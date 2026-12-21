#!/usr/bin/env python3
"""state_diff.py A B [--all] [--exe A.exe B.exe [--mask FILE]]: two hosts' summed states (--state-dump's PREFIX.bin
and .txt) compared a region at a time, a 32-bit word at a time. Two words that differ, each in its host's image, are
pointers: two pointers into the same summed region compare by their offset there (the game memory's layout is the same
on every host); two into anything else only as pointers (their places differ between links). Prints each region's
words that differ, the first of them, and the pointers that couldn't be compared. Regions of different sizes (the
game's data and bss differ between linkers) are compared only up to the shorter, and said so.

With --exe, the two programs' symbols (nm's) place the game's data and bss: each word is compared with the one at the
same symbol and offset in the other, and pointers into them by symbol and offset, so that two programs whose modules
differ (the exact and native renderers, NATIVE.md) compare. Symbols only one has are counted, not compared. --mask
FILE: what isn't compared, a line each (# starts a comment): what only the renderer reads, as its packets. A line is
a symbol (NAME), a field of one (NAME+0xOFF:LEN, LEN bytes, 4 if left out), a block of the game's memory manager
(block NAME+0xOFF: the block whose handle is the word there, as mflRetrieve finds it, each program's own), or a
field of what a pointer points to in the game's memory (via NAME+0xOFF FIELD:LEN)."""
import os
import struct
import subprocess
import sys


def load(prefix):
    regions = []
    with open(prefix + '.txt') as f:
        for line in f:
            w = line.split()
            if w[0] == 'image':
                image = (int(w[1], 16), int(w[2], 16))
            elif w[0] == 'region':
                regions.append((' '.join(w[3:]), int(w[1], 16), int(w[2])))
    data = open(prefix + '.bin', 'rb').read()
    out, at = [], 0
    for name, addr, size in regions:
        out.append((name, addr, size, data[at:at + size]))
        at += size
    return image, out


def where(v, image, regions):
    """('region', i, offset) for a pointer into summed region i, ('image',) for another place in the image, None for
    a plain value. A pointer may carry the EE's segment or a DMA queue's type in its top four bits (FL_QUEUE_ADRS):
    those are kept with the offset, but for bit 31, a DMA tag's scratchpad flag, which flps2dma.c sets by a test of
    the host's address bits (FL_SPR_ADRS), so by where each program's link put the memory (the host's DMA ignores
    it)"""
    top = v >> 28
    if not image[0] <= v < image[1]:
        v &= 0x0FFFFFFF
        if top == 0 or not image[0] <= v < image[1]:
            return None
    for i, (name, addr, size, _) in enumerate(regions):
        if addr <= v < addr + size:
            return ('region', i, v - addr, top & 7)
    return ('image',)


def symbols(exe):
    """the data and bss symbols, sorted: [(address, (name, nth of that name))]"""
    nm = os.environ.get('NM', 'nm')
    out = subprocess.run([nm, '-n', exe], capture_output=True, text=True, check=True).stdout
    syms, seen = [], {}
    for line in out.splitlines():
        w = line.split()
        if len(w) != 3 or w[1] not in 'dDbB' or w[2].startswith('.'):
            continue
        name = w[2].lstrip('_')
        k = seen.get(name, 0)
        seen[name] = k + 1
        syms.append((int(w[0], 16), (name, k)))
    return syms


class Places:
    """a program's symbols in its summed data and bss regions"""

    def __init__(self, syms, regions):
        import bisect
        self.bisect = bisect
        self.data = [(a, k) for a, k in syms
                     if any(n.startswith('game ') and n != 'game memory' and r <= a < r + z for n, r, z, _ in regions)]
        self.addrs = [a for a, _ in self.data]
        self.by_key = {k: a for a, k in self.data}
        self.regions = regions

    def key(self, addr):
        """(symbol key, offset) for an address in the data or bss, or None"""
        i = self.bisect.bisect_right(self.addrs, addr) - 1
        if i < 0:
            return None
        a, k = self.data[i]
        end = self.addrs[i + 1] if i + 1 < len(self.addrs) else None
        for n, r, z, _ in self.regions:
            if n.startswith('game ') and n != 'game memory' and r <= addr < r + z:
                if end is None or end > r + z:
                    end = r + z
                return (k, addr - a) if addr < end else None
        return None

    def word(self, addr):
        for _, r, z, d in self.regions:
            if r <= addr and addr + 4 <= r + z:
                return struct.unpack_from('<I', d, addr - r)[0]
        return None


