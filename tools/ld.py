"""Link with mwldps2: python tools/ld.py OUT.elf MAP LCF RSP (RSP lists the objects, one per line; run in build/).

The linker runs under decompals' wibo, which needs Linux: on Windows that is WSL
(FJM_WSL_DISTRO, default Debian). -keeplocal off gives FJMLOAD's stripped layout directly.
"""
import os
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from project import MWLD, WIBO  # noqa: E402


def linux_path(p):
    p = Path(p).resolve()
    if os.name != "nt":
        return p.as_posix()
    return "/mnt/%s%s" % (p.drive[0].lower(), p.as_posix()[2:])


def main():
    out, map_, lcf, rsp = sys.argv[1:5]
    objs = Path(rsp).read_text().split()
    cmd = "MWCIncludes=. %s %s -nostdlib -main _start -keeplocal off -map -o %s %s %s" % (
        linux_path(WIBO), linux_path(MWLD), out, linux_path(lcf), " ".join(objs))
    script = Path("link.sh")
    script.write_text("#!/bin/sh\ncd %s && %s\n" % (linux_path(Path.cwd()), cmd), newline="\n")
    if os.name == "nt":
        r = subprocess.run(["wsl.exe", "-d", os.environ.get("FJM_WSL_DISTRO", "Debian"), "--", "sh",
                            linux_path(script)])
    else:
        r = subprocess.run(["sh", str(script)])
    xmap = Path(out + ".xMAP")
    if xmap.exists():
        xmap.replace(map_)
    sys.exit(r.returncode)


if __name__ == "__main__":
    main()
