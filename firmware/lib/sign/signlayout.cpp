#include "signlayout.h"

#include <algorithm>
#include <cctype>

namespace signlayout {

const Rgb COLORS[COLOR_COUNT] = {
    {0, 0, 0},        // OFF
    {255, 120, 0},    // ROUTE
    {255, 210, 150},  // DEST
    {191, 157, 112},  // DEST_DIM
    {0, 230, 70},     // LIVE
    {130, 130, 150},  // SCHEDULED
    {0, 138, 42},     // LIVE_DIM
    {78, 78, 90},     // SCHEDULED_DIM
    {0, 150, 255},    // HEADING
    {60, 60, 95},     // RULE
    {255, 120, 0},    // NOTICE
};

const char COLOR_CODES[COLOR_COUNT + 1] = ".rdblsgth-n";

// -------------------------------------------------------------------- fonts

template <int ROWS>
struct Glyph {
  char ch;
  uint8_t rows[ROWS];
};

static const Glyph<7> FONT[] = {
#include "font.inc"
};

static const Glyph<5> SMALL_FONT[] = {
#include "font3x5.inc"
};

template <int ROWS, size_t N>
static const uint8_t *findGlyph(const Glyph<ROWS> (&font)[N], char ch) {
  for (const Glyph<ROWS> &g : font) {
    if (g.ch == ch) return g.rows;
  }
  return nullptr;
}

template <int ROWS, size_t N>
static const uint8_t *glyphOrFallback(const Glyph<ROWS> (&font)[N], char ch) {
  const uint8_t *rows = findGlyph(font, ch);
  if (rows == nullptr) {
    rows = findGlyph(
        font, static_cast<char>(toupper(static_cast<unsigned char>(ch))));
  }
  return rows != nullptr ? rows : findGlyph(font, '?');
}

const uint8_t *glyph(char ch) { return glyphOrFallback(FONT, ch); }

const uint8_t *smallGlyph(char ch) { return glyphOrFallback(SMALL_FONT, ch); }

int textWidth(const std::string &text) {
  return text.empty() ? 0 : static_cast<int>(text.size()) * CHAR_W - 1;
}

int drawText(const Put &put, int x, int y, const std::string &text,
             uint8_t color) {
  for (char ch : text) {
    const uint8_t *rows = glyph(ch);
    for (int row = 0; row < 7; row++) {
      for (int col = 0; col < 5; col++) {
        if (rows[row] & (16 >> col)) put(x + col, y + row, color);
      }
    }
    x += CHAR_W;
  }
  return x;
}

void drawTextRight(const Put &put, int right, int y, const std::string &text,
                   uint8_t color) {
  drawText(put, right - textWidth(text) + 1, y, text, color);
}

int smallWidth(const std::string &text) {
  return text.empty() ? 0 : static_cast<int>(text.size()) * SMALL_CHAR_W - 1;
}

int drawSmall(const Put &put, int x, int y, const std::string &text,
              uint8_t color) {
  for (char ch : text) {
    const uint8_t *rows = smallGlyph(ch);
    for (int row = 0; row < 5; row++) {
      for (int col = 0; col < 3; col++) {
        if (rows[row] & (4 >> col)) put(x + col, y + row, color);
      }
    }
    x += SMALL_CHAR_W;
  }
  return x;
}

void drawSmallRight(const Put &put, int right, int y, const std::string &text,
                    uint8_t color) {
  drawSmall(put, right - smallWidth(text) + 1, y, text, color);
}

// ------------------------------------------------------------- destinations

struct Replacement {
  const char *from;
  const char *to;
};

// Whole-name replacements (checked first), then word abbreviations.
static const Replacement DEST_NAMES[] = {
    {"CITY SUSSEX ST", "CITY"},
    {"CITY WYNYARD", "CITY"},
    {"CITY QVB", "CITY"},
    {"ROYAL NORTH SHORE HOSPITAL", "RNS HOSP"},
};
static const Replacement DEST_WORDS[] = {
    {"NORTH", "NTH"},   {"SOUTH", "STH"},    {"EAST", "E"},
    {"WEST", "W"},      {"POINT", "PT"},     {"STATION", ""},
    {"INTERCHANGE", ""}, {"WHARF", "WHF"},   {"HOSPITAL", "HOSP"},
    {"STREET", "ST"},   {"ROAD", "RD"},
};

std::string shortDest(const std::string &name) {
  std::string text = name.substr(0, name.find(','));
  for (char &c : text) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
  const size_t via = text.find(" VIA ");
  if (via != std::string::npos) text.resize(via);

  // Split on whitespace, which also trims the ends.
  std::vector<std::string> words;
  std::string current;
  for (char c : text + " ") {
    if (isspace(static_cast<unsigned char>(c))) {
      if (!current.empty()) words.push_back(current);
      current.clear();
    } else {
      current += c;
    }
  }

  std::string joined;
  for (const std::string &word : words) {
    if (!joined.empty()) joined += ' ';
    joined += word;
  }
  for (const Replacement &r : DEST_NAMES) {
    if (joined == r.from) return r.to;
  }

  std::string result;
  for (std::string word : words) {
    for (const Replacement &r : DEST_WORDS) {
      if (word == r.from) {
        word = r.to;
        break;
      }
    }
    if (word.empty()) continue;
    if (!result.empty()) result += ' ';
    result += word;
  }
  return result;
}

std::string destTag(const std::string &name, size_t room) {
  std::string tag = shortDest(name);
  // A leading compass word keeps only its initial, so the place name that
  // tells destinations apart survives the cut: "NTH SYDNEY" -> "N SYD".
  static const char *const COMPASS[] = {"NTH", "STH", "E", "W"};
  const size_t space = tag.find(' ');
  if (space != std::string::npos) {
    const std::string first = tag.substr(0, space);
    for (const char *word : COMPASS) {
      if (first == word) {
        const size_t end = tag.find(' ', space + 1);
        const std::string second = tag.substr(space + 1, end - space - 1);
        tag = first.substr(0, 1) + " " + second.substr(0, 3);
        break;
      }
    }
  }
  tag = tag.substr(0, room);
  while (!tag.empty() && tag.back() == ' ') tag.pop_back();
  return tag;
}

// ----------------------------------------------------------------- messages

void drawMessage(const Put &put, const std::string &line1,
                 const std::string &line2, int width) {
  const std::string *lines[2] = {&line1, &line2};
  for (int i = 0; i < 2; i++) {
    if (lines[i]->empty()) continue;
    const int x = std::max(0, (width - textWidth(*lines[i])) / 2);
    drawText(put, x, 8 + i * ROW_H, *lines[i], NOTICE);
  }
}

}  // namespace signlayout
