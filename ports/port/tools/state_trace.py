#!/usr/bin/env python3
"""state_trace.py EXE DIR [DIR...]: what one or more memory traces (port/state/state_trace.c, a CFJ_STATE_TRACE build's
CFJ_STATE_TRACE=DIR) say the game carries from frame to frame, name by name. EXE is the traced program (its names, by
nm: NM, default mingw32's). More than one DIR are merged: a byte is state when it is in any of them.

A byte is live when some counted frame read it before writing it; state when it is live to the logic and changed (or
was written) in a counted frame. The drawing's own carried bytes (live to the drawing or the vertical blank's
callback, never to the logic) are listed apart, and so are the bytes the logic reads that the drawing (or a writer
the calls can't see) wrote last: the draw path's writes into the game's state, by writer and reader.

Prints a summary, and writes into the first DIR:
  state.tsv     each name's bytes: live to the logic, state, the drawing's own, fed by another part, and its writers
  ranges.txt    the state's byte ranges, and the drawing's own (gaps of GAP bytes, 16, filled): which, kind, offset
                in it, length, name, and how many of its bytes are pointers (host addresses: summed, they'd differ
                between hosts)
  feeds.tsv     the logic reading what another part wrote last: writer's routine, part, reader's routine, count,
                first and last frame, first byte's name
  drawn.tsv     the drawing's writes into the game's data, bss and memory: writer's routine, part, kind, name,
                bytes written over the counted frames, first and last frame, and the name's state and fed bytes
  frames.txt    the counted frames' pages by kind: written by each part, changed, bytes changed (mean, most)

state_trace.py table OUT [--host FILE] --ps2 EXE DIR... --arcade EXE DIR...: the checksum's table
(port/state/state_sum_table.c) from fight traces of a PS2 program and the arcade's: each program's state bytes less
pointer words, by name and offset (gaps of GAP bytes filled within a name where no word in them held a host address),
and offsets in the game's memory. File statics and the port's bytes are left out (no table can name them); the file's
comments list them. FILE (port/state/state_sum_host.txt) lists more words to leave out: "ps2|arcade NAME OFFSET" (NAME
0: the game's memory), those two hosts' runs found different.

state_trace.py hostwords [--before V] TABLE ps2|arcade A.bin B.bin [A.bin B.bin...]: the words of the table's list
that differ between two hosts' runs of one route, or the two sides of a session (CFJ_SUM_PARTS=N,FILE,
port/game/host_test.c), compared blank by blank (those before V: a session's desync ends it on guesses), as FILE's
lines, on stdout.

state_trace.py cut TABLE FILE: FILE's words taken out of the table's lists where they stand (words found since the
table was made from its traces).

state_trace.py typewords TABLE FILE PS2_ELF ARCADE_ELF: the words of the table's lists whose C type is a pointer (or a
union with one), from the programs' DWARF (Linux builds with -g: pyelftools), and every word at the same offset in an
element of an array as a word FILE lists, in either program (the game keeps addresses in plain integers, and casts
its works to other types: one element seen holding one says the place does), as FILE's lines, on stdout.
"""
import bisect
import os
import re
import subprocess
import sys
from collections import defaultdict

import numpy as np

W_NOW, LIVE_L, LIVE_D, LIVE_V, LIVE_H, CHANGED, READ_L, UNSEEN = 1, 2, 4, 8, 16, 32, 64, 128
WR_L, WR_D, WR_V, WR_H, FED = 1, 2, 4, 8, 128
PARTS = ["logic", "draw", "vsync", "host", "unseen"]
KINDS = ["game_data", "game_bss", "game_memory"]
NM = os.environ.get("NM", "C:/msys64/mingw32/bin/nm.exe")
GAP = int(os.environ.get("GAP", "16"))
IMAGE_LO = 0x400000  # the traced program's image: Windows' default base (the programs link without a moving one)


def symbols(exe):
    """the program's names by address: data and bss ones, and code ones"""
    out = subprocess.run([NM, "-n", exe], capture_output=True, text=True, check=True).stdout
    data, code = [], []
    for line in out.splitlines():
        w = line.split()
        if len(w) != 3:
            continue
        a, t, name = int(w[0], 16), w[1], w[2]
        if name.startswith("."):
            continue
        if name.startswith("_"):
            name = name[1:]
        if t in "DdBbRr":
            data.append((a, name))
        elif t in "Tt":
            code.append((a, name))
    return data, code


