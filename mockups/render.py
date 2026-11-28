"""Reference pictures of the sign's themes, drawn as LED dots.

  python mockups/render.py              themes.png and explored.png (needs Pillow)
  python mockups/render.py --fixtures   also rewrites the C++ test fixtures
                                        and the small font from this file

The themes in THEMES are what the firmware builds: its tests compare each
one, pixel for pixel, with the grids this file generates. The layouts under
"Explored, not built" were candidates only.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, ROOT)

import signlayout  # noqa: E402  (the 5x7 font and destination shortening)

W, H = 128, 32
PANEL = 64

# Name -> (RGB, the character that stands for it in a text grid). The names
# and characters match the Color enum and COLOR_CODES in signlayout.h.
PALETTE = {
    "ROUTE": ((255, 120, 0), "r"),
    "DEST": ((255, 210, 150), "d"),
    "DEST_DIM": ((191, 157, 112), "b"),
    "LIVE": ((0, 230, 70), "l"),
    "SCHEDULED": ((130, 130, 150), "s"),
    "LIVE_DIM": ((0, 138, 42), "g"),
    "SCHEDULED_DIM": ((78, 78, 90), "t"),
    "HEADING": ((0, 150, 255), "h"),
    "RULE": ((60, 60, 95), "-"),
    "NOTICE": ((255, 120, 0), "n"),
}


# ------------------------------------------------------------------- canvas

class Canvas:
    def __init__(self):
        self.pixels = {}

    def put(self, x, y, color):
        if not (0 <= x < W and 0 <= y < H):
            raise ValueError("drawn off the sign at %d,%d" % (x, y))
        if (x, y) in self.pixels:
            raise ValueError("two things drawn at %d,%d" % (x, y))
        self.pixels[(x, y)] = color

    def grid(self):
        return ["".join(PALETTE[self.pixels[(x, y)]][1]
                        if (x, y) in self.pixels else "." for x in range(W))
                for y in range(H)]


def big_width(text):
    return len(text) * 6 - 1


def big(cv, x, y, text, color):
    """Draw text in the sign's 5x7 font and return the x after it."""
    for ch in text:
        glyph = signlayout.GLYPHS.get(ch) or signlayout.GLYPHS["?"]
        for row in range(7):
            for col in range(5):
                if glyph[row] & (16 >> col):
                    cv.put(x + col, y + row, color)
        x += 6
    return x


def big_right(cv, right, y, text, color):
    big(cv, right - big_width(text) + 1, y, text, color)


SMALL = {
    " ": "000 000 000 000 000", "0": "111 101 101 101 111",
    "1": "010 110 010 010 111", "2": "111 001 111 100 111",
    "3": "111 001 011 001 111", "4": "101 101 111 001 001",
    "5": "111 100 111 001 111", "6": "111 100 111 101 111",
    "7": "111 001 001 010 010", "8": "111 101 111 101 111",
    "9": "111 101 111 001 111", "A": "010 101 111 101 101",
    "B": "110 101 110 101 110", "C": "011 100 100 100 011",
    "D": "110 101 101 101 110", "E": "111 100 110 100 111",
    "F": "111 100 110 100 100", "G": "011 100 101 101 011",
    "H": "101 101 111 101 101", "I": "111 010 010 010 111",
    "J": "001 001 001 101 010", "K": "101 101 110 101 101",
    "L": "100 100 100 100 111", "M": "101 111 111 101 101",
    "N": "101 111 111 111 101", "O": "010 101 101 101 010",
    "P": "110 101 110 100 100", "Q": "010 101 101 111 011",
    "R": "110 101 110 101 101", "S": "111 100 111 001 111",
    "T": "111 010 010 010 010", "U": "101 101 101 101 111",
    "V": "101 101 101 101 010", "W": "101 101 111 111 101",
    "X": "101 101 010 101 101", "Y": "101 101 010 010 010",
    "Z": "111 001 010 100 111", "?": "111 001 010 000 010",
    "-": "000 000 111 000 000", "/": "001 001 010 100 100",
    "'": "010 010 000 000 000", "&": "010 101 010 101 011",
}


def small_width(text):
    return len(text) * 4 - 1


def small(cv, x, y, text, color):
    """Draw text in the 3x5 font and return the x after it."""
    for ch in text:
        rows = (SMALL.get(ch) or SMALL.get(ch.upper()) or SMALL["?"]).split()
        for row in range(5):
            for col in range(3):
                if rows[row][col] == "1":
                    cv.put(x + col, y + row, color)
        x += 4
    return x


