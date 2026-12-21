"""The checks CI can make on the tree without the game's files: each module a program's LCF links has its source,
each Python tool compiles, and nothing in the tree looks like game data or a build's output.

usage: python3 -I .github/tree_check.py   (from anywhere)
"""
import py_compile
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LCFS = ("fjmload.lcf", "slus_209.50.lcf", "slpm_657.94.lcf", "sles_528.54.lcf")
FOLDERS = ("src", "srcps2", "lib", "acrsdk", "arcade", "middleware", "sdk")
DATA = (".bin", ".chd", ".iso", ".cue", ".zip", ".7z", ".elf", ".irx", ".afs", ".adx", ".sfd", ".ps2", ".o", ".a",
        ".exe", ".dll", ".so", ".3dsx", ".cia", ".pbp", ".appimage", ".wav", ".bmp")
BIG = 5 << 20


def committed():
    """the files a commit would take: git's tracked and new ones, less what .gitignore keeps out"""
    try:
        out = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "-z"], cwd=ROOT, capture_output=True,
                             check=True).stdout
    except (OSError, subprocess.CalledProcessError):
        sys.exit("tree_check.py needs git and the tree's .git")
    return [ROOT / n for n in out.decode().split("\0") if n and (ROOT / n).is_file()]


def main():
    errors = []
    sources = {p.stem for f in FOLDERS for p in (ROOT / f).rglob("*") if p.suffix in (".c", ".s")}
    linked = 0
    for name in LCFS:
        if not (ROOT / name).is_file():
            continue
        for stem in dict.fromkeys(re.findall(r"^\s*(\S+)\.o \(", (ROOT / name).read_text(encoding="utf-8"), re.M)):
            linked += 1
            if stem not in sources:
                errors.append("%s: no source for %s.o" % (name, stem))
    tools = sorted({*ROOT.glob("tools/*.py"), *ROOT.glob(".github/*.py"), *ROOT.glob("ports/port/tools/*.py")})
    with tempfile.TemporaryDirectory() as tmp:
        for t in tools:
            try:
                py_compile.compile(str(t), cfile=str(Path(tmp) / "t.pyc"), doraise=True)
            except py_compile.PyCompileError as e:
                errors.append("%s: %s" % (t.relative_to(ROOT).as_posix(), e.msg.strip()))
    files = committed()
    for p in files:
        rel = p.relative_to(ROOT).as_posix()
        if p.suffix.lower() in DATA or p.name == "FJMLOAD":
            errors.append("%s: a data file" % rel)
        elif p.stat().st_size > BIG:
            errors.append("%s: %d MB" % (rel, p.stat().st_size >> 20))
    for e in errors:
        print(e)
    print("%d objects linked, %d Python tools, %d files: %s"
          % (linked, len(tools), len(files), "%d problems" % len(errors) if errors else "all right"))
    sys.exit(1 if errors else 0)


if __name__ == "__main__":
    main()
