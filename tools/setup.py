"""Take the game's program out of the user's copy and check it.

python tools/setup.py
Reads fghtjam.zip (MAME's set) from rom/ (or roms/), finds jam1vera.ic002 (a PS2 memory card image) and writes
its FJMLOAD to build/orig/FJMLOAD.

python tools/setup.py --target ps2us [IMAGE]   (or ps2jp: SLPM_657.94, the Japanese disc of Capcom Fighting Jam;
ps2eu: SLES_528.54, the European disc of Capcom Fighting Evolution)
Reads the US PS2 disc of Capcom Fighting Evolution (SLUS-20950): IMAGE, else the disc image in rom/ (or roms/) that
boots SLUS_209.50 (an .iso, a .bin of 2048- or 2352-byte sectors or the .cue naming it, or a CD or DVD CHD, which
needs MAME's chdman), and writes that program to build/orig/SLUS_209.50, and the image's path to
build/orig/SLUS_209.50.disc for the build's disc image (tools/ps2disc.py). Another PS2 target reads its own disc
the same way.

The build takes only the game's data from the program (the sound banks and the VU1 microcode, tools/cutdata.py).
All of the Japanese and European programs' data is in the arcade's FJMLOAD too, so ps2jp and ps2eu can take it
from the arcade card instead: with IMAGE fghtjam.zip, or with no disc image of theirs in rom/, setup.py writes the
card's FJMLOAD to build/orig/FJMLOAD and checks each piece of the target's data against its SHA-1 in the target's
cutdata.txt. The build then checks the program against its known SHA-1, and writes no disc image. Two of the US
program's sound banks differ from the arcade's, so ps2us needs its disc.
"""
import hashlib
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from project import ROOT, TARGET, TARGETS  # noqa: E402
from ps2mc import Card  # noqa: E402

ROMS = (ROOT / "rom", ROOT / "roms")  # where the user's copies go (rom/ in the public tree)


def rom_zip():
    """the user's fghtjam.zip"""
    for d in ROMS:
        if (d / "fghtjam.zip").exists():
            return d / "fghtjam.zip"
    raise SystemExit("setup: put MAME's fghtjam.zip in rom/")


def disc_image(path=None):
    """the disc image at path, else the one in rom/ that boots the target's program"""
    import ps2disc  # the PS2 targets' disc reader (the arcade's build from source has none)
    if path:
        images = [Path(path)]
    else:
        found = [p for d in ROMS for p in sorted(d.glob("*"))]
        images = [p for p in found if p.suffix.lower() in (".chd", ".iso", ".cue")]
        cued = {ps2disc.cue_file(p).name.lower() for p in images if p.suffix.lower() == ".cue"}
        images += [p for p in found if p.suffix.lower() == ".bin" and p.name.lower() not in cued]
    booted = []
    for p in images:
        try:
            image = ps2disc.open_image(p)
            name = ps2disc.boot_program(image)
        except SystemExit as e:  # not a PS2 disc
            booted.append("%s: %s" % (p.name, e))
            continue
        if name == TARGET.program:
            return image
        booted.append("%s boots %s" % (p.name, name))
    raise SystemExit("setup: no disc image that boots %s (%s): put it in rom/ (.iso, .bin/.cue or .chd), or name it: "
                     "python tools/setup.py --target %s IMAGE"
                     % (TARGET.program, "; ".join(booted) or "none in rom/", TARGET.name))


def card_program(path=None):
    """the arcade's FJMLOAD, from the security card in fghtjam.zip (path, else the user's in rom/)"""
    z = zipfile.ZipFile(path or rom_zip())
    card = Card(z.read("jam1vera.ic002"))
    files = {p: (length, cl) for kind, p, length, cl in card.walk() if kind == "file"}
    length, cl = files["/FJMLOAD"]
    return card.read(cl, length)


def write(target, data):
    """the target's program to build/orig/, checked against its SHA-1"""
    out = target.orig
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(data)
    h = hashlib.sha1(data).hexdigest()
    ok = h == target.sha1
    print(out.relative_to(ROOT).as_posix(), len(data), h, "OK" if ok else "UNEXPECTED (expected %s)" % target.sha1)
    if not ok:
        sys.exit(1)


def from_card(path=None):
    """the target's data from the arcade card: the card's FJMLOAD, with each piece of the target's data checked"""
    import cutdata
    lacks = cutdata.not_on_card(TARGET)
    if lacks:
        raise SystemExit("setup: the arcade card lacks %s's %s: it needs its disc" % (TARGET.program, ", ".join(lacks)))
    arcade = TARGETS["arcade"]
    data = card_program(path)
    write(arcade, data)
    own, placed = cutdata.table(TARGET), cutdata.table(arcade)
    for name, (_, _, h) in own.items():
        addr, size, _ = placed[name]
        if hashlib.sha1(data[addr - cutdata.LOAD:addr - cutdata.LOAD + size]).hexdigest() != h:
            raise SystemExit("setup: the card's %s is not %s's" % (name, TARGET.program))
    print("%s's data from the arcade card: its %d pieces (%s) checked against their SHA-1s. With no disc, the build "
          "checks %s against its SHA-1 and writes no disc image."
          % (TARGET.program, len(own), (TARGET.config / "cutdata.txt").relative_to(ROOT).as_posix(), TARGET.program))


def from_disc(image):
    """the target's program from its disc, and the disc's path for the build's disc image"""
    import ps2disc
    TARGET.disc.parent.mkdir(parents=True, exist_ok=True)
    TARGET.disc.write_text(str(Path(image.path).resolve()) + "\n", encoding="utf-8")
    write(TARGET, ps2disc.read_file(image, TARGET.program)[0])


def main():
    if not TARGET.ps2:
        write(TARGET, card_program())
        return
    import cutdata
    arg = sys.argv[1] if len(sys.argv) > 1 else None
    if arg and arg.lower().endswith(".zip"):
        return from_card(arg)
    if arg or cutdata.not_on_card(TARGET):
        return from_disc(disc_image(arg))
    try:
        image = disc_image()
    except SystemExit as e:  # no disc of the target's: its data from the arcade card
        if not any((d / "fghtjam.zip").exists() for d in ROMS):
            raise SystemExit("%s; or put MAME's fghtjam.zip there: the arcade card has %s's data" % (e, TARGET.program))
        return from_card()
    from_disc(image)


if __name__ == "__main__":
    main()