def small_right(cv, right, y, text, color):
    small(cv, right - small_width(text) + 1, y, text, color)


# -------------------------------------------------------------- sample data
# A side is (heading, [(route, destination, [(minutes away, live?), ...])]).
# The times are made up; the routes and destinations are the real ones.

NORTH = ("NORTHBOUND", [
    ("144", "Chatswood", [(9, True), (19, True), (31, False)]),
    ("252", "Gladesville", [(8, True), (38, False), (68, False)]),
    ("254", "Riverview", [(16, True), (46, False)]),
    ("291", "Epping", [(4, True), (34, True), (64, False)]),
])
SOUTH = ("SOUTHBOUND", [
    ("144", "Manly", [(6, True), (15, True), (26, True)]),
    ("252", "North Sydney", [(14, True), (44, False), (74, False)]),
    ("254", "McMahons Point", [(2, True), (32, False)]),
    ("291", "McMahons Point", [(21, False), (51, False), (81, False)]),
])
NOTHING = ("NORTHBOUND", [])


def soonest(routes):
    return min(range(len(routes)), key=lambda i: routes[i][2][0][0])


def by_next_bus(routes):
    return sorted(routes, key=lambda r: r[2][0][0])


def time_color(live, column):
    name = "LIVE" if live else "SCHEDULED"
    return name if column == 0 else name + "_DIM"


def dest_tag(dest, room=5):
    """Cut a destination to fit the small themes, e.g. "North Sydney" -> "N SYD"."""
    words = signlayout.short_dest(dest).split()
    if len(words) > 1 and words[0] in ("NTH", "STH", "E", "W"):
        tag = words[0][0] + " " + words[1][:3]
    else:
        tag = " ".join(words)
    return tag[:room].rstrip()


def divider(cv, x):
    for y in range(0, 31):
        cv.put(x, y, "RULE")


# ------------------------------------------------------------------- themes

def big_panel(cv, x0, side, highlight):
    """Draw one direction's panel in the 5x7 font.

    Each row is a route, then three right-aligned time columns. 59 wide.
    """
    routes = side[1]
    if not routes:
        big(cv, x0 + 6, 12, "NO BUSES", "SCHEDULED")
        return
    first = soonest(routes) if highlight else None
    for i, (route, _, times) in enumerate(routes[:4]):
        y = i * 8
        color = "DEST" if i == first else "ROUTE"
        if len(route) <= 3:
            big(cv, x0, y, route, color)
        else:   # a four-character route only fits in the small font
            small(cv, x0, y + 1, route[:4], color)
        for col, (minutes, live) in enumerate(times[:3]):
            big_right(cv, x0 + 30 + col * 14, y, str(minutes),
                      time_color(live, col))


def theme_big(left, right, sort=False):
    def draw(cv):
        sides = [(s[0], by_next_bus(s[1]) if sort else s[1])
                 for s in (left, right)]
        big_panel(cv, 1, sides[0], highlight=not sort)
        divider(cv, 63)
        big_panel(cv, 67, sides[1], highlight=not sort)
    return draw


