#!/usr/bin/env python3
"""Draw the Pogoda launcher icon (a sun behind a cloud) as PNG files.

Uses only the Python standard library. Each icon size is drawn directly at
its final resolution so the pixel edges stay crisp:

    make-icon.py OUTPUT_DIR            -> icon44x44.png and icon42x29.png
"""

import math
import struct
import sys
import zlib
from pathlib import Path

CLEAR = (0, 0, 0, 0)
BLUE = (7, 101, 238, 255)       # the Illustro accent bar colour
SKY = (122, 184, 255, 255)
WHITE = (236, 242, 252, 255)
SIZES = ((44, 44), (42, 29))


def draw(width, height):
    scale = min(width, height) / 44
    ox = (width - 44 * scale) / 2
    oy = (height - 44 * scale) / 2

    def inside_circle(x, y, cx, cy, r):
        px = (x + 0.5 - ox) / scale
        py = (y + 0.5 - oy) / scale
        return (px - cx) ** 2 + (py - cy) ** 2 <= r * r

    def design(x, y):
        return (x + 0.5 - ox) / scale, (y + 0.5 - oy) / scale

    def cloud(x, y):
        px, py = design(x, y)
        if 8 <= px <= 37 and 27 <= py <= 37:
            return True
        return any(inside_circle(x, y, cx, cy, r)
                   for cx, cy, r in ((13, 30, 7), (22, 24, 9.5), (32, 29, 6.5)))

    def sun(x, y):
        return inside_circle(x, y, 28, 17, 7.5)

    def ray(x, y):
        px, py = design(x, y)
        dx, dy = px - 28, py - 17
        dist = math.hypot(dx, dy)
        if not 10.5 <= dist <= 14 or dy > 1:
            return False
        angle = math.degrees(math.atan2(dy, dx)) % 45
        return min(angle, 45 - angle) * math.pi / 180 * dist <= 0.6 / scale

    def edge(test, x, y):
        return test(x, y) and not all(
            test(nx, ny) if 0 <= nx < width and 0 <= ny < height else False
            for nx, ny in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)))

    pixels = []
    for y in range(height):
        row = []
        for x in range(width):
            if cloud(x, y):
                row.append(BLUE if edge(cloud, x, y) else WHITE)
            elif sun(x, y):
                row.append(BLUE if edge(sun, x, y) else SKY)
            elif ray(x, y):
                row.append(BLUE)
            else:
                row.append(CLEAR)
        pixels.append(row)
    return pixels


def png(pixels):
    height, width = len(pixels), len(pixels[0])

    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data
                + struct.pack(">I", zlib.crc32(kind + data)))

    raw = b"".join(b"\0" + bytes(c for px in row for c in px) for row in pixels)
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for width, height in SIZES:
        (out / f"icon{width}x{height}.png").write_bytes(png(draw(width, height)))


if __name__ == "__main__":
    main()
