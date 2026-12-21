#!/usr/bin/env python3
"""icon.py OUT.png [SIZE]: the programs' icon, "CFJ" in the menu's colours (port/front/menu_look.c) on a rounded
square, SIZE pixels a side (256 by default); the Linux package's (tools/linux/package.sh)."""

import struct
import sys
import zlib

# the letters, 5 by 7
GLYPHS = {
    "C": ["01111", "10000", "10000", "10000", "10000", "10000", "01111"],
    "F": ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    "J": ["00111", "00010", "00010", "00010", "00010", "10010", "01100"],
}
BACK = (16, 19, 26, 255)    # LOOK_TINT
EDGE = (95, 215, 255, 255)  # LOOK_SCREEN, the display group's accent
TEXT = (255, 224, 64, 255)  # LOOK_PICK


def png(path, size, pixels):
    rows = b"".join(b"\0" + bytes(c for p in pixels[y * size:(y + 1) * size] for c in p) for y in range(size))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(rows, 9)))
        f.write(chunk(b"IEND", b""))


def main():
    out = sys.argv[1]
    size = int(sys.argv[2]) if len(sys.argv) > 2 else 256
    radius, border = size // 8, max(2, size // 40)
    pixels = []
    for y in range(size):
        for x in range(size):
            # the rounded square: outside its corners' circles, clear
            cx = min(max(x, radius), size - 1 - radius)
            cy = min(max(y, radius), size - 1 - radius)
            d2 = (x - cx) ** 2 + (y - cy) ** 2
            if d2 > radius * radius:
                pixels.append((0, 0, 0, 0))
            elif d2 > (radius - border) ** 2 or min(x, y, size - 1 - x, size - 1 - y) < border:
                pixels.append(EDGE)
            else:
                pixels.append(BACK)
    # the letters: three glyphs and two gaps across 70% of the side
    cell = int(size * 0.7) // 17
    left = (size - cell * 17) // 2
    top = (size - cell * 7) // 2
    for i, ch in enumerate("CFJ"):
        for gy, row in enumerate(GLYPHS[ch]):
            for gx, bit in enumerate(row):
                if bit == "1":
                    for y in range(top + gy * cell, top + (gy + 1) * cell):
                        for x in range(left + (i * 6 + gx) * cell, left + (i * 6 + gx + 1) * cell):
                            pixels[y * size + x] = TEXT
    # the underline, the menu's highlight
    for y in range(top + 8 * cell, top + 8 * cell + max(2, cell // 2)):
        for x in range(left, left + cell * 17):
            pixels[y * size + x] = EDGE
    png(out, size, pixels)


if __name__ == "__main__":
    main()
