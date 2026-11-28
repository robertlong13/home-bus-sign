# Run from the project folder:  python3 -m unittest discover tests
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)
sys.path.insert(0, os.path.join(ROOT, "tools"))

import busdata          # noqa: E402
import signlayout       # noqa: E402
import sample_data      # noqa: E402
from sample_data import NOW  # noqa: E402


class TimeTests(unittest.TestCase):
    def test_iso_round_trip(self):
        t = busdata.parse_iso("2026-11-23T16:33:42Z")
        self.assertEqual(t, 1795451622)
        self.assertEqual(busdata.civil_from_days(t // 86400), (2026, 11, 23))

    def test_http_date(self):
        self.assertEqual(busdata.parse_http_date("Mon, 23 Nov 2026 16:33:42 GMT"),
                         1795451622)
        self.assertIsNone(busdata.parse_http_date(""))

    def test_sydney_daylight_saving(self):
        e = busdata.epoch
        # DST ended 3:00 AEDT Sun 5 Apr 2026 = 16:00 UTC Sat 4 Apr
        self.assertEqual(busdata.sydney_offset(e(2026, 4, 4, 15, 59)), 11 * 3600)
        self.assertEqual(busdata.sydney_offset(e(2026, 4, 4, 16, 0)), 10 * 3600)
        # DST started 2:00 AEST Sun 4 Oct 2026 = 16:00 UTC Sat 3 Oct
        self.assertEqual(busdata.sydney_offset(e(2026, 10, 3, 15, 59)), 10 * 3600)
        self.assertEqual(busdata.sydney_offset(e(2026, 10, 3, 16, 0)), 11 * 3600)
        # Mid-winter and mid-summer
        self.assertEqual(busdata.sydney_offset(e(2026, 7, 1)), 10 * 3600)
        self.assertEqual(busdata.sydney_offset(e(2027, 1, 1)), 11 * 3600)

    def test_sydney_clock(self):
        self.assertEqual(busdata.sydney_hm(NOW), (7, 50))

    def test_clock_runs_on(self):
        c = busdata.Clock()
        self.assertIsNone(c.now(5))
        c.set(1000, 5)
        self.assertEqual(c.now(65), 1060)


class DepartureTests(unittest.TestCase):
    def setUp(self):
        self.top = busdata.parse_departures(sample_data.northbound())
        self.bottom = busdata.parse_departures(sample_data.southbound())

    def test_parse(self):
        d = self.top[1]
        self.assertEqual((d.route, d.dest), ("290", "Epping"))
        self.assertTrue(d.live)
        self.assertEqual(d.delay_minutes, 2)          # 140 s late
        self.assertFalse(self.top[2].live)
        self.assertTrue(self.bottom[1].cancelled)
        self.assertEqual(self.bottom[0].delay_minutes, -1)   # 50 s early

    def test_upcoming_skips_buses_you_cannot_catch(self):
        nxt = busdata.upcoming(self.top, NOW, 2, hide_under_minutes=1)
        self.assertEqual([d.route for d in nxt], ["290", "252"])
        nxt = busdata.upcoming(self.top, NOW, 2, hide_under_minutes=0)
        self.assertEqual([d.route for d in nxt], ["144", "290"])

    def test_ignore_routes(self):
        nxt = busdata.upcoming(self.top, NOW, 2, 0, ignore_routes=("144",))
        self.assertEqual([d.route for d in nxt], ["290", "252"])

    def test_empty_response(self):
        self.assertEqual(busdata.parse_departures({}), [])

    def test_url(self):
        url = busdata.departure_url("206530")
        self.assertIn("name_dm=206530", url)
        self.assertIn("outputFormat=rapidJSON", url)


class LayoutTests(unittest.TestCase):
    def right(self, dep):
        return signlayout.right_side(dep, NOW)

    def test_right_side(self):
        top = busdata.parse_departures(sample_data.northbound())
        bottom = busdata.parse_departures(sample_data.southbound())
        L = signlayout
        self.assertEqual(self.right(top[0]), [("NOW", L.LIVE)])
        self.assertEqual(self.right(top[1]), [("5m", L.LIVE), ("+2", L.LATE)])
        self.assertEqual(self.right(top[2]), [("11m", L.SCHEDULED)])
        self.assertEqual(self.right(bottom[0]), [("5m", L.LIVE), ("-1", L.EARLY)])
        self.assertEqual(self.right(bottom[1]), [("CANX", L.LATE)])
        self.assertEqual(self.right(bottom[3]), [("9:05", L.SCHEDULED)])

    def test_short_dest(self):
        s = signlayout.short_dest
        self.assertEqual(s("City Sussex St"), "CITY")
        self.assertEqual(s("McMahons Point"), "MCMAHONS PT")
        self.assertEqual(s("North Sydney"), "NTH SYDNEY")
        self.assertEqual(s("Chatswood Station, Chatswood"), "CHATSWOOD")
        self.assertEqual(s("Ryde via Lane Cove"), "RYDE")

    def test_every_glyph_is_5x7(self):
        for ch, g in signlayout.GLYPHS.items():
            self.assertEqual(len(g), 7, ch)
            self.assertTrue(all(0 <= row < 32 for row in g), ch)

    def test_board_stays_inside_128x32_and_rows_do_not_overlap(self):
        top = busdata.upcoming(busdata.parse_departures(sample_data.northbound()), NOW, 2)
        bottom = busdata.upcoming(busdata.parse_departures(sample_data.southbound()), NOW, 2)
        pixels = {}

        def put(x, y, c):
            self.assertTrue(0 <= x < 128 and 0 <= y < 32, (x, y))
            self.assertNotIn((x, y), pixels, "two things drawn on one pixel")
            pixels[(x, y)] = c

        signlayout.draw_board(put, top, bottom, NOW)
        self.assertGreater(len(pixels), 300)

    def test_long_destination_is_cut_to_fit(self):
        dep = busdata.Departure("287", "Denistone East Extremely Long", NOW + 600,
                                NOW + 900, False)
        xs = []
        signlayout.draw_row(lambda x, y, c: xs.append((x, c)), 0, dep, NOW)
        dest_right = max(x for x, c in xs if c == signlayout.DEST)
        time_left = min(x for x, c in xs if c in (signlayout.LIVE, signlayout.LATE))
        self.assertGreaterEqual(time_left - dest_right, 4)


if __name__ == "__main__":
    unittest.main()
