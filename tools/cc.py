"""Compile one module for the build: python tools/cc.py SRC OUT.o (tools/match.py compiles the same way).

SRC is a C file, or a GCC library's module written in assembler, which its toolchain's driver assembles. It also
writes OUT.o.d, the headers the file includes (directly or not), so ninja rebuilds it when one changes.
"""
import os
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
# ninja passes no environment on, so the build folder comes from where the object goes: FOLDER/obj/...
if __name__ == "__main__":
    os.environ["FJM_OUT"] = str(next(p.parent for p in Path(sys.argv[2]).resolve().parents if p.name == "obj"))
import cutdata  # noqa: E402
import gcc  # noqa: E402
import project  # noqa: E402  (toolchain paths and flags: one place for the build and tools/match.py)
from project import ROOT  # noqa: E402

MWCC = project.MWCC
MWCCGAP = project.MWCCGAP
AS = Path(str(project.BINUTILS) + "as.exe")
CFLAGS = ["-c"] + project.CFLAGS.split()

INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


# INCLUDE_ASM's routines: build/asm/nonmatchings for the main build, FJM_OUT/asm/nonmatchings for a worker's, so a
# worker never writes into the shared split
NONMATCHINGS = project.OUT / "asm/nonmatchings"


def cut_asm(module):
    """Write NONMATCHINGS/MODULE/NAME.s for each routine in splat's module file. A module the split already gives
    to C has no module file: splat writes those routines into build/asm/nonmatchings itself, and each loses the
    sized NAME.NON_MATCHING symbol (the linker would count the routine twice) and the padding after it."""
    src = project.ASM / (module + ".s")
    out = NONMATCHINGS / module
    # the module's own statics are NAME__MODULE in symbols.txt but NAME in its C, where the asm must find them
    own = re.compile(r"\b(\w+)__%s\b" % re.escape(module.split("/")[-1]))
    if not src.exists():
        out.mkdir(parents=True, exist_ok=True)
        for f in (project.ASM / "nonmatchings" / module).glob("*.s"):
            lines = f.read_text().splitlines()
            keep = [own.sub(r"\1", ln) for ln in lines if not ln.startswith("nonmatching ")]
            end = next((i for i, ln in enumerate(keep) if ln.startswith("endlabel")), len(keep) - 1)
            text = "\n".join(keep[:end + 1]) + "\n"
            if not (out / f.name).exists() or (out / f.name).read_text() != text:
                (out / f.name).write_text(text)
        return
    out.mkdir(parents=True, exist_ok=True)
    cur, lines = None, []
    for line in src.read_text().splitlines():
        m = re.match(r"(?:nonmatching|glabel) (\w+)", line)
        if m and line.startswith("glabel"):
            cur, lines = m.group(1), [line]
        elif cur:
            lines.append(own.sub(r"\1", line))
            if line.startswith("endlabel"):
                (out / (cur + ".s")).write_text(".set noat\n.set noreorder\n\n" + "\n".join(lines) + "\n")
                cur = None


