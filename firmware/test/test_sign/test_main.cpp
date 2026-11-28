// Tests for the time, parsing, layout and theme logic. Run on a computer:
//   pio test -e native
#include <cstring>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include <unity.h>

#include "busdata.h"
#include "fixtures.h"
#include "signlayout.h"
#include "theme_fixtures.h"
#include "themes.h"

using busdata::Departure;
using busdata::RouteTimes;

void setUp() {}
void tearDown() {}

static std::vector<Departure> parse(const char *json) {
  std::vector<Departure> out;
  TEST_ASSERT_TRUE(busdata::parseDepartures(json, strlen(json), out));
  return out;
}

// ---------------------------------------------------------------------- time

static void test_iso_round_trip() {
  int64_t t = 0;
  TEST_ASSERT_TRUE(busdata::parseIso("2026-11-23T16:33:42Z", t));
  TEST_ASSERT_EQUAL_INT64(1795451622, t);
  int y, m, d;
  busdata::civilFromDays(t / 86400, y, m, d);
  TEST_ASSERT_EQUAL(2026, y);
  TEST_ASSERT_EQUAL(11, m);
  TEST_ASSERT_EQUAL(23, d);
  TEST_ASSERT_FALSE(busdata::parseIso(nullptr, t));
  TEST_ASSERT_FALSE(busdata::parseIso("", t));
  TEST_ASSERT_FALSE(busdata::parseIso("not a timestamp at all", t));
}

static void test_http_date() {
  int64_t t = 0;
  TEST_ASSERT_TRUE(busdata::parseHttpDate("Mon, 23 Nov 2026 16:33:42 GMT", t));
  TEST_ASSERT_EQUAL_INT64(1795451622, t);
  TEST_ASSERT_TRUE(busdata::parseHttpDate("Sat, 28 NOV 2026 03:02:59 GMT", t));
  TEST_ASSERT_EQUAL_INT64(1795834979, t);
  TEST_ASSERT_FALSE(busdata::parseHttpDate("", t));
  TEST_ASSERT_FALSE(busdata::parseHttpDate(nullptr, t));
  TEST_ASSERT_FALSE(busdata::parseHttpDate("Mon, 23 Xyz 2026 16:33:42 GMT", t));
}

static void test_sydney_daylight_saving() {
  using busdata::epoch;
  using busdata::sydneyOffset;
  // DST ended 3:00 AEDT Sun 5 Apr 2026 = 16:00 UTC Sat 4 Apr
  TEST_ASSERT_EQUAL(11 * 3600, sydneyOffset(epoch(2026, 4, 4, 15, 59)));
  TEST_ASSERT_EQUAL(10 * 3600, sydneyOffset(epoch(2026, 4, 4, 16, 0)));
  // DST started 2:00 AEST Sun 4 Oct 2026 = 16:00 UTC Sat 3 Oct
  TEST_ASSERT_EQUAL(10 * 3600, sydneyOffset(epoch(2026, 10, 3, 15, 59)));
  TEST_ASSERT_EQUAL(11 * 3600, sydneyOffset(epoch(2026, 10, 3, 16, 0)));
  // Mid-winter and mid-summer
  TEST_ASSERT_EQUAL(10 * 3600, sydneyOffset(epoch(2026, 7, 1)));
  TEST_ASSERT_EQUAL(11 * 3600, sydneyOffset(epoch(2027, 1, 1)));
}

static void test_sydney_clock() {
  int h, m;
  busdata::sydneyHm(FIXTURE_NOW, h, m);
  TEST_ASSERT_EQUAL(7, h);
  TEST_ASSERT_EQUAL(50, m);
}

static void test_clock_runs_on() {
  busdata::Clock clock;
  TEST_ASSERT_FALSE(clock.known());
  clock.set(1000, 5);
  TEST_ASSERT_TRUE(clock.known());
  TEST_ASSERT_EQUAL_INT64(1060, clock.now(65));
}

// ------------------------------------------------------------------- parsing

