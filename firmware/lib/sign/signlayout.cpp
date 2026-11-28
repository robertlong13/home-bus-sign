#include "signlayout.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace signlayout {

const Rgb COLORS[COLOR_COUNT] = {
    {0, 0, 0},        // OFF
    {255, 120, 0},    // ROUTE
    {255, 210, 150},  // DEST
    {0, 230, 70},     // LIVE
    {130, 130, 150},  // SCHEDULED
    {255, 30, 20},    // LATE
    {0, 170, 255},    // EARLY
    {255, 120, 0},    // NOTICE
};

struct Glyph {
  char ch;
  uint8_t rows[7];
};

static const Glyph FONT[] = {
#include "font.inc"
};

static const uint8_t *findGlyph(char ch) {
  for (const Glyph &g : FONT) {
    if (g.ch == ch) return g.rows;
  }
  return nullptr;
}

const uint8_t *glyph(char ch) {
  const uint8_t *rows = findGlyph(ch);
  if (rows == nullptr) {
    rows = findGlyph(static_cast<char>(toupper(static_cast<unsigned char>(ch))));
  }
  return rows != nullptr ? rows : findGlyph('?');
}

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

// ------------------------------------------------------------------- layout

std::vector<Part> rightSide(const busdata::Departure &dep, int64_t now) {
  if (dep.cancelled) return {{"CANX", LATE}};

  const int64_t secs = dep.when() - now;
  const uint8_t color = dep.live ? LIVE : SCHEDULED;
  std::vector<Part> parts;
  if (secs < 60) {
    parts.push_back({"NOW", color});
  } else if (secs < 60 * 60) {
    parts.push_back({std::to_string(secs / 60) + "m", color});
  } else {
    int hour, minute;
    busdata::sydneyHm(dep.when(), hour, minute);
    hour = hour % 12 == 0 ? 12 : hour % 12;
    char text[8];
    snprintf(text, sizeof text, "%d:%02d", hour, minute);
    parts.push_back({text, color});
  }

  const int delay = dep.delayMinutes();
  if (delay >= 1) {
    parts.push_back({"+" + std::to_string(std::min(delay, 99)), LATE});
  } else if (delay <= -1) {
    parts.push_back({"-" + std::to_string(std::min(-delay, 99)), EARLY});
  }
  return parts;
}

void drawRow(const Put &put, int y, const busdata::Departure &dep, int64_t now,
             int width) {
  const std::string route = dep.route.substr(0, 4);
  drawText(put, 0, y, route, ROUTE);
  // A four-character route such as "N90X" pushes the destination right a bit.
  const int destX = route.size() <= 3 ? CHAR_W * 4 : CHAR_W * 4 + 3;

  const std::vector<Part> parts = rightSide(dep, now);
  const int gap = 2;  // extra pixels between "5m" and "+2"
  int chars = 0;
  for (const Part &part : parts) chars += static_cast<int>(part.text.size());
  const int total =
      chars * CHAR_W - 1 + gap * (static_cast<int>(parts.size()) - 1);
  int x = width - total;
  for (const Part &part : parts) {
    x = drawText(put, x, y, part.text, part.color) + gap;
  }

  // Keep at least 4 clear pixels between the destination and the time.
  const int room = width - total - 4 - destX;
  const int maxChars = std::max(0, (room + 1) / CHAR_W);
  drawText(put, destX, y, shortDest(dep.dest).substr(0, maxChars), DEST);
}

void drawBoard(const Put &put, const std::vector<busdata::Departure> &top,
               const std::vector<busdata::Departure> &bottom, int64_t now,
               int width) {
  const std::vector<busdata::Departure> *halves[2] = {&top, &bottom};
  for (int half = 0; half < 2; half++) {
    const int y0 = half * 2 * ROW_H;
    const std::vector<busdata::Departure> &rows = *halves[half];
    if (rows.empty()) {
      drawText(put, 0, y0, "NO BUSES", SCHEDULED);
      continue;
    }
    for (size_t i = 0; i < rows.size() && i < 2; i++) {
      drawRow(put, y0 + static_cast<int>(i) * ROW_H, rows[i], now, width);
    }
  }
}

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
