#!/usr/bin/env python3
"""Draw Mana Life's bitmaps: a pip for each of the five colours (in three
sizes: the two-player game, the colour picker, and the three- and four-player
game), the picker's arrows, the seat maps of the commander damage screen, and
the store icons. With --mock, also draw a picture of the main screen for
checking the design without the simulator.

Run from anywhere:  python Tools/make_art.py [--mock FILE.png]

The pips are original drawings (a sun, a drop, a skull, a flame and a tree)
in the spirit of the five colours, not copies of any game's symbols.

Everything is hard-edged and in the panel's palette, two bits per channel
(each channel 0x00, 0x55, 0xAA or 0xFF): the watch cannot show the in-between
tones an antialiased edge needs. Shapes are drawn 8x larger and reduced to a
mask with a hard threshold, which smooths their outline without adding tones.

The colours must match gui/common/ManaPalette.hpp.
"""

import argparse
import math
import os

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
GUI = os.path.join(ROOT, "Software", "Apps", "TouchGFX-GUI")
IMAGES = os.path.join(GUI, "assets", "images")
RESOURCES = os.path.join(ROOT, "Resources")
FONTS = os.path.join(GUI, "assets", "fonts")

# disc: the pip   glyph: its symbol   bg: the player's half of the screen
# life: the total   dim: older log lines
MANA = [
    ("white", dict(disc="#FFFFAA", glyph="#AA5500", bg="#555555", life="#FFFFAA", dim="#AAAA55")),
    ("blue",  dict(disc="#55AAFF", glyph="#000055", bg="#000055", life="#AAFFFF", dim="#5555AA")),
    ("black", dict(disc="#AAAAAA", glyph="#000000", bg="#000000", life="#FFAAFF", dim="#555555")),
    ("red",   dict(disc="#FF5500", glyph="#550000", bg="#550000", life="#FFAA55", dim="#AA5555")),
    ("green", dict(disc="#00AA55", glyph="#005500", bg="#005500", life="#AAFF55", dim="#55AA55")),
]

PIP = 40
PIP_LARGE = 80
PIP_SMALL = 24
SEAT = 24
SEAT_ON = "#FFFFFF"
SEAT_OFF = "#555555"
ARROW = (14, 9)
ARROW_COLOUR = "#AAAAAA"
SS = 8   # supersampling for the masks


def hard_mask(draw_fn, size):
    """Draw with draw_fn(ImageDraw, scale) at SS times size; return a 1-bit mask of size."""
    big = Image.new("L", (size * SS, size * SS), 0)
    draw_fn(ImageDraw.Draw(big), size * SS)
    small = big.resize((size, size), Image.BOX)
    return small.point(lambda v: 255 if v >= 128 else 0, "L")


def disc(d, s, inset=0.0):
    r = s / 2 - inset * s
    c = s / 2
    d.ellipse([c - r, c - r, c + r, c + r], fill=255)


# --- the five symbols, drawn in a unit square of side s --------------------

def sun(d, s):
    c = s / 2
    d.ellipse([c - s * 0.15, c - s * 0.15, c + s * 0.15, c + s * 0.15], fill=255)
    for i in range(8):
        a = math.radians(i * 45)
        w = math.radians(11)
        r0, r1 = s * 0.21, s * 0.36
        d.polygon([(c + r0 * math.cos(a - w), c + r0 * math.sin(a - w)),
                   (c + r1 * math.cos(a), c + r1 * math.sin(a)),
                   (c + r0 * math.cos(a + w), c + r0 * math.sin(a + w))], fill=255)


def drop(d, s):
    c = s / 2
    r = s * 0.2
    cy = s * 0.6
    d.ellipse([c - r, cy - r, c + r, cy + r], fill=255)
    # The point: tangent lines from the tip to the circle.
    tip = s * 0.16
    dist = cy - tip
    a = math.asin(r / dist)
    tx = r * math.cos(a)
    ty = cy - r * math.sin(a)
    d.polygon([(c, tip), (c - tx, ty), (c + tx, ty)], fill=255)


def skull(d, s):
    c = s / 2
    d.ellipse([c - s * 0.25, s * 0.17, c + s * 0.25, s * 0.63], fill=255)       # cranium
    d.rounded_rectangle([c - s * 0.15, s * 0.5, c + s * 0.15, s * 0.8], radius=s * 0.04, fill=255)  # jaw
    for ex in (-0.11, 0.11):                                                     # eyes
        d.ellipse([c + ex * s - s * 0.075, s * 0.38, c + ex * s + s * 0.075, s * 0.52], fill=0)
    d.polygon([(c, s * 0.54), (c - s * 0.035, s * 0.62), (c + s * 0.035, s * 0.62)], fill=0)  # nose
    for tx in (-0.075, 0.0, 0.075):                                              # teeth gaps
        d.rectangle([c + tx * s - s * 0.012, s * 0.7, c + tx * s + s * 0.012, s * 0.8], fill=0)


