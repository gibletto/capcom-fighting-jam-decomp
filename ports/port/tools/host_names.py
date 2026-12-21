"""The names the kept decomp code uses and doesn't define, by the replaced module that defines them.

usage: python -I port/tools/host_names.py NM DECOMP BUILD docs/HOST_NAMES.md [port/data/replaced_data.txt]
(from ports/). The second file lists every name a replaced module defines as data, for port/tools/gen_stubs.py.
NM is the decomp's MIPS nm (mips-ps2-decompals-nm).
BUILD is a clean build's folder (link.sh, obj/, gcc/, ps2us/...). The arcade program's objects come from
BUILD's link.sh, the US program's from its ps2us folder's link.sh. In a fresh clone of the decomp (DECOMP):
setup.py, then configure.py with FJM_OUT=BUILD and ninja -C BUILD; setup.py --target ps2us (the US disc), then
configure.py --target ps2us with FJM_OUT set to BUILD's ps2us folder, and ninja in that folder.
"""
import os
import re
import subprocess
import sys
from collections import defaultdict

NM, DECOMP, BUILD, OUT = sys.argv[1:5]
DATA_OUT = sys.argv[5] if len(sys.argv) > 5 else None
REPLACED_DATA = set()

# kept: compiled for the host as they are
KEPT_DIRS = ("src/", "acrsdk/common/", "arcade/", "srcps2/")
KEPT_MODULES = {"middleware/PS2/acrmw"} | {"middleware/PS2/CapSndEng/" + m for m in
                                           ("cse", "eflSpuMap", "emlMemMap", "emlRefPhd", "emlSndDrv", "emlTSB")}
# replaced, and how (the group a name is listed under)
REPLACED = [
    ("middleware/PS2/CapSndEng/", "CSE's IOP link (the port's sound driver and SPU in its place)"),
    ("middleware/PS2/ADX/", "acrsdk middleware: ADX and Sofdec glue"),
    ("middleware/PS2/FONT/", "acrsdk middleware: the system font (graphics)"),
    ("acrsdk/ps2/", "acrsdk/ps2"),
    ("sdk/", "crt0"),
]
LIB_KINDS = [
    (r"\bCRI\b|Sofdec|ADX|CRI's|cri_", "lib: CRI (ADX, Sofdec, middleware)"),
    (r"Namco|n246|acmem|accdvd", "lib: Namco (System 246)"),
    (r"newlib|libgcc|fdlibm|libm\b|fp-bit|^# \w+ \*?(mem|str)\w+\(", "lib: newlib and libgcc (the host's C library)"),
    (r"kernel's system calls", "lib: SCE"),
    (r"SCE|libgraph|libdma|libvu0|libpad|libmc|libcdvd|libmpeg|libkernl|libipu|libsdr|libdev|sce", "lib: SCE"),
]


PROVIDE = """How the ports provide each group:

- acrsdk/ps2's flps2etc, flps2motion and ps2PAD, and middleware/PS2/ADX/flADX: the decomp's, compiled as they are
  over the host's libraries.
- The drawing modules (foundaps2, flps2vram, flps2render, flps2ps, flps2seqs2, flps2d3d, with flps2dma and
  flps2shader), the system font and flSFD: the decomp's as they are in the exact renderer's programs, and adapted
  copies (`port/native`, `docs/NATIVE.md`) in the native renderer's.
- flps2math and flps2asm: the port's C in place of their VU0 and assembly code (`port/game/fl_math.c`,
  `fl_asm.c`).
- CSE's IOP link: the port's sound driver and SPU (`port/snd`).
- CRI's, Namco's and Sony's libraries: the port's hosts (`port/game`'s cri_host.c, namco_host.c, sce_host.c and the
  rest). newlib and libgcc: the host's C library.

"""

