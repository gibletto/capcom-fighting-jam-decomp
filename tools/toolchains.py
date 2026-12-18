"""Fetch the toolchains the build uses: python3 tools/toolchains.py [DIR]

Downloads each package from where its README line says, checks its SHA-256 and unpacks it into DIR (toolchains/
by default, where tools/project.py looks first; FJM_TOOLCHAINS names another). A package already unpacked is
left as it is, and a download already in DIR/dl is used again once its hash checks.
"""
import hashlib
import os
import shutil
import sys
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DECOMPME = "https://github.com/decompme/compilers/releases/download/compilers/"

# (folder under DIR, URL, SHA-256): archives unpack into their folder, a single file goes into it
PACKAGES = [
    # Metrowerks CodeWarrior for PS2 3.0b50: the compiler and its assembler
    ("mwcps2/mwcps2-3.0b50-030527", DECOMPME + "mwcps2-3.0b50-030527.tar.gz",
     "74afc8c7cc13d129d3da205ebaed749a3f5eb789a321c7a669709f11d3d7c653"),
    # 3.0b38: its linker, the one the build links with
    ("mwcps2/mwcps2-3.0b38-030307", DECOMPME + "mwcps2-3.0b38-030307.tar.gz",
     "db3d0606c77d4335d2ad884a1285a4bc3b9e68cdd6161dd46d6e2a2cd3313276"),
    # SCE's ee-gcc 2.96 and 2.9 (991111-01), for the libraries config/compilers.txt gives them
    ("ee-gcc2.96", DECOMPME + "ee-gcc2.96.tar.xz",
     "0590d2ca9da8f5903889d66761220d14b47a8d14ba987ca53db84a1650a1fd0a"),
    ("ee-gcc2.9-991111-01", DECOMPME + "ee-gcc2.9-991111-01.tar.xz",
     "ed684fd98f89d36b0121caab311052089103e3b36241fcef4338cc9ea41c75b8"),
    # wibo, which runs the Metrowerks tools on Linux
    ("wibo", "https://github.com/decompals/wibo/releases/download/1.2.0/wibo-x86_64",
     "13f86a2d618f0dbe67179d349625345eabf9b46450295cb4c904e49f6aff85af"),
]


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def fetch(url, want, dl):
    """the download of url in dl, its hash checked"""
    path = dl / url.rsplit("/", 1)[1]
    if not path.exists() or sha256(path) != want:
        print("fetching", url)
        part = path.with_name(path.name + ".part")
        with urllib.request.urlopen(url) as r, open(part, "wb") as f:
            shutil.copyfileobj(r, f)
        part.replace(path)
    got = sha256(path)
    if got != want:
        raise SystemExit("toolchains: %s has SHA-256 %s, not %s" % (path, got, want))
    return path


def main():
    top = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(os.environ.get("FJM_TOOLCHAINS", ROOT / "toolchains"))
    dl = top / "dl"
    dl.mkdir(parents=True, exist_ok=True)
    for folder, url, want in PACKAGES:
        dest = top / folder
        if dest.exists():
            print("%s: there" % dest)
            continue
        path = fetch(url, want, dl)
        part = dest.with_name(dest.name + ".part")
        part.mkdir(parents=True, exist_ok=True)
        if ".tar." in path.name:
            with tarfile.open(path) as t:
                if hasattr(tarfile, "data_filter"):
                    t.extractall(part, filter="data")
                else:
                    t.extractall(part)
        else:
            shutil.copy(path, part / path.name)
            (part / path.name).chmod(0o755)
        part.rename(dest)
        print("%s: unpacked" % dest)


if __name__ == "__main__":
    main()
