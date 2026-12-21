"""The decomp's eeregs.h for a host: python host_eeregs.py EEREGS_H OUT

Each register's address, ((type *)0xADDR), becomes EE_REG(type, 0xADDR): the host's copy of it in host_ee_regs
(port/game/host_main.c), a quadword for each register of the two blocks they sit in (0x10000000 and 0x12000000), so
that it's still a constant. The decomp's own text stays as it is: gcc 2.96 builds the PS2 programs' CRI libraries
from it, and any change to it moves their code. The result keeps the original's guard, so included first it stands
in for it.
"""
import re
import sys

src, out = sys.argv[1], sys.argv[2]
text = open(src, newline="").read()
text, n = re.subn(r"\(\(([^()]*?) \*\)(0x[0-9A-Fa-f]{8})\)", r"EE_REG(\1, \2)", text)
if n < 70 or re.search(r"\*\)0x[0-9A-Fa-f]{8}", text):
    raise SystemExit("host_eeregs.py: %s has registers in a form this doesn't know (%d made host copies)" % (src, n))
include = '#include "eetypes.h"\n'
if include not in text:
    raise SystemExit("host_eeregs.py: no %r in %s" % (include.strip(), src))
text = text.replace(include, include + """
/* made by port/tools/host_eeregs.py from the decomp's eeregs.h: a register at adrs, of type, is the host's copy of
   it */
extern unsigned int host_ee_regs[2][4096][4];
#define EE_REG(type, adrs) ((type *)host_ee_regs[((adrs) >> 25) & 1][((adrs) >> 4) & 0xFFF])
""", 1)
try:
    if open(out, newline="").read() == text:
        sys.exit(0)  # unchanged: leave its time alone, so nothing rebuilds
except OSError:
    pass
with open(out, "w", newline="") as f:
    f.write(text)
