// What themes draw with: the sign's size and colors, two LED fonts, and
// destination shortening. The themes themselves are in themes.h.
//
// Everything draws through a put(x, y, color) callback, so the same code
// drives the real LED panels and the tests on a computer.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

namespace signlayout {

constexpr int WIDTH = 128;
constexpr int HEIGHT = 32;

// Palette indexes into COLORS. A theme that needs another color adds it
// here, in COLORS and in COLOR_CODES.
enum Color : uint8_t {
  OFF,
  ROUTE,          // amber, like a bus destination blind
  DEST,           // warm white
  DEST_DIM,       // the same, dimmer, for long runs of text
  LIVE,           // green: minutes from GPS tracking
  SCHEDULED,      // gray: timetable only, bus not tracked
  LIVE_DIM,       // the same two, for buses after the next one
  SCHEDULED_DIM,
  HEADING,        // blue
  RULE,           // faint dividing lines
  NOTICE,         // amber messages
  COLOR_COUNT
};

struct Rgb {
  uint8_t r, g, b;
};
extern const Rgb COLORS[COLOR_COUNT];

// One character per Color, for showing the sign as text: on the status page
// and in the tests' expected pictures.
extern const char COLOR_CODES[COLOR_COUNT + 1];

using Put = std::function<void(int x, int y, uint8_t color)>;

// ------------------------------------------------------------------- fonts
// Both fonts fall back to a character's upper-case form, then to '?'. Text is
// placed by its top-left corner; the draw functions return the x after it.

// 5x7 font, 6 pixels per character and 8 per line: letters 28 mm tall.
constexpr int CHAR_W = 6;
constexpr int ROW_H = 8;
const uint8_t *glyph(char ch);  // seven rows, bit 4 = leftmost pixel
int textWidth(const std::string &text);
int drawText(const Put &put, int x, int y, const std::string &text,
             uint8_t color);
// As drawText, but ending at column `right`.
void drawTextRight(const Put &put, int right, int y, const std::string &text,
                   uint8_t color);

// 3x5 font, 4 pixels per character and 6 per line: letters 20 mm tall.
constexpr int SMALL_CHAR_W = 4;
constexpr int SMALL_ROW_H = 6;
const uint8_t *smallGlyph(char ch);  // five rows, bit 2 = leftmost pixel
int smallWidth(const std::string &text);
int drawSmall(const Put &put, int x, int y, const std::string &text,
              uint8_t color);
void drawSmallRight(const Put &put, int right, int y, const std::string &text,
                    uint8_t color);

// ------------------------------------------------------------ destinations

// Shortens a destination for the sign, e.g. "City Sussex St" -> "CITY",
// "Ryde via Lane Cove" -> "RYDE".
std::string shortDest(const std::string &name);

// Cuts a destination to at most `room` characters, e.g. "North Sydney" ->
// "N SYD", "McMahons Point" -> "MCMAH".
std::string destTag(const std::string &name, size_t room = 5);

// ---------------------------------------------------------------- messages

// One or two centered lines in the middle of the sign.
void drawMessage(const Put &put, const std::string &line1,
                 const std::string &line2 = "", int width = WIDTH);

}  // namespace signlayout
