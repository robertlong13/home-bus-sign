# What the sign looks like: a 5x7 LED font and the 4-row layout.
#
# Everything draws through put(x, y, color_index), so the same code drives
# the real LED panels and the preview picture made on a computer.

import busdata

WIDTH = 128
HEIGHT = 32
CHAR_W = 6          # 5 pixels plus 1 pixel gap
ROW_H = 8           # 7 pixel letters plus 1 pixel gap

# Palette indexes (RGB values in COLORS below).
OFF, ROUTE, DEST, LIVE, SCHEDULED, LATE, EARLY, NOTICE = range(8)

COLORS = (
    (0, 0, 0),          # OFF
    (255, 120, 0),      # ROUTE      amber, like a bus destination blind
    (255, 210, 150),    # DEST       warm white
    (0, 230, 70),       # LIVE       green: minutes from GPS tracking
    (130, 130, 150),    # SCHEDULED  grey: timetable only, bus not tracked
    (255, 30, 20),      # LATE       red: "+3" = three minutes late
    (0, 170, 255),      # EARLY      blue: "-1" = one minute early
    (255, 120, 0),      # NOTICE     amber messages
)

_FONT = {
    " ": ".....|.....|.....|.....|.....|.....|.....",
    "A": ".###.|#...#|#...#|#####|#...#|#...#|#...#",
    "B": "####.|#...#|#...#|####.|#...#|#...#|####.",
    "C": ".###.|#...#|#....|#....|#....|#...#|.###.",
    "D": "####.|#...#|#...#|#...#|#...#|#...#|####.",
    "E": "#####|#....|#....|####.|#....|#....|#####",
    "F": "#####|#....|#....|####.|#....|#....|#....",
    "G": ".###.|#...#|#....|#.###|#...#|#...#|.####",
    "H": "#...#|#...#|#...#|#####|#...#|#...#|#...#",
    "I": ".###.|..#..|..#..|..#..|..#..|..#..|.###.",
    "J": "..###|...#.|...#.|...#.|...#.|#..#.|.##..",
    "K": "#...#|#..#.|#.#..|##...|#.#..|#..#.|#...#",
    "L": "#....|#....|#....|#....|#....|#....|#####",
    "M": "#...#|##.##|#.#.#|#.#.#|#...#|#...#|#...#",
    "N": "#...#|#...#|##..#|#.#.#|#..##|#...#|#...#",
    "O": ".###.|#...#|#...#|#...#|#...#|#...#|.###.",
    "P": "####.|#...#|#...#|####.|#....|#....|#....",
    "Q": ".###.|#...#|#...#|#...#|#.#.#|#..#.|.##.#",
    "R": "####.|#...#|#...#|####.|#.#..|#..#.|#...#",
    "S": ".####|#....|#....|.###.|....#|....#|####.",
    "T": "#####|..#..|..#..|..#..|..#..|..#..|..#..",
    "U": "#...#|#...#|#...#|#...#|#...#|#...#|.###.",
    "V": "#...#|#...#|#...#|#...#|#...#|.#.#.|..#..",
    "W": "#...#|#...#|#...#|#.#.#|#.#.#|#.#.#|.#.#.",
    "X": "#...#|#...#|.#.#.|..#..|.#.#.|#...#|#...#",
    "Y": "#...#|#...#|.#.#.|..#..|..#..|..#..|..#..",
    "Z": "#####|....#|...#.|..#..|.#...|#....|#####",
    "0": ".###.|#...#|#..##|#.#.#|##..#|#...#|.###.",
    "1": "..#..|.##..|..#..|..#..|..#..|..#..|.###.",
    "2": ".###.|#...#|....#|...#.|..#..|.#...|#####",
    "3": "#####|...#.|..#..|...#.|....#|#...#|.###.",
    "4": "...#.|..##.|.#.#.|#..#.|#####|...#.|...#.",
    "5": "#####|#....|####.|....#|....#|#...#|.###.",
    "6": "..##.|.#...|#....|####.|#...#|#...#|.###.",
    "7": "#####|....#|...#.|..#..|.#...|.#...|.#...",
    "8": ".###.|#...#|#...#|.###.|#...#|#...#|.###.",
    "9": ".###.|#...#|#...#|.####|....#|...#.|.##..",
    "m": ".....|.....|##.#.|#.#.#|#.#.#|#.#.#|#.#.#",
    "+": ".....|..#..|..#..|#####|..#..|..#..|.....",
    "-": ".....|.....|.....|#####|.....|.....|.....",
    ":": ".....|.##..|.##..|.....|.##..|.##..|.....",
    ".": ".....|.....|.....|.....|.....|.##..|.##..",
    "/": ".....|....#|...#.|..#..|.#...|#....|.....",
    "&": ".##..|#..#.|#.#..|.#...|#.#.#|#..#.|.##.#",
    "'": ".##..|..#..|.#...|.....|.....|.....|.....",
    "?": ".###.|#...#|....#|...#.|..#..|.....|..#..",
    "!": "..#..|..#..|..#..|..#..|..#..|.....|..#..",
    "(": "...#.|..#..|.#...|.#...|.#...|..#..|...#.",
    ")": ".#...|..#..|...#.|...#.|...#.|..#..|.#...",
}