static void test_parse() {
  const std::vector<Departure> top = parse(NORTHBOUND_JSON);
  const std::vector<Departure> bottom = parse(SOUTHBOUND_JSON);
  TEST_ASSERT_EQUAL_size_t(4, top.size());
  TEST_ASSERT_EQUAL_STRING("290", top[1].route.c_str());
  TEST_ASSERT_EQUAL_STRING("Epping", top[1].dest.c_str());
  TEST_ASSERT_TRUE(top[1].live);
  TEST_ASSERT_EQUAL_INT64(140, top[1].estimated - top[1].planned);
  TEST_ASSERT_EQUAL_INT64(top[1].estimated, top[1].when());
  TEST_ASSERT_FALSE(top[2].live);
  TEST_ASSERT_EQUAL_INT64(top[2].planned, top[2].when());
  TEST_ASSERT_TRUE(bottom[1].cancelled);
}

static void test_parse_details() {
  // Not realtime-controlled: the estimate is ignored. Route falls back from
  // disassembledName to number to "?". A status mentioning cancellation counts.
  const char json[] =
      "{\"stopEvents\":["
      "{\"departureTimePlanned\":\"2026-11-23T21:00:00Z\","
      "\"departureTimeEstimated\":\"2026-11-23T21:05:00Z\","
      "\"isRealtimeControlled\":false,"
      "\"transportation\":{\"number\":\"N90\",\"destination\":{\"name\":\"Hornsby\"}}},"
      "{\"departureTimePlanned\":\"2026-11-23T21:10:00Z\","
      "\"realtimeStatus\":[\"MONITORED\",\"Trip_Cancelled\"]},"
      "{\"transportation\":{\"number\":\"1\"}}"
      "]}";
  const std::vector<Departure> deps = parse(json);
  TEST_ASSERT_EQUAL_size_t(2, deps.size());  // third has no planned time
  TEST_ASSERT_FALSE(deps[0].live);
  TEST_ASSERT_EQUAL_STRING("N90", deps[0].route.c_str());
  TEST_ASSERT_FALSE(deps[0].cancelled);
  TEST_ASSERT_EQUAL_STRING("?", deps[1].route.c_str());
  TEST_ASSERT_EQUAL_STRING("", deps[1].dest.c_str());
  TEST_ASSERT_TRUE(deps[1].cancelled);
}

static void test_empty_and_bad_responses() {
  std::vector<Departure> out = parse(NORTHBOUND_JSON);
  TEST_ASSERT_TRUE(busdata::parseDepartures("{}", 2, out));
  TEST_ASSERT_EQUAL_size_t(0, out.size());
  TEST_ASSERT_FALSE(busdata::parseDepartures("<html>", 6, out));
  TEST_ASSERT_FALSE(busdata::parseDepartures("", 0, out));
}

static void test_deeply_nested_response_parses() {
  // Real responses nest deeper than ArduinoJson's default limit in parts the
  // sign skips.
  std::string json = "{\"stopEvents\":[{\"departureTimePlanned\":"
                     "\"2026-11-23T21:00:00Z\",\"location\":";
  for (int i = 0; i < 20; i++) json += "{\"parent\":";
  json += "1";
  for (int i = 0; i < 20; i++) json += "}";
  json += "}]}";
  std::vector<Departure> out;
  TEST_ASSERT_TRUE(busdata::parseDepartures(json.c_str(), json.size(), out));
  TEST_ASSERT_EQUAL_size_t(1, out.size());
}

static void test_url() {
  const std::string url = busdata::departureUrl("206530");
  TEST_ASSERT_NOT_NULL(strstr(url.c_str(), "name_dm=206530"));
  TEST_ASSERT_NOT_NULL(strstr(url.c_str(), "outputFormat=rapidJSON"));
}

// ------------------------------------------------------------ buses by route

static const int64_t NOW = FIXTURE_NOW;

// A bus `seconds` away.
static Departure bus(const char *route, int seconds, bool live = true,
                     const char *dest = "Somewhere") {
  Departure dep;
  dep.route = route;
  dep.dest = dest;
  dep.planned = NOW + seconds;
  dep.estimated = NOW + seconds;
  dep.live = live;
  return dep;
}

// "144:18L 252:11S" for routes with those next buses (L live, S scheduled).
static std::string summary(const std::vector<RouteTimes> &routes) {
  std::string out;
  for (const RouteTimes &r : routes) {
    if (!out.empty()) out += " ";
    out += r.route + ":";
    for (size_t i = 0; i < r.times.size(); i++) {
      if (i) out += ",";
      out += std::to_string(r.times[i].minutes) + (r.times[i].live ? "L" : "S");
    }
  }
  return out;
}

static void assertSummary(const char *expected,
                          const std::vector<RouteTimes> &routes) {
  TEST_ASSERT_EQUAL_STRING(expected, summary(routes).c_str());
}

