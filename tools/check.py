"""Check the built program: python tools/check.py build/FJMLOAD [--target ps2us]

Prints OK when its SHA-1 is the original's (tools/project.py's), else DIFFERENT and, where the original is in
build/orig/ (tools/setup.py's copy), where the program first differs (with the symbol it falls in) and how much
differs.
"""
import bisect
import hashlib
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from project import TARGET  # noqa: E402


def symbols(built):
    """(address, name), sorted: config/symbols.txt's, or where there is none (the build from source) the link map's"""
    out = []
    files = [TARGET.config / f for f in ("symbols.txt", "symbols_manual.txt") if (TARGET.config / f).exists()]
    for f in files:
        for line in open(f, encoding="utf-8"):
            m = re.match(r"(\w+) = 0x(\w+);", line)
            if m:
                out.append((int(m[2], 16), m[1]))
    if not files:
        for line in open(Path(built).parent / (TARGET.program + ".map"), encoding="latin-1"):
            m = re.match(r"\s+([0-9A-F]{8}) [0-9A-F]{8} \.\w+\s+([\w.$@]+)\t", line)
            if m and not m[2].startswith("."):
                out.append((int(m[1], 16), m[2]))
    out.sort()
    return out


def main():
    a = Path(sys.argv[1]).read_bytes()
    h = hashlib.sha1(a).hexdigest()
    if h == TARGET.sha1:
        print("OK: %s matches (sha1 %s)" % (sys.argv[1], h))
        return
    print("DIFFERENT: sha1 %s, %s's is %s" % (h, TARGET.program, TARGET.sha1))
    if not TARGET.orig.exists():
        sys.exit(1)
    b = TARGET.orig.read_bytes()
    syms = symbols(sys.argv[1])
    keys = [s[0] for s in syms]
    diff = [i for i in range(min(len(a), len(b))) if a[i] != b[i]]
    print("  sizes %#x vs %#x, %d differing bytes in the common part" % (len(a), len(b), len(diff)))
    shown = set()
    for i in diff:
        if i < 0x80:
            print("  ELF header at %#x" % i)
            continue
        va = 0x100000 + i - 0x80
        k = bisect.bisect_right(keys, va) - 1
        name = "%s+%#x" % (syms[k][1], va - syms[k][0]) if k >= 0 else "?"
        if syms[k][1] in shown:
            continue
        shown.add(syms[k][1])
        print("  %08x %s" % (va, name))
        if len(shown) >= 15:
            break
    sys.exit(1)


if __name__ == "__main__":
    main()
