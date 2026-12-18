"""Cut the game's data from the user's copy for a source to include: python tools/cutdata.py build/inc/DIR/NAME.inc

For data only the game's own files can give (the sound banks, the VU1 microcode): a C file keeps the variable's
name, type and size, and its initializer comes from the original program at build time, so none of the bytes are
committed:

    char phd_pl00[1440] = {
    #include "snd/phd_pl00.inc"
    };

Any include ending in .inc is one of these, as bytes written out in C; an assembler source's .incbin of a .bin
takes them as they are. The target's cutdata.txt (config/cutdata.txt for FJMLOAD) gives each one's address, size
and SHA-1, and every cut is checked against its SHA-1. The bytes come from the target's own program
(build/orig/, which tools/setup.py writes), or, for a PS2 target whose every piece the arcade's FJMLOAD also has
(the Japanese and European discs' programs), from the arcade card's FJMLOAD at the address config/cutdata.txt
gives the same name. The file is written only when its bytes change, so the build reruns nothing it doesn't need to.
"""
import hashlib
import os
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import project  # noqa: E402

INCLUDE = re.compile(r'^\s*(?:#\s*include\s+"([^"]+\.inc)"|\.incbin\s+"([^"]+\.bin)")', re.M)
LOAD = 0x100000 - 0x80  # the program's one segment: vaddr 0x100000 at file offset 0x80
ARCADE = project.TARGETS["arcade"]


def is_generated(name):
    """whether an #include names a file this tool cuts"""
    return name.endswith(".inc")


def generated(text):
    """the files under build/inc a source's text includes"""
    return [project.GENERATED / (a or b) for a, b in INCLUDE.findall(text)]


def table(target):
    """{NAME: (address, size, sha1)}: the target's cutdata.txt"""
    out = {}
    for line in (target.config / "cutdata.txt").read_text(encoding="utf-8").splitlines():
        f = line.split("#", 1)[0].split()
        if f:
            out[f[0]] = int(f[1], 16), int(f[2], 16), f[3]
    return out


def not_on_card(target):
    """the names in the target's cutdata.txt whose bytes the arcade's FJMLOAD does not have (by their SHA-1s)"""
    arcade = table(ARCADE)
    return [n for n, (_, _, h) in table(target).items() if n not in arcade or arcade[n][2] != h]


def source(target=project.TARGET):
    """(the program the build cuts the target's data from, the target whose cutdata.txt places it there): the
    target's own (from its disc), else the arcade card's FJMLOAD when that has all of it"""
    if target.orig.exists() or not target.ps2 or not_on_card(target):
        return target.orig, target
    return ARCADE.orig, ARCADE


def cut(path):
    path = Path(path)
    name = path.resolve().relative_to(project.GENERATED.resolve()).with_suffix("").as_posix()
    own = table(project.TARGET)
    if name not in own:
        raise SystemExit("cutdata: %s has no address and size for %s"
                         % ((project.TARGET.config / "cutdata.txt").relative_to(project.ROOT).as_posix(), name))
    program, placed = source()
    addr, size, _ = table(placed)[name]
    image = program.read_bytes()
    data = image[addr - LOAD:addr - LOAD + size]
    if addr < 0x100000 or len(data) != size:
        raise SystemExit("cutdata: %s (0x%X, 0x%X bytes) is not inside %s" % (name, addr, size, program.name))
    if hashlib.sha1(data).hexdigest() != own[name][2]:
        raise SystemExit("cutdata: %s from %s is not %s's (sha1 %s, expected %s)"
                         % (name, program.name, project.TARGET.program, hashlib.sha1(data).hexdigest(), own[name][2]))
    if path.suffix == ".inc":
        data = "".join("    %s\n" % " ".join("0x%02X," % b for b in data[i:i + 16]) for i in range(0, size, 16)).encode()
    if path.exists() and path.read_bytes() == data:
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    # the main build and a worker's may cut the same file: each writes its own and swaps it in
    tmp = path.with_name("%s.%d.tmp" % (path.name, os.getpid()))
    tmp.write_bytes(data)
    os.replace(tmp, path)


def main():
    if len(sys.argv) < 2:
        raise SystemExit("usage: python %s build/inc/DIR/NAME.inc|.bin ..." % sys.argv[0])
    for p in sys.argv[1:]:
        cut(p)


if __name__ == "__main__":
    main()
