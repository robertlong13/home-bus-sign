# Display glitch test for the sign. Runs on the board, not on a computer.
#
# Names each 20-second phase on the panels to show what makes ghost
# images flash. reference_phases() is the full comparison:
#
#   1 RADIO OFF    control: WiFi powered down, nothing happening
#   2 OFF + STALL  WiFi still off, but small flash writes stall the processor's
#                  interrupts ten times a second (timing trouble, no radio)
#   3 FETCH D4     downloading bus data back to back, 4-bit color (the sign's
#                  normal setting)
#   4 FETCH D2     the same with 2-bit color
#   5 FETCH D6     the same with 6-bit color
#
# To run it, copy this file to CIRCUITPY and replace code.py with one line:
#   import glitchtest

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

PHASE_SECONDS = 20

# About one third brightness at every bit depth used here, so the phases look
# alike apart from the glitches.
ON = 80
COLORS = ((0, 0, 0), (ON, 0, 0), (0, ON, 0), (ON, ON, 0), (ON, ON, ON))
RED, GREEN, YELLOW, WHITE = 1, 2, 3, 4

bitmap = displayio.Bitmap(signlayout.WIDTH, signlayout.HEIGHT, len(COLORS))
palette = displayio.Palette(len(COLORS))
for i, color in enumerate(COLORS):
    palette[i] = color
display = None


def set_depth(bit_depth):
    global display
    displayio.release_displays()
    matrix = rgbmatrix.RGBMatrix(
        width=signlayout.WIDTH, height=signlayout.HEIGHT * 2,
        bit_depth=bit_depth,
        rgb_pins=[board.MTX_R1, board.MTX_G1, board.MTX_B1,
                  board.MTX_R2, board.MTX_G2, board.MTX_B2],
        addr_pins=[board.MTX_ADDRA, board.MTX_ADDRB, board.MTX_ADDRC,
                   board.MTX_ADDRD, board.MTX_ADDRE],
        clock_pin=board.MTX_CLK, latch_pin=board.MTX_LAT,
        output_enable_pin=board.MTX_OE, doublebuffer=True)
    display = framebufferio.FramebufferDisplay(matrix, auto_refresh=False)
    group = displayio.Group()
    group.append(displayio.TileGrid(bitmap, pixel_shader=palette))
    display.root_group = group


def put(x, y, color):
    if 0 <= x < signlayout.WIDTH and 0 <= y < signlayout.HEIGHT:
        bitmap[x, y] = color


def label(text):
    """Draw four rows of text, like the real sign, once per phase."""
    bitmap.fill(0)
    signlayout.draw_text(put, 0, 0, "290  EPPING", WHITE)
    signlayout.draw_text(put, 0, 8, "144  MANLY", RED)
    signlayout.draw_text(put, 0, 16, "GLITCH TEST", GREEN)
    signlayout.draw_text(put, 0, 24, text, YELLOW)
    display.refresh()
    print(text)


def radio(on):
    wifi.radio.enabled = on
    if on:
        try:
            wifi.radio.connect(os.getenv("CIRCUITPY_WIFI_SSID"),
                               os.getenv("CIRCUITPY_WIFI_PASSWORD"))
        except Exception as err:
            print("connect failed:", repr(err))


URL = busdata.departure_url(os.getenv("STOP_TOP"))
HEADERS = {"Authorization": "apikey " + str(os.getenv("TFNSW_API_KEY"))}


def fetch_repeatedly():
    session = adafruit_requests.Session(socketpool.SocketPool(wifi.radio),
                                        ssl.create_default_context())
    end = time.monotonic() + PHASE_SECONDS
    while time.monotonic() < end:
        try:
            with session.get(URL, headers=HEADERS, timeout=20) as response:
                response.content
        except Exception as err:
            print("fetch failed:", repr(err))
            time.sleep(1)


def reference_phases():
    """Run the full comparison: radio off, stalled, then fetching at 4/2/6."""
    radio(False)
    set_depth(4)
    label("1 RADIO OFF")
    time.sleep(PHASE_SECONDS)

    label("2 OFF + STALL")
    end = time.monotonic() + PHASE_SECONDS
    n = 0
    while time.monotonic() < end:
        n = (n + 1) % 256
        microcontroller.nvm[0:1] = bytes([n])
        time.sleep(0.1)

    radio(True)
    for depth in (4, 2, 6):
        set_depth(depth)
        label("%d FETCH D%d" % ({4: 3, 2: 4, 6: 5}[depth], depth))
        fetch_repeatedly()


# Currently alternates fetching and idle at 5-bit color; reference_phases()
# is not called.
radio(True)
set_depth(5)
while True:
    label("FETCH D5")
    fetch_repeatedly()
    label("IDLE D5")
    time.sleep(PHASE_SECONDS)
