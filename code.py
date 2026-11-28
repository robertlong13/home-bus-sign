# Sydney bus sign
# CircuitPython 9 or 10 on an Adafruit Matrix Portal S3 driving two chained
# 64x32 RGB LED panels (128x32 pixels in all).
#
# Top two rows: next buses from STOP_TOP. Bottom two rows: STOP_BOTTOM.
# Settings (WiFi, API key, stops, brightness, night hours) live in settings.toml.

import gc
import os
import time

import board
import displayio
import framebufferio
import microcontroller
import rgbmatrix
import socketpool
import ssl
import wifi

import adafruit_requests

import busdata
import signlayout


def setting(name, default):
    value = os.getenv(name)
    return default if value is None or value == "" else value


def hhmm_to_minutes(text):
    h, m = str(text).split(":")
    return int(h) * 60 + int(m)


SSID = setting("CIRCUITPY_WIFI_SSID", "")
PASSWORD = setting("CIRCUITPY_WIFI_PASSWORD", "")
API_KEY = setting("TFNSW_API_KEY", "")
STOP_TOP = str(setting("STOP_TOP", "206530"))        # Pacific Hwy opp Crows Nest Station
STOP_BOTTOM = str(setting("STOP_BOTTOM", "206515"))  # Crows Nest Station, Pacific Hwy
BRIGHTNESS = int(setting("BRIGHTNESS", 60))             # percent
HIDE_UNDER = int(setting("HIDE_UNDER_MINUTES", 1))
REFRESH = max(20, int(setting("REFRESH_SECONDS", 30)))
NIGHT_START = hhmm_to_minutes(setting("NIGHT_START", "23:30"))
NIGHT_END = hhmm_to_minutes(setting("NIGHT_END", "05:30"))
IGNORE = tuple(r.strip() for r in str(setting("IGNORE_ROUTES", "")).split(",")
               if r.strip())
STALE_AFTER = 5 * 60    # stop showing times we haven't refreshed for 5 minutes

# ------------------------------------------------------------------ display

displayio.release_displays()
# These panels (label "64X32-32S", HUB75-E) scan all 32 rows one at a time
# using five address lines and only the R1/G1/B1 data pins. rgbmatrix models
# that as a 64-row panel whose bottom half (R2/G2/B2) doesn't exist, so the
# matrix is twice the sign's height and the sign is drawn in the top half.
matrix = rgbmatrix.RGBMatrix(
    width=signlayout.WIDTH, height=signlayout.HEIGHT * 2, bit_depth=4,
    rgb_pins=[board.MTX_R1, board.MTX_G1, board.MTX_B1,
              board.MTX_R2, board.MTX_G2, board.MTX_B2],
    addr_pins=[board.MTX_ADDRA, board.MTX_ADDRB, board.MTX_ADDRC,
               board.MTX_ADDRD, board.MTX_ADDRE],
    clock_pin=board.MTX_CLK, latch_pin=board.MTX_LAT,
    output_enable_pin=board.MTX_OE, doublebuffer=True)
display = framebufferio.FramebufferDisplay(matrix, auto_refresh=False)

bitmap = displayio.Bitmap(signlayout.WIDTH, signlayout.HEIGHT,
                          len(signlayout.COLORS))
palette = displayio.Palette(len(signlayout.COLORS))
scale = max(5, min(100, BRIGHTNESS)) / 100
for i, (r, g, b) in enumerate(signlayout.COLORS):
    palette[i] = (int(r * scale), int(g * scale), int(b * scale))
group = displayio.Group()
group.append(displayio.TileGrid(bitmap, pixel_shader=palette))
display.root_group = group


def put(x, y, colour):
    if 0 <= x < signlayout.WIDTH and 0 <= y < signlayout.HEIGHT:
        bitmap[x, y] = colour


# What the panels show now. Every refresh makes stray lines flash on the
# panels, so the display is only redrawn when this would change.
shown = None