class Names:
    def __init__(self, pairs):
        pairs.sort()
        self.at = [a for a, _ in pairs]
        self.name = [n for _, n in pairs]

    def find(self, a):
        i = bisect.bisect_right(self.at, a) - 1
        if i < 0:
            return "?", 0
        return self.name[i], a - self.at[i]


def read_trace(d):
    t = {"regions": [], "kinds": {}, "allocs": [], "feeds": [], "drawn": []}
    with open(os.path.join(d, "trace.txt")) as f:
        for line in f:
            w = line.split()
            if not w:
                continue
            if w[0] == "frames":
                t["frames"], t["counted"] = int(w[1]), int(w[3])
                t["barriers"] = int(w[11]) if len(w) > 11 else 0
            elif w[0] == "at":
                t["at"] = int(w[2], 16)
            elif w[0] == "kind":
                t["kinds"][w[1]] = (int(w[2], 16), int(w[3], 16))
            elif w[0] == "region":
                t["regions"].append((int(w[1]), int(w[2], 16), int(w[3]), w[4]))
            elif w[0] == "alloc":
                t["allocs"].append((int(w[1], 16), int(w[2]), int(w[3], 16), int(w[4])))
            elif w[0] == "drawn":
                t["drawn"].append((int(w[1], 16), w[2], int(w[3], 16), int(w[4]), int(w[5]), int(w[6])))
            elif w[0] == "feed":
                t["feeds"].append((int(w[1], 16), int(w[2], 16), w[3], int(w[4]), int(w[5]), int(w[6]),
                                   int(w[7], 16)))
    return t


def runs(idx):
    """the byte ranges (start, end) of sorted indices, gaps of GAP or less filled"""
    breaks = np.nonzero(np.diff(idx) > GAP + 1)[0]
    s = 0
    for b in list(breaks) + [len(idx) - 1]:
        yield int(idx[s]), int(idx[b]) + 1
        s = b + 1


def load(dirs):
    """the traces, and each region's flags merged over them (or'd; the last writer's routine from the first trace
    that has one; state and the drawing's own as in any one trace)"""
    traces = [read_trace(d) for d in dirs]
    t0 = traces[0]
    for d, t in zip(dirs, traces):
        if t["regions"] != t0["regions"] or t["kinds"] != t0["kinds"]:
            sys.exit("%s: another program's layout than %s's (traces merge only from one program)" % (d, dirs[0]))
    regs = []
    for i, lo, n, name in t0["regions"]:
        f1 = np.zeros(n, np.uint8)
        f2 = np.zeros(n, np.uint8)
        pc = np.zeros(n, np.uint32)
        ptr = np.zeros(n, np.uint8)
        st = np.zeros(n, bool)
        dr = np.zeros(n, bool)
        for d in dirs:
            pp = os.path.join(d, "ptrs_%d.bin" % i)
            if os.path.exists(pp):
                ptr |= np.repeat(np.fromfile(pp, np.uint8), 4)[:n]
            g1 = np.fromfile(os.path.join(d, "flags_%d.bin" % i), np.uint8)
            g2 = np.fromfile(os.path.join(d, "flags2_%d.bin" % i), np.uint8)
            # state in any one trace (live and changed in the same one)
            moved = ((g1 & CHANGED) != 0) | ((g2 & 0x0F) != 0)
            st |= ((g1 & LIVE_L) != 0) & moved
            dr |= ((g1 & (LIVE_D | LIVE_V)) != 0) & moved
            f1 |= g1
            f2 |= g2
            p = np.fromfile(os.path.join(d, "pcs_%d.bin" % i), np.uint32)
            pc = np.where(pc == 0, p, pc)
            # a word holding a host address at the end (one set once, never changed while counted) is a pointer too
            vp = os.path.join(d, "values_%d.bin" % i)
            if os.path.exists(vp):
                v = np.fromfile(vp, np.uint32)
                kinds = t0["kinds"]
                hi = t0["regions"][-1][1] + t0["regions"][-1][2]
                like = ((v >= IMAGE_LO) & (v < hi)) | ((v >= kinds["game_memory"][0]) & (v < kinds["game_memory"][1]))
                ptr |= np.repeat(like.astype(np.uint8), 4)[:n]
        regs.append((lo, n, name, f1, f2, pc, ptr, st, dr & ~st))
    return traces, regs


