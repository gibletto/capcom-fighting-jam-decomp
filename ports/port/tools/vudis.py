"""vudis.py BLOB [BLOB...]: VU1 microcode as the game's Vu1Code_* packets carry it, disassembled.

A blob is a DMA packet (a ret tag, VIF NOPs and MPGs): each MPG's instructions are listed at their VU1 address,
lower and upper side by side, with the I, E, M, D and T bits."""

import struct
import sys

FIELDS = "xyzw"


def dest(op):
    d = (op >> 21) & 15
    return "".join(FIELDS[i] for i in range(4) if d & (8 >> i))


def bc(op):
    return FIELDS[op & 3]


def upper(op):
    ft, fs, fd = (op >> 16) & 31, (op >> 11) & 31, (op >> 6) & 31
    d = dest(op)
    c = op & 0x3F
    names = ["ADD", "SUB", "MADD", "MSUB", "MAX", "MINI", "MUL"]
    if c < 0x1C:
        return "%s%s.%s vf%d, vf%d, vf%d%s" % (names[c >> 2], bc(op), d, fd, fs, ft, bc(op))
    simple = {0x1C: ("MULq", "q"), 0x1D: ("MAXi", "i"), 0x1E: ("MULi", "i"), 0x1F: ("MINIi", "i"),
              0x20: ("ADDq", "q"), 0x21: ("MADDq", "q"), 0x22: ("ADDi", "i"), 0x23: ("MADDi", "i"),
              0x24: ("SUBq", "q"), 0x25: ("MSUBq", "q"), 0x26: ("SUBi", "i"), 0x27: ("MSUBi", "i")}
    if c in simple:
        n, r = simple[c]
        return "%s.%s vf%d, vf%d, %s" % (n, d, fd, fs, r)
    full = {0x28: "ADD", 0x29: "MADD", 0x2A: "MUL", 0x2B: "MAX", 0x2C: "SUB", 0x2D: "MSUB", 0x2E: "OPMSUB",
            0x2F: "MINI"}
    if c in full:
        return "%s.%s vf%d, vf%d, vf%d" % (full[c], d, fd, fs, ft)
    if c >= 0x3C:
        x = ((op >> 6) & 0x1F) * 4 + (op & 3)
        if x < 0x10:
            return "%sA%s.%s ACC, vf%d, vf%d%s" % (["ADD", "SUB", "MADD", "MSUB"][x >> 2], bc(op), d, fs, ft, bc(op))
        if 0x10 <= x < 0x18:
            n = ["ITOF0", "ITOF4", "ITOF12", "ITOF15", "FTOI0", "FTOI4", "FTOI12", "FTOI15"][x - 0x10]
            return "%s.%s vf%d, vf%d" % (n, d, ft, fs)
        if 0x18 <= x < 0x1C:
            return "MULA%s.%s ACC, vf%d, vf%d%s" % (bc(op), d, fs, ft, bc(op))
        sp = {0x1C: "MULAq.%s ACC, vf%d, q", 0x1E: "MULAi.%s ACC, vf%d, i", 0x20: "ADDAq.%s ACC, vf%d, q",
              0x21: "MADDAq.%s ACC, vf%d, q", 0x22: "ADDAi.%s ACC, vf%d, i", 0x23: "MADDAi.%s ACC, vf%d, i",
              0x24: "SUBAq.%s ACC, vf%d, q", 0x25: "MSUBAq.%s ACC, vf%d, q", 0x26: "SUBAi.%s ACC, vf%d, i",
              0x27: "MSUBAi.%s ACC, vf%d, i"}
        if x in sp:
            return sp[x] % (d, fs)
        if x == 0x1D:
            return "ABS.%s vf%d, vf%d" % (d, ft, fs)
        if x == 0x1F:
            return "CLIP.xyz vf%d, vf%d.w" % (fs, ft)
        full = {0x28: "ADDA", 0x29: "MADDA", 0x2A: "MULA", 0x2C: "SUBA", 0x2D: "MSUBA", 0x2E: "OPMULA"}
        if x in full:
            return "%s.%s ACC, vf%d, vf%d" % (full[x], d, fs, ft)
        if x == 0x2F:
            return "NOP"
    return "upper?%08X" % op


