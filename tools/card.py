"""Write the built FJMLOAD into the security cart's image: python tools/card.py [FJMLOAD]

The cart is a PS2 memory card. MAME's set has its 512-byte pages (jam1vera.ic002) and each page's 16 spare bytes
(jam1vera_spr.ic002), whose first 12 are an error-correcting code over the page's four 128-byte quarters. This
writes the program (build/FJMLOAD by default) over the clusters the user's card gives FJMLOAD, recomputes the
code of every page it changes, and writes jam1vera.ic002 and jam1vera_spr.ic002 beside it for MAME.
"""
import hashlib
import os
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ps2mc import Card  # noqa: E402
from project import OUT, ROOT  # noqa: E402
from setup import rom_zip  # noqa: E402

SHA1 = {
    "jam1vera.ic002": "165195a773bac717b5701647bca4073d86906f4e",
    "jam1vera_spr.ic002": "60146cddc3474cd4c5b51d13cf116dce1664a759",
}
PAGE, SPARE = 512, 16


def parity(b):
    b ^= b >> 4
    b ^= b >> 2
    b ^= b >> 1
    return b & 1


# a byte's column parities: bits 0-2 over its even bits, pairs and low nibble, bits 4-6 over the complements
COLUMN = [sum(parity(b & m) << k for k, m in enumerate((0x55, 0x33, 0x0F, 0x00, 0xAA, 0xCC, 0xF0)))
          for b in range(256)]


def ecc(quarter):
    """the 3 code bytes of 128 bytes: column parity, then the line parity of the byte indices and of their
    complements, each of the odd-parity bytes"""
    col, lines0, lines1 = 0x77, 0x7F, 0x7F
    for i, b in enumerate(quarter):
        col ^= COLUMN[b]
        if parity(b):
            lines0 ^= ~i & 0x7F
            lines1 ^= i
    return bytes((col, lines0, lines1))


def main():
    built = Path(sys.argv[1] if len(sys.argv) > 1 else OUT / "FJMLOAD").resolve()
    program = built.read_bytes()
    z = zipfile.ZipFile(rom_zip())
    pages, spare = bytearray(z.read("jam1vera.ic002")), bytearray(z.read("jam1vera_spr.ic002"))
    card = Card(bytes(pages))
    files = {p: (length, cl) for kind, p, length, cl in card.walk() if kind == "file"}
    length, first = files["/FJMLOAD"]
    if len(program) != length:
        raise SystemExit("card: FJMLOAD is %d bytes, the card's %d: it only writes a program of the same size"
                         % (len(program), length))
    for k, n in enumerate(card.chain(first)):
        part = program[k * card.csize:(k + 1) * card.csize]
        if not part:
            break
        at = (n + card.alloc_off) * card.csize
        for o in range(0, len(part), PAGE):
            new = part[o:o + PAGE]
            old = pages[at + o:at + o + len(new)]
            if new == old:
                continue  # an unchanged page keeps its spare bytes as they are (blank pages have no code)
            pages[at + o:at + o + len(new)] = new
            p = (at + o) // PAGE
            page = pages[p * PAGE:(p + 1) * PAGE]
            spare[p * SPARE:p * SPARE + 12] = b"".join(ecc(page[q:q + 128]) for q in range(0, PAGE, 128))
    ok = True
    for name, data in (("jam1vera.ic002", pages), ("jam1vera_spr.ic002", spare)):
        out = built.parent / name
        out.write_bytes(data)
        h = hashlib.sha1(data).hexdigest()
        ok &= h == SHA1[name]
        state = "OK" if h == SHA1[name] else "(expected %s)" % SHA1[name]
        print("%s: %d bytes, sha1 %s %s" % (Path(os.path.relpath(out, ROOT)).as_posix(), len(data), h, state))
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