def _bezier(p0, p1, p2, n=24):
    return [((1 - t) ** 2 * p0[0] + 2 * (1 - t) * t * p1[0] + t ** 2 * p2[0],
             (1 - t) ** 2 * p0[1] + 2 * (1 - t) * t * p1[1] + t ** 2 * p2[1])
            for t in (i / n for i in range(n + 1))]


def _tongue(d, s, cx, cy, r, tip, bend, fill):
    """A flame tongue: a round base at (cx, cy), drawn up to a tip that leans by bend."""
    d.ellipse([(cx - r) * s, (cy - r) * s, (cx + r) * s, (cy + r) * s], fill=fill)
    left = _bezier((cx - r, cy), (cx - r * 0.9 + bend * 0.2, cy - (cy - tip[1]) * 0.55), tip)
    right = _bezier(tip, (cx + r * 0.6 + bend, cy - (cy - tip[1]) * 0.45), (cx + r, cy))
    d.polygon([(x * s, y * s) for (x, y) in left + right], fill=fill)


def flame(d, s):
    _tongue(d, s, 0.5, 0.62, 0.21, (0.56, 0.12), 0.08, 255)        # the fire
    _tongue(d, s, 0.31, 0.58, 0.07, (0.24, 0.34), -0.04, 255)      # a lick on the left
    _tongue(d, s, 0.5, 0.69, 0.1, (0.49, 0.43), -0.03, 0)          # its hollow heart


def tree(d, s):
    c = s / 2
    d.rectangle([c - s * 0.05, s * 0.52, c + s * 0.05, s * 0.82], fill=255)      # trunk
    d.polygon([(c - s * 0.05, s * 0.8), (c - s * 0.15, s * 0.84), (c + s * 0.15, s * 0.84),
               (c + s * 0.05, s * 0.8)], fill=255)                               # roots
    for (x, y, r) in ((0, 0.32, 0.16), (-0.15, 0.45, 0.13), (0.15, 0.45, 0.13), (0, 0.48, 0.12)):
        d.ellipse([c + x * s - r * s, y * s - r * s, c + x * s + r * s, y * s + r * s], fill=255)


SYMBOLS = {"white": sun, "blue": drop, "black": skull, "red": flame, "green": tree}


def pip(name, pal, size=PIP):
    """The colour's pip: a disc with its symbol, on transparent."""
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    img.paste(pal["disc"], (0, 0), hard_mask(lambda d, s: disc(d, s), size))
    img.paste(pal["glyph"], (0, 0), hard_mask(SYMBOLS[name], size))
    return img


def arrow(up):
    """A solid triangle for the picker's button hints, pointing up or down."""
    w, h = ARROW
    big = Image.new("L", (w * SS, h * SS), 0)
    d = ImageDraw.Draw(big)
    W, H = w * SS, h * SS
    d.polygon([(0, H), (W / 2, 0), (W, H)] if up else [(0, 0), (W / 2, H), (W, 0)], fill=255)
    mask = big.resize((w, h), Image.BOX).point(lambda v: 255 if v >= 128 else 0, "L")
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    img.paste(ARROW_COLOUR, (0, 0), mask)
    return img


def seat_rects(players, s):
    """Each seat's part of the screen, as (x0, y0, x1, y1) in a square of side s,
    in seat order: as MainView lays out the table."""
    h = s / 2
    if players == 2:
        return [(0, 0, h, s), (h, 0, s, s)]
    if players == 3:
        return [(0, 0, h, h), (h, 0, s, h), (0, h, s, s)]
    return [(0, 0, h, h), (h, 0, s, h), (h, h, s, s), (0, h, h, s)]


def seat_map(players, seat):
    """A small round map of the table with one seat lit, to tell players apart
    when two share a colour."""
    S = SEAT * SS
    gap = SS * 1.5
    rects = seat_rects(players, S)
    img = Image.new("RGBA", (SEAT, SEAT), (0, 0, 0, 0))
    for i, (x0, y0, x1, y1) in enumerate(rects):
        def draw(d, s, r=(x0, y0, x1, y1)):
            d.ellipse([0, 0, S - 1, S - 1], fill=255)
            # cut the gaps between seats
            m = Image.new("L", (S, S), 0)
            ImageDraw.Draw(m).rectangle([r[0] + gap / 2, r[1] + gap / 2, r[2] - gap / 2, r[3] - gap / 2], fill=255)
            d.bitmap((0, 0), Image.eval(m, lambda v: 255 - v), fill=0)
        img.paste(SEAT_ON if i == seat else SEAT_OFF, (0, 0), hard_mask(draw, SEAT))
    return img