def compile_c(src, obj):
    obj.parent.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, MWCIncludes=str(ROOT / "include"))
    text = src.read_text(encoding="utf-8", errors="replace")  # Shift-JIS sources (msg_tblNN_j) too
    incs = ["-I" + str(src.parent), "-I" + str(ROOT / "include"), "-I" + str(project.GENERATED)]
    generated = cutdata.generated(text)
    for inc in generated:
        cutdata.cut(inc)
    folders = set(re.findall(r'^\s*INCLUDE_ASM\(\s*"([^"]+)"', text, re.M))
    module = Path(src).resolve().relative_to(ROOT).with_suffix("").as_posix()
    cc, flags = project.compiler(module)
    if cc != "mwcc":  # a GCC module: one .text in source order, so none of MW's reordering below
        for folder in folders:
            cut_asm(folder)
        dirs = [src.parent, ROOT / "include"] + ([project.GENERATED] if generated else [])
        r = gcc.compile(src, obj, module, list(flags) + project.DEFINES, dirs,
                        gcc.stage_asm(module, NONMATCHINGS, folders))
        if r.returncode or not obj.exists():
            sys.stdout.write(r.stdout + r.stderr)
            raise SystemExit("compile failed: %s" % src)
        if r.stdout.strip() or r.stderr.strip():
            sys.stdout.write(r.stdout + r.stderr)
        unbias_pc16(obj)
        return
    build = project.mwcc_build(module)
    env["FJM_CC"] = build  # tools/wibo_cc.py runs the build this names
    mwcc = project.mwcc(build)[0]
    first = project.compiled_after(module)
    if first and folders:
        raise SystemExit("%s: compiled after %s in one run, so it can't INCLUDE_ASM" % (src, first))
    if folders:
        for folder in folders:
            cut_asm(folder)
        # mwccgap adds -c, and -EL for the assembler
        cmd = [sys.executable, str(ROOT / "tools/mwccgap_win.py"), str(MWCCGAP), str(src), str(obj), "--mwcc-path", str(mwcc),
               "--as-path", str(AS), "--as-march", "r5900", "--as-mabi", "eabi", "--as-flags", "-G0",
               "--asm-dir-prefix", str(NONMATCHINGS),
               "--macro-inc-path", str(ROOT / "include/macro.inc")] + CFLAGS[1:] + incs
    else:
        run = [sys.executable, str(mwcc)] if mwcc.suffix == ".py" else [str(mwcc)]
        cmd = run + CFLAGS + incs + ["-o", str(obj), str(src)]
    if first:
        r = compile_after(run + CFLAGS + incs, ROOT / (first + ".c"), src, obj, env)
    else:
        r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace", cwd=ROOT,
                           stdin=subprocess.DEVNULL)
    if r.returncode or not obj.exists():
        sys.stdout.write(r.stdout + r.stderr)
        raise SystemExit("compile failed: %s" % src)
    if r.stdout.strip() or r.stderr.strip():
        sys.stdout.write(r.stdout + r.stderr)
    if folders:
        reorder_text(obj, source_order(text))
        unbias_pc16(obj)


def compile_after(run, first, src, obj, env):
    """Compile src in the same run of mwccps2 as first, after it (project.compiled_after). The compiler writes both
    files' objects into the folder -o names; src's is the one kept."""
    for inc in cutdata.generated(first.read_text(encoding="utf-8", errors="replace")):
        cutdata.cut(inc)
    with tempfile.TemporaryDirectory(dir=obj.parent) as tmp:
        r = subprocess.run(run + ["-I" + str(first.parent), "-o", tmp, str(first), str(src)], env=env,
                           capture_output=True, text=True, errors="replace", cwd=ROOT, stdin=subprocess.DEVNULL)
        made = Path(tmp) / (src.stem + ".o")
        if made.exists() and not r.returncode:
            os.replace(made, obj)
        elif not r.returncode:
            r.returncode = 1
    return r


def unbias_pc16(path):
    """Take the PC+4 bias (-1) GNU as leaves in an R_MIPS_PC16 branch to a global label out of the instruction:
    mwldps2 applies it a second time. MW's own objects have no such relocations; asm modules and INCLUDE_ASM's
    routines (a switch case's jlabel is global) do."""
    d = bytearray(path.read_bytes())
    shoff, = struct.unpack_from("<I", d, 0x20)
    shnum, = struct.unpack_from("<H", d, 0x30)
    secs = [struct.unpack_from("<10I", d, shoff + 40 * i) for i in range(shnum)]
    for s in secs:
        if s[1] != 9:  # SHT_REL
            continue
        target = secs[s[7]]
        for o in range(s[4], s[4] + s[5], 8):
            r_off, info = struct.unpack_from("<II", d, o)
            if info & 0xFF == 10:  # R_MIPS_PC16
                p = target[4] + r_off
                w, = struct.unpack_from("<I", d, p)
                struct.pack_into("<I", d, p, (w & 0xFFFF0000) | ((w + 1) & 0xFFFF))
    path.write_bytes(d)


DEFINITION = re.compile(r"^(?:static\s+)?(?:inline\s+)?\w[\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*\{", re.M)
INCLUDED = re.compile(r'^\s*INCLUDE_ASM\(\s*"[^"]+"\s*,\s*(\w+)\s*\)', re.M)


