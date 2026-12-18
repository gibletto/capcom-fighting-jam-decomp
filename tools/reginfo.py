"""Write the object that carries FJMLOAD's .reginfo: python tools/reginfo.py OUT.o

mwldps2 ORs every input's .reginfo register masks and writes _gp as the gp value. MW's objects carry none and
the GCC objects only the registers their own code uses, so this object gives the program's masks: every GPR but
zero and k1, every FPR (SCE's crt0, built with GNU as, would have given them).
"""
import struct
import sys
from pathlib import Path

GPRMASK, CPR1MASK = 0xF7FFFFFE, 0xFFFFFFFF
EF_MIPS = 0x20924000  # mips3, eabi64, 5900: GNU as's flags for the EE
SHT_MIPS_REGINFO = 0x70000006


def main():
    out = Path(sys.argv[1])
    out.parent.mkdir(parents=True, exist_ok=True)
    reginfo = struct.pack("<6I", GPRMASK, 0, CPR1MASK, 0, 0, 0)
    # mwldps2 crashes on an object without a symbol table, hence the marker symbol
    symtab = bytes(16) + struct.pack("<IIIBBH", 1, 0, 0, 0x10, 0, 0xFFF1)  # global, absolute, 0
    strtab = b"\0__reginfo_marker\0"
    shstrtab = b"\0.reginfo\0.symtab\0.strtab\0.shstrtab\0"
    body = reginfo + symtab + strtab + shstrtab
    offs = [52, 52 + len(reginfo), 52 + len(reginfo) + len(symtab), 52 + len(reginfo) + len(symtab) + len(strtab)]
    shoff = 52 + len(body)
    shoff += -shoff % 4
    sections = [
        bytes(40),
        struct.pack("<10I", 1, SHT_MIPS_REGINFO, 0, 0, offs[0], len(reginfo), 0, 0, 1, 1),
        struct.pack("<10I", 10, 2, 0, 0, offs[1], len(symtab), 3, 1, 4, 16),
        struct.pack("<10I", 18, 3, 0, 0, offs[2], len(strtab), 0, 0, 1, 0),
        struct.pack("<10I", 26, 3, 0, 0, offs[3], len(shstrtab), 0, 0, 1, 0),
    ]
    header = b"\x7fELF\x01\x01\x01" + bytes(9) + struct.pack(
        "<HHIIIIIHHHHHH", 1, 8, 1, 0, 0, shoff, EF_MIPS, 52, 0, 0, 40, len(sections), 4)
    data = header + body
    out.write_bytes(data + bytes(shoff - len(data)) + b"".join(sections))


if __name__ == "__main__":
    main()
