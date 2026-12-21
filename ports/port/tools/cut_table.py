"""cut_table.py CUTDATA OUT.c: the table cut_data.c fills the game's cut data from (the decomp's config cutdata.txt).

Each line names an array, where its bytes are in the user's program and their SHA-1. The sound banks' (snd/) are
the ones src/data/snd/src declares; the VU1 microcode's (vu/), which acrsdk/ps2/vutext.s defines on the PS2, are
defined here, for the packets that send it and the host's VU1."""

import sys


def main():
    cutdata, out = sys.argv[1], sys.argv[2]
    rows = []
    with open(cutdata, encoding="utf-8") as f:
        for line in f:
            parts = line.split()
            if len(parts) == 4 and parts[0].startswith(("snd/", "vu/")):
                rows.append((parts[0].split("/")[1], int(parts[1], 16), int(parts[2], 16), parts[3]))
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        f.write("/* written by port/tools/cut_table.py from %s: don't edit */\n" % cutdata.replace("\\", "/").split("/config/")[-1])
        f.write('#include "cut_table.h"\n\n')
        for name, _, size, _ in rows:
            if name.startswith("Vu1Code_"):
                f.write("unsigned int %s[%d] __attribute__((aligned(16)));\n" % (name, size // 4))
            else:
                f.write("extern char %s[];\n" % name)
        f.write("\nconst CUT_DATA cut_table[] = {\n")
        for name, adrs, size, sha in rows:
            f.write('    { "%s", (char *)%s, 0x%08X, 0x%X, "%s" },\n' % (name, name, adrs, size, sha))
        f.write("};\n\nconst int cut_count = %d;\n" % len(rows))


if __name__ == "__main__":
    main()