UNSEEN = """What a symbol scan doesn't show, from reading the kept code:

- Fixed addresses. arcade/boot.c takes the board's backup memory at 0x50000000, the JVS buffers at 0x60002000 and
  0x60002300, and an IOP module's buffer at 0x500000. middleware/PS2/acrmw.c reads the field bit of GS_CSR
  (0x12001000). The European srcps2/bootsub.c (video_mode_box, a follow-up) builds a GS packet in the scratchpad
  (0x70000000) and queues it with flPS2psAddQueue. Each has a host form: the host's array or copy in its place, the
  same bytes on the PS2.
- Done as HOST_PORT forms:
  - for the host to build and run: HANG() (common.h), the 128-bit types (eetypes.h, flps2dma.h), va_list
    (stdarg.h), the scratchpad (flps2dma.h's FL_SPR_ADRS), ExitHandler (eekernel.h), the arcade board's memories
    (arcade/boot.c), and VU0's sums in C (flps2seqs2.c's VFTOI4, flps2shader.c's texture matrix rows and matrix
    product);
  - the European version at 60 Hz: foundaps2.c's display mode, and sysinit.c's PAL menu skipped;
  - an original read before a table (player.c, below);
  - the host's speed, with the same results: memmgr.c's hints for its block table and list walks (memmgr.h),
    plAMO.c's kept chunks and resumed directory walks while a model is converted (plAMO.h, model.c's plAMOKeep),
    and flps2etc.c's flMemcpy and flMemset through the C library where the bytes don't overlap.
- The EE's registers need no change to the decomp: the build makes the host's eeregs.h from the decomp's
  (port/tools/host_eeregs.py), each register's address turned into the host's copy of it. Any change to eeregs.h's
  text moves gcc 2.96's code for two of the PS2 programs' CRI routines.
- 64-bit `long`. MW's EE `long` is 64 bits. Kept code and headers use it for GS registers (eestruct.h's bitfields,
  foundaps2.h's FLPS2State, pltim2.c's TIM2 header, flps2dma.h's QWORD) and vibuf.h's times; the game's own code
  has none of its own, and no `long long`. The port's prefix (port/include/port_prefix.h) defines `long` as
  `long long` for the decomp's files, and the port's own files include the decomp's headers through a wrapper
  that does the same, so both sides see one layout.
- Reads and writes past an array, as the PS2 has them (the host compiler's warnings): mlPAD.c's
  `flpad_io_map[csh[j]]` past its 25 entries, model.c's `mdlw_heap[MDLW_MAX]` (the byte after it, read and
  cleared), sel.c's `col[2]`/`sel[2]` (inside the struct, so the same on every host), player.c's
  `hit_back_kind[d0]` with a negative `d0` (a damage_back of 64 to 127 in a char: the PS2 reads `pl_yure_tbl`, the
  table linked before it, and so does the host's HOST_PORT form). What lies after a global
  table differs on the host; each needs the PS2's neighbour's value (a HOST_PORT form) where the game can reach it.
- Alignment. arcade.c and boot.c align statics with `__attribute__((aligned(...)))` (64 and 128); the host keeps them.
- Floats. The EE's single precision has no denormals, infinities or NaNs and rounds toward zero, so a host's IEEE
  sums can differ from the PS2's in the last bit. The hosts agree with one another when every build uses SSE2 (not
  x87) on x86, no fused multiply-adds (-ffp-contract=off) and one denormal mode (NEON flushes them): netplay between
  platforms needs that, and the state checksums show whether it holds.
- mlPAD's doubles (`dptofp`, `litodp`, `atan2`): fp-bit soft-float on the PS2, native doubles on the host.

"""


def module_of(obj):
    m = obj[obj.index("obj/") + 4:] if "obj/" in obj else obj
    if m.startswith("gcc/"):
        m = m[4:]
    m = re.sub(r"(\.(bss|data|rodata|sdata|sbss))?\.o$", "", m)
    return m


def lib_kind(module, cache={}):
    if module in cache:
        return cache[module]
    name = module.split("/", 1)[1]
    head = ""
    for ext in (".c", ".s"):
        p = os.path.join(DECOMP, "lib", name + ext)
        if os.path.exists(p):
            with open(p, encoding="utf-8", errors="replace") as f:
                head = f.read(400).lstrip()
            break
    kind = "lib: unclassified"
    for pat, k in LIB_KINDS:
        if re.search(pat, head, re.M):
            kind = k
            break
    cache[module] = kind
    return kind


def group_of(module):
    if module in KEPT_MODULES or module.startswith(KEPT_DIRS):
        return None
    for prefix, g in REPLACED:
        if module.startswith(prefix):
            return g + ("" if prefix in ("middleware/PS2/CapSndEng/", "sdk/") else
                        ": " + module[len(prefix):] if prefix == "acrsdk/ps2/" else "")
    if module.startswith("lib/"):
        return lib_kind(module)
    return "other: " + module


def objects(link):
    text = open(link, encoding="utf-8").read()
    base = os.path.dirname(link)
    return [os.path.join(base, o) for o in re.findall(r"(?<=\s)((?:obj|gcc)/[^\s]+\.o)", text)]


def scan(objs):
    """{module: (defined {name: kind}, undefined set)}"""
    out = defaultdict(lambda: ({}, set()))
    for i in range(0, len(objs), 150):
        r = subprocess.run([NM, "-A"] + objs[i:i + 150], capture_output=True, text=True)
        for line in r.stdout.splitlines():
            path, _, rest = line.partition(".o:")
            parts = rest.split()
            mod = module_of(path + ".o")
            if len(parts) == 2 and parts[0] == "U":
                out[mod][1].add(parts[1])
            elif len(parts) == 3 and parts[1] in "TDBRSGCVW":
                out[mod][0][parts[2]] = "function" if parts[1] == "T" else "data"
    return out


