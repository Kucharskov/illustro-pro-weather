#!/usr/bin/env python3
"""Draw the 32x32 weather condition icons as PNG files.

Uses only the Python standard library:

    make-weather-icons.py OUTPUT_DIR [--preview FILE]

Writes day-NN.png and night-NN.png for every icon in ICONS (NN is the bitmap
index used by the app, see src/view.h). Day icons sit on the panel colour, the
night set is a dim red version on black for the night palette. The PNGs have
no transparency; the background colour is baked in.
"""

import math
import struct
import sys
import zlib
from pathlib import Path

SIZE = 32
DAY_BACK = (19, 23, 30)
NIGHT_BACK = (0, 0, 0)
NIGHT_TINT = (150, 40, 30)

BLUE = (7, 101, 238)
SKY = (122, 184, 255)
WHITE = (236, 242, 252)
GREY = (150, 168, 196)
GREY_EDGE = (78, 98, 130)
YELLOW = (255, 204, 51)
AMBER = (226, 146, 22)
MOON = (226, 232, 246)


class Canvas:
    def __init__(self):
        self.px = [[None] * SIZE for _ in range(SIZE)]

    def put(self, x, y, colour):
        if 0 <= x < SIZE and 0 <= y < SIZE:
            self.px[y][x] = colour

    def shape(self, test, fill, edge=None):
        """Fill pixels whose centre passes test; outline them in edge."""
        inside = [[test(x + 0.5, y + 0.5) for x in range(SIZE)] for y in range(SIZE)]
        for y in range(SIZE):
            for x in range(SIZE):
                if not inside[y][x]:
                    continue
                border = any(
                    not (0 <= nx < SIZE and 0 <= ny < SIZE and inside[ny][nx])
                    for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)))
                self.put(x, y, edge if (edge and border) else fill)

    def line(self, x0, y0, x1, y1, colour, width=1.0):
        def test(px, py):
            dx, dy = x1 - x0, y1 - y0
            t = max(0.0, min(1.0, ((px - x0) * dx + (py - y0) * dy) / (dx * dx + dy * dy)))
            return math.hypot(px - x0 - t * dx, py - y0 - t * dy) <= width / 2
        self.shape(test, colour)

    def rgb(self, back):
        return [[c if c else back for c in row] for row in self.px]


