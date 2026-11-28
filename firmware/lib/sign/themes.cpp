#include "themes.h"

#include <algorithm>

namespace themes {

using busdata::BusTime;
using busdata::RouteTimes;
using signlayout::Put;

std::vector<RouteTimes> byNextBus(std::vector<RouteTimes> routes) {
  std::stable_sort(routes.begin(), routes.end(),
                   [](const RouteTimes &a, const RouteTimes &b) {
                     return a.times[0].minutes < b.times[0].minutes;
                   });
  return routes;
}

// The index of the route whose next bus is soonest (the first, on a tie).
static int soonest(const std::vector<RouteTimes> &routes) {
  int best = 0;
  for (size_t i = 1; i < routes.size(); i++) {
    if (routes[i].times[0].minutes < routes[best].times[0].minutes) {
      best = static_cast<int>(i);
    }
  }
  return best;
}

// The next bus on a route is drawn at full brightness, later ones dimmer.
static uint8_t timeColor(const BusTime &bus, size_t column) {
  if (column == 0) return bus.live ? signlayout::LIVE : signlayout::SCHEDULED;
  return bus.live ? signlayout::LIVE_DIM : signlayout::SCHEDULED_DIM;
}

static Side sorted(const Side &side) { return {side.heading, byNextBus(side.routes)}; }

// Draws a route in the 5x7 font, or in the small one if it has four
// characters, which don't fit at full size.
static void drawRoute(const Put &put, int x, int y, const std::string &route,
                      uint8_t color) {
  if (route.size() <= 3) {
    signlayout::drawText(put, x, y, route, color);
  } else {
    signlayout::drawSmall(put, x, y + 1, route.substr(0, 4), color);
  }
}

// ---------------------------------------------------------------------- BIG
// 5x7 font. Each panel has four rows: the route, then its next three buses in
// right-aligned columns. A panel's content is 59 pixels wide.

static void bigPanel(const Put &put, int x0, const Side &side, bool highlight) {
  const std::vector<RouteTimes> &routes = side.routes;
  if (routes.empty()) {
    signlayout::drawText(put, x0 + 6, 12, "NO BUSES", signlayout::SCHEDULED);
    return;
  }
  const int first = highlight ? soonest(routes) : -1;
  for (size_t i = 0; i < routes.size() && i < 4; i++) {
    const RouteTimes &r = routes[i];
    const int y = static_cast<int>(i) * signlayout::ROW_H;
    const uint8_t color =
        static_cast<int>(i) == first ? signlayout::DEST : signlayout::ROUTE;
    drawRoute(put, x0, y, r.route, color);
    for (size_t col = 0; col < r.times.size() && col < 3; col++) {
      signlayout::drawTextRight(put, x0 + 30 + static_cast<int>(col) * 14, y,
                                std::to_string(r.times[col].minutes),
                                timeColor(r.times[col], col));
    }
  }
}

static void drawBigPanels(const Put &put, const Side &left, const Side &right,
                          bool highlight) {
  bigPanel(put, 1, left, highlight);
  for (int y = 0; y < 31; y++) put(63, y, signlayout::RULE);
  bigPanel(put, 67, right, highlight);
}

// Routes stay in timetable order; the one with the next bus is lit white.
static void themeBig(const Put &put, const Board &board) {
  drawBigPanels(put, board.left, board.right, true);
}

static void themeBigSorted(const Put &put, const Board &board) {
  drawBigPanels(put, sorted(board.left), sorted(board.right), false);
}

// -------------------------------------------------------------------- SMALL
// 3x5 font. Each panel has a heading, then four rows: route, a short
// destination, and the next three buses. A panel's content is 62 pixels wide.

static void smallPanel(const Put &put, int x0, const Side &side) {
  signlayout::drawSmall(put, x0, 0, side.heading.substr(0, 15),
                        signlayout::HEADING);
  for (int x = x0; x < x0 + 62; x++) put(x, 6, signlayout::RULE);

  const std::vector<RouteTimes> &routes = side.routes;
  if (routes.empty()) {
    signlayout::drawSmall(put, x0, 14, "NO BUSES", signlayout::SCHEDULED);
    return;
  }
  for (size_t i = 0; i < routes.size() && i < 4; i++) {
    const RouteTimes &r = routes[i];
    const int y = 8 + static_cast<int>(i) * signlayout::SMALL_ROW_H;
    const std::string route = r.route.substr(0, 4);
    signlayout::drawSmall(put, x0, y, route, signlayout::ROUTE);
    // A four-character route leaves room for one letter less of destination.
    const int tagX = route.size() <= 3 ? 14 : 16;
    signlayout::drawSmall(put, x0 + tagX, y,
                          signlayout::destTag(r.dest, (34 - tagX) / 4),
                          signlayout::DEST);
    for (size_t col = 0; col < r.times.size() && col < 3; col++) {
      signlayout::drawSmallRight(put, x0 + 41 + static_cast<int>(col) * 10, y,
                                 std::to_string(r.times[col].minutes),
                                 timeColor(r.times[col], col));
    }
  }
}

static void themeSmall(const Put &put, const Board &board) {
  smallPanel(put, 0, board.left);
  smallPanel(put, 66, board.right);
}

static void themeSmallSorted(const Put &put, const Board &board) {
  smallPanel(put, 0, sorted(board.left));
  smallPanel(put, 66, sorted(board.right));
}

// --------------------------------------------------------------------- WIDE
// 5x7 font, one direction across both panels: four rows of route, destination
// spelled out, and the next three buses. The other direction isn't shown.

static void widePanel(const Put &put, const Side &side) {
  const std::vector<RouteTimes> &routes = side.routes;
  if (routes.empty()) {
    // With no destinations on show, the heading says which direction this is.
    const std::string lines[2] = {side.heading.substr(0, 21), "NO BUSES"};
    const uint8_t colors[2] = {signlayout::HEADING, signlayout::SCHEDULED};
    for (int i = 0; i < 2; i++) {
      signlayout::drawText(
          put, (signlayout::WIDTH - signlayout::textWidth(lines[i])) / 2,
          8 + i * signlayout::ROW_H, lines[i], colors[i]);
    }
    return;
  }
  const int first = soonest(routes);
  for (size_t i = 0; i < routes.size() && i < 4; i++) {
    const RouteTimes &r = routes[i];
    const int y = static_cast<int>(i) * signlayout::ROW_H;
    drawRoute(put, 0, y, r.route,
              static_cast<int>(i) == first ? signlayout::DEST
                                           : signlayout::ROUTE);
    signlayout::drawText(put, 21, y, signlayout::shortDest(r.dest).substr(0, 11),
                         signlayout::DEST_DIM);
    for (size_t col = 0; col < r.times.size() && col < 3; col++) {
      signlayout::drawTextRight(put, 99 + static_cast<int>(col) * 14, y,
                                std::to_string(r.times[col].minutes),
                                timeColor(r.times[col], col));
    }
  }
}

// These two are named for the directions on this sign. They show the left
// and the right stop, whatever HEADING_LEFT and HEADING_RIGHT are set to.
static void themeNorthboundBig(const Put &put, const Board &board) {
  widePanel(put, board.left);
}

static void themeSouthboundBig(const Put &put, const Board &board) {
  widePanel(put, board.right);
}

// ---------------------------------------------------------------------------

const Theme THEMES[] = {
    {"BIG", themeBig},
    {"BIG SORTED", themeBigSorted},
    {"SMALL", themeSmall},
    {"SMALL SORTED", themeSmallSorted},
    {"NORTHBOUND BIG", themeNorthboundBig},
    {"SOUTHBOUND BIG", themeSouthboundBig},
};
const int THEME_COUNT = sizeof THEMES / sizeof THEMES[0];

int find(const std::string &name) {
  for (int i = 0; i < THEME_COUNT; i++) {
    if (name == THEMES[i].name) return i;
  }
  return 0;
}

}  // namespace themes
