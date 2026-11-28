// The sign's themes: different ways of drawing the same board of upcoming
// buses. The UP and DOWN buttons step through THEMES.
//
// To add a theme, write a function that draws a Board through put, using the
// fonts and colors in signlayout.h, and add it to THEMES in themes.cpp with
// the name to show on the sign. mockups/render.py is the place to try a
// layout out as a picture first.
#pragma once

#include <string>
#include <vector>

#include "busdata.h"
#include "signlayout.h"

namespace themes {

// The buses in one direction: the left or the right panel.
struct Side {
  std::string heading;  // e.g. "NORTHBOUND"
  // Up to four routes in timetable order, as busdata::nextByRoute returns.
  std::vector<busdata::RouteTimes> routes;
};

struct Board {
  Side left, right;
};

struct Theme {
  const char *name;  // shown on the sign when the theme is chosen
  void (*draw)(const signlayout::Put &put, const Board &board);
};

extern const Theme THEMES[];
extern const int THEME_COUNT;

// The index of the theme with this name, or 0 if there isn't one.
int find(const std::string &name);

// Routes reordered so the one with the soonest bus is first.
std::vector<busdata::RouteTimes> byNextBus(
    std::vector<busdata::RouteTimes> routes);

}  // namespace themes
