"""Assemble a hand-written MW module (crt0, flps2asm): python tools/mwas.py SRC.s OUT.o

MW's own assembler, asm_r5900_elf ("MW GAS R5900 Assembler" in CFE's debug information), under wibo like the
compiler and the linker (WSL on Windows). Without debug information: FJMLOAD keeps none. It runs in build/inc, so
an .incbin names a file tools/cutdata.py cuts there from the user's FJMLOAD (the VU1 microcode).
"""
import os
import shlex
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ld import linux_path  # noqa: E402
from project import GENERATED, MWAS, WIBO, WSL_DISTRO  # noqa: E402


def main():
    src, out = Path(sys.argv[1]), Path(sys.argv[2])
    out.parent.mkdir(parents=True, exist_ok=True)
    out.unlink(missing_ok=True)  # so a failed assembly leaves no old object behind
    args = [linux_path(WIBO), linux_path(MWAS), "-nodebug", "-o", linux_path(out), linux_path(src)]
    GENERATED.mkdir(parents=True, exist_ok=True)
    cmd = "cd %s && %s" % (shlex.quote(linux_path(GENERATED)), " ".join(map(shlex.quote, args)))
    if os.name == "nt":
        r = subprocess.run(["wsl.exe", "-d", WSL_DISTRO, "--", "sh", "-c", cmd])
    else:
        r = subprocess.run(["sh", "-c", cmd])
    sys.exit(r.returncode or not out.exists())


if __name__ == "__main__":
    main()
