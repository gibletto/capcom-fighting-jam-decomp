"""Compile a module with ee-gcc (config/compilers.txt), for the build (tools/cc.py) and tools/lint.py.

ee-gcc 2.96 compiles with its own assembler (GNU as 2.10-ee), which fills the branch delay slots the compiler
leaves to it: that assembler is part of what makes the code match. An INCLUDE_ASM'd routine goes through it too,
in place (include/include_asm.h): splat's cut of it is rewritten in that assembler's dialect first, its registers
by number and its labels through include/macro_gcc.inc.
"""
import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import project  # noqa: E402
from ld import linux_path  # noqa: E402

GPR = ["zero", "at", "v0", "v1", "a0", "a1", "a2", "a3", "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
       "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra"]
REG = re.compile(r"\$(%s)\b" % "|".join(GPR + ["s8"]))
NUMBER = dict({n: k for k, n in enumerate(GPR)}, s8=30)


def old_as(text):
    """splat's asm as GNU as 2.10 reads it: general registers by number ($ra is $31)"""
    return REG.sub(lambda m: "$%d" % NUMBER[m[1]], text)


def stage_asm(module, nonmatchings, folders):
    """OUT/gcc/MODULE/asm: the INCLUDE_ASM'd routines of folders and the asm runs the module includes, in the old
    assembler's dialect, and its macros"""
    out = project.OUT / "gcc" / module / "asm"
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    shutil.copyfile(project.ROOT / "include/macro_gcc.inc", out / "macro_gcc.inc")
    for folder in folders:
        for f in (nonmatchings / folder).glob("*.s"):
            dst = out / folder / f.name
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_text(old_as(f.read_text(encoding="utf-8")), encoding="utf-8", newline="\n")
    # INCLUDE_RODATA's runs: splat's data file at its path under asm/data, with the old assembler's macros
    for u in project.included(module):
        dst = out / u.source.relative_to(project.ASM / "data")
        dst.parent.mkdir(parents=True, exist_ok=True)
        text = u.source.read_text(encoding="utf-8").replace('.include "macro.inc"', '.include "macro_gcc.inc"')
        dst.write_text(old_as(text), encoding="utf-8", newline="\n")
    return out


MEMCPY = project.OUT / "gcc/memcpy.so"


def wsl(cmd):
    """run a shell command in WSL (on Windows) or here"""
    if os.name == "nt":
        return subprocess.run(["wsl.exe", "-d", project.WSL_DISTRO, "--", "sh", "-c", cmd], capture_output=True,
                              text=True, errors="replace", stdin=subprocess.DEVNULL)
    return subprocess.run(["sh", "-c", cmd], capture_output=True, text=True, errors="replace",
                          stdin=subprocess.DEVNULL)


def build_memcpy(so):
    """so: tools/gcc_memcpy.c, a memcpy safe on overlapping bytes, built for the old assembler's 32 bits by the
    host's gcc. It is written under a temporary name and renamed, so no compile ever loads half of one."""
    src = project.ROOT / "tools/gcc_memcpy.c"
    so.parent.mkdir(parents=True, exist_ok=True)
    tmp = so.with_name("%s.%d" % (so.name, os.getpid()))
    r = wsl("gcc -m32 -shared -fPIC -nostdlib -ffreestanding -fno-builtin -fno-tree-loop-distribute-patterns -O2"
            " -o %s %s" % (shlex.quote(linux_path(tmp)), shlex.quote(linux_path(src))))
    if r.returncode:
        tmp.unlink(missing_ok=True)
        sys.exit("%s%sgcc_memcpy.c: WSL's gcc can't build it (needs -m32: Debian's gcc and lib32gcc-s1)"
                 % (r.stdout, r.stderr))
    os.replace(tmp, so)


def compile(src, obj, module, flags, incs, asm_dir):
    """Compile src to obj with the module's GCC: incs are include folders, asm_dir the staged INCLUDE_ASM routines.
    Returns the CompletedProcess (its output is the compiler's messages)."""
    cc = project.compiler(module)[0]
    tool = project.COMPILERS[cc]
    # a (compiler, assembler) pair goes to gcc_cc.sh as COMPILER:ASSEMBLER
    tool = ":".join(linux_path(t) for t in tool) if isinstance(tool, tuple) else linux_path(tool)
    # ninja builds memcpy.so before any compile (its own edge); match.py and lint.py, one compile at a time, build
    # it here when it is missing or older than its source
    if not MEMCPY.exists() or MEMCPY.stat().st_mtime < (project.ROOT / "tools/gcc_memcpy.c").stat().st_mtime:
        build_memcpy(MEMCPY)
    args = [tool, linux_path(MEMCPY), linux_path(obj), linux_path(src), linux_path(asm_dir)]
    args += [linux_path(i) for i in incs] + ["--"] + list(flags)
    cmd = "sh %s %s" % (shlex.quote(linux_path(project.ROOT / "tools/gcc_cc.sh")), " ".join(map(shlex.quote, args)))
    return wsl(cmd)


if __name__ == "__main__":
    # python gcc.py OUT/gcc/memcpy.so: ninja's memcpy.so edge
    build_memcpy(Path(sys.argv[1]).resolve())