def sext(v, bits):
    m = 1 << (bits - 1)
    return (v ^ m) - m


def lower(op, pc):
    opc = op >> 25
    it, is_, id_ = (op >> 16) & 31, (op >> 11) & 31, (op >> 6) & 31
    imm11 = sext(op & 0x7FF, 11)
    d = dest(op)
    if opc == 0x00:
        return "LQ.%s vf%d, %d(vi%d)" % (d, it, imm11, is_)
    if opc == 0x01:
        return "SQ.%s vf%d, %d(vi%d)" % (d, is_, imm11, it)
    if opc == 0x04:
        return "ILW.%s vi%d, %d(vi%d)" % (d, it, imm11, is_)
    if opc == 0x05:
        return "ISW.%s vi%d, %d(vi%d)" % (d, it, imm11, is_)
    if opc in (0x08, 0x09):
        imm15 = (op & 0x7FF) | ((op >> 10) & 0x7800)
        return "%s vi%d, vi%d, 0x%X" % ("IADDIU" if opc == 8 else "ISUBIU", it, is_, imm15)
    fc = {0x10: "FCEQ", 0x11: "FCSET", 0x12: "FCAND", 0x13: "FCOR"}
    if opc in fc:
        return "%s vi1, 0x%06X" % (fc[opc], op & 0xFFFFFF)
    fs_ = {0x14: "FSEQ", 0x15: "FSSET", 0x16: "FSAND", 0x17: "FSOR"}
    if opc in fs_:
        return "%s vi%d, 0x%03X" % (fs_[opc], it, (op & 0x7FF) | ((op >> 10) & 0x800))
    fm = {0x18: "FMEQ", 0x1A: "FMAND", 0x1B: "FMOR"}
    if opc in fm:
        return "%s vi%d, vi%d" % (fm[opc], it, is_)
    if opc == 0x1C:
        return "FCGET vi%d" % it
    if opc in (0x20, 0x21):
        t = pc + 1 + imm11
        return ("B L%03X" % t) if opc == 0x20 else ("BAL vi%d, L%03X" % (it, t))
    if opc == 0x24:
        return "JR vi%d" % is_
    if opc == 0x25:
        return "JALR vi%d, vi%d" % (it, is_)
    br = {0x28: "IBEQ", 0x29: "IBNE", 0x2C: "IBLTZ", 0x2D: "IBGTZ", 0x2E: "IBLEZ", 0x2F: "IBGEZ"}
    if opc in br:
        t = pc + 1 + imm11
        if opc in (0x28, 0x29):
            return "%s vi%d, vi%d, L%03X" % (br[opc], it, is_, t)
        return "%s vi%d, L%03X" % (br[opc], is_, t)
    if opc != 0x40:
        return "lower?%08X" % op
    c = op & 0x3F
    if c == 0x30:
        return "IADD vi%d, vi%d, vi%d" % (id_, is_, it)
    if c == 0x31:
        return "ISUB vi%d, vi%d, vi%d" % (id_, is_, it)
    if c == 0x32:
        return "IADDI vi%d, vi%d, %d" % (it, is_, sext(id_, 5))
    if c == 0x34:
        return "IAND vi%d, vi%d, vi%d" % (id_, is_, it)
    if c == 0x35:
        return "IOR vi%d, vi%d, vi%d" % (id_, is_, it)
    if (c & 0x3C) != 0x3C:
        return "lower?%08X" % op
    x = ((op >> 6) & 0x1F) * 4 + (op & 3)
    fsf, ftf = FIELDS[(op >> 21) & 3], FIELDS[(op >> 23) & 3]
    t = {
        0x30: "MOVE.%s vf%d, vf%d" % (d, it, is_), 0x31: "MR32.%s vf%d, vf%d" % (d, it, is_),
        0x34: "LQI.%s vf%d, (vi%d++)" % (d, it, is_), 0x35: "SQI.%s vf%d, (vi%d++)" % (d, is_, it),
        0x36: "LQD.%s vf%d, (--vi%d)" % (d, it, is_), 0x37: "SQD.%s vf%d, (--vi%d)" % (d, is_, it),
        0x38: "DIV Q, vf%d%s, vf%d%s" % (is_, fsf, it, ftf), 0x39: "SQRT Q, vf%d%s" % (it, ftf),
        0x3A: "RSQRT Q, vf%d%s, vf%d%s" % (is_, fsf, it, ftf), 0x3B: "WAITQ",
        0x3C: "MTIR vi%d, vf%d%s" % (it, is_, fsf), 0x3D: "MFIR.%s vf%d, vi%d" % (d, it, is_),
        0x3E: "ILWR.%s vi%d, (vi%d)" % (d, it, is_), 0x3F: "ISWR.%s vi%d, (vi%d)" % (d, it, is_),
        0x40: "RNEXT.%s vf%d, R" % (d, it), 0x41: "RGET.%s vf%d, R" % (d, it), 0x42: "RINIT R, vf%d%s" % (is_, fsf),
        0x43: "RXOR R, vf%d%s" % (is_, fsf), 0x64: "MFP.%s vf%d, P" % (d, it), 0x68: "XTOP vi%d" % it,
        0x69: "XITOP vi%d" % it, 0x6C: "XGKICK vi%d" % is_, 0x70: "ESADD P, vf%d" % is_,
        0x71: "ERSADD P, vf%d" % is_, 0x72: "ELENG P, vf%d" % is_, 0x73: "ERLENG P, vf%d" % is_,
        0x74: "EATANxy P, vf%d" % is_, 0x75: "EATANxz P, vf%d" % is_, 0x76: "ESUM P, vf%d" % is_,
        0x78: "ESQRT P, vf%d%s" % (is_, fsf), 0x79: "ERSQRT P, vf%d%s" % (is_, fsf),
        0x7A: "ERCPR P, vf%d%s" % (is_, fsf), 0x7B: "WAITP", 0x7C: "ESIN P, vf%d%s" % (is_, fsf),
        0x7D: "EATAN P, vf%d%s" % (is_, fsf), 0x7E: "EEXP P, vf%d%s" % (is_, fsf),
    }.get(x)
    if x == 0x30 and op == 0x8000033C:
        return "NOP"
    return t or "lower?%08X" % op