def program_parts(exe, dirs, host=()):
    """a program's summed parts from its traces: (name, offset, length) in the game's data and bss, ("", offset,
    length) in its memory; and the names left out (file statics, which no table can name, and the port's). host:
    (name, offset) words left out too (name "": the game's memory)"""
    traces, regs = load(dirs)
    kinds = traces[0]["kinds"]
    out = subprocess.run([NM, "-n", exe], capture_output=True, text=True, check=True).stdout
    syms, local = [], set()
    for line in out.splitlines():
        w = line.split()
        if len(w) == 3 and w[1] in "DdBb" and not w[2].startswith("."):
            name = w[2][1:] if w[2].startswith("_") else w[2]
            syms.append((int(w[0], 16), name))
            if w[1] in "db":
                local.add(name)
    names = Names(syms)
    runs_found, left = [], defaultdict(int)
    gm_lo, gm_hi = kinds["game_memory"]
    where = {name: a for a, name in syms}
    host_at = [(gm_lo if name == "" else where[name]) + off for name, off in host if name == "" or name in where]
    for lo, n, rname, f1, f2, pc, ptr, state, own_draw in regs:
        ptr = ptr.copy()
        for a in host_at:
            if lo <= a < lo + n:
                ptr[a - lo:a - lo + 4] = 1
        mask = state & (ptr == 0)
        idx = np.nonzero(mask)[0]
        if len(idx) == 0:
            continue
        addrs = idx + lo
        # no run across a name's start
        bounds = np.array(names.at, np.int64)
        which = np.searchsorted(bounds, addrs, side="right") - 1
        brk = np.nonzero((np.diff(idx) != 1) | (np.diff(which) != 0))[0]
        s0 = 0
        for b in list(brk) + [len(idx) - 1]:
            a0, a1 = int(addrs[s0]), int(addrs[b]) + 1
            s0 = b + 1
            if gm_lo <= a0 < gm_hi:
                runs_found.append(("", gm_lo, a0, a1, ptr, lo))
                continue
            game = any(kinds[k][0] <= a0 < kinds[k][1] for k in ("game_data", "game_bss"))
            name, off = names.find(a0)
            if not game or name in local:
                left[("game " if game else "port ") + name] += a1 - a0
                continue
            runs_found.append((name, a0 - off, a0, a1, ptr, lo))
    # runs of one name GAP bytes or less apart joined, where no pointer lies between
    parts = []
    for name, base, a0, a1, ptr, lo in runs_found:
        if parts:
            pname, pbase, p0, p1, pptr, plo = parts[-1]
            if pname == name and pbase == base and a0 - p1 <= GAP and not ptr[p1 - lo:a0 - lo].any():
                parts[-1] = (name, base, p0, a1, ptr, lo)
                continue
        parts.append((name, base, a0, a1, ptr, lo))
    return [(name, a0 - base, a1 - a0) for name, base, a0, a1, ptr, lo in parts], left


