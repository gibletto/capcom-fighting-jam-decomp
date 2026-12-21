"""The decomp's C files a host build compiles for a program, one a line, in the program's link order.

usage: game_sources.py DECOMP arcade|us|jp|eu

The program's LCF (fjmload.lcf, slus_209.50.lcf, slpm_657.94.lcf, sles_528.54.lcf) names its objects; of those the host keeps the game's own modules
(src/, its sound data, acrsdk/common, arcade/ or srcps2/, middleware/PS2/acrmw.c and the Capcom sound engine's EE
side). The rest, acrsdk/ps2 and the libraries, the port replaces (docs/HOST_NAMES.md).
"""
import re
import sys
from pathlib import Path

LCF = {"arcade": "fjmload.lcf", "us": "slus_209.50.lcf", "jp": "slpm_657.94.lcf", "eu": "sles_528.54.lcf"}
FOLDERS = ("src", "srcps2", "lib", "acrsdk", "arcade", "middleware", "sdk")
KEPT_DIRS = ("src/", "acrsdk/common/", "arcade/", "srcps2/")
# CSE's IOP link (eflSifRpc, emlRpcQueue) is the port's
KEPT = {"middleware/PS2/acrmw"} | {"middleware/PS2/CapSndEng/" + m for m in
                                   ("cse", "eflSpuMap", "emlMemMap", "emlRefPhd", "emlSndDrv", "emlTSB")}


def main():
    decomp, program = Path(sys.argv[1]), sys.argv[2]
    sources = {}
    for folder in FOLDERS:
        for p in sorted((decomp / folder).rglob("*")):
            if p.suffix in (".c", ".s"):
                sources[p.stem] = p.relative_to(decomp).with_suffix("").as_posix()
    lcf = (decomp / LCF[program]).read_text(encoding="utf-8")
    for stem in dict.fromkeys(re.findall(r"^\s*(\S+)\.o \(", lcf, re.M)):
        module = sources.get(stem)
        if module is None:
            raise SystemExit("game_sources: %s links %s.o, and the decomp has no source for it" % (LCF[program], stem))
        if module in KEPT or module.startswith(KEPT_DIRS):
            print(module + ".c")


main()