def source_order(text):
    """the routines of a C file, defined or INCLUDE_ASM'd, in the order the file has them"""
    found = [(m.start(), m[1]) for m in DEFINITION.finditer(text)] + [(m.start(), m[1]) for m in INCLUDED.finditer(text)]
    return [n for _, n in sorted(found)]


def reorder_text(path, order):
    """Put the routines of an object in the order -inline deferred gives a file that is all C: the reverse of the
    source. mwccgap's stand-ins for INCLUDE_ASM'd routines are asm functions, which MW emits at once, ahead of the
    deferred C ones. Only the section headers move (and the indices that name them); the bytes stay put."""
    d = bytearray(path.read_bytes())
    shoff, shentsize, shnum = struct.unpack_from("<I", d, 0x20)[0], *struct.unpack_from("<HH", d, 0x2E)
    hdr = [bytes(d[shoff + i * shentsize:shoff + (i + 1) * shentsize]) for i in range(shnum)]
    typ = [struct.unpack_from("<I", h, 4)[0] for h in hdr]
    symtab = typ.index(2)
    so, ss = struct.unpack_from("<II", hdr[symtab], 16)
    func_of = {}
    for o in range(so, so + ss, 16):
        info, shndx = d[o + 12], struct.unpack_from("<H", d, o + 14)[0]
        # a routine starts its section; an alabel (a second entry inside an INCLUDE_ASM'd one) doesn't
        if info & 0xF == 2 and shndx and struct.unpack_from("<I", d, o + 4)[0] == 0:
            name_off = struct.unpack_from("<I", d, o)[0]
            stro = struct.unpack_from("<I", hdr[struct.unpack_from("<I", hdr[symtab], 24)[0]], 16)[0]
            func_of[shndx] = bytes(d[stro + name_off:d.index(0, stro + name_off)]).decode()
    rank = {n: k for k, n in enumerate(reversed(order))}
    slots = sorted(func_of)
    missing = [func_of[i] for i in slots if func_of[i] not in rank]
    if missing:
        raise SystemExit("%s: can't find %s in the source to order the text" % (path.name, ", ".join(missing)))
    want = sorted(slots, key=lambda i: rank[func_of[i]])
    new_of = {old: new for new, old in zip(slots, want)}
    if all(o == n for o, n in new_of.items()):
        return
    for old, new in new_of.items():
        d[shoff + new * shentsize:shoff + (new + 1) * shentsize] = hdr[old]
    remap = lambda i: new_of.get(i, i)
    for i in range(shnum):  # only routines' sections move: a relocation section keeps its index
        if typ[i] in (4, 9):  # RELA, REL: sh_info names the section they apply to
            struct.pack_into("<I", d, shoff + i * shentsize + 28, remap(struct.unpack_from("<I", hdr[i], 28)[0]))
    for o in range(so, so + ss, 16):
        shndx = struct.unpack_from("<H", d, o + 14)[0]
        if 0 < shndx < 0xFF00:
            struct.pack_into("<H", d, o + 14, remap(shndx))
    path.write_bytes(bytes(d))




def headers(src):
    """the project headers src includes, followed through each header"""
    seen, todo = [], [Path(src)]
    while todo:
        at = todo.pop()
        text = at.read_text(encoding="utf-8", errors="replace")
        for name in INCLUDE.findall(text):
            # as the compiler looks: beside the including file, beside the C file, then include/
            h = next((d / name for d in (at.parent, Path(src).parent, ROOT / "include") if (d / name).exists()), None)
            if h is not None and h not in seen:
                seen.append(h)
                todo.append(h)
    return seen


def main():
    sys.stdout.reconfigure(errors="replace")  # a Shift-JIS source's lines in the compiler's messages
    src, out = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    compile_c(src, out)
    deps = headers(src)
    first = project.compiled_after(src.relative_to(ROOT).with_suffix("").as_posix())
    if first:  # the file the same run compiles ahead of it, and that file's headers
        first = ROOT / (first + ".c")
        deps += [h for h in [first] + headers(first) if h not in deps]
    deps = " ".join(Path(os.path.relpath(h)).as_posix() for h in deps)
    Path(str(out) + ".d").write_text("%s: %s\n" % (Path(os.path.relpath(out)).as_posix(), deps), encoding="utf-8")


if __name__ == "__main__":
    main()