class Mask:
    """--mask FILE's lines: symbols, fields, memory manager blocks, parts of the state's other regions and words of
    game memory B writes where A has 0 (word VALUE/BITS: B's word with BITS of it VALUE)"""

    def __init__(self, path=None):
        self.names, self.fields, self.blocks, self.vias, self.regions, self.words = set(), [], [], [], [], []
        if path is None:
            return
        for line in open(path):
            line = line.split('#')[0].strip()
            if not line:
                continue
            if line.startswith('word '):
                value, _, bits = line[5:].strip().partition('/')
                self.words.append((int(value, 0), int(bits or '0xFFFFFFFF', 0)))
            elif line.startswith('region '):
                name, _, rest = line[7:].strip().rpartition('+')
                off, _, size = rest.partition(':')
                self.regions.append((name, int(off, 0), int(size or '4', 0)))
            elif line.startswith('block '):
                name, _, off = line[6:].strip().partition('+')
                self.blocks.append((name, int(off or '0', 0)))
            elif line.startswith('via '):
                where, field = line[4:].split()
                name, _, off = where.partition('+')
                at, _, size = field.partition(':')
                self.vias.append((name, int(off or '0', 0), int(at, 0), int(size or '4', 0)))
            elif '+' in line:
                name, _, rest = line.partition('+')
                off, _, size = rest.partition(':')
                self.fields.append((name, int(off, 0), int(size or '4', 0)))
            else:
                self.names.add(line)

    def field(self, name, off):
        return any(n == name and o <= off < o + z for n, o, z in self.fields)

    def memory(self, places, regions):
        """the blocks' and pointed-to fields' offsets in the game memory region, (start, end), as one program has
        them"""
        gm = [(r, z) for n, r, z, _ in regions if n == 'game memory']
        mgr = places.by_key.get(('sysmemmgr', 0))
        if not gm or mgr is None:
            return []
        table, out = places.word(mgr + 8), []
        for name, off, at, size in self.vias:
            sym = places.by_key.get((name, 0))
            ptr = places.word(sym + off) if sym is not None else None
            if ptr is not None and gm[0][0] <= ptr + at < gm[0][0] + gm[0][1]:
                out.append((ptr + at - gm[0][0], ptr + at - gm[0][0] + size))
        for name, off in self.blocks:
            at = places.by_key.get((name, 0))
            handle = places.word(at + off) if at is not None else None
            if not handle or table is None:
                continue
            ptr, size = places.word(table + (handle - 1) * 16), places.word(table + (handle - 1) * 16 + 4)
            if ptr is not None and size and gm[0][0] <= ptr < gm[0][0] + gm[0][1]:
                out.append((ptr - gm[0][0], ptr - gm[0][0] + size))
        return out