static void test_groups_by_route_in_timetable_order() {
  const std::vector<Departure> top = parse(NORTHBOUND_JSON);
  // The 144 leaving in 20 s can't be caught, so its next one is listed.
  assertSummary("144:18L 252:11S 290:5L", busdata::nextByRoute(top, NOW, 1));
  assertSummary("144:0L,18L 252:11S 290:5L", busdata::nextByRoute(top, NOW, 0));
}

static void test_cancelled_trips_are_left_out() {
  const std::vector<RouteTimes> routes =
      busdata::nextByRoute(parse(SOUTHBOUND_JSON), NOW, 1);
  assertSummary("254:75S 287:14L 290:5L", routes);
  TEST_ASSERT_EQUAL_STRING("City Sussex St", routes[2].dest.c_str());
}

static void test_ignore_routes() {
  assertSummary("252:11S 290:5L",
                busdata::nextByRoute(parse(NORTHBOUND_JSON), NOW, 0, {"144"}));
}

static void test_three_times_per_route_soonest_first() {
  const std::vector<Departure> deps = {
      bus("144", 40 * 60), bus("144", 10 * 60, false), bus("144", 30 * 60),
      bus("144", 20 * 60), bus("144", 50 * 60)};
  assertSummary("144:10S,20L,30L", busdata::nextByRoute(deps, NOW));
}

static void test_destination_is_the_next_bus_on_the_route() {
  const std::vector<Departure> deps = {bus("254", 30 * 60, true, "Later"),
                                       bus("254", 5 * 60, true, "Sooner")};
  TEST_ASSERT_EQUAL_STRING("Sooner",
                           busdata::nextByRoute(deps, NOW)[0].dest.c_str());
}

static void test_only_shows_buses_under_100_minutes_away() {
  const std::vector<Departure> deps = {bus("144", 99 * 60 + 59),
                                       bus("144", 100 * 60),
                                       bus("252", 100 * 60)};
  assertSummary("144:99L", busdata::nextByRoute(deps, NOW));
}

static void test_keeps_the_four_routes_with_the_soonest_buses() {
  const std::vector<Departure> deps = {
      bus("291", 4 * 60), bus("144", 9 * 60),  bus("252", 8 * 60),
      bus("254", 16 * 60), bus("261", 12 * 60), bus("144", 19 * 60)};
  assertSummary("144:9L,19L 252:8L 261:12L 291:4L",
                busdata::nextByRoute(deps, NOW));
  assertSummary("252:8L 291:4L", busdata::nextByRoute(deps, NOW, 0, {}, 2));
}

static void test_route_order() {
  const std::vector<Departure> deps = {bus("N90", 60), bus("320X", 60),
                                       bus("144", 60), bus("20", 60),
                                       bus("320", 60)};
  assertSummary("20:1L 144:1L 320:1L 320X:1L N90:1L",
                busdata::nextByRoute(deps, NOW, 0, {}, 5));
}

static void test_no_buses() {
  TEST_ASSERT_EQUAL_size_t(0, busdata::nextByRoute({}, NOW).size());
}

// ------------------------------------------------------- fonts, destinations

static void test_short_dest() {
  using signlayout::shortDest;
  TEST_ASSERT_EQUAL_STRING("CITY", shortDest("City Sussex St").c_str());
  TEST_ASSERT_EQUAL_STRING("MCMAHONS PT", shortDest("McMahons Point").c_str());
  TEST_ASSERT_EQUAL_STRING("NTH SYDNEY", shortDest("North Sydney").c_str());
  TEST_ASSERT_EQUAL_STRING("CHATSWOOD",
                           shortDest("Chatswood Station, Chatswood").c_str());
  TEST_ASSERT_EQUAL_STRING("RYDE", shortDest("Ryde via Lane Cove").c_str());
  TEST_ASSERT_EQUAL_STRING("", shortDest("").c_str());
}

