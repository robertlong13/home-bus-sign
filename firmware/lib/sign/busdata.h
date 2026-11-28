// Bus departure data for the Sydney bus sign: time math, the Sydney
// clock, and parsing Transport NSW departure_mon responses.
//
// Plain C++ with no Arduino dependencies, so it also builds and is tested on
// a computer (pio test -e native).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace busdata {

// ----------------------------------------------------------------- time math
// All times are seconds since 1970-01-01 UTC.

int64_t daysFromCivil(int year, int month, int day);
void civilFromDays(int64_t days, int &year, int &month, int &day);
int64_t epoch(int year, int month, int day, int hour = 0, int minute = 0,
              int second = 0);

// "2026-11-23T16:33:42Z". Returns false if the text isn't in that form.
bool parseIso(const char *text, int64_t &out);

// "Mon, 23 Nov 2026 16:33:42 GMT". Returns false if the text isn't in that form.
bool parseHttpDate(const char *text, int64_t &out);

// Seconds to add to UTC for Sydney time: 10 h, or 11 h during daylight saving
// (2:00 AEST first Sunday in October to 3:00 AEDT first Sunday in April).
int sydneyOffset(int64_t t);

void sydneyHm(int64_t t, int &hour, int &minute);

// Wall clock taken from the API's HTTP Date header and kept running with an
// uptime counter between fetches, so the sign needs no NTP or RTC.
class Clock {
 public:
  void set(int64_t utc, int64_t uptime) {
    base_ = utc;
    baseUptime_ = uptime;
    known_ = true;
  }
  bool known() const { return known_; }
  // Only meaningful once known() is true.
  int64_t now(int64_t uptime) const { return base_ + (uptime - baseUptime_); }

 private:
  bool known_ = false;
  int64_t base_ = 0;
  int64_t baseUptime_ = 0;
};

// ---------------------------------------------------------------- departures

struct Departure {
  std::string route;
  std::string dest;
  int64_t planned = 0;
  int64_t estimated = 0;  // only meaningful when live
  bool live = false;      // false when the bus isn't tracked by GPS
  bool cancelled = false;

  int64_t when() const { return live ? estimated : planned; }
};

std::string departureUrl(const std::string &stopId);

// Parses a departure_mon rapidJSON response, replacing the contents of out.
// Returns false if the text isn't valid JSON; a valid response with no
// departures gives true and an empty list.
bool parseDepartures(const char *json, size_t length,
                     std::vector<Departure> &out);

// One upcoming bus on a route.
struct BusTime {
  int minutes;  // whole minutes until it leaves, 0 to 99
  bool live;    // false when the time is from the timetable, not GPS
};

// A route's next few buses from one stop, soonest first; never empty.
struct RouteTimes {
  std::string route;
  std::string dest;  // where the next bus is going
  std::vector<BusTime> times;
};

// Groups the buses that can still be caught by route, each with its next
// `maxTimes` buses. Cancelled trips, ignored routes and buses 100 minutes or
// more away are left out. If more than `maxRoutes` routes have a bus coming,
// the ones whose next bus is soonest are kept. Routes come back in timetable
// order: numbered routes by number, then lettered ones such as "N90".
std::vector<RouteTimes> nextByRoute(
    const std::vector<Departure> &departures, int64_t now,
    int hideUnderMinutes = 0, const std::vector<std::string> &ignoreRoutes = {},
    size_t maxRoutes = 4, size_t maxTimes = 3);

}  // namespace busdata