def by_symbol(ia, ra, ib, rb, pa, pb, mask, show_all):
    """the game's data and bss compared symbol by symbol"""
    masked = mask.names
    def place(v, image, regions, places):
        if not image[0] <= v < image[1]:
            return None
        k = places.key(v)
        if k is not None:
            return ('sym',) + k
        return where(v, image, regions)

    only_a = [k for _, k in pa.data if k not in pb.by_key and k[0] not in masked]
    only_b = [k for _, k in pb.data if k not in pa.by_key and k[0] not in masked]
    for name, addr, size, data in ra:
        if not name.startswith('game ') or name == 'game memory':
            continue
        differ, pointers, shown, skipped = 0, 0, 0, 0
        for off in range(0, size - 3, 4):
            a = addr + off
            ka = pa.key(a)
            if ka is None or ka[0][0] in masked or ka[0] not in pb.by_key or mask.field(ka[0][0], ka[1]):
                skipped += 1
                continue
            x = struct.unpack_from('<I', data, off)[0]
            y = pb.word(pb.by_key[ka[0]] + ka[1])
            if y is None or x == y:
                continue
            px, py = place(x, ia, ra, pa), place(y, ib, rb, pb)
            if px is None and py is None:
                same = False
            elif px is not None and py is not None:
                if px[0] in ('sym', 'region') and px[0] == py[0]:
                    same = px[1:] == py[1:]
                else:
                    pointers += 1
                    same = px[0] == py[0]
            else:
                same = False
            if not same:
                differ += 1
                if shown < (1000 if show_all else 8):
                    shown += 1
                    print('  %s %s+0x%X: %08X %08X %s %s' % (name, ka[0][0], ka[1], x, y, px, py))
        print('%s: %d words differ, %d pointers outside the summed regions (by symbol; %d words masked or only in A)'
              % (name, differ, pointers, skipped))
    if only_a or only_b:
        print('symbols only in A: %d (%s), only in B: %d (%s)' % (len(only_a), ' '.join(k[0] for k in only_a[:8]),
                                                                   len(only_b), ' '.join(k[0] for k in only_b[:8])))


def main():
    args = sys.argv[1:]
    show_all = '--all' in args
    exes, mask = None, Mask()
    if '--exe' in args:
        k = args.index('--exe')
        exes = args[k + 1:k + 3]
        del args[k:k + 3]
    if '--mask' in args:
        k = args.index('--mask')
        mask = Mask(args[k + 1])
        del args[k:k + 2]
    a_pre, b_pre = [x for x in args if x != '--all'][:2]
    ia, ra = load(a_pre)
    ib, rb = load(b_pre)
    blocks = []
    if exes:
        pa, pb = Places(symbols(exes[0]), ra), Places(symbols(exes[1]), rb)
        by_symbol(ia, ra, ib, rb, pa, pb, mask, show_all)
        blocks = mask.memory(pa, ra) + mask.memory(pb, rb)
    for k, ((name, _, sa, da), (_, _, sb, db)) in enumerate(zip(ra, rb)):
        if exes and name.startswith('game ') and name != 'game memory':
            continue
        n = min(sa, sb) // 4
        wa = struct.unpack('<%dI' % n, da[:n * 4])
        wb = struct.unpack('<%dI' % n, db[:n * 4])
        differ, pointers, shown, skipped = 0, 0, 0, 0
        for i in range(n):
            x, y = wa[i], wb[i]
            if x == y:
                continue
            if (name == 'game memory' and any(lo <= i * 4 < hi for lo, hi in blocks)) or \
                    (name == 'game memory' and x == 0 and any(y & b == v for v, b in mask.words)) or \
                    any(n == name and o <= i * 4 < o + z for n, o, z in mask.regions):
                skipped += 1
                continue
            px, py = where(x, ia, ra), where(y, ib, rb)
            if px is None and py is None:
                same = False
            elif px is not None and py is not None:
                if px[0] == 'region' and py[0] == 'region':
                    same = px[1:] == py[1:]
                else:
                    pointers += 1
                    same = px[0] == py[0]
            else:
                same = False
            if not same:
                differ += 1
                if shown < (1000 if show_all else 8):
                    shown += 1
                    print('  %s +0x%06X: %08X %08X %s %s' % (name, i * 4, x, y, px, py))
        note = '' if sa == sb else ' (sizes %d and %d)' % (sa, sb)
        if skipped:
            note += ' (%d differing words masked)' % skipped
        print('%s: %d words differ, %d pointers outside the summed regions%s' % (name, differ, pointers, note))


if __name__ == '__main__':
    main()