def code_of(blob):
    """The (address, lower, upper) instructions the blob's MPGs load."""
    out = []
    i = 0
    words = struct.unpack("<%dI" % (len(blob) // 4), blob)
    n = 2  # the DMA tag's VIF codes are words 2 and 3 of its quadword
    pos = 2
    while pos < len(words):
        w = words[pos]
        cmd = (w >> 24) & 0x7F
        pos += 1
        if cmd == 0x4A:
            num = (w >> 16) & 0xFF or 256
            adr = w & 0xFFFF
            for k in range(num):
                out.append((adr + k, words[pos], words[pos + 1]))
                pos += 2
        elif cmd in (0x00, 0x10, 0x11, 0x13):
            continue
        else:
            break
    return out


def main():
    for path in sys.argv[1:]:
        blob = open(path, "rb").read()
        print("; %s" % path)
        for adr, lo, hi in code_of(blob):
            bits = "".join(c if hi & m else "-" for c, m in zip("IEMDT", (1 << 31, 1 << 30, 1 << 29, 1 << 28, 1 << 27)))
            lo_text = ("I = %g" % struct.unpack("<f", struct.pack("<I", lo))[0]) if hi & (1 << 31) else lower(lo, adr)
            print("L%03X %s  %-36s %s" % (adr, bits, upper(hi & 0x07FFFFFF), lo_text))
        print()


if __name__ == "__main__":
    main()