def small_panel(cv, x0, side):
    """Draw one direction's panel in the 3x5 font.

    A heading, then rows of route, destination and times. 62 wide.
    """
    heading, routes = side
    small(cv, x0, 0, heading[:15], "HEADING")
    for x in range(x0, x0 + 62):
        cv.put(x, 6, "RULE")
    if not routes:
        small(cv, x0, 14, "NO BUSES", "SCHEDULED")
        return
    for i, (route, dest, times) in enumerate(routes[:4]):
        y = 8 + i * 6
        route = route[:4]
        small(cv, x0, y, route, "ROUTE")
        tag_x = 14 if len(route) <= 3 else 16
        small(cv, x0 + tag_x, y, dest_tag(dest, (34 - tag_x) // 4), "DEST")
        for col, (minutes, live) in enumerate(times[:3]):
            small_right(cv, x0 + 41 + col * 10, y, str(minutes),
                        time_color(live, col))


def theme_small(left, right, sort=False):
    def draw(cv):
        sides = [(s[0], by_next_bus(s[1]) if sort else s[1])
                 for s in (left, right)]
        small_panel(cv, 0, sides[0])
        small_panel(cv, 66, sides[1])
    return draw


def theme_wide(side):
    """Return a function that draws one direction across both panels.

    Each row is a route, its destination spelled out, then three
    right-aligned time columns. The other direction isn't shown.
    """
    def draw(cv):
        heading, routes = side
        if not routes:
            for y, text, color in ((8, heading[:21], "HEADING"),
                                    (16, "NO BUSES", "SCHEDULED")):
                big(cv, (W - big_width(text)) // 2, y, text, color)
            return
        first = soonest(routes)
        for i, (route, dest, times) in enumerate(routes[:4]):
            y = i * 8
            color = "DEST" if i == first else "ROUTE"
            if len(route) <= 3:
                big(cv, 0, y, route, color)
            else:
                small(cv, 0, y + 1, route[:4], color)
            big(cv, 21, y, signlayout.short_dest(dest)[:11], "DEST_DIM")
            for col, (minutes, live) in enumerate(times[:3]):
                big_right(cv, 99 + col * 14, y, str(minutes),
                          time_color(live, col))
    return draw


# name on the sign, title for the picture, note, draw function
THEMES = [
    ("BIG", "Full-size numbers, routes in a fixed order",
     "Left panel northbound, right southbound. Route, then the next three "
     "buses in minutes. White route = the next bus that way.",
     theme_big(NORTH, SOUTH)),
    ("BIG SORTED", "Full-size numbers, soonest route on top",
     "Rows reorder so the top-left number is always the next bus of any route.",
     theme_big(NORTH, SOUTH, sort=True)),
    ("SMALL", "Small font with headings and destinations, fixed order",
     "A heading for each direction and a short destination beside each route.",
     theme_small(NORTH, SOUTH)),
    ("SMALL SORTED", "Small font, soonest route on top",
     "The same, with rows reordered so the next bus is always first.",
     theme_small(NORTH, SOUTH, sort=True)),
    ("NORTHBOUND BIG", "One direction across both panels: the left stop",
     "Full-size numbers with each destination spelled out. Southbound buses "
     "aren't shown.",
     theme_wide(NORTH)),
    ("SOUTHBOUND BIG", "One direction across both panels: the right stop",
     "The same for the other direction. Northbound buses aren't shown.",
     theme_wide(SOUTH)),
]


# ------------------------------------------------------ explored, not built

def layout_hybrid(cv):
    for x0, (_, routes) in ((6, NORTH), (70, SOUTH)):
        first = soonest(routes)
        for i, (route, _, times) in enumerate(routes):
            y = i * 8
            big(cv, x0, y, route, "DEST" if i == first else "ROUTE")
            big_right(cv, x0 + 30, y, str(times[0][0]),
                      time_color(times[0][1], 0))
            for col, (minutes, live) in enumerate(times[1:]):
                small_right(cv, x0 + 41 + col * 10, y + 2, str(minutes),
                            time_color(live, 1))


def layout_timeline(cv):
    for x0, (_, routes) in ((1, NORTH), (67, SOUTH)):
        first = soonest(routes)
        for i, (route, _, times) in enumerate(routes):
            y = i * 8
            big(cv, x0, y, route, "DEST" if i == first else "ROUTE")
            big_right(cv, x0 + 30, y, str(times[0][0]),
                      time_color(times[0][1], 0))
            for tick in range(5, 26, 5):
                cv.put(x0 + 33 + tick, y + 6, "RULE")
            for n, (minutes, live) in enumerate(times):
                if minutes > 25:
                    continue
                for dx in (0, 1):
                    for dy in range(1, 6):
                        cv.put(x0 + 33 + minutes + dx, y + dy,
                               time_color(live, min(n, 1)))
    divider(cv, 63)


# title for the picture, note, draw function
EXPLORED = [
    ("Next bus full size, later buses small",
     "The second and third times drop to the small font, leaving a wide gap "
     "between the two directions.", layout_hybrid),
    ("Next bus plus a 25-minute timeline",
     "A number for the next bus, then a bar for every bus in the next 25 "
     "minutes; dots mark each 5 minutes.", layout_timeline),
]


# ----------------------------------------------------------------- pictures

PITCH = 8   # screen pixels per LED
DOT = 6
MARGIN = 20


def led_image(draw_fn):
    from PIL import Image, ImageDraw
    cv = Canvas()
    draw_fn(cv)
    img = Image.new("RGB", (W * PITCH + 2 * MARGIN, H * PITCH + 2 * MARGIN),
                    (8, 8, 8))
    d = ImageDraw.Draw(img)
    for y in range(H):
        for x in range(W):
            name = cv.pixels.get((x, y))
            color = PALETTE[name][0] if name else (24, 24, 24)
            px, py = MARGIN + x * PITCH, MARGIN + y * PITCH
            d.ellipse([px, py, px + DOT, py + DOT], fill=color)
    # Where the two physical panels meet.
    seam = MARGIN + PANEL * PITCH - 1
    for y0, y1 in ((4, MARGIN - 6), (img.height - MARGIN + 5, img.height - 5)):
        d.line([seam, y0, seam, y1], fill=(120, 120, 120), width=2)
    return img


def sheet(blocks, path):
    """Stack blocks of LED pictures into one picture and save it.

    Args:
        blocks: [(title, note, [draw functions])], top to bottom.
    """
    from PIL import Image, ImageDraw, ImageFont

    def font(size, bold=False):
        try:
            return ImageFont.truetype("segoeuib.ttf" if bold else "segoeui.ttf",
                                      size)
        except OSError:
            return ImageFont.load_default()

    title_font, note_font = font(26, bold=True), font(18)
    rendered = [(title, note, [led_image(fn) for fn in fns])
                for title, note, fns in blocks]
    width = W * PITCH + 2 * MARGIN + 40
    height = 20 + sum(84 + sum(i.height + 8 for i in images)
                      for _, _, images in rendered)
    out = Image.new("RGB", (width, height), (245, 245, 242))
    d = ImageDraw.Draw(out)
    y = 20
    for title, note, images in rendered:
        d.text((20, y), title, font=title_font, fill=(20, 20, 20))
        d.text((20, y + 36), note, font=note_font, fill=(70, 70, 70))
        y += 68
        for img in images:
            out.paste(img, (20, y))
            y += img.height + 8
        y += 16
    out.save(path)
    print("wrote", path)


# ----------------------------------------------------------------- fixtures

def grid_of(draw_fn):
    cv = Canvas()
    draw_fn(cv)
    return cv.grid()


def c_string(text):
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def c_side(name, side):
    heading, routes = side
    lines = ["  board.%s.heading = %s;" % (name, c_string(heading)),
             "  board.%s.routes = {" % name]
    for route, dest, times in routes:
        buses = ", ".join("{%d, %s}" % (m, "true" if live else "false")
                          for m, live in times)
        lines.append("      {%s, %s, {%s}}," % (c_string(route), c_string(dest),
                                               buses))
    lines.append("  };")
    return lines


def c_grid(name, rows):
    return (["static const char *const %s[32] = {" % name]
            + ["    %s," % c_string(row) for row in rows] + ["};", ""])


def write_fixtures():
    out = [
        "// Generated by mockups/render.py --fixtures. Do not edit.",
        "//",
        "// The sample board the theme pictures are drawn from, and what each",
        "// theme should show for it: one character per LED, as COLOR_CODES in",
        "// signlayout.h.",
        "#pragma once",
        "",
        '#include "themes.h"',
        "",
        "static themes::Board sampleBoard() {",
        "  themes::Board board;",
    ]
    out += c_side("left", NORTH) + c_side("right", SOUTH)
    out += ["  return board;", "}", ""]
    for name, _, _, draw in THEMES:
        out += c_grid("EXPECTED_" + name.replace(" ", "_"), grid_of(draw))
    out += c_grid("EXPECTED_BIG_NO_BUSES", grid_of(theme_big(NOTHING, SOUTH)))
    out += c_grid("EXPECTED_SMALL_NO_BUSES",
                  grid_of(theme_small(NOTHING, SOUTH)))
    out += c_grid("EXPECTED_WIDE_NO_BUSES", grid_of(theme_wide(NOTHING)))
    path = os.path.join(ROOT, "firmware", "test", "test_sign",
                        "theme_fixtures.h")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))
    print("wrote", path)

    font = ["// 3x5 glyphs, one byte per row, bit 2 = leftmost pixel.",
            "// Generated from SMALL in mockups/render.py; in character order."]
    for ch in sorted(SMALL):
        rows = ", ".join(str(int(r, 2)) for r in SMALL[ch].split())
        font.append("    {'%s', {%s}}," % ("\\'" if ch == "'" else ch, rows))
    path = os.path.join(ROOT, "firmware", "lib", "sign", "font3x5.inc")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(font) + "\n")
    print("wrote", path)


def main():
    if "--fixtures" in sys.argv:
        write_fixtures()
    sheet([("%s: %s" % (name, title), note, [draw])
           for name, title, note, draw in THEMES],
          os.path.join(HERE, "themes.png"))
    sheet([(title, note, [draw]) for title, note, draw in EXPLORED],
          os.path.join(HERE, "explored.png"))


if __name__ == "__main__":
    main()