def circle(cx, cy, r):
    return lambda x, y: (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def polygon(points):
    def test(x, y):
        inside = False
        for (x0, y0), (x1, y1) in zip(points, points[1:] + points[:1]):
            if (y0 > y) != (y1 > y) and x < x0 + (y - y0) * (x1 - x0) / (y1 - y0):
                inside = not inside
        return inside
    return test


def cloud_test(dx=0, dy=0, scale=1.0):
    parts = [(9.5, 20, 5.5), (16.5, 14.5, 7.5), (23.5, 19, 5.5)]

    def test(x, y):
        x = (x - dx - 16) / scale + 16
        y = (y - dy - 20) / scale + 20
        if 5 <= x <= 28 and 19 <= y <= 25:
            return True
        return any((x - cx) ** 2 + (y - cy) ** 2 <= r * r for cx, cy, r in parts)
    return test


def sun(c, cx, cy, r, rays=True):
    if rays:
        for i in range(8):
            a = i * math.pi / 4
            c.line(cx + math.cos(a) * (r + 2.5), cy + math.sin(a) * (r + 2.5),
                   cx + math.cos(a) * (r + 5), cy + math.sin(a) * (r + 5), YELLOW, 1.6)
    c.shape(circle(cx, cy, r), YELLOW, AMBER)


def moon(c, cx, cy, r):
    outer, inner = circle(cx, cy, r), circle(cx + r * 0.55, cy - r * 0.4, r * 0.8)
    c.shape(lambda x, y: outer(x, y) and not inner(x, y), MOON, SKY)


def cloud(c, dx=0, dy=0, scale=1.0, fill=WHITE, edge=BLUE):
    c.shape(cloud_test(dx, dy, scale), fill, edge)


def drops(c, xs, top, length=3, colour=SKY):
    for i, x in enumerate(xs):
        y = top + (i % 2) * 2
        c.line(x + 1.5, y + 0.5, x + 0.5, y + length - 0.5, colour, 1.9)


def clear_day(c):
    sun(c, 16, 16, 7)


def clear_night(c):
    moon(c, 15, 16, 10)


def few_day(c):
    sun(c, 19, 12, 6)
    cloud(c, -3, 4, 0.8)


def few_night(c):
    moon(c, 20, 11, 7)
    cloud(c, -3, 4, 0.8)


def clouds(c):
    cloud(c, 0, 1)


def broken(c):
    cloud(c, 5, -5, 0.75, GREY, GREY_EDGE)
    cloud(c, -2, 3, 0.9)


def shower(c):
    cloud(c, 5, -8, 0.7, GREY, GREY_EDGE)
    cloud(c, -1, -3, 0.9)
    drops(c, [8, 12, 16, 20, 24], 24, 4, SKY)


def rain(c):
    sun(c, 21, 10, 5)
    cloud(c, -2, -3, 0.85)
    drops(c, [9, 15, 21], 24, 4, SKY)


def thunder(c):
    cloud(c, 0, -5, 0.95, GREY, GREY_EDGE)
    c.shape(polygon([(19, 13), (11, 23), (16, 23), (12, 31.5), (22, 19.5), (17, 19.5), (21, 13)]),
            YELLOW, AMBER)


def snow(c):
    cloud(c, 0, -4, 0.9)
    for x, y in ((8, 26), (16, 28), (24, 26)):
        for d in (-2, -1, 1, 2):
            c.put(x + d, y, SKY)
            c.put(x, y + d, SKY)
        for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
            c.put(x + dx, y + dy, SKY)
        c.put(x, y, WHITE)


def mist(c):
    for y, (x0, x1), colour in ((9, (6, 22), SKY), (14, (9, 27), WHITE),
                                (19, (4, 24), SKY), (24, (10, 26), WHITE)):
        c.line(x0, y, x1, y, colour, 2.2)


# Index order is the bitmap order in weather.mbm; keep in sync with src/view.h.
ICONS = [clear_day, clear_night, few_day, few_night, clouds, broken,
         shower, rain, thunder, snow, mist]


def night(pixels):
    out = []
    for row in pixels:
        out.append([tuple(int(t * ((0.30 * r + 0.59 * g + 0.11 * b) / 255) ** 1.3) for t in NIGHT_TINT)
                    for r, g, b in row])
    return out


def png(pixels):
    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data
                + struct.pack(">I", zlib.crc32(kind + data)))
    raw = b"".join(b"\0" + bytes(v for px in row for v in px) for row in pixels)
    header = struct.pack(">IIBBBBB", len(pixels[0]), len(pixels), 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    args = sys.argv[1:]
    if not args or args[0].startswith("-"):
        sys.exit(__doc__)
    out = Path(args[0])
    out.mkdir(parents=True, exist_ok=True)
    days, nights = [], []
    for index, draw in enumerate(ICONS):
        canvas = Canvas()
        draw(canvas)
        day = canvas.rgb(DAY_BACK)
        days.append(day)
        nights.append(night(canvas.rgb(NIGHT_BACK)))
        (out / f"day-{index:02d}.png").write_bytes(png(day))
        (out / f"night-{index:02d}.png").write_bytes(png(nights[-1]))
    if len(args) == 3 and args[1] == "--preview":
        rows = []
        for group in (days, nights):
            for y in range(SIZE):
                row = []
                for icon in group:
                    row += icon[y] + [(255, 0, 255)] * 2
                rows.append(row)
        Path(args[2]).write_bytes(png(rows))


if __name__ == "__main__":
    main()
