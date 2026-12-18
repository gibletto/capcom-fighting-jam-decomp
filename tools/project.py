"""The split as the build sees it: config/fjmload.yaml's subsegments in link order, and the toolchain paths."""
import fnmatch
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"


class Target:
    """A program the tree builds: its name, its config folder (the split, symbols and side lists) and its build
    folder (the split's asm/, the objects, the link), the original's SHA-1, the defines its C is compiled with (the
    platform's, then the region's, as CVS2's TARGET_DC and TARGET_US), and where its sections start: .vutext, .data,
    .rodata, .bss and the end of .bss. A PS2 target also has its disc: which (as "the USA disc") and the SHA-1 of its known good image (2048-byte
    sectors)."""

    def __init__(self, name, program, title, config, home, sha1, defines, layout, disc=(None, None)):
        self.name, self.program, self.title, self.sha1, self.defines = name, program, title, sha1, defines
        self.disc_name, self.disc_sha1 = disc
        self.config = ROOT / config
        self.home = BUILD / home
        self.yaml = self.config / (program.lower() + ".yaml")
        self.lcf = ROOT / (program.lower() + ".lcf")
        self.orig = BUILD / "orig" / program
        self.disc = BUILD / "orig" / (program + ".disc")  # the disc image setup.py read the program from
        self.text_end, self.vutext_end, self.rodata, self.bss, self.end = layout

    @property
    def ps2(self):
        """a PS2 disc's program (CFE's build carried on), not the arcade's"""
        return "TARGET_PS2" in self.defines


TARGETS = {
    # the arcade's FJMLOAD (Capcom Fighting Jam), the default
    "arcade": Target("arcade", "FJMLOAD", "FJMLOAD (Capcom Fighting Jam, JAM1 Ver.A)", "config", "",
                     "419438a48840037408cb8ff6fa2ae04ae29a645d", (),
                     (0x2A3180, 0x2A8000, 0x30B580, 0x32A680, 0x41B280)),
    # the US PS2 disc's SLUS_209.50 (Capcom Fighting Evolution)
    "ps2us": Target("ps2us", "SLUS_209.50", "SLUS_209.50 (Capcom Fighting Evolution, the US PS2 disc)",
                    "config/ps2us", "ps2us", "78b5a0ff3898ba689fc333f4fd179b9eae812d32",
                    ("TARGET_PS2", "TARGET_OVERSEAS", "TARGET_US"),
                    (0x2A9880, 0x2AE700, 0x311F00, 0x32A100, 0x408B00),
                    ("the USA disc", "2a435f8b7fd3ffd147e4f3e9c3bb44d2197dd6b6")),
    # the Japanese PS2 disc's SLPM_657.94 (Capcom Fighting Jam)
    "ps2jp": Target("ps2jp", "SLPM_657.94", "SLPM_657.94 (Capcom Fighting Jam, the Japanese PS2 disc)",
                    "config/ps2jp", "ps2jp", "48943491252b6421240effed963f14f2a9d14072", ("TARGET_PS2", "TARGET_JP"),
                    (0x2A9900, 0x2AE780, 0x314000, 0x334100, 0x411A80),
                    ("the Japan disc", "2cbbe29e9eb312d73d4e43702282cdbd6e25fce3")),
    # the European PS2 disc's SLES_528.54 (Capcom Fighting Evolution, PAL)
    "ps2eu": Target("ps2eu", "SLES_528.54", "SLES_528.54 (Capcom Fighting Evolution, the European PS2 disc)",
                    "config/ps2eu", "ps2eu", "24eea4a9d8a5eba084813a20b88f7d99ffc7c039",
                    ("TARGET_PS2", "TARGET_OVERSEAS", "TARGET_EU"),
                    (0x2AB480, 0x2B0300, 0x313C80, 0x32C300, 0x40AE80),
                    ("the Europe disc", "0502470bdc6cd4a389ad2ff7627af250a5bb6407")),
}
# The program to build: FJM_TARGET, or --target NAME among a tool's arguments (ninja passes no environment on, so
# the PS2 build's commands carry it), which is taken out of sys.argv here.
_name = os.environ.get("FJM_TARGET", "arcade")
if "--target" in sys.argv[1:-1]:
    _k = sys.argv.index("--target")
    _name = sys.argv[_k + 1]
    del sys.argv[_k:_k + 2]
    os.environ["FJM_TARGET"] = _name  # for the tools this one runs
