// Tests for the time, parsing and layout logic. Run on a computer:
//   pio test -e native
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include <unity.h>

#include "busdata.h"
#include "fixtures.h"
#include "signlayout.h"

using busdata::Departure;
using signlayout::Part;

void setUp() {}
void tearDown() {}

static std::vector<Departure> parse(const char *json) {
  std::vector<Departure> out;
  TEST_ASSERT_TRUE(busdata::parseDepartures(json, strlen(json), out));
  return out;
}

static void assertRoutes(const std::vector<std::string> &expected,
                         const std::vector<Departure> &deps) {
  TEST_ASSERT_EQUAL_size_t(expected.size(), deps.size());
  for (size_t i = 0; i < expected.size(); i++) {
    TEST_ASSERT_EQUAL_STRING(expected[i].c_str(), deps[i].route.c_str());
  }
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

// ---------------------------------------------------------------- departures

static void test_parse() {
  const std::vector<Departure> top = parse(NORTHBOUND_JSON);
  const std::vector<Departure> bottom = parse(SOUTHBOUND_JSON);
  TEST_ASSERT_EQUAL_size_t(4, top.size());
  TEST_ASSERT_EQUAL_STRING("290", top[1].route.c_str());
  TEST_ASSERT_EQUAL_STRING("Epping", top[1].dest.c_str());
  TEST_ASSERT_TRUE(top[1].live);
  TEST_ASSERT_EQUAL(2, top[1].delayMinutes());  // 140 s late
  TEST_ASSERT_FALSE(top[2].live);
  TEST_ASSERT_TRUE(bottom[1].cancelled);
  TEST_ASSERT_EQUAL(-1, bottom[0].delayMinutes());  // 50 s early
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

static void test_upcoming_skips_buses_you_cannot_catch() {
  const std::vector<Departure> top = parse(NORTHBOUND_JSON);
  assertRoutes({"290", "252"}, busdata::upcoming(top, FIXTURE_NOW, 2, 1));
  assertRoutes({"144", "290"}, busdata::upcoming(top, FIXTURE_NOW, 2, 0));
}

static void test_ignore_routes() {
  const std::vector<Departure> top = parse(NORTHBOUND_JSON);
  assertRoutes({"290", "252"},
               busdata::upcoming(top, FIXTURE_NOW, 2, 0, {"144"}));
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

// -------------------------------------------------------------------- layout

static void assertParts(const std::vector<Part> &expected,
                        const Departure &dep) {
  const std::vector<Part> actual = signlayout::rightSide(dep, FIXTURE_NOW);
  TEST_ASSERT_EQUAL_size_t(expected.size(), actual.size());
  for (size_t i = 0; i < expected.size(); i++) {
    TEST_ASSERT_EQUAL_STRING(expected[i].text.c_str(), actual[i].text.c_str());
    TEST_ASSERT_EQUAL(expected[i].color, actual[i].color);
  }
}

static void test_right_side() {
  using namespace signlayout;
  const std::vector<Departure> top = parse(NORTHBOUND_JSON);
  const std::vector<Departure> bottom = parse(SOUTHBOUND_JSON);
  assertParts({{"NOW", LIVE}}, top[0]);
  assertParts({{"5m", LIVE}, {"+2", LATE}}, top[1]);
  assertParts({{"11m", SCHEDULED}}, top[2]);
  assertParts({{"5m", LIVE}, {"-1", EARLY}}, bottom[0]);
  assertParts({{"CANX", LATE}}, bottom[1]);
  assertParts({{"9:05", SCHEDULED}}, bottom[3]);
}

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

static void test_glyph_fallbacks() {
  using signlayout::glyph;
  TEST_ASSERT_EQUAL_PTR(glyph('A'), glyph('a'));  // no lower-case a
  TEST_ASSERT_TRUE(glyph('M') != glyph('m'));     // but m has its own
  TEST_ASSERT_EQUAL_PTR(glyph('?'), glyph('~'));  // unknown
  for (int ch = 32; ch < 127; ch++) {
    const uint8_t *rows = glyph(static_cast<char>(ch));
    for (int row = 0; row < 7; row++) TEST_ASSERT_TRUE(rows[row] < 32);
  }
}

// Renders through put into 32 strings using the fixtures' character code, and
// fails if anything is drawn outside the sign or twice on one LED.
static std::vector<std::string> render(
    const std::function<void(const signlayout::Put &)> &draw) {
  static const char CODE[] = ".rdlsxen";
  std::vector<std::string> grid(signlayout::HEIGHT,
                                std::string(signlayout::WIDTH, '.'));
  draw([&](int x, int y, uint8_t color) {
    TEST_ASSERT_TRUE(x >= 0 && x < signlayout::WIDTH);
    TEST_ASSERT_TRUE(y >= 0 && y < signlayout::HEIGHT);
    TEST_ASSERT_EQUAL_MESSAGE('.', grid[y][x], "two things drawn on one pixel");
    grid[y][x] = CODE[color];
  });
  return grid;
}

static void assertGrid(const char *const expected[32],
                       const std::vector<std::string> &actual) {
  for (int y = 0; y < signlayout::HEIGHT; y++) {
    TEST_ASSERT_EQUAL_STRING(expected[y], actual[y].c_str());
  }
}

static void test_board_matches_the_python_original() {
  const auto top = busdata::upcoming(parse(NORTHBOUND_JSON), FIXTURE_NOW, 2, 1);
  const auto bottom = busdata::upcoming(parse(SOUTHBOUND_JSON), FIXTURE_NOW, 2, 1);
  assertGrid(EXPECTED_BOARD, render([&](const signlayout::Put &put) {
    signlayout::drawBoard(put, top, bottom, FIXTURE_NOW);
  }));
}

static void test_message_matches_the_python_original() {
  assertGrid(EXPECTED_MESSAGE, render([](const signlayout::Put &put) {
    signlayout::drawMessage(put, "NO BUS DATA", "RETRYING");
  }));
}

static void test_empty_half_says_no_buses() {
  const auto bottom = busdata::upcoming(parse(SOUTHBOUND_JSON), FIXTURE_NOW, 1, 1);
  assertGrid(EXPECTED_NO_BUSES, render([&](const signlayout::Put &put) {
    signlayout::drawBoard(put, {}, bottom, FIXTURE_NOW);
  }));
}

static void test_long_destination_is_cut_to_fit() {
  Departure dep;
  dep.route = "287";
  dep.dest = "Denistone East Extremely Long";
  dep.planned = FIXTURE_NOW + 600;
  dep.estimated = FIXTURE_NOW + 900;
  dep.live = true;
  int destRight = -1, timeLeft = signlayout::WIDTH;
  signlayout::drawRow(
      [&](int x, int, uint8_t color) {
        if (color == signlayout::DEST && x > destRight) destRight = x;
        if ((color == signlayout::LIVE || color == signlayout::LATE) &&
            x < timeLeft) {
          timeLeft = x;
        }
      },
      0, dep, FIXTURE_NOW);
  TEST_ASSERT_TRUE(destRight >= 0);
  TEST_ASSERT_TRUE(timeLeft - destRight >= 4);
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
  RUN_TEST(test_upcoming_skips_buses_you_cannot_catch);
  RUN_TEST(test_ignore_routes);
  RUN_TEST(test_empty_and_bad_responses);
  RUN_TEST(test_deeply_nested_response_parses);
  RUN_TEST(test_url);
  RUN_TEST(test_right_side);
  RUN_TEST(test_short_dest);
  RUN_TEST(test_glyph_fallbacks);
  RUN_TEST(test_board_matches_the_python_original);
  RUN_TEST(test_message_matches_the_python_original);
  RUN_TEST(test_empty_half_says_no_buses);
  RUN_TEST(test_long_destination_is_cut_to_fit);
  return UNITY_END();
}
