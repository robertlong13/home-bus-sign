# Bus departure data for the Sydney bus sign.
#
# Pure Python: runs on the sign (CircuitPython) and on a computer (for tests
# and the preview tool). No datetime module, because CircuitPython lacks one.

API_URL = "https://api.transport.nsw.gov.au/v1/tp/departure_mon"

MONTHS = ("Jan", "Feb", "Mar", "Apr", "May", "Jun",
          "Jul", "Aug", "Sep", "Oct", "Nov", "Dec")


def departure_url(stop_id):
    return (API_URL
            + "?outputFormat=rapidJSON&coordOutputFormat=EPSG%3A4326"
            + "&mode=direct&type_dm=stop&name_dm=" + str(stop_id)
            + "&departureMonitorMacro=true&TfNSWDM=true&version=10.2.1.42")


# ---------------------------------------------------------------- time maths

def days_from_civil(y, m, d):
    """Days since 1970-01-01 for a calendar date (Howard Hinnant's method)."""
    if m <= 2:
        y -= 1
    era = (y if y >= 0 else y - 399) // 400
    yoe = y - era * 400
    mp = m - 3 if m > 2 else m + 9
    doy = (153 * mp + 2) // 5 + d - 1
    doe = yoe * 365 + yoe // 4 - yoe // 100 + doy
    return era * 146097 + doe - 719468


def civil_from_days(z):
    """Inverse of days_from_civil: returns (year, month, day)."""
    z += 719468
    era = (z if z >= 0 else z - 146096) // 146097
    doe = z - era * 146097
    yoe = (doe - doe // 1460 + doe // 36524 - doe // 146096) // 365
    y = yoe + era * 400
    doy = doe - (365 * yoe + yoe // 4 - yoe // 100)
    mp = (5 * doy + 2) // 153
    d = doy - (153 * mp + 2) // 5 + 1
    m = mp + 3 if mp < 10 else mp - 9
    if m <= 2:
        y += 1
    return y, m, d


def epoch(y, mo, d, h=0, mi=0, s=0):
    return days_from_civil(y, mo, d) * 86400 + h * 3600 + mi * 60 + s


def parse_iso(text):
    """'2026-11-23T16:33:42Z' -> seconds since 1970 (UTC)."""
    if not text:
        return None
    return epoch(int(text[0:4]), int(text[5:7]), int(text[8:10]),
                 int(text[11:13]), int(text[14:16]), int(text[17:19]))


def parse_http_date(text):
    """'Mon, 23 Nov 2026 16:33:42 GMT' -> seconds since 1970 (UTC)."""
    try:
        parts = text.split()
        day = int(parts[1])
        name = parts[2][:3]     # CircuitPython's str has no .title()
        month = MONTHS.index(name[0].upper() + name[1:].lower()) + 1
        year = int(parts[3])
        h, mi, s = [int(p) for p in parts[4].split(":")]
        return epoch(year, month, day, h, mi, s)
    except (AttributeError, IndexError, ValueError):
        return None


def _first_sunday(year, month):
    wd = (days_from_civil(year, month, 1) + 4) % 7  # 0 = Sunday
    return 1 + (7 - wd) % 7


def sydney_offset(t):
    """Seconds to add to UTC for Sydney time (AEST +10, AEDT +11).

    Daylight saving starts 2:00 AEST on the first Sunday in October and
    ends 3:00 AEDT on the first Sunday in April.
    """
    year = civil_from_days(t // 86400)[0]
    starts = epoch(year, 10, _first_sunday(year, 10), 2) - 10 * 3600
    ends = epoch(year, 4, _first_sunday(year, 4), 3) - 11 * 3600
    if t >= starts or t < ends:
        return 11 * 3600
    return 10 * 3600


def sydney_hm(t):
    """(hour, minute) in Sydney for a UTC timestamp."""
    minutes = ((t + sydney_offset(t)) // 60) % 1440
    return minutes // 60, minutes % 60


class Clock:
    """Wall clock taken from the API's HTTP Date header, kept running with a
    monotonic counter between fetches, so the sign needs no NTP or RTC."""

    def __init__(self):
        self.base = None
        self.base_mono = 0

    def set(self, utc, mono):
        if utc:
            self.base = utc
            self.base_mono = mono

    def now(self, mono):
        if self.base is None:
            return None
        return self.base + (mono - self.base_mono)


# ------------------------------------------------------------- departures

class Departure:
    def __init__(self, route, dest, planned, estimated, cancelled):
        self.route = route
        self.dest = dest
        self.planned = planned
        self.estimated = estimated      # None when the bus isn't tracked live
        self.cancelled = cancelled

    @property
    def live(self):
        return self.estimated is not None

    @property
    def when(self):
        return self.estimated if self.estimated is not None else self.planned

    @property
    def delay_minutes(self):
        """Minutes late (+) or early (-) versus the timetable; 0 if not live."""
        if self.estimated is None:
            return 0
        diff = self.estimated - self.planned
        if diff >= 0:
            return (diff + 30) // 60
        return -((-diff + 30) // 60)

    def __repr__(self):
        return "Departure(%s %s %s %s)" % (self.route, self.dest,
                                           self.planned, self.estimated)


def _cancelled(event):
    if event.get("isCancelled"):
        return True
    for status in event.get("realtimeStatus") or ():
        if "CANCEL" in str(status).upper():
            return True
    return False


def parse_departures(data):
    """Turn a departure_mon rapidJSON response into a list of Departures."""
    result = []
    for event in data.get("stopEvents") or ():
        transport = event.get("transportation") or {}
        planned = parse_iso(event.get("departureTimePlanned"))
        if planned is None:
            continue
        estimated = None
        if event.get("isRealtimeControlled", True):
            estimated = parse_iso(event.get("departureTimeEstimated"))
        route = (transport.get("disassembledName")
                 or transport.get("number") or "?")
        dest = (transport.get("destination") or {}).get("name") or ""
        result.append(Departure(route, dest, planned, estimated,
                                _cancelled(event)))
    return result


def upcoming(departures, now, count=2, hide_under_minutes=0, ignore_routes=()):
    """The next `count` buses that haven't left and that you can still catch."""
    cutoff = now + hide_under_minutes * 60 - 20
    keep = [d for d in departures
            if d.when >= cutoff and d.route not in ignore_routes]
    keep.sort(key=lambda d: d.when)
    return keep[:count]
