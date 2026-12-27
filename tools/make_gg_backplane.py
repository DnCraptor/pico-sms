#!/usr/bin/env python3
"""make_gg_backplane.py - the built-in Game Gear backplane from a photo.

    make_gg_backplane.py photo.webp gg.png
    make_gbbp.py gg.png --scale-x 0.333333333333 --scale-y 0.333333333333 \\
        -o ../sd-card/SMS/gg-black.gbbp --preview gg-preview.png

The photo: 1280x693, a black Game Gear Micro from the front on white, its
screen (4:3) at x 448..829, y 113..399 in a grey frame x 423..858, y 86..427.
Another photo needs the numbers below measured again.

The game window is 160x144 square cells (10:9), narrower than that screen.
The photo is not squeezed to it (the buttons and the lettering would be):
it keeps its proportions, SCALE cells per pixel both ways, and the difference
is cut out of the middle of the body.  The cut is under the window and, above
and below it, in the parts of the body that are the same across; the halves
are blended there.  The window lies on the inner part of the grey frame, so
that FRAME pixels of it are left on every side and both logos are inside the
320 columns of HDMI/VGA.

The result: 384x240 cells (TV-SOFT; HDMI/VGA is its columns 32..351), 3x3
pixels each, the window at cells 112..271 x 48..191.
"""
import math
import sys

from make_gbbp import load_picture, write_png

W, H = 384, 240            # cells
FINE = 3                   # pixels of the result per cell, both ways
WIN = (112, 48, 160, 144)  # the game window: x, y, w, h (cells)

PHOTO = (1280, 693)
FRAME_BOX = (423.0, 86.5, 858.0, 427.5)  # the outer edge of the grey frame
SCALE = 0.45               # cells per pixel of the photo
FRAME = (FRAME_BOX[3] - FRAME_BOX[1] - WIN[3] / SCALE) / 2  # 10.5 pixels
BLEND = 60                 # cells, around the middle
GAMMA = 0.9                # the photo is dark: the frame must not be lost on VGA (RGB222)
BEVEL = 0.4                # the cell around the window: the dark inner edge of the frame


def background(px, w, h):
    """The white around the body, from the edges of the photo, and 2 pixels
    of the body's edge, mixed with it: 1 where the photo is not used."""
    out = [bytearray(w) for _ in range(h)]
    stack = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    while stack:
        x, y = stack.pop()
        if 0 <= x < w and 0 <= y < h and not out[y][x] and min(px[y][x][:3]) > 110:
            out[y][x] = 1
            stack += [(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)]
    for _ in range(2):
        old = [bytes(row) for row in out]
        for y in range(h):
            for x in range(w):
                if not old[y][x] and ((x and old[y][x - 1]) or (x + 1 < w and old[y][x + 1]) or
                                      (y and old[y - 1][x]) or (y + 1 < h and old[y + 1][x])):
                    out[y][x] = 1
    return out


def spans(first, count, size):
    """for each fine pixel: the photo pixels under it and their shares;
    beyond the photo nothing (black)"""
    step = 1 / (SCALE * FINE)
    out = []
    for i in range(count):
        a, b = first + i * step, first + (i + 1) * step
        out.append([(p, (min(b, p + 1) - max(a, p)) / step)
                    for p in range(max(0, math.floor(a)), min(size, math.ceil(b)))])
    return out


def neutral(color):
    """The darkest greys without the faint blue of the body: on VGA (RGB222)
    their channels pass the first level apart, a teal line along every edge."""
    top = max(color)
    if top - min(color) >= 20 or top >= 66:
        return color
    grey = sum(color) / 3
    t = max(0.0, (top - 52) / 14)
    return [grey + (c - grey) * t for c in color]


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    w, h, px = load_picture(sys.argv[1])
    if (w, h) != PHOTO:
        raise SystemExit('%s: %dx%d, the numbers here are for the %dx%d photo' % ((sys.argv[1], w, h) + PHOTO))
    out = sys.argv[2] if len(sys.argv) > 2 else 'gg.png'

    white = background(px, w, h)
    lift = [255 * (v / 255) ** GAMMA for v in range(256)]
    photo = [[(0.0, 0.0, 0.0) if white[y][x] else tuple(lift[v] for v in px[y][x][:3]) for x in range(w)]
             for y in range(h)]

    wx, wy, ww, wh = WIN
    # the photo pixel under the left edge of the result, for the left half (the
    # frame at the left of the window) and for the right one (at its right)
    left = spans(FRAME_BOX[0] + FRAME - wx / SCALE, W * FINE, w)
    right = spans(FRAME_BOX[2] - FRAME - (wx + ww) / SCALE, W * FINE, w)
    down = spans(FRAME_BOX[1] + FRAME - wy / SCALE, H * FINE, h)

    def across(row, span):
        return [tuple(sum(row[p][c] * k for p, k in s) for c in range(3)) for s in span]

    halves = [(across(row, left), across(row, right)) for row in photo]
    rows = []
    for v in range(H * FINE):
        line = bytearray()
        for u in range(W * FINE):
            t = min(1.0, max(0.0, ((u + 0.5) / FINE - W / 2) / BLEND + 0.5))
            k = 1.0
            cu, cv = u // FINE, v // FINE
            if wx - 1 <= cu <= wx + ww and wy - 1 <= cv <= wy + wh:
                k = BEVEL
            color = [k * sum((halves[p][0][u][c] * (1 - t) + halves[p][1][u][c] * t) * share
                             for p, share in down[v]) for c in range(3)]
            line += bytes(min(255, int(c + 0.5)) for c in neutral(color))
        rows.append(line)
    write_png(out, W * FINE, H * FINE, rows)
    print('%s: %d cells a side, frame %.1f photo pixels around the window' % (out, FINE, FRAME))


if __name__ == '__main__':
    main()
