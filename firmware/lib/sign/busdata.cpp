#include "busdata.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstring>

#include <ArduinoJson.h>

namespace busdata {

// ----------------------------------------------------------------- time math

// Howard Hinnant's days-from-civil algorithm.
int64_t daysFromCivil(int year, int month, int day) {
  int64_t y = year;
  if (month <= 2) y -= 1;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const int64_t yoe = y - era * 400;
  const int64_t mp = month > 2 ? month - 3 : month + 9;
  const int64_t doy = (153 * mp + 2) / 5 + day - 1;
  const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

void civilFromDays(int64_t days, int &year, int &month, int &day) {
  int64_t z = days + 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const int64_t doe = z - era * 146097;
  const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t y = yoe + era * 400;
  const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const int64_t mp = (5 * doy + 2) / 153;
  day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
  month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
  if (month <= 2) y += 1;
  year = static_cast<int>(y);
}

int64_t epoch(int year, int month, int day, int hour, int minute, int second) {
  return daysFromCivil(year, month, day) * 86400 + hour * 3600 + minute * 60 +
         second;
}

// Reads `count` decimal digits at text; false if any isn't a digit.
static bool digits(const char *text, int count, int &out) {
  out = 0;
  for (int i = 0; i < count; i++) {
    if (!isdigit(static_cast<unsigned char>(text[i]))) return false;
    out = out * 10 + (text[i] - '0');
  }
  return true;
}

bool parseIso(const char *text, int64_t &out) {
  if (text == nullptr || strlen(text) < 19) return false;
  int y, mo, d, h, mi, s;
  if (!digits(text, 4, y) || !digits(text + 5, 2, mo) ||
      !digits(text + 8, 2, d) || !digits(text + 11, 2, h) ||
      !digits(text + 14, 2, mi) || !digits(text + 17, 2, s)) {
    return false;
  }
  out = epoch(y, mo, d, h, mi, s);
  return true;
}

bool parseHttpDate(const char *text, int64_t &out) {
  static const char *const MONTHS[] = {"jan", "feb", "mar", "apr", "may", "jun",
                                       "jul", "aug", "sep", "oct", "nov", "dec"};
  if (text == nullptr) return false;
  // Split on whitespace: weekday, day, month, year, time, zone.
  std::vector<std::string> parts;
  std::string current;
  for (const char *p = text;; p++) {
    if (*p == '\0' || isspace(static_cast<unsigned char>(*p))) {
      if (!current.empty()) parts.push_back(current);
      current.clear();
      if (*p == '\0') break;
    } else {
      current += *p;
    }
  }
  if (parts.size() < 5) return false;

  const std::string &dayText = parts[1];
  int day = 0;
  if (dayText.empty() || dayText.size() > 2 ||
      !digits(dayText.c_str(), static_cast<int>(dayText.size()), day)) {
    return false;
  }

  std::string name = parts[2].substr(0, 3);
  for (char &c : name) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
  int month = 0;
  for (int i = 0; i < 12; i++) {
    if (name == MONTHS[i]) month = i + 1;
  }
  if (month == 0) return false;

  int year = 0;
  if (parts[3].size() != 4 || !digits(parts[3].c_str(), 4, year)) return false;

  const std::string &clock = parts[4];
  int h, mi, s;
  if (clock.size() != 8 || clock[2] != ':' || clock[5] != ':' ||
      !digits(clock.c_str(), 2, h) || !digits(clock.c_str() + 3, 2, mi) ||
      !digits(clock.c_str() + 6, 2, s)) {
    return false;
  }
  out = epoch(year, month, day, h, mi, s);
  return true;
}

static int firstSunday(int year, int month) {
  const int weekday =
      static_cast<int>((daysFromCivil(year, month, 1) + 4) % 7);  // 0 = Sunday
  return 1 + (7 - weekday) % 7;
}

int sydneyOffset(int64_t t) {
  int year, month, day;
  civilFromDays(t / 86400, year, month, day);
  const int64_t starts = epoch(year, 10, firstSunday(year, 10), 2) - 10 * 3600;
  const int64_t ends = epoch(year, 4, firstSunday(year, 4), 3) - 11 * 3600;
  return (t >= starts || t < ends) ? 11 * 3600 : 10 * 3600;
}

void sydneyHm(int64_t t, int &hour, int &minute) {
  const int64_t minutes = ((t + sydneyOffset(t)) / 60) % 1440;
  hour = static_cast<int>(minutes / 60);
  minute = static_cast<int>(minutes % 60);
}

// ---------------------------------------------------------------- departures

std::string departureUrl(const std::string &stopId) {
  return "https://api.transport.nsw.gov.au/v1/tp/departure_mon"
         "?outputFormat=rapidJSON&coordOutputFormat=EPSG%3A4326"
         "&mode=direct&type_dm=stop&name_dm=" +
         stopId + "&departureMonitorMacro=true&TfNSWDM=true&version=10.2.1.42";
}

static bool isCancelled(JsonObjectConst event) {
  if (event["isCancelled"].as<bool>()) return true;
  for (JsonVariantConst status : event["realtimeStatus"].as<JsonArrayConst>()) {
    std::string text = status.as<std::string>();
    for (char &c : text) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    if (text.find("CANCEL") != std::string::npos) return true;
  }
  return false;
}

bool parseDepartures(const char *json, size_t length,
                     std::vector<Departure> &out) {
  out.clear();

  // A real response is about 60 KB, nearly all of it fields the sign doesn't
  // use. The filter keeps only these, so the parsed document stays small.
  JsonDocument filter;
  JsonObject keep = filter["stopEvents"][0].to<JsonObject>();
  keep["departureTimePlanned"] = true;
  keep["departureTimeEstimated"] = true;
  keep["isRealtimeControlled"] = true;
  keep["isCancelled"] = true;
  keep["realtimeStatus"] = true;
  keep["transportation"]["disassembledName"] = true;
  keep["transportation"]["number"] = true;
  keep["transportation"]["destination"]["name"] = true;

  JsonDocument doc;
  // Skipped parts of the response nest deeper than ArduinoJson's default
  // limit of 10 allows.
  const DeserializationError error =
      deserializeJson(doc, json, length, DeserializationOption::Filter(filter),
                      DeserializationOption::NestingLimit(40));
  // With a filter, ArduinoJson skips over some non-JSON text (an HTML error
  // page, say) without reporting an error, so also insist on an object.
  if (error || !doc.is<JsonObjectConst>()) return false;

  for (JsonObjectConst event : doc["stopEvents"].as<JsonArrayConst>()) {
    Departure dep;
    if (!parseIso(event["departureTimePlanned"].as<const char *>(), dep.planned)) {
      continue;
    }
    if (event["isRealtimeControlled"] | true) {
      dep.live = parseIso(event["departureTimeEstimated"].as<const char *>(),
                          dep.estimated);
    }
    JsonObjectConst transport = event["transportation"];
    dep.route = transport["disassembledName"] | "";
    if (dep.route.empty()) dep.route = transport["number"] | "";
    if (dep.route.empty()) dep.route = "?";
    dep.dest = transport["destination"]["name"] | "";
    dep.cancelled = isCancelled(event);
    out.push_back(dep);
  }
  return true;
}

// Timetable order: by leading number, then by name, with routes that don't
// start with a number (such as "N90") after those that do.
static bool routeBefore(const std::string &a, const std::string &b) {
  const auto number = [](const std::string &route) {
    long value = 0;
    size_t i = 0;
    while (i < route.size() && isdigit(static_cast<unsigned char>(route[i]))) {
      value = value * 10 + (route[i++] - '0');
    }
    return i == 0 ? LONG_MAX : value;
  };
  const long na = number(a), nb = number(b);
  return na != nb ? na < nb : a < b;
}

std::vector<RouteTimes> nextByRoute(const std::vector<Departure> &departures,
                                    int64_t now, int hideUnderMinutes,
                                    const std::vector<std::string> &ignoreRoutes,
                                    size_t maxRoutes, size_t maxTimes) {
  // 20 s of grace, so a bus shown as "1" doesn't vanish while it still reads 1.
  const int64_t cutoff = now + hideUnderMinutes * 60 - 20;
  std::vector<const Departure *> coming;
  for (const Departure &dep : departures) {
    if (dep.cancelled || dep.when() < cutoff) continue;
    if (dep.when() - now >= 100 * 60) continue;
    if (std::find(ignoreRoutes.begin(), ignoreRoutes.end(), dep.route) !=
        ignoreRoutes.end()) {
      continue;
    }
    coming.push_back(&dep);
  }
  std::stable_sort(coming.begin(), coming.end(),
                   [](const Departure *a, const Departure *b) {
                     return a->when() < b->when();
                   });

  // Built in order of each route's next bus, so cutting the list to
  // maxRoutes keeps the soonest.
  std::vector<RouteTimes> routes;
  for (const Departure *dep : coming) {
    auto found = std::find_if(
        routes.begin(), routes.end(),
        [&](const RouteTimes &r) { return r.route == dep->route; });
    if (found == routes.end()) {
      routes.push_back({dep->route, dep->dest, {}});
      found = routes.end() - 1;
    }
    if (found->times.size() < maxTimes) {
      const int64_t seconds = std::max<int64_t>(0, dep->when() - now);
      found->times.push_back({static_cast<int>(seconds / 60), dep->live});
    }
  }
  if (routes.size() > maxRoutes) routes.resize(maxRoutes);
  std::sort(routes.begin(), routes.end(),
            [](const RouteTimes &a, const RouteTimes &b) {
              return routeBefore(a.route, b.route);
            });
  return routes;
}

}  // namespace busdata