static void test_dest_tag() {
  using signlayout::destTag;
  TEST_ASSERT_EQUAL_STRING("CHATS", destTag("Chatswood").c_str());
  TEST_ASSERT_EQUAL_STRING("MANLY", destTag("Manly").c_str());
  TEST_ASSERT_EQUAL_STRING("N SYD", destTag("North Sydney").c_str());
  TEST_ASSERT_EQUAL_STRING("MCMAH", destTag("Mcmahons Point").c_str());
  TEST_ASSERT_EQUAL_STRING("CITY", destTag("City Sussex St").c_str());
  TEST_ASSERT_EQUAL_STRING("RNS", destTag("Royal North Shore Hospital", 4).c_str());
  TEST_ASSERT_EQUAL_STRING("E", destTag("East").c_str());
  TEST_ASSERT_EQUAL_STRING("", destTag("").c_str());
}

static void test_glyph_fallbacks() {
  using signlayout::glyph;
  using signlayout::smallGlyph;
  TEST_ASSERT_EQUAL_PTR(glyph('A'), glyph('a'));  // no lower-case a
  TEST_ASSERT_TRUE(glyph('M') != glyph('m'));     // but m has its own
  TEST_ASSERT_EQUAL_PTR(glyph('?'), glyph('~'));  // unknown
  TEST_ASSERT_EQUAL_PTR(smallGlyph('A'), smallGlyph('a'));
  TEST_ASSERT_EQUAL_PTR(smallGlyph('?'), smallGlyph('~'));
  for (int ch = 32; ch < 127; ch++) {
    const uint8_t *rows = glyph(static_cast<char>(ch));
    for (int row = 0; row < 7; row++) TEST_ASSERT_TRUE(rows[row] < 32);
    rows = smallGlyph(static_cast<char>(ch));
    for (int row = 0; row < 5; row++) TEST_ASSERT_TRUE(rows[row] < 8);
  }
}

static void test_every_color_has_a_code() {
  TEST_ASSERT_EQUAL_size_t(signlayout::COLOR_COUNT,
                           strlen(signlayout::COLOR_CODES));
  const std::set<char> codes(signlayout::COLOR_CODES,
                             signlayout::COLOR_CODES + signlayout::COLOR_COUNT);
  TEST_ASSERT_EQUAL_size_t(signlayout::COLOR_COUNT, codes.size());
}

// -------------------------------------------------------------------- themes

// Draws into 32 strings, one COLOR_CODES character per LED, and fails if
// anything is drawn outside the sign or twice on one LED.
static std::vector<std::string> render(
    const std::function<void(const signlayout::Put &)> &draw) {
  std::vector<std::string> grid(signlayout::HEIGHT,
                                std::string(signlayout::WIDTH, '.'));
  draw([&](int x, int y, uint8_t color) {
    TEST_ASSERT_TRUE(x >= 0 && x < signlayout::WIDTH);
    TEST_ASSERT_TRUE(y >= 0 && y < signlayout::HEIGHT);
    TEST_ASSERT_TRUE(color > 0 && color < signlayout::COLOR_COUNT);
    TEST_ASSERT_EQUAL_MESSAGE('.', grid[y][x], "two things drawn on one pixel");
    grid[y][x] = signlayout::COLOR_CODES[color];
  });
  return grid;
}

static std::vector<std::string> render(const char *theme,
                                       const themes::Board &board) {
  const themes::Theme &t = themes::THEMES[themes::find(theme)];
  TEST_ASSERT_EQUAL_STRING(theme, t.name);
  return render([&](const signlayout::Put &put) { t.draw(put, board); });
}

static void assertGrid(const char *const expected[32],
                       const std::vector<std::string> &actual) {
  for (int y = 0; y < signlayout::HEIGHT; y++) {
    TEST_ASSERT_EQUAL_STRING(expected[y], actual[y].c_str());
  }
}

static void test_message_matches_the_python_original() {
  assertGrid(EXPECTED_MESSAGE, render([](const signlayout::Put &put) {
    signlayout::drawMessage(put, "NO BUS DATA", "RETRYING");
  }));
}

// The expected pictures come from mockups/render.py, which also draws
// mockups/themes.png.
static void test_themes_match_their_pictures() {
  const themes::Board board = sampleBoard();
  assertGrid(EXPECTED_BIG, render("BIG", board));
  assertGrid(EXPECTED_BIG_SORTED, render("BIG SORTED", board));
  assertGrid(EXPECTED_SMALL, render("SMALL", board));
  assertGrid(EXPECTED_SMALL_SORTED, render("SMALL SORTED", board));
  assertGrid(EXPECTED_NORTHBOUND_BIG, render("NORTHBOUND BIG", board));
  assertGrid(EXPECTED_SOUTHBOUND_BIG, render("SOUTHBOUND BIG", board));
}

