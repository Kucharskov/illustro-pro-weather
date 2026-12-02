#!/usr/bin/env python3
"""Draw the skin's weather icons as transparent PNG files.

Uses only the Python standard library and the same pixel-art designs as the
N-Gage app (symbian/tools/make-weather-icons.py):

    make-skin-icons.py [OUTPUT_DIR]

Writes <code>.png for every icon code OpenWeather can return (01d, 01n, ...)
plus na.png, which is shown when the code is missing. The default output
directory is @Resources/Icons. Icons are drawn at 32x32 and doubled to 64x64
(nearest neighbour) so Rainmeter can scale them down nicely.
"""

import importlib.util
import struct
import sys
import zlib
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parent.parent
SCALE = 2

# Load the N-Gage generator (the file name has dashes, so no plain import).
spec = importlib.util.spec_from_file_location(
    "weather_icons", ROOT / "symbian" / "tools" / "make-weather-icons.py")
base = importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)

# OpenWeather icon code -> index in base.ICONS. Codes without a night design
# use the day one.
CODES = {
    "01d": 0, "01n": 1,
    "02d": 2, "02n": 3,
    "03d": 4, "03n": 4,
    "04d": 5, "04n": 5,
    "09d": 6, "09n": 6,
    "10d": 7, "10n": 7,
    "11d": 8, "11n": 8,
    "13d": 9, "13n": 9,
    "50d": 10, "50n": 10,
}

DIM = (120, 132, 156)


def draw_na(c):
    """A small dim "?" cloud for when the weather is not known."""
    base.cloud(c, 0, 1, 1.0, DIM, base.GREY_EDGE)
    glyph = ("..XXX..",
             ".X...X.",
             ".....X.",
             "....X..",
             "...X...",
             "...X...",
             ".......",
             "...X...")
    for y, line in enumerate(glyph):
        for x, ch in enumerate(line):
            if ch == "X":
                c.put(13 + x, 12 + y, base.WHITE)


def rgba(canvas):
    """Canvas to rows of (r, g, b, a), doubled in both directions."""
    rows = []
    for row in canvas.px:
        out = []
        for colour in row:
            out += [colour + (255,) if colour else (0, 0, 0, 0)] * SCALE
        rows += [out] * SCALE
    return rows


def png(rows):
    def chunk(kind, data):
        return (struct.pack(">I", len(data)) + kind + data
                + struct.pack(">I", zlib.crc32(kind + data)))
    raw = b"".join(b"\0" + bytes(v for px in row for v in px) for row in rows)
    header = struct.pack(">IIBBBBB", len(rows[0]), len(rows), 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "@Resources" / "Icons"
    out.mkdir(parents=True, exist_ok=True)
    for code, index in CODES.items():
        canvas = base.Canvas()
        base.ICONS[index](canvas)
        (out / f"{code}.png").write_bytes(png(rgba(canvas)))
    canvas = base.Canvas()
    draw_na(canvas)
    (out / "na.png").write_bytes(png(rgba(canvas)))


if __name__ == "__main__":
    main()
