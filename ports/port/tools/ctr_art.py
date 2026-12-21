"""ctr_art.py OUTDIR TITLE  The 3DS package's art, made at build time with no other modules: icon.png (48 by 48),
banner.png (256 by 128) with TITLE's letters in a small square font, and banner.wav (half a second of silence)."""
import os
import struct
import sys
import zlib

FONT = {  # 5 by 7, a row a string
    "A": ".###.#...##...########...##...##...#", "B": "####.#...#####.#...##...##...#####.",
    "C": ".#####....#....#....#....#.....####", "D": "####.#...##...##...##...##...#####.",
    "E": "######....####.#....#....#....#####", "F": "######....####.#....#....#....#....",
    "G": ".#####....#..###...##...##...#.####", "H": "#...##...#######...##...##...##...#",
    "I": "#####..#....#....#....#....#..#####", "J": "....#....#....#....##...##...#.###.",
    "K": "#...##..#.###..#..#.#...##...##...#", "L": "#....#....#....#....#....#....#####",
    "M": "#...###.###.#.##...##...##...##...#", "N": "#...###..##.#.##..###...##...##...#",
    "O": ".###.#...##...##...##...##...#.###.", "P": "####.#...##...#####.#....#....#....",
    "R": "####.#...##...#####.#..#.#...##...#", "S": ".#####....#.....###.....#....#####.",
    "T": "#####..#....#....#....#....#....#..", "U": "#...##...##...##...##...##...#.###.",
    "V": "#...##...##...##...#.#.#..#.#...#..", "Y": "#...##...#.#.#...#....#....#....#..",
    "2": ".###.#...#....#..##..#...#....#####", "4": "...#...##..#.#.#..#.#####...#....#.",
    "6": ".###.#....#....####.#...##...#.###.", " ": "." * 35,
}


def png(path, w, h, pixels):
    rows = b"".join(b"\0" + bytes(c for p in pixels[y * w:(y + 1) * w] for c in p) for y in range(h))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) +
                chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))


def picture(w, h, lines, cell):
    back, edge, ink = (24, 28, 72, 255), (200, 40, 40, 255), (250, 230, 120, 255)
    px = [back] * (w * h)
    for x in range(w):
        for y in list(range(3)) + list(range(h - 3, h)):
            px[y * w + x] = edge
    tall = len(lines) * 8 * cell - cell
    for n, text in enumerate(lines):
        x0 = (w - len(text) * 6 * cell + cell) // 2
        y0 = (h - tall) // 2 + n * 8 * cell
        for i, ch in enumerate(text.upper()):
            bits = FONT.get(ch, FONT[" "])
            for r in range(7):
                for c in range(5):
                    if bits[r * 5 + c] == "#":
                        for dy in range(cell):
                            for dx in range(cell):
                                x, y = x0 + i * 6 * cell + c * cell + dx, y0 + r * cell + dy
                                if 0 <= x < w and 0 <= y < h:
                                    px[y * w + x] = ink
    return px


def main():
    out, title = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    png(os.path.join(out, "icon.png"), 48, 48, picture(48, 48, ["CFJ"], 2))
    words = title.split()
    lines = [" ".join(words[:len(words) // 2]), " ".join(words[len(words) // 2:])] if len(words) > 2 else [title]
    png(os.path.join(out, "banner.png"), 256, 128, picture(256, 128, lines, 3))
    rate, n = 22050, 11025
    with open(os.path.join(out, "banner.wav"), "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", 36 + n * 2) + b"WAVEfmt " +
                struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16) + b"data" + struct.pack("<I", n * 2) +
                b"\0\0" * n)


if __name__ == "__main__":
    main()
