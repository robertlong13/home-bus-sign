// What the sign looks like: a 5x7 LED font and the 4-row layout.
//
// Everything draws through a put(x, y, color) callback, so the same code
// drives the real LED panels and the tests on a computer.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "busdata.h"

namespace signlayout {

constexpr int WIDTH = 128;
constexpr int HEIGHT = 32;
constexpr int CHAR_W = 6;  // 5 pixels plus 1 pixel gap
constexpr int ROW_H = 8;   // 7 pixel letters plus 1 pixel gap

// Palette indexes into COLORS.
enum Color : uint8_t {
  OFF,
  ROUTE,      // amber, like a bus destination blind
  DEST,       // warm white
  LIVE,       // green: minutes from GPS tracking
  SCHEDULED,  // gray: timetable only, bus not tracked
  LATE,       // red: "+3" = three minutes late
  EARLY,      // blue: "-1" = one minute early
  NOTICE,     // amber messages
  COLOR_COUNT
};

struct Rgb {
  uint8_t r, g, b;
};
extern const Rgb COLORS[COLOR_COUNT];

using Put = std::function<void(int x, int y, uint8_t color)>;

// The seven rows of a character's glyph, bit 4 = leftmost pixel. Characters
// without a glyph fall back to their upper-case form, then to '?'.
const uint8_t *glyph(char ch);

int textWidth(const std::string &text);

// Draws text with its top-left corner at (x, y); returns the x after it.
int drawText(const Put &put, int x, int y, const std::string &text,
             uint8_t color);

// Shortens a destination for the sign, e.g. "City Sussex St" -> "CITY",
// "Ryde via Lane Cove" -> "RYDE".
std::string shortDest(const std::string &name);

struct Part {
  std::string text;
  uint8_t color;
  bool operator==(const Part &other) const {
    return text == other.text && color == other.color;
  }
};

// The colored pieces at the right end of a row, e.g. "4m" then "+2".
std::vector<Part> rightSide(const busdata::Departure &dep, int64_t now);

void drawRow(const Put &put, int y, const busdata::Departure &dep, int64_t now,
             int width = WIDTH);

// top and bottom each hold up to two departures; an empty half shows
// "NO BUSES".
void drawBoard(const Put &put, const std::vector<busdata::Departure> &top,
               const std::vector<busdata::Departure> &bottom, int64_t now,
               int width = WIDTH);

// One or two centered lines in the middle of the sign.
void drawMessage(const Put &put, const std::string &line1,
                 const std::string &line2 = "", int width = WIDTH);

}  // namespace signlayout