def program(link):
    mods = scan(objects(link))
    defined = {}
    for mod, (d, _) in mods.items():
        for n, k in d.items():
            defined.setdefault(n, (mod, k))
    kept_defs = set()
    for mod, (d, _) in mods.items():
        if group_of(mod) is None:
            kept_defs |= set(d)
    need = defaultdict(set)  # name -> kept modules using it
    for mod, (_, u) in mods.items():
        if group_of(mod) is None:
            for n in u:
                if n not in kept_defs:
                    need[n].add(mod)
    rows = {}
    for n, users in need.items():
        mod, kind = defined.get(n, ("(link script)", "address"))
        rows[n] = (group_of(mod) if mod != "(link script)" else "link script", mod, kind, users)
    kept = sorted(m for m in mods if group_of(m) is None)
    REPLACED_DATA.update(n for n, (mod, kind) in defined.items() if kind == "data" and group_of(mod) is not None)
    return rows, kept


def main():
    head = subprocess.run(["git", "-C", os.path.dirname(os.path.abspath(BUILD)), "rev-parse", "--short", "HEAD"], capture_output=True,
                          text=True).stdout.strip()
    arcade, kept_a = program(os.path.join(BUILD, "link.sh"))
    us, kept_u = program(os.path.join(BUILD, "ps2us", "link.sh"))
    groups = defaultdict(dict)
    for prog, rows in (("A", arcade), ("U", us)):
        for n, (g, mod, kind, users) in rows.items():
            e = groups[g].setdefault(n, [mod, kind, "", set()])
            e[2] += prog
            e[3] |= users
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("# Host names: what the kept code needs from the replaced modules\n\n")
        f.write(("Written by `port/tools/host_names.py` (`nm` over a clean build of the decomp at its HEAD, the arcade FJMLOAD's and\n"
                 "the US SLUS_209.50's link lists; decomp %s). The kept code is the game's own, compiled for the host as it is:\n"
                 "src/ (with its sound data), acrsdk/common, middleware/PS2/acrmw.c, CSE's EE side (cse, eflSpuMap, emlMemMap,\n"
                 "emlRefPhd, emlSndDrv, emlTSB), and arcade/ (the arcade program) or srcps2/ (the US program). Each name below is one\n"
                 "the kept code uses and only a module below it defines: the game's interface to the foundation library, the\n"
                 "middleware and the libraries.\n\n"
                 % head) + PROVIDE)
        f.write(UNSEEN)
        f.write("Columns: the name; function or data (as the defining object has it); A = the arcade program needs it,\n"
                "U = the US program; the module that defines it; the kept modules that use it (the first three, and\n"
                "how many).\n\n")
        f.write("Kept modules: arcade %d, US %d.\n\n" % (len(kept_a), len(kept_u)))
        f.write("| group | names | functions | data | arcade | US |\n|---|---|---|---|---|---|\n")
        order = sorted(groups, key=lambda g: (not g.startswith("acrsdk/ps2"), g))
        tot = [0] * 5
        for g in order:
            es = groups[g].values()
            c = [len(es), sum(e[1] == "function" for e in es), sum(e[1] != "function" for e in es),
                 sum("A" in e[2] for e in es), sum("U" in e[2] for e in es)]
            tot = [a + b for a, b in zip(tot, c)]
            f.write("| %s | %d | %d | %d | %d | %d |\n" % ((g,) + tuple(c)))
        f.write("| all | %d | %d | %d | %d | %d |\n\n" % tuple(tot))
        for g in order:
            f.write("## %s\n\n| name | kind | in | defined in | used by |\n|---|---|---|---|---|\n" % g)
            for n in sorted(groups[g], key=lambda n: (groups[g][n][0], groups[g][n][1] != "function", n.lower())):
                mod, kind, progs, users = groups[g][n]
                u = sorted(users)
                shown = ", ".join(x.rsplit("/", 1)[-1] for x in u[:3]) + (" +%d" % (len(u) - 3) if len(u) > 3 else "")
                f.write("| `%s` | %s | %s | %s | %s |\n" % (n, kind, progs, mod, shown))
            f.write("\n")
    if DATA_OUT:
        with open(DATA_OUT, "w", encoding="utf-8", newline="\n") as f:
            f.write("# what the replaced modules define as data (port/tools/host_names.py): a stub can't stand for one\n")
            f.write("".join(n + "\n" for n in sorted(REPLACED_DATA)))
    print("arcade %d names, US %d names" % (len(arcade), len(us)))
    for g in order:
        print("%4d %s" % (len(groups[g]), g))


main()
