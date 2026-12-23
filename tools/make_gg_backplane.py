#!/usr/bin/env python3
"""make_gg_backplane.py - the built-in Game Gear style backplane picture.

Draws a plain handheld body (no logos, no lettering) around the Game Gear
window as a 384x240 PNG in backplane cells (TV-SOFT part at scale 1, the
HDMI/VGA part is its columns 32..351), for make_gbbp.py:

    make_gg_backplane.py gg.png
    make_gbbp.py gg.png -o ../sd-card/SMS/gg-black.gbbp --preview gg-preview.png

The game window (cells) is 112..271 x 48..191, as the 2x window of the
pico-gameboy backplanes; the controls stay inside the HDMI/VGA columns.
"""
import math
import struct
import sys
import zlib

W, H = 384, 240
WIN = (112, 48, 160, 144)  # x, y, w, h


def rounded(x, y, x0, y0, x1, y1, r):
    """inside the rounded rectangle [x0, x1) x [y0, y1) with corner radius r"""
    if x < x0 or x >= x1 or y < y0 or y >= y1:
        return False
    cx = min(max(x, x0 + r), x1 - 1 - r)
    cy = min(max(y, y0 + r), y1 - 1 - r)
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def shade(c, k):
    return tuple(max(0, min(255, int(round(v * k)))) for v in c)


def pixel(x, y):
    px, py = x + 0.5, y + 0.5
    body = rounded(px, py, 6, 18, 378, 224, 44)
    if not body:
        return (0, 0, 0)
    # the body: dark charcoal, lit from the top, a darker rim
    t = (py - 18) / (224 - 18)
    base = shade((52, 52, 58), 1.12 - 0.35 * t)
    if not rounded(px, py, 9, 21, 375, 221, 41):
        base = shade(base, 0.62)
    # the screen bezel around the window
    wx, wy, ww, wh = WIN
    if rounded(px, py, wx - 14, wy - 12, wx + ww + 14, wy + wh + 12, 10):
        c = (20, 20, 23)
        if not rounded(px, py, wx - 12, wy - 10, wx + ww + 12, wy + wh + 10, 9):
            c = (34, 34, 38)
        # the power lamp, top left of the bezel
        if (px - (wx - 6)) ** 2 + (py - (wy - 5)) ** 2 <= 2.2 ** 2:
            c = (190, 40, 36)
        return c
    # the D-pad: a cross with a slight bevel
    dx, dy = px - 66, py - 128
    arm, half = 9, 27
    if (abs(dx) <= arm and abs(dy) <= half) or (abs(dy) <= arm and abs(dx) <= half):
        edge = abs(dx) > arm - 2 and abs(dy) > arm - 2 or abs(dx) > half - 2 or abs(dy) > half - 2
        if abs(dx) <= 4 and abs(dy) <= 4:
            return (30, 30, 33)
        return (44, 44, 48) if edge else (26, 26, 29)
    if dx * dx + dy * dy <= 34 ** 2:  # the recess around it
        base = shade(base, 0.86)
    # buttons 1 and 2
    for bx, by in ((306, 140), (336, 114)):
        d = math.hypot(px - bx, py - by)
        if d <= 12:
            return (24, 24, 27) if d < 10 else (58, 58, 64)
        if d <= 15:
            base = shade(base, 0.8)
    # START, a small pill
    if rounded(px, py, 306, 66, 334, 76, 5):
        return (28, 28, 31) if rounded(px, py, 307, 67, 333, 75, 4) else (60, 60, 66)
    # the speaker: rows of holes
    for sy in range(176, 210, 7):
        for sx in range(292, 346, 7):
            if (px - sx) ** 2 + (py - sy) ** 2 <= 1.8 ** 2:
                return (14, 14, 16)
    return base


def write_png(path, rows):
    raw = b"".join(b"\x00" + bytes(v for p in row for v in p) for row in rows)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        f.write(chunk(b"IEND", b""))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "gg.png"
    write_png(out, [[pixel(x, y) for x in range(W)] for y in range(H)])


if __name__ == "__main__":
    main()