def icon(size):
    """The store icon: the five pips round a ring, on black."""
    img = Image.new("RGBA", (size, size), (0, 0, 0, 255))
    ring = int(size * 0.34)
    p = int(size * 0.36)
    for i, (name, pal) in enumerate(MANA):
        a = math.radians(-90 + i * 72)
        x = int(size / 2 + ring * math.cos(a) - p / 2)
        y = int(size / 2 + ring * math.sin(a) - p / 2)
        img.alpha_composite(pip(name, pal, p), (x, y))
    return img


def mock(path, left=3, right=1):
    """Picture the main screen: player 1 in MANA[left], player 2 in MANA[right]."""
    S = 240
    img = Image.new("RGB", (S, S), "black")
    d = ImageDraw.Draw(img)
    big = ImageFont.truetype(os.path.join(FONTS, "Poppins-SemiBold.ttf"), 64)
    mid = ImageFont.truetype(os.path.join(FONTS, "Poppins-SemiBold.ttf"), 22)
    small = ImageFont.truetype(os.path.join(FONTS, "Poppins-Medium.ttf"), 15)
    for side, idx in ((0, left), (1, right)):
        name, pal = MANA[idx]
        x0 = side * 121
        d.rectangle([x0, 0, x0 + 118, S], fill=pal["bg"])
        cx = 60 + side * 120
        img.paste(pip(name, pal), (cx - PIP // 2, 30), pip(name, pal))
        d.text((cx, 108), ("17", "26")[side], font=big, fill=pal["life"], anchor="mm")
        d.text((cx, 150), ("-3", "+6")[side], font=mid, fill=pal["disc"], anchor="mm")
        d.text((17 + side * 206, 64), "+", font=mid, fill="#AAAAAA", anchor="mm")
        d.text((17 + side * 206, 172), "-", font=mid, fill="#AAAAAA", anchor="mm")
    rows = [(1, "+6", "26"), (0, "-3", "17"), (0, "-5", "20")]
    for i, (p, delta, after) in enumerate(rows):
        _, pal = MANA[(left, right)[p]]
        y = 176 + i * 17
        col = pal["life"] if i == 0 else pal["dim"]
        text = f"{delta}  {after}" if p == 0 else f"{after}  {delta}"
        d.text((114 if p == 0 else 126, y), text, font=small, fill=col, anchor="rm" if p == 0 else "lm")
    # the round panel
    m = Image.new("L", (S, S), 0)
    ImageDraw.Draw(m).ellipse([0, 0, S - 1, S - 1], fill=255)
    out = Image.new("RGB", (S, S), "#202020")
    out.paste(img, (0, 0), m)
    out.resize((S * 2, S * 2), Image.NEAREST).save(path)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--mock", help="also write a picture of the main screen here")
    args = ap.parse_args()

    os.makedirs(IMAGES, exist_ok=True)
    os.makedirs(RESOURCES, exist_ok=True)
    for name, pal in MANA:
        pip(name, pal).save(os.path.join(IMAGES, f"Pip_{name}_{PIP}x{PIP}.png"))
        pip(name, pal, PIP_LARGE).save(os.path.join(IMAGES, f"PipLarge_{name}_{PIP_LARGE}x{PIP_LARGE}.png"))
        pip(name, pal, PIP_SMALL).save(os.path.join(IMAGES, f"PipSmall_{name}_{PIP_SMALL}x{PIP_SMALL}.png"))
    for players in (2, 3, 4):
        for seat in range(players):
            seat_map(players, seat).save(os.path.join(IMAGES, f"Seats{players}_{seat}_{SEAT}x{SEAT}.png"))
    arrow(True).save(os.path.join(IMAGES, f"ArrowUp_{ARROW[0]}x{ARROW[1]}.png"))
    arrow(False).save(os.path.join(IMAGES, f"ArrowDown_{ARROW[0]}x{ARROW[1]}.png"))
    icon(60).save(os.path.join(RESOURCES, "icon_60x60.png"))
    icon(30).save(os.path.join(RESOURCES, "icon_30x30.png"))
    if args.mock:
        mock(args.mock)


if __name__ == "__main__":
    main()