if _name not in TARGETS:
    raise SystemExit("unknown target %s (%s)" % (_name, ", ".join(TARGETS)))
TARGET = TARGETS[_name]
# Where objects and the link go: the target's build folder. A second worker sets FJM_OUT=build/<name> to build
# beside the main build: it shares the target's asm/ (the split, refreshed by the main build only) and has its own
# obj/, program and check.
OUT = Path(os.environ.get("FJM_OUT", TARGET.home)).resolve()
# The split (splat) always follows the target's yaml (config/fjmload.yaml). A worker's own copy of it
# (build/<name>/fjmload.yaml), when there is one, says which modules that worker builds from C: its modules are
# switched there, not in the shared file.
YAML = (OUT / TARGET.yaml.name if OUT != TARGET.home.resolve() and (OUT / TARGET.yaml.name).exists()
        else TARGET.yaml)
# the split's disassembly
ASM = TARGET.home / "asm"
# Files the build cuts from the user's original for sources to include (tools/cutdata.py: a C file's #include, an
# asm file's .incbin): on every compile's include path, shared by all builds like the split.
GENERATED = TARGET.home / "inc"
# The toolchains: FJM_TOOLCHAINS, else toolchains/ (tools/toolchains.py fetches them there)
TOOLCHAINS = Path(os.environ.get("FJM_TOOLCHAINS", ROOT / "toolchains"))
# The compiler: 3.0b50-030527, the arcade's: it pads short loops to seven words as FJMLOAD has them, and folds a
# stepped pointer's steps (`*p++`) in pairs as FJMLOAD does. Like the linker it runs under wibo, through
# tools/wibo_cc.py (tools/wibo_cc.bat on Windows, for mwccgap). FJM_CC=b38 picks 3.0b38-030307, the linker's build, which folds the whole chain of steps and
# otherwise gives the same code; FJM_CC=b22 picks 3.0b22-020926, which runs natively and also differs in the padding.
# config/compilers.txt can pin a module to another build (mwcc-b38).
MWCC_BUILDS = {"b50": "mwcps2/mwcps2-3.0b50-030527/mwccps2.exe", "b38": "mwcps2/mwcps2-3.0b38-030307/mwccps2.exe",
               "b22": "mwcps2/_bundle/mwcps2-3.0b22-020926/mwccps2.exe"}
CC_BUILD = os.environ.get("FJM_CC", "b50")


def mwcc(build):
    """(what to run, the compiler's exe) for mwccps2 BUILD: b50 and b38 under wibo, b22 natively (on Windows)"""
    exe = TOOLCHAINS / MWCC_BUILDS.get(build, MWCC_BUILDS["b22"])
    if build not in ("b50", "b38"):
        return exe, exe
    return ROOT / ("tools/wibo_cc.bat" if os.name == "nt" else "tools/wibo_cc.py"), exe


