"""List and extract files from a raw PS2 memory card image (no ECC), e.g. a System 246 security cart dump.

python -I tools/ps2mc.py IMAGE [OUTDIR]
"""
import os
import struct
import sys


class Card:
    def __init__(self, data):
        self.d = data
        assert data.startswith(b"Sony PS2 Memory Card Format")
        (self.page_len, self.ppc, self.ppb, _, self.clusters, self.alloc_off, self.alloc_end,
         self.root) = struct.unpack_from("<HHHHIIII", data, 0x28)
        self.ifc = struct.unpack_from("<32I", data, 0x50)
        self.csize = self.page_len * self.ppc
        self.epc = self.csize // 4  # FAT entries per cluster

    def cluster(self, n):
        o = n * self.csize
        return self.d[o:o + self.csize]

    def fat(self, n):
        ind = n // self.epc // self.epc
        fat_cluster = struct.unpack_from("<I", self.cluster(self.ifc[ind]), 4 * ((n // self.epc) % self.epc))[0]
        return struct.unpack_from("<I", self.cluster(fat_cluster), 4 * (n % self.epc))[0]

    def chain(self, first):
        n = first
        seen = 0
        while True:
            yield n
            e = self.fat(n)
            if e == 0xFFFFFFFF or not e & 0x80000000:
                return
            n = e & 0x7FFFFFFF
            seen += 1
            if seen > self.clusters:
                raise ValueError("FAT loop")

    def read(self, first, length):
        out = bytearray()
        for n in self.chain(first):
            out += self.cluster(n + self.alloc_off)
            if len(out) >= length:
                break
        return bytes(out[:length])

    def entries(self, first, count):
        raw = self.read(first, count * 512)
        for i in range(count):
            e = raw[i * 512:(i + 1) * 512]
            mode, length = struct.unpack_from("<HxxI", e, 0)
            cl, = struct.unpack_from("<I", e, 0x10)
            name = e[0x40:0x60].split(b"\0")[0].decode("latin-1")
            yield mode, length, cl, name

    def walk(self, first=None, count=None, path=""):
        if first is None:
            first = self.root
            mode, count, cl, name = next(self.entries(first, 1))
        for mode, length, cl, name in self.entries(first, count):
            if not mode & 0x8000 or name in (".", ".."):
                continue
            p = path + "/" + name
            if mode & 0x20:
                yield ("dir", p, length, cl)
                yield from self.walk(cl, length, p)
            else:
                yield ("file", p, length, cl)


def main():
    c = Card(open(sys.argv[1], "rb").read())
    out = sys.argv[2] if len(sys.argv) > 2 else None
    print("page %d, cluster %d bytes, %d clusters, alloc @%d, root %d" % (c.page_len, c.csize, c.clusters, c.alloc_off, c.root))
    for kind, p, length, cl in c.walk():
        print("%-4s %9d %s" % (kind, length, p))
        if out and kind == "file":
            dst = os.path.join(out, p.lstrip("/"))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            open(dst, "wb").write(c.read(cl, length))


if __name__ == "__main__":
    main()
