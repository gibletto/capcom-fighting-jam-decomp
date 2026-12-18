"""Read files from a PS2 CD or DVD image: an ISO (2048-byte sectors), a .bin of 2048- or 2352-byte sectors (or the
.cue that names it), or a CHD through MAME's chdman.

python tools/ps2disc.py IMAGE [NAME]   list the root directory, or copy the file NAME out into the current folder
python tools/ps2disc.py --target ps2us --write [PROGRAM]
    write the target's whole disc as an ISO (2048-byte sectors) beside PROGRAM (build/ps2us/SLUS_209.50 by
    default), as SLUS_209.50.iso: the user's disc (the image setup.py read, else the one in rom/) with PROGRAM
    over the sectors the disc gives the boot program, checked against the SHA-1 of the disc's known good image

Only ISO 9660's root directory is read: the boot program and SYSTEM.CNF live there.
"""
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

SECTOR = 2048
SYNC = b"\x00" + b"\xff" * 10 + b"\x00"


class Image:
    """a disc image's 2048-byte sectors: ISO, or raw sectors (data after the 16-byte MODE1 or 24-byte MODE2 header)"""

    def __init__(self, path):
        self.path = Path(path)
        with open(self.path, "rb") as f:
            for size, skip in ((2048, 0), (2352, 16), (2352, 24)):
                f.seek(16 * size + skip)
                if f.read(6) == b"\x01CD001":
                    if size == 2352:
                        f.seek(16 * size)
                        head = f.read(16)
                        if head[:12] != SYNC:
                            continue
                    self.size, self.skip = size, skip
                    return
        raise SystemExit("%s: no ISO 9660 volume (2048- or 2352-byte sectors)" % self.path)

    def read(self, lba, count=1):
        """count sectors' user data from lba on"""
        out = bytearray()
        with open(self.path, "rb") as f:
            for k in range(count):
                f.seek((lba + k) * self.size + self.skip)
                out += f.read(SECTOR)
        return bytes(out)

    def offset(self, lba):
        """where sector lba's user data starts in the image file"""
        return lba * self.size + self.skip

    def count(self):
        """the image's sectors"""
        return self.path.stat().st_size // self.size

    def chunks(self, n=4096):
        """the user data of every sector, n sectors at a time"""
        with open(self.path, "rb") as f:
            if self.size == SECTOR:
                while True:
                    data = f.read(n * SECTOR)
                    if not data:
                        return
                    yield data
            while True:
                raw = f.read(n * self.size)
                if len(raw) < self.size:
                    return
                yield b"".join(raw[k + self.skip:k + self.skip + SECTOR] for k in range(0, len(raw), self.size))


class Chd:
    """a CHD's sectors through chdman extractraw: a CD CHD stores each sector as a 2448-byte unit, its data first
    (2048 bytes for a MODE1 track, 2352 for a raw one); a DVD CHD stores the 2048-byte sectors as they are"""

    def __init__(self, path, chdman):
        self.path, self.chdman = Path(path), chdman
        info = subprocess.run([chdman, "info", "-i", str(self.path)], capture_output=True, text=True)
        if info.returncode:
            raise SystemExit("chdman info failed on %s\n%s" % (self.path, info.stdout + info.stderr))
        m = re.search(r"Unit Size:\s*([\d,]+)", info.stdout)
        tracks = re.findall(r"TRACK:(\d+) TYPE:(\S+)", info.stdout)
        if not m:
            raise SystemExit("%s: chdman gives no unit size" % self.path)
        self.unit = int(m[1].replace(",", ""))
        # a DVD's CHD is its 2048-byte sectors, with no track list
        kind = tracks[0][1] if tracks else "DVD" if self.unit == SECTOR else "none"
        self.skip = {"MODE1": 0, "MODE2_FORM1": 0, "MODE1_RAW": 16, "MODE2_RAW": 24, "DVD": 0}.get(kind)
        if self.skip is None:
            raise SystemExit("%s: its first track is %s, not a data track" % (self.path, kind))
        if self.read(16)[:6] != b"\x01CD001":
            raise SystemExit("%s: no ISO 9660 volume in its first track" % self.path)

    def read(self, lba, count=1):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "raw"
            r = subprocess.run([self.chdman, "extractraw", "-i", str(self.path), "-o", str(out), "-f",
                                "-isb", str(lba * self.unit), "-ib", str(count * self.unit)],
                               capture_output=True, text=True)
            if r.returncode or not out.exists():
                raise SystemExit("chdman extractraw failed on %s\n%s" % (self.path, r.stdout + r.stderr))
            raw = out.read_bytes()
        return b"".join(raw[k * self.unit + self.skip:k * self.unit + self.skip + SECTOR] for k in range(count))

    def count(self):
        """the volume's sectors, as its primary volume descriptor gives them"""
        return struct.unpack_from("<I", self.read(16), 80)[0]

    def chunks(self, n=65536):
        count = self.count()
        for lba in range(0, count, n):
            yield self.read(lba, min(n, count - lba))