MWCC, MWCC_EXE = mwcc(CC_BUILD)
# MW's assembler (the same program in the b50 and b38 packages), for Capcom's and Metrowerks' hand-written modules
MWAS = TOOLCHAINS / "mwcps2/mwcps2-3.0b50-030527/asm_r5900_elf.exe"
MWLD = Path(os.environ.get("FJM_MWLD", TOOLCHAINS / "mwcps2/mwcps2-3.0b38-030307/mwldps2.exe"))
WIBO = Path(os.environ.get("FJM_WIBO", TOOLCHAINS / "wibo/wibo-x86_64"))  # decompals/wibo 1.2.0
BINUTILS = TOOLCHAINS / "binutils-mips-ps2/mips-ps2-decompals-"
MWCCGAP = TOOLCHAINS / "mwccgap/mwccgap.py"
# no intrinsics: abs() is always a call. -inline deferred: Capcom's builds inline across the whole file (only
# functions marked inline) and emit the routines in reverse of the source order, data in source order.
CFLAGS = "-O4,p -opt nointrinsics -inline deferred -sdatathreshold 0 -str readonly"
# a target's code (#ifdef TARGET_PS2, TARGET_OVERSEAS, TARGET_US) for its build: the defines change no other code
DEFINES = ["-D" + d for d in TARGET.defines]
CFLAGS = " ".join([CFLAGS] + DEFINES)
ASFLAGS = "-march=r5900 -mabi=eabi -EL -G0"
# GCC-built modules (config/compilers.txt): SCE's ee-gcc 2.96-ee-001003-1, decomp.me's ee-gcc2.96 archive unpacked
# as it comes (bin/, ee/bin/as, lib/gcc-lib/). Its tools are 32-bit Linux programs: on Windows they run in WSL.
# SCE's own libraries (libgraph, libdma, libvu0) and Namco's n246jvio: decomp.me's ee-gcc2.9-991111-01. libgraph and
# libdma take its compiler with 2.96's assembler, which fills delay slots that its own leaves as nops; libvu0 takes its
# own assembler, since 2.96's sets vsqrt's unused fsf field.
EE_GCC = Path(os.environ.get("FJM_EE_GCC", TOOLCHAINS / "ee-gcc2.96"))
EE_GCC_29 = TOOLCHAINS / "ee-gcc2.9-991111-01"
COMPILERS = {"ee-gcc2.96": EE_GCC, "ee-gcc2.9-991111-01": EE_GCC_29, "ee-gcc2.9-991111-01+as2.96": (EE_GCC_29, EE_GCC)}
WSL_DISTRO = os.environ.get("FJM_WSL_DISTRO", "Debian")


def _compiler_lines():
    out = []
    for line in (ROOT / "config/compilers.txt").read_text(encoding="utf-8").splitlines():
        f = line.split("#", 1)[0].split()
        if f:
            out.append((f[0], f[1], f[2:]))
    return out


def _compiler_line(name):
    """config/compilers.txt's first (compiler, flags) whose glob matches the module's name, else None"""
    for glob, cc, flags in _compiler_lines():
        if fnmatch.fnmatchcase(name, glob):
            if cc not in COMPILERS and cc.removeprefix("mwcc-") not in MWCC_BUILDS:
                raise SystemExit("config/compilers.txt: unknown compiler %s" % cc)
            return cc, flags
    return None


def compiler(name):
    """(compiler, flags) for a C module (src/enemy, lib/abs): config/compilers.txt's first line whose glob matches
    its name, else ("mwcc", CFLAGS). A pinned mwccps2 build (mwcc-b38) is "mwcc" here: mwcc_build gives the build."""
    line = _compiler_line(name)
    if line is None or line[0].startswith("mwcc-"):
        return "mwcc", (line and line[1]) or CFLAGS.split()
    return line


def mwcc_build(name):
    """the mwccps2 build of an MW module: its config/compilers.txt pin, else CC_BUILD"""
    line = _compiler_line(name)
    return line[0].removeprefix("mwcc-") if line and line[0].startswith("mwcc-") else CC_BUILD


def compiled_after(name):
    """the module whose C file the same run of mwccps2 compiles first, ahead of this one's (the target's
    compile_after.txt, a line MODULE FIRST), else None. The compiler carries state from one file of a run to the
    next, so the module's object can differ from the one its file gives alone."""
    path = TARGET.config / "compile_after.txt"
    if path.exists():
        for line in path.read_text(encoding="utf-8").splitlines():
            f = line.split("#", 1)[0].split()
            if f and f[0] == name:
                return f[1]
    return None


