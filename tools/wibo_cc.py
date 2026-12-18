"""Run mwccps2 under wibo, with mwccps2's own arguments: python tools/wibo_cc.py ARGS...

It runs the build FJM_CC names (3.0b50 by default; tools/match.py sets it for a module config/compilers.txt pins).
Like the linker it runs under decompals' wibo, which needs Linux: on Windows that is WSL (FJM_WSL_DISTRO, default
Debian). Windows paths in the arguments, and MWCIncludes, become WSL paths.
tools/wibo_cc.bat gives mwccgap something to run in the compiler's place.
"""
import os
import re
import shlex
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ld import linux_path  # noqa: E402
from project import MWCC_EXE, WIBO  # noqa: E402

WINDOWS_PATH = re.compile(r"^(-[A-Za-z]+)?([A-Za-z]:[\\/].*)$")


def wsl_arg(a):
    m = WINDOWS_PATH.match(a)
    return (m[1] or "") + linux_path(m[2]) if m else a


def main():
    args = [linux_path(WIBO), linux_path(MWCC_EXE)] + [wsl_arg(a) for a in sys.argv[1:]]
    inc = os.environ.get("MWCIncludes")
    cmd = ("MWCIncludes=%s " % shlex.quote(linux_path(inc)) if inc else "") + " ".join(map(shlex.quote, args))
    cmd = "cd %s && %s" % (shlex.quote(linux_path(Path.cwd())), cmd)
    if os.name == "nt":
        r = subprocess.run(["wsl.exe", "-d", os.environ.get("FJM_WSL_DISTRO", "Debian"), "--", "sh", "-c", cmd])
    else:
        r = subprocess.run(["sh", "-c", cmd])
    sys.exit(r.returncode)


if __name__ == "__main__":
    main()