def _compile(rows):
    out = []
    for row in rows.split("|"):
        bits = 0
        for ch in row:
            bits = (bits << 1) | (1 if ch == "#" else 0)
        out.append(bits)
    return tuple(out)


GLYPHS = {}
for _ch, _rows in _FONT.items():
    GLYPHS[_ch] = _compile(_rows)
del _FONT


def text_width(text):
    return len(text) * CHAR_W - 1 if text else 0


def draw_text(put, x, y, text, color):
    for ch in text:
        glyph = GLYPHS.get(ch) or GLYPHS.get(ch.upper()) or GLYPHS["?"]
        for row in range(7):
            bits = glyph[row]
            if bits:
                for col in range(5):
                    if bits & (16 >> col):
                        put(x + col, y + row, color)
        x += CHAR_W
    return x


# ------------------------------------------------------------ destinations

# Whole-name replacements (checked first), then word abbreviations.
DEST_NAMES = {
    "CITY SUSSEX ST": "CITY",
    "CITY WYNYARD": "CITY",
    "CITY QVB": "CITY",
    "ROYAL NORTH SHORE HOSPITAL": "RNS HOSP",
}
DEST_WORDS = {
    "NORTH": "NTH", "SOUTH": "STH", "EAST": "E", "WEST": "W",
    "POINT": "PT", "STATION": "", "INTERCHANGE": "", "WHARF": "WHF",
    "HOSPITAL": "HOSP", "STREET": "ST", "ROAD": "RD",
}


def short_dest(name):
    name = name.split(",")[0].upper()
    if " VIA " in name:
        name = name[:name.index(" VIA ")]
    name = name.strip()
    if name in DEST_NAMES:
        return DEST_NAMES[name]
    words = []
    for word in name.split():
        word = DEST_WORDS.get(word, word)
        if word:
            words.append(word)
    return " ".join(words)


# ------------------------------------------------------------------ layout

def right_side(dep, now):
    """The coloured pieces at the right end of a row, e.g. '4m' '+2'."""
    if dep.cancelled:
        return [("CANX", LATE)]
    secs = dep.when - now
    colour = LIVE if dep.live else SCHEDULED
    if secs < 60:
        parts = [("NOW", colour)]
    elif secs < 60 * 60:
        parts = [(str(secs // 60) + "m", colour)]
    else:
        h, m = busdata.sydney_hm(dep.when)
        h = h % 12 or 12
        parts = [("%d:%02d" % (h, m), colour)]
    delay = dep.delay_minutes
    if delay >= 1:
        parts.append(("+" + str(min(delay, 99)), LATE))
    elif delay <= -1:
        parts.append(("-" + str(min(-delay, 99)), EARLY))
    return parts


def draw_row(put, y, dep, now, width=WIDTH):
    route = dep.route[:4]
    draw_text(put, 0, y, route, ROUTE)
    dest_x = CHAR_W * 4 if len(route) <= 3 else CHAR_W * 4 + 3

    parts = right_side(dep, now)
    gap = 2     # extra pixels between "5m" and "+2"
    total = sum(len(text) for text, _ in parts) * CHAR_W - 1 + gap * (len(parts) - 1)
    x = width - total
    for text, colour in parts:
        x = draw_text(put, x, y, text, colour) + gap

    room = width - total - 4 - dest_x
    max_chars = (room + 1) // CHAR_W
    draw_text(put, dest_x, y, short_dest(dep.dest)[:max_chars], DEST)


def draw_board(put, top, bottom, now, width=WIDTH):
    """top/bottom: up to two Departures each, or a string message."""
    for half, rows in ((0, top), (1, bottom)):
        y0 = half * 2 * ROW_H
        if isinstance(rows, str):
            draw_text(put, 0, y0, rows, NOTICE)
        elif not rows:
            draw_text(put, 0, y0, "NO BUSES", SCHEDULED)
        else:
            for i, dep in enumerate(rows[:2]):
                draw_row(put, y0 + i * ROW_H, dep, now, width)


def draw_message(put, line1, line2="", width=WIDTH):
    for i, line in enumerate((line1, line2)):
        if line:
            x = max(0, (width - text_width(line)) // 2)
            draw_text(put, x, 8 + i * ROW_H, line, NOTICE)
