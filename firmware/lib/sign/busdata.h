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

  // Minutes late (+) or early (-) versus the timetable, rounded to the
  // nearest minute; 0 if not live.
  int delayMinutes() const;
};

std::string departureUrl(const std::string &stopId);

// Parses a departure_mon rapidJSON response, replacing the contents of out.
// Returns false if the text isn't valid JSON; a valid response with no
// departures gives true and an empty list.
bool parseDepartures(const char *json, size_t length,
                     std::vector<Departure> &out);

// The next `count` buses that haven't left and can still be caught,
// soonest first.
std::vector<Departure> upcoming(const std::vector<Departure> &departures,
                                int64_t now, int count,
                                int hideUnderMinutes = 0,
                                const std::vector<std::string> &ignoreRoutes = {});

}  // namespace busdata
