# Draws what the sign will show, as a PNG, using the same layout code as the
# sign itself. Needs Pillow:  python3 tools/preview.py  -> preview.png
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)
sys.path.insert(0, os.path.join(ROOT, "tools"))

from PIL import Image, ImageDraw   # noqa: E402

import busdata      # noqa: E402
import signlayout   # noqa: E402
import sample_data  # noqa: E402

PITCH = 8   # screen pixels per LED
DOT = 6


def render(draw_fn):
    grid = {}
    draw_fn(lambda x, y, c: grid.__setitem__((x, y), c))
    w, h = signlayout.WIDTH, signlayout.HEIGHT
    img = Image.new("RGB", (w * PITCH + 2 * PITCH, h * PITCH + 2 * PITCH), (8, 8, 8))
    d = ImageDraw.Draw(img)
    for y in range(h):
        for x in range(w):
            c = signlayout.COLORS[grid.get((x, y), 0)]
            if c == (0, 0, 0):
                c = (26, 26, 26)    # unlit LED
            px, py = PITCH + x * PITCH, PITCH + y * PITCH
            d.ellipse([px, py, px + DOT, py + DOT], fill=c)
    return img


def main(out):
    now = sample_data.NOW
    top = busdata.upcoming(busdata.parse_departures(sample_data.northbound()), now, 2, 1)
    bottom = busdata.upcoming(busdata.parse_departures(sample_data.southbound()), now, 2, 1)
    panels = [
        render(lambda put: signlayout.draw_board(put, top, bottom, now)),
        render(lambda put: signlayout.draw_board(
            put, busdata.upcoming(busdata.parse_departures(sample_data.northbound()),
                                  now, 2, 0), bottom, now)),
        render(lambda put: signlayout.draw_message(put, "NO BUS DATA", "RETRYING")),
    ]
    gap = 24
    sheet = Image.new("RGB", (panels[0].width,
                              sum(p.height for p in panels) + gap * (len(panels) - 1)),
                      (255, 255, 255))
    y = 0
    for p in panels:
        sheet.paste(p, (0, y))
        y += p.height + gap
    sheet.save(out)
    print("wrote", out)


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "preview.png"))
