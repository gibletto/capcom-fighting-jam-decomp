"""Write the stubs a host program needs: each name the game's objects use that neither they, the port's objects nor the
host's C library define.

usage: gen_stubs.py NM OUT.c [--underscore] [--list=FILE] [--data=FILE] GAME_OBJECT... -- PORT_OBJECT...
       (@FILE in place of objects: the objects FILE lists, one a line, past a command line's length)

Only the game's names are stubbed: the port's own must all be defined, and the rest of what they use is the host's C
library.

A routine's stub says once, on the log, that it was called, and returns 0. A name the replaced modules define as
data (--data's list, port/data/replaced_data.txt) must be the port's own: left undefined it stops the build, as a
stub can't know its size. --list writes the names stubbed, one a line, for the gates (a name that leaves the list has been
written).
"""
import subprocess
import sys

# the host's C library and its compiler's helpers have these
LIBC = {
    "abs", "atan2", "cosf", "exit", "free", "malloc", "memchr", "memcmp", "memcpy", "memmove", "memset", "printf",
    "sinf", "sprintf", "sqrt", "sqrtf", "strcat", "strchr", "strcmp", "strcpy", "strlen", "strncmp", "strncpy",
    "vsprintf", "floor", "floorf", "fabs", "fabsf", "atan", "atanf", "atan2f", "tanf", "acosf", "asinf", "powf",
    "sscanf", "strstr", "strcasecmp", "atoi", "atof", "atol", "strtol", "strtoul", "strtod", "rand", "srand",
    "vsnprintf", "snprintf", "puts", "putchar", "qsort", "strrchr", "toupper", "tolower", "sin", "cos", "pow", "fmod",
    "ldexp", "frexp", "modf", "ceil", "ceilf", "fmodf", "expf", "logf", "log", "exp", "acos", "asin", "tan",
    "strncat", "calloc", "realloc",
}


def symbols(nm, objects, underscore):
    """(defined, undefined, data): names defined in, used by, and defined as data in the objects"""
    defined, undefined, data = set(), set(), set()
    for i in range(0, len(objects), 100):
        out = subprocess.run([nm, "-g"] + objects[i:i + 100], capture_output=True, text=True, check=True).stdout
        for line in out.splitlines():
            parts = line.split()
            if len(parts) < 2 or line.endswith(":"):
                continue
            kind, name = parts[-2], parts[-1]
            if underscore:
                if not name.startswith("_"):
                    continue
                name = name[1:]
            if kind == "U":
                undefined.add(name)
            else:
                defined.add(name)
                if kind in "BDRSCGV":
                    data.add(name)
    return defined, undefined, data


def main():
    args = sys.argv[1:]
    underscore = "--underscore" in args
    lists = [a[len("--list="):] for a in args if a.startswith("--list=")]
    data = set()
    for path in (a[len("--data="):] for a in args if a.startswith("--data=")):
        with open(path) as f:
            data |= {line.strip() for line in f if line.strip() and not line.startswith("#")}
    args = [a for a in args if a != "--underscore" and not a.startswith(("--list=", "--data="))]
    nm, out = args[0], args[1]
    rest = []
    for a in args[2:]:
        if a.startswith("@"):
            with open(a[1:]) as f:
                rest += [line.strip() for line in f if line.strip()]
        else:
            rest.append(a)
    split = rest.index("--")
    game, port = rest[:split], rest[split + 1:]
    g_def, g_undef, _ = symbols(nm, game, underscore)
    p_def, p_undef, _ = symbols(nm, port, underscore)
    need = sorted(n for n in g_undef - g_def - p_def - LIBC if not n.startswith("__"))
    missing = [n for n in need if n in data]
    if missing:
        raise SystemExit("gen_stubs: the port must define the data %s" % " ".join(missing))
    with open(out, "w", newline="\n") as f:
        f.write("/* written by port/tools/gen_stubs.py: what the game uses and nothing defines yet */\n"
                "void host_stub(const char *name, int *said);\n\n")
        for n in need:
            f.write("int %s(void)\n{\n    static int said;\n    host_stub(\"%s\", &said);\n    return 0;\n}\n\n"
                    % (n, n))
    for path in lists:
        with open(path, "w", newline="\n") as f:
            f.write("".join(n + "\n" for n in need))
    print("%d stubs" % len(need))


if __name__ == "__main__":
    main()