def chdman():
    """MAME's chdman: FJM_CHDMAN, else on the PATH"""
    exe = os.environ.get("FJM_CHDMAN") or shutil.which("chdman")
    if not exe or not Path(exe).exists():
        raise SystemExit("reading a CHD needs MAME's chdman: put it on the PATH or set FJM_CHDMAN to it")
    return exe


def open_image(path):
    """the image at path: a .chd, a .cue (the .bin it names), or an ISO/.bin"""
    path = Path(path)
    if path.suffix.lower() == ".chd":
        return Chd(path, chdman())
    if path.suffix.lower() == ".cue":
        path = cue_file(path)
    return Image(path)


def cue_file(cue):
    """the image file a .cue names"""
    m = re.search(r'^\s*FILE\s+"([^"]+)"', Path(cue).read_text(errors="replace"), re.M)
    if not m:
        raise SystemExit("%s names no FILE" % cue)
    return Path(cue).parent / m[1]


def root(image):
    """{NAME: (lba, size)} for the files in the root directory (ISO 9660 names, without ;1)"""
    pvd = image.read(16)
    lba, size = struct.unpack_from("<I", pvd, 156 + 2)[0], struct.unpack_from("<I", pvd, 156 + 10)[0]
    data = image.read(lba, (size + SECTOR - 1) // SECTOR)
    out, o = {}, 0
    while o < len(data):
        n = data[o]
        if n == 0:  # the rest of this sector is padding
            o = (o // SECTOR + 1) * SECTOR
            continue
        ext, length, flags, nlen = (struct.unpack_from("<I", data, o + 2)[0], struct.unpack_from("<I", data, o + 10)[0],
                                    data[o + 25], data[o + 32])
        name = data[o + 33:o + 33 + nlen].decode("ascii", "replace").split(";")[0]
        if not flags & 2 and name not in ("\0", "\1"):
            out[name] = (ext, length)
        o += n
    return out


def read_file(image, name):
    """a root-directory file's bytes and its first sector"""
    files = root(image)
    if name not in files:
        raise SystemExit("%s has no %s" % (getattr(image, "path", image), name))
    lba, size = files[name]
    return image.read(lba, (size + SECTOR - 1) // SECTOR)[:size], lba


def boot_program(image):
    """the program SYSTEM.CNF boots (BOOT2 = cdrom0:\\SLUS_209.50;1 -> SLUS_209.50)"""
    cnf = read_file(image, "SYSTEM.CNF")[0].decode("ascii", "replace")
    m = re.search(r"BOOT2\s*=\s*cdrom0:\\+([^;\s]+)", cnf)
    if not m:
        raise SystemExit("SYSTEM.CNF names no BOOT2 program")
    return m[1]


def write(program, out):
    """the target's disc with program over its boot program's sectors, written to out; its SHA-1"""
    from project import TARGET
    from setup import disc_image
    known = TARGET.disc.read_text(encoding="utf-8").strip() if TARGET.disc.exists() else None
    image = disc_image(known)
    lba, size = root(image)[TARGET.program]
    if len(program) != size:
        raise SystemExit("ps2disc: %s is %d bytes, the disc's %d: it only writes a program of the same size"
                         % (TARGET.program, len(program), size))
    start, h, at = lba * SECTOR, hashlib.sha1(), 0
    with open(out, "wb") as f:
        for data in image.chunks():
            if at < start + size and start < at + len(data):  # the chunk holds part of the program
                data = bytearray(data)
                lo, hi = max(start, at), min(start + size, at + len(data))
                data[lo - at:hi - at] = program[lo - start:hi - start]
            f.write(data)
            h.update(data)
            at += len(data)
    return h.hexdigest()


def main():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from project import OUT, ROOT, TARGET  # takes --target out of the arguments
    if sys.argv[1:2] == ["--write"]:
        built = Path(sys.argv[2] if len(sys.argv) > 2 else OUT / TARGET.program).resolve()
        out = built.parent / (TARGET.program + ".iso")
        h = write(built.read_bytes(), out)
        state = "OK" if h == TARGET.disc_sha1 else "DIFFERS"
        print("%s: %d bytes, sha1 %s; %s's image is %s: %s" % (Path(os.path.relpath(out, ROOT)).as_posix(),
              out.stat().st_size, h, TARGET.disc_name, TARGET.disc_sha1, state))
        sys.exit(0 if h == TARGET.disc_sha1 else 1)
    image = open_image(sys.argv[1])
    if len(sys.argv) < 3:
        for name, (lba, size) in sorted(root(image).items(), key=lambda x: x[1]):
            print("%8d %10d %s" % (lba, size, name))
        return
    data, lba = read_file(image, sys.argv[2])
    Path(sys.argv[2]).write_bytes(data)
    print("%s: %d bytes from sector %d" % (sys.argv[2], len(data), lba))


if __name__ == "__main__":
    main()