def show_message(line1, line2=""):
    global shown
    if shown == (line1, line2):
        return
    bitmap.fill(0)
    signlayout.draw_message(put, line1, line2)
    display.refresh()
    shown = (line1, line2)


def blank():
    global shown
    if shown == "blank":
        return
    bitmap.fill(0)
    display.refresh()
    shown = "blank"


def frame_key(departures, now):
    return tuple((d.route, d.dest, tuple(signlayout.right_side(d, now)))
                 for d in departures)


# ------------------------------------------------------------------ network

requests = None


def connect():
    global requests
    if not wifi.radio.connected:
        show_message("CONNECTING", "TO WIFI")
        wifi.radio.connect(SSID, PASSWORD)
    if requests is None:
        pool = socketpool.SocketPool(wifi.radio)
        requests = adafruit_requests.Session(pool, ssl.create_default_context())


class ApiKeyError(Exception):
    pass


def fetch(stop_id, clock):
    url = busdata.departure_url(stop_id)
    headers = {"Authorization": "apikey " + API_KEY}
    with requests.get(url, headers=headers, timeout=20) as response:
        if response.status_code in (401, 403):
            raise ApiKeyError()
        if response.status_code != 200:
            raise RuntimeError("HTTP %d" % response.status_code)
        clock.set(busdata.parse_http_date(response.headers.get("date", "")),
                  uptime())
        data = response.json()
    departures = busdata.parse_departures(data)
    del data
    gc.collect()
    return departures


def uptime():
    return time.monotonic_ns() // 1_000_000_000


def is_night(now):
    if NIGHT_START == NIGHT_END:
        return False
    h, m = busdata.sydney_hm(now)
    t = h * 60 + m
    if NIGHT_START < NIGHT_END:
        return NIGHT_START <= t < NIGHT_END
    return t >= NIGHT_START or t < NIGHT_END


# --------------------------------------------------------------------- main

def main():
    global shown
    if not (SSID and API_KEY):
        show_message("CHECK", "SETTINGS.TOML")
        while True:
            time.sleep(60)

    clock = busdata.Clock()
    stops = {STOP_TOP: None, STOP_BOTTOM: None}     # stop -> list of departures
    fetched_at = 0
    next_fetch = 0
    failures = 0
    problem = None

    while True:
        mono = uptime()
        now = clock.now(mono)

        if now is not None and is_night(now):
            blank()
            time.sleep(30)
            next_fetch = 0           # fresh data as soon as morning comes
            continue

        if mono >= next_fetch:
            try:
                connect()
                for stop in stops:
                    stops[stop] = fetch(stop, clock)
                fetched_at = mono
                failures = 0
                problem = None
                next_fetch = mono + REFRESH
            except ApiKeyError:
                problem = ("API KEY", "NOT ACCEPTED")
                next_fetch = mono + 300
            except Exception as err:     # WiFi drop, timeout, bad response
                print("fetch failed:", repr(err))
                failures += 1
                problem = ("NO WIFI", "RETRYING") if not wifi.radio.connected \
                    else ("NO BUS DATA", "RETRYING")
                next_fetch = mono + min(15 * failures, 120)
                if failures >= 20:      # ~30 minutes of failures: start afresh
                    microcontroller.reset()
            now = clock.now(uptime())

        fresh = now is not None and fetched_at and mono - fetched_at < STALE_AFTER
        if not fresh:
            show_message(*(problem or ("LOADING", "")))
        else:
            top = busdata.upcoming(stops[STOP_TOP] or [], now, 2, HIDE_UNDER, IGNORE)
            bottom = busdata.upcoming(stops[STOP_BOTTOM] or [], now, 2,
                                      HIDE_UNDER, IGNORE)
            frame = (frame_key(top, now), frame_key(bottom, now))
            if frame != shown:
                bitmap.fill(0)
                signlayout.draw_board(put, top, bottom, now)
                display.refresh()
                shown = frame

        time.sleep(1)


main()