static void test_a_direction_with_no_buses() {
  themes::Board board = sampleBoard();
  board.left.routes.clear();
  assertGrid(EXPECTED_BIG_NO_BUSES, render("BIG", board));
  assertGrid(EXPECTED_SMALL_NO_BUSES, render("SMALL", board));
  assertGrid(EXPECTED_WIDE_NO_BUSES, render("NORTHBOUND BIG", board));
}

static void test_every_theme_copes_with_awkward_boards() {
  // render() fails on anything drawn off the sign or over something else.
  std::vector<themes::Board> boards;

  themes::Board wide;  // the widest of everything
  wide.left.heading = "A HEADING THAT IS MUCH TOO LONG TO FIT";
  wide.right.heading = "WWWWWWWWWWWWWWWWWWWW";
  for (const char *route : {"N90X", "320X", "888", "M52X5"}) {
    const RouteTimes r = {route, "Wollstonecraft Interchange via Everywhere",
                          {{88, true}, {98, false}, {99, true}}};
    wide.left.routes.push_back(r);
    wide.right.routes.push_back(r);
  }
  boards.push_back(wide);

  themes::Board sparse;  // one route one way, nothing the other
  sparse.left.routes = {{"1", "", {{0, false}}}};
  sparse.right.heading = wide.left.heading;
  boards.push_back(sparse);

  themes::Board crowded = sampleBoard();  // more routes than there are rows
  crowded.left.routes.push_back({"999", "Nowhere", {{1, true}}});
  crowded.left.routes.push_back({"998", "Nowhere", {{2, true}}});
  boards.push_back(crowded);

  for (const themes::Board &board : boards) {
    for (int i = 0; i < themes::THEME_COUNT; i++) {
      render([&](const signlayout::Put &put) {
        themes::THEMES[i].draw(put, board);
      });
    }
  }
}

static void test_sorted_themes_put_the_next_bus_first() {
  const std::vector<RouteTimes> sorted =
      themes::byNextBus(sampleBoard().left.routes);
  assertSummary("291:4L,34L,64S 252:8L,38S,68S 144:9L,19L,31S 254:16L,46S",
                sorted);
}

static void test_theme_names() {
  std::set<std::string> names;
  for (int i = 0; i < themes::THEME_COUNT; i++) {
    const std::string name = themes::THEMES[i].name;
    names.insert(name);
    TEST_ASSERT_EQUAL(i, themes::find(name));
    // The name is shown on the sign as a one-line message.
    TEST_ASSERT_TRUE(signlayout::textWidth(name) <= signlayout::WIDTH);
  }
  TEST_ASSERT_EQUAL_size_t(themes::THEME_COUNT, names.size());
  TEST_ASSERT_EQUAL(0, themes::find("NO SUCH THEME"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_iso_round_trip);
  RUN_TEST(test_http_date);
  RUN_TEST(test_sydney_daylight_saving);
  RUN_TEST(test_sydney_clock);
  RUN_TEST(test_clock_runs_on);
  RUN_TEST(test_parse);
  RUN_TEST(test_parse_details);
  RUN_TEST(test_empty_and_bad_responses);
  RUN_TEST(test_deeply_nested_response_parses);
  RUN_TEST(test_url);
  RUN_TEST(test_groups_by_route_in_timetable_order);
  RUN_TEST(test_cancelled_trips_are_left_out);
  RUN_TEST(test_ignore_routes);
  RUN_TEST(test_three_times_per_route_soonest_first);
  RUN_TEST(test_destination_is_the_next_bus_on_the_route);
  RUN_TEST(test_only_shows_buses_under_100_minutes_away);
  RUN_TEST(test_keeps_the_four_routes_with_the_soonest_buses);
  RUN_TEST(test_route_order);
  RUN_TEST(test_no_buses);
  RUN_TEST(test_short_dest);
  RUN_TEST(test_dest_tag);
  RUN_TEST(test_glyph_fallbacks);
  RUN_TEST(test_every_color_has_a_code);
  RUN_TEST(test_message_matches_the_python_original);
  RUN_TEST(test_themes_match_their_pictures);
  RUN_TEST(test_a_direction_with_no_buses);
  RUN_TEST(test_every_theme_copes_with_awkward_boards);
  RUN_TEST(test_sorted_themes_put_the_next_bus_first);
  RUN_TEST(test_theme_names);
  return UNITY_END();
}