class Unit:
    """One object file: kind is asm or c (text), or data/rodata/bss/databin. A hand-written asm module (the yaml's
    hasm: crt0, the kernel's stubs, newlib's string routines) is kind asm with hand set: its source is the committed
    NAME.s, which its toolchain's assembler builds."""

    def __init__(self, kind, name, start, is_vram=False):
        # ".data" etc. (splat's dotted types): that section of the module of the same name, C or hand-written asm
        self.of_c = kind.startswith(".")
        self.hand = kind == "hasm"
        self.kind, self.name, self.start = kind.lstrip(".").replace("hasm", "asm"), name, start
        self.vram = start if is_vram else start - 0x80 + 0x100000
        self.compiles = False  # a dotted unit that builds its C file (one with no text, as chrdef00.c)
        self.included = False  # an asm run its C module includes (see units)

    @property
    def align(self):
        """the alignment its place in FJMLOAD allows (up to 64, the kernel stubs' after libipu): an object after a C
        file must restore the pad"""
        a = 64
        while self.vram % a:
            a //= 2
        return a

    @property
    def source(self):
        if self.hand:
            return ROOT / (self.name + ".s")
        if self.kind == "c" or self.of_c:
            return ROOT / (self.name + ".c")  # names are paths from the root: src/enemy
        if self.kind in ("asm",):
            return ASM / (self.name + ".s")
        if self.kind == "databin":
            return ASM / "data" / (self.name + ".s")
        return ASM / "data" / ("%s.%s.s" % (self.name, self.kind))

    @property
    def obj(self):
        if self.of_c:
            return OUT / "obj" / (self.name + ".o")
        return OUT / "obj" / (self.name + (".%s" % self.kind if self.kind in ("data", "rodata", "bss") else "") + ".o")

    @property
    def compiler(self):
        """the compiler that builds its C file: mwcc, or a GCC config/compilers.txt names"""
        return compiler(self.name)[0]

    @property
    def module(self):
        """the module whose object holds this unit: an included run's is its C module's"""
        return self.name.rsplit("/", 1)[0] if self.included else self.name

    @property
    def built(self):
        """this unit has its own object to build (a dotted unit's object is its C file's, an included run's too)"""
        return (not self.of_c or self.compiles) and not self.included

    @property
    def section(self):
        return {"asm": ".text", "c": ".text", "databin": ".data", "data": ".data", "rodata": ".rodata",
                "bss": ".bss"}[self.kind]


def units(yaml=None):
    """main's subsegments, in order (from YAML, or the module list given)"""
    out = []
    text = Path(yaml or YAML).read_text(encoding="utf-8")
    body = text.split("    subsegments:", 1)[1]
    for raw in body.splitlines():
        line = raw.split("#", 1)[0].strip()
        if line and len(raw) - len(raw.lstrip()) < 6:
            break  # the next segment
        m = re.match(r"- \[0x([0-9A-Fa-f]+), (\.?\w+), ([^\]]+)\]", line)
        if m:
            if m[2] != "bin":  # what the link writes itself (the table of overlay groups after .rodata)
                out.append(Unit(m[2], m[3].strip(), int(m[1], 16)))
            continue
        m = re.match(r"- \{ *type: *(\.?\w+), *vram: *0x([0-9A-Fa-f]+), *name: *([^ }]+) *\}", line)
        if m:
            out.append(Unit(m[1], m[3], int(m[2], 16), is_vram=True))
            continue
        if line.startswith("- [0x") and "," not in line or line.startswith("- name:"):
            break
    hand = {u.name for u in out if u.hand}
    for u in out:
        u.hand = u.name in hand  # a hand-written module's .data, .rodata and .bss are in its .s too
    with_text = {u.name for u in out if u.kind == "c"} | hand
    for u in out:
        if u.of_c and u.name not in with_text:
            u.compiles = True
            with_text.add(u.name)
    # an asm rodata run named MODULE/ROUTINE under a C module: a parked routine's data inside the module's run,
    # which INCLUDE_RODATA puts into the module's object where the C file has it
    for u in out:
        if not u.of_c and u.kind == "rodata" and u.name.rsplit("/", 1)[0] in with_text - hand:
            u.included = True
    return out


def included(module, us=None):
    """the asm runs the C module includes (units); none in the build from source, which has no split"""
    if us is None and not YAML.exists():
        return []
    return [u for u in (us if us is not None else units()) if u.included and u.module == module]
