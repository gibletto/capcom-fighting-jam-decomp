#!/usr/bin/env python3
"""memhash_cmp.py PLAIN TEST: two runs' CFJ_MEMHASH files (host_test.c) compared on the frames both logged, a part
at a time: the summed state (S), the undo log's zones (Z), the picture (P), the GS's registers (R), VU1's data (V)
and the GS's memory, by 64 KB block. Prints each part's frames that differ, the first of them; exit status 1 when
any does (or no frame is in both)."""
import sys

NAMES = ["state", "zones", "picture", "GS registers", "VU1 data"]


def load(path):
    frames = {}
    with open(path) as f:
        for line in f:
            words = line.split()
            if words:
                frames[int(words[0])] = words[1:]
    return frames


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    a, b = load(sys.argv[1]), load(sys.argv[2])
    both = sorted(set(a) & set(b))
    if not both:
        print("no frame in both")
        return 1
    bad = {}
    for v in both:
        for i, (x, y) in enumerate(zip(a[v], b[v])):
            if x != y:
                bad.setdefault(i, []).append(v)
    print("%d frames in both (vsync %d to %d), %d differ" %
          (len(both), both[0], both[-1], len(set(v for vs in bad.values() for v in vs))))
    blocks = [i for i in bad if i >= len(NAMES)]
    for i in sorted(bad):
        if i < len(NAMES):
            print("  %s: %d frames, from vsync %d" % (NAMES[i], len(bad[i]), bad[i][0]))
    if blocks:
        first = min(bad[i][0] for i in blocks)
        print("  GS memory: blocks %s, from vsync %d" % (",".join(str(i - len(NAMES)) for i in sorted(blocks)), first))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