def table(argv):
    """table OUT --ps2 EXE DIR... --arcade EXE DIR...: the summed parts as C (port/state/state_sum_table.c)"""
    groups, cur, host_file = {}, None, None
    args = list(argv[1:])
    while args:
        a = args.pop(0)
        if a == "--host" and args:
            host_file = args.pop(0)
        elif a in ("--ps2", "--arcade"):
            cur = groups.setdefault(a[2:], [])
        elif cur is not None:
            cur.append(a)
    host = defaultdict(set)
    if host_file:
        for line in open(host_file):
            w = line.split()
            if len(w) == 3 and not line.startswith("#"):
                host[w[0]].add(("" if w[1] == "0" else w[1], int(w[2], 16)))
    if not argv or set(groups) != {"ps2", "arcade"} or any(len(g) < 2 for g in groups.values()):
        sys.exit(table.__doc__)
    lines = ["/* state_sum_table.c  The bytes the state's checksum covers (state_sum.c): what the game carries from",
             "   one fight frame to the next, less words that hold host addresses (seen so in the traces, or listed",
             "   in state_sum_host.txt). Made by port/tools/state_trace.py table from traces of versus fights",
             "   (CFJ_STATE_TRACE builds): don't edit by hand */",
             "",
             '#include "state_sum.h"',
             ""]
    for prog, cond in (("ps2", "#ifdef TARGET_PS2"), ("arcade", "#else")):
        exe, dirs = groups[prog][0], groups[prog][1:]
        parts, left = program_parts(exe, dirs, host[prog])
        named = sorted({p[0] for p in parts if p[0]})
        total = sum(p[2] for p in parts)
        lines.append(cond)
        lines.append("/* %d parts, %d bytes; left out (file statics and the port's): %s */" % (
            len(parts), total, ", ".join("%s %d" % (k, v) for k, v in sorted(left.items())) or "none"))
        for i in range(0, len(named), 6):
            lines.append("extern char %s;" % ", ".join("%s[]" % n for n in named[i:i + 6]))
        lines.append("const STATE_SUM_PART state_sum_parts[] = {")
        for name, off, n in parts:
            lines.append("    { %s, 0x%x, %d }," % (name or "0", off, n))
        lines.append("};")
        lines.append("const unsigned state_sum_count = sizeof state_sum_parts / sizeof state_sum_parts[0];")
        print("%s: %d parts, %d bytes, %d names; left out %s" % (prog, len(parts), total, len(named), dict(left)))
    lines.append("#endif")
    with open(argv[0], "w", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


def table_parts(path, prog):
    """the table's list for prog (ps2 or arcade) in state_sum_table.c: (name, offset, length), name "0" the memory"""
    parts, on = [], False
    for line in open(path):
        if line.startswith("#ifdef TARGET_PS2") or line.startswith("#else"):
            on = (prog == "ps2") == line.startswith("#ifdef")
        elif line.startswith("#endif"):
            on = False
        elif on and line.startswith("    { "):
            w = line.strip().strip("{},").replace(",", " ").split()
            parts.append((w[0], int(w[1], 16), int(w[2])))
    return parts


def cut(argv):
    """cut TABLE FILE: FILE's words (its lines) left out of TABLE's lists, in place"""
    if len(argv) != 3:
        sys.exit(cut.__doc__)
    host = defaultdict(set)
    for line in open(argv[2]):
        w = line.split()
        if len(w) == 3 and not line.startswith("#"):
            host[w[0]].add((w[1], int(w[2], 16) & ~3))
    out, prog, count = [], None, {}
    for line in open(argv[1]):
        m = re.match(r"    \{ (\w+), 0x([0-9a-f]+), (\d+) \},$", line)
        if line.startswith("#ifdef TARGET_PS2"):
            prog = "ps2"
        elif line.startswith("#else"):
            prog = "arcade"
        if not m:
            out.append((prog, line))
            continue
        name, at, end = m[1], int(m[2], 16), int(m[2], 16) + int(m[3])
        c = count.setdefault(prog, [0, 0])
        while at < end:
            if (name, at & ~3) in host[prog]:
                at = (at & ~3) + 4
                continue
            to = at
            while to < end and (name, to & ~3) not in host[prog]:
                to = min(end, (to & ~3) + 4)
            out.append((prog, "    { %s, 0x%x, %d },\n" % (name, at, to - at)))
            c[0] += 1
            c[1] += to - at
            at = to
    with open(argv[1], "w", newline="\n") as f:
        for prog, line in out:
            if re.match(r"/\* \d+ parts, \d+ bytes", line):
                line = re.sub(r"\d+ parts, \d+ bytes", "%d parts, %d bytes" % tuple(count[prog]), line, count=1)
            f.write(line)
    print(", ".join("%s: %d parts, %d bytes" % (k, *v) for k, v in count.items()))


def hostwords(argv):
    """hostwords [--before V] TABLE ps2|arcade A.bin B.bin [A.bin B.bin...]: the listed words two runs differ in"""
    before = 1 << 32
    if len(argv) > 2 and argv[0] == "--before":
        before, argv = int(argv[1]), argv[2:]
    if len(argv) < 4 or len(argv) % 2 or argv[1] not in ("ps2", "arcade"):
        sys.exit(hostwords.__doc__)
    parts = table_parts(argv[0], argv[1])
    total = sum(p[2] for p in parts)
    starts = np.cumsum([0] + [p[2] for p in parts])
    differ = np.zeros(total, bool)
    def records(path):
        """a file's records, the last of each blank (a session's frame run again writes its own after)"""
        r = np.fromfile(path, np.uint8)
        r = r[:len(r) // (total + 4) * (total + 4)].reshape(-1, total + 4)
        v = r[:, :4].copy().view("<u4")[:, 0]
        last = {int(x): i for i, x in enumerate(v)}
        return last, r

    for a, b in zip(argv[2::2], argv[3::2]):
        la, ra = records(a)
        lb, rb = records(b)
        both = sorted(v for v in set(la) & set(lb) if v < before)
        ia = np.array([la[v] for v in both], np.int64)
        ib = np.array([lb[v] for v in both], np.int64)
        d = np.zeros(total, bool)
        for k in range(0, len(both), 256):
            d |= (ra[ia[k:k + 256], 4:] != rb[ib[k:k + 256], 4:]).any(axis=0)
        print("# %s %s: %d blanks, %d bytes differ" % (a, b, len(both), int(d.sum())), file=sys.stderr)
        differ |= d
    words = set()
    for i in np.nonzero(differ)[0]:
        p = int(np.searchsorted(starts, i, side="right")) - 1
        name, off, n = parts[p]
        words.add((name, (off + int(i - starts[p])) & ~3))
    for name, off in sorted(words):
        print("%s %s %x" % (argv[1], name, off))


def typewords(argv):
    """typewords TABLE FILE PS2_ELF ARCADE_ELF: the listed words a pointer type holds, and those at a place FILE's
    words are at (in either program), by the programs' DWARF"""
    from elftools.elf.elffile import ELFFile

    if len(argv) != 4:
        sys.exit(typewords.__doc__)
    seen = defaultdict(set)
    for line in open(argv[1]):
        w = line.split()
        if len(w) == 3 and not line.startswith("#"):
            seen[(w[0], w[1])].add(int(w[2], 16))

    def program(prog, path):
        listed = defaultdict(list)
        for name, off, n in table_parts(argv[0], prog):
            if name != "0":
                listed[name].append((off, off + n))
        dwarf = ELFFile(open(path, "rb")).get_dwarf_info()

        def strip(die):
            while die.tag in ("DW_TAG_typedef", "DW_TAG_const_type", "DW_TAG_volatile_type", "DW_TAG_restrict_type"):
                if "DW_AT_type" not in die.attributes:
                    return None
                die = die.get_DIE_from_attribute("DW_AT_type")
            return die

        def size(die):
            die = strip(die)
            if die is None:
                return 0
            if die.tag == "DW_TAG_array_type":
                n = 1
                for sub in die.iter_children():
                    if sub.tag == "DW_TAG_subrange_type":
                        if "DW_AT_count" in sub.attributes:
                            n *= sub.attributes["DW_AT_count"].value
                        elif "DW_AT_upper_bound" in sub.attributes:
                            n *= sub.attributes["DW_AT_upper_bound"].value + 1
                        else:
                            n = 0
                return n * size(die.get_DIE_from_attribute("DW_AT_type"))
            return die.attributes["DW_AT_byte_size"].value if "DW_AT_byte_size" in die.attributes else 0

        def fields(die, at, path, out, depth=0):
            """each word's place in the type, array indices left out: {offset: path}"""
            die = strip(die)
            if die is None or depth > 40:
                return
            if die.tag in ("DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_class_type"):
                for m in die.iter_children():
                    if m.tag != "DW_TAG_member" or "DW_AT_type" not in m.attributes:
                        continue
                    loc = m.attributes.get("DW_AT_data_member_location")
                    off = 0 if loc is None else loc.value if isinstance(loc.value, int) else loc.value[-1]
                    nm = m.attributes["DW_AT_name"].value.decode() if "DW_AT_name" in m.attributes else "?"
                    fields(m.get_DIE_from_attribute("DW_AT_type"), at + off, path + "." + nm, out, depth + 1)
            elif die.tag == "DW_TAG_array_type":
                el = die.get_DIE_from_attribute("DW_AT_type")
                es = size(el)
                if es:
                    for k in range(size(die) // es):
                        for o in range(0, es, 4):
                            out.setdefault(at + k * es + o, "%s[]@%x" % (path, o))
            else:
                for o in range(at & ~3, at + max(size(die), 1), 4):
                    out.setdefault(o, path)

        def pointers(die, at, out, depth=0):
            die = strip(die)
            if die is None or depth > 40:
                return
            if die.tag in ("DW_TAG_pointer_type", "DW_TAG_reference_type"):
                out.add(at & ~3)
            elif die.tag in ("DW_TAG_structure_type", "DW_TAG_union_type", "DW_TAG_class_type"):
                for m in die.iter_children():
                    if m.tag != "DW_TAG_member" or "DW_AT_type" not in m.attributes:
                        continue
                    loc = m.attributes.get("DW_AT_data_member_location")
                    off = 0 if loc is None else loc.value if isinstance(loc.value, int) else loc.value[-1]
                    pointers(m.get_DIE_from_attribute("DW_AT_type"), at + off, out, depth + 1)
            elif die.tag == "DW_TAG_array_type":
                el = die.get_DIE_from_attribute("DW_AT_type")
                es = size(el)
                inner = set()
                pointers(el, 0, inner, depth + 1)
                if inner and es:
                    for k in range(size(die) // es):
                        out.update(at + k * es + o for o in inner)

        found = {}
        for cu in dwarf.iter_CUs():
            for die in cu.iter_DIEs():
                if die.tag != "DW_TAG_variable" or "DW_AT_name" not in die.attributes:
                    continue
                name = die.attributes["DW_AT_name"].value.decode()
                if name not in listed or name in found or "DW_AT_type" not in die.attributes:
                    continue
                words, place = set(), {}
                pointers(die.get_DIE_from_attribute("DW_AT_type"), 0, words)
                fields(die.get_DIE_from_attribute("DW_AT_type"), 0, "", place)
                found[name] = (words, place)
        return listed, found

    progs = {prog: program(prog, path) for prog, path in (("ps2", argv[2]), ("arcade", argv[3]))}
    keys = set()
    for prog, (listed, found) in progs.items():
        for name, (words, place) in found.items():
            keys.update((name, place[o]) for o in seen[(prog, name)] if o in place)
    for prog, (listed, found) in progs.items():
        for name in sorted(listed):
            if name not in found:
                print("# %s %s: not in the DWARF" % (prog, name), file=sys.stderr)
                continue
            words, place = found[name]
            words = words | {o for o, p in place.items() if (name, p) in keys}
            for w in sorted(words):
                if any(a <= w + 3 and w < b for a, b in listed[name]):
                    print("%s %s %x" % (prog, name, w))


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "typewords":
        return typewords(sys.argv[2:])
    if len(sys.argv) > 1 and sys.argv[1] == "table":
        return table(sys.argv[2:])
    if len(sys.argv) > 1 and sys.argv[1] == "hostwords":
        return hostwords(sys.argv[2:])
    if len(sys.argv) > 1 and sys.argv[1] == "cut":
        return cut(sys.argv[1:])
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    exe, dirs = sys.argv[1], sys.argv[2:]
    data_syms, code_syms = symbols(exe)
    code = Names(code_syms)
    traces, regs = load(dirs)
    t0 = traces[0]
    kinds = t0["kinds"]
    gm_lo = kinds["game_memory"][0]
    # names: the program's data and bss, the game's memory by its allocations (the frame memory's)
    names = list(data_syms)
    for at, size, apc, fr in t0["allocs"]:
        names.append((at, "mem:%s@%x" % (code.find(apc)[0], at - gm_lo)))
    names.append((gm_lo, "mem:start"))
    for k in KINDS:
        names.append((kinds[k][1], "after:" + k))
    nm = Names(names)

    def kind_of(a):
        for k in KINDS:
            lo, hi = kinds[k]
            if lo <= a < hi:
                return k
        return "port"

    totals = defaultdict(lambda: defaultdict(int))
    per_name = defaultdict(lambda: defaultdict(int))
    writers = defaultdict(lambda: defaultdict(int))
    ranges = []
    for lo, n, rname, f1, f2, pc, ptr, state, own_draw in regs:
        live_l = (f1 & LIVE_L) != 0
        live_draw = (f1 & (LIVE_D | LIVE_V)) != 0
        fed = (f2 & FED) != 0
        changed = (f1 & CHANGED) != 0
        draw_too = state & ((f2 & (WR_D | WR_V)) != 0)
        pointers = (state | own_draw) & (ptr != 0)
        for what, mask in (("live", live_l), ("state", state), ("draw_own", own_draw), ("fed", fed),
                           ("changed", changed), ("draw_too", draw_too), ("pointers", pointers)):
            idx = np.nonzero(mask)[0]
            if len(idx) == 0:
                continue
            # by name: split the indices where the name changes
            addrs = idx.astype(np.int64) + lo
            starts = np.array(nm.at, np.int64)
            which = np.searchsorted(starts, addrs, side="right") - 1
            uniq, counts = np.unique(which, return_counts=True)
            for u, c in zip(uniq, counts):
                name = nm.name[u] if u >= 0 else "?"
                k = kind_of(int(nm.at[u])) if u >= 0 else "port"
                per_name[(k, name)][what] += int(c)
                totals[k][what] += int(c)
            if what in ("state", "draw_own"):
                for a0, a1 in runs(idx):
                    ranges.append((a0 + lo, a1 + lo, what, int(ptr[a0:a1].sum())))
            if what == "state":
                wp = pc[idx]
                for u, c in zip(*np.unique(wp, return_counts=True)):
                    writers["state"][int(u)] += int(c)
    # the state's names' writers (each name's state bytes by their last writer's routine)
    name_writers = defaultdict(lambda: defaultdict(int))
    for lo, n, rname, f1, f2, pc, ptr, state, own_draw in regs:
        idx = np.nonzero(state)[0]
        if len(idx) == 0:
            continue
        addrs = idx.astype(np.int64) + lo
        starts = np.array(nm.at, np.int64)
        which = np.searchsorted(starts, addrs, side="right") - 1
        keys = which.astype(np.int64) * (1 << 32) + pc[idx].astype(np.int64)
        for k2, c in zip(*np.unique(keys, return_counts=True)):
            u, p = int(k2 >> 32), int(k2 & 0xFFFFFFFF)
            name = nm.name[u] if u >= 0 else "?"
            k = kind_of(int(nm.at[u])) if u >= 0 else "port"
            w = code.find(p)[0] if p else "(unseen or not written)"
            name_writers[(k, name)][w] += int(c)

    out = dirs[0]
    print("traces: %s; frames %s, counted %s, barriers among them %s" % (
        ", ".join(dirs), [t["frames"] for t in traces], [t["counted"] for t in traces],
        [t["barriers"] for t in traces]))
    print("%-12s %10s %10s %10s %10s %10s %10s %10s" % ("kind", "live", "state", "draw_too", "draw_own", "pointers",
                                                        "fed", "changed"))
    for k in KINDS + ["port"]:
        tk = totals[k]
        print("%-12s %10d %10d %10d %10d %10d %10d %10d" % (k, tk["live"], tk["state"], tk["draw_too"],
                                                            tk["draw_own"], tk["pointers"], tk["fed"], tk["changed"]))
    for what in ("state", "draw_own"):
        for where in ("game", "port"):
            rr = [r for r in ranges if r[2] == what and (kind_of(r[0]) == "port") == (where == "port")]
            print("%s ranges in the %s's (gaps of %d filled): %d ranges, %d bytes, %d of them pointers" % (
                what, where, GAP, len(rr), sum(r[1] - r[0] for r in rr), sum(r[3] for r in rr)))
    with open(os.path.join(out, "state.tsv"), "w", newline="\n") as f:
        f.write("kind\tname\tlive\tstate\tdraw_too\tdraw_own\tpointers\tfed\tchanged\twriters\n")
        for (k, name), v in sorted(per_name.items(), key=lambda kv: (kv[0][0], -kv[1]["state"], kv[0][1])):
            ws = name_writers.get((k, name), {})
            wl = ",".join("%s:%d" % (w, c) for w, c in sorted(ws.items(), key=lambda x: -x[1])[:6])
            f.write("%s\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n" % (k, name, v["live"], v["state"], v["draw_too"],
                                                                  v["draw_own"], v["pointers"], v["fed"], v["changed"],
                                                                  wl))
    with open(os.path.join(out, "ranges.txt"), "w", newline="\n") as f:
        for a0, a1, what, nptr in sorted(ranges):
            k = kind_of(a0)
            base = kinds[k][0] if k != "port" else 0
            name, off = nm.find(a0)
            f.write("%s\t%s\t%x\t%d\t%s+%x\t%d\n" % (what, k, a0 - base, a1 - a0, name, off, nptr))
    # the feeds, merged over the traces
    feeds = defaultdict(lambda: [0, 1 << 30, 0, 0])
    for t in traces:
        for wpc, rpc, part, count, ff, lf, at in t["feeds"]:
            key = (code.find(wpc)[0] if wpc else "(unseen)", part, code.find(rpc)[0])
            e = feeds[key]
            if ff < e[1]:
                e[1], e[3] = ff, at
            e[0] += count
            e[2] = max(e[2], lf)
    with open(os.path.join(out, "feeds.tsv"), "w", newline="\n") as f:
        f.write("writer\tpart\treader\tcount\tfirst\tlast\tbyte\n")
        for (w, part, r), (count, ff, lf, at) in sorted(feeds.items(), key=lambda kv: -kv[1][0]):
            name, off = nm.find(at)
            f.write("%s\t%s\t%s\t%d\t%d\t%d\t%s+%x\n" % (w, part, r, count, ff, lf, name, off))
    # the drawing's writes into the game's data, bss and memory, by routine and name
    drawn = defaultdict(lambda: [0, 1 << 30, 0, set()])
    for t in traces:
        for pc, part, at, n, ff, lf in t["drawn"]:
            name = nm.find(at)[0]
            key = (code.find(pc)[0], part, kind_of(at), name)
            e = drawn[key]
            e[0] += n
            e[1] = min(e[1], ff)
            e[2] = max(e[2], lf)
    if drawn:
        with open(os.path.join(out, "drawn.tsv"), "w", newline="\n") as f:
            f.write("writer\tpart\tkind\tname\tbytes\tfirst\tlast\tname_state\tname_fed\n")
            for (w, part, k, name), (n, ff, lf, _) in sorted(drawn.items(), key=lambda kv: (kv[0][2], -kv[1][0])):
                v = per_name.get((k, name), {})
                f.write("%s\t%s\t%s\t%s\t%d\t%d\t%d\t%d\t%d\n" % (w, part, k, name, n, ff, lf, v.get("state", 0),
                                                                 v.get("fed", 0)))
    # the counted frames' pages
    with open(os.path.join(out, "frames.txt"), "w", newline="\n") as fo:
        for d in dirs:
            rows = []
            with open(os.path.join(d, "frames.tsv")) as f:
                head = f.readline().split()
                for line in f:
                    w = line.split()
                    if w[4] == "1":
                        rows.append([int(x) for x in w])
            if not rows:
                continue
            a = np.array(rows)
            fo.write("%s: %d counted frames (%d in a fight)\n" % (d, len(a), int(a[:, 1].sum())))
            fo.write("  fighters %s\n" % sorted(set((int(r[2]), int(r[3])) for r in rows if r[1])))
            for j in range(5, len(head)):
                fo.write("  %-22s mean %9.1f most %8d\n" % (head[j], a[:, j].mean(), a[:, j].max()))
    print("wrote state.tsv, ranges.txt, feeds.tsv, frames.txt in %s" % out)


if __name__ == "__main__":
    main()
