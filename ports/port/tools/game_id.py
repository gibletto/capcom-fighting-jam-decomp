#!/usr/bin/env python3
"""game_id.py OUT ROOT:DIR...: the netplay's build id, CFJ_GAME_ID in the header OUT, of the C sources and
headers under each ROOT/DIR: BLAKE2b's first 8 bytes over their paths from ROOT and their text (CRLF made LF), in
path order. Two hosts built from one tree get the same id, whatever their compilers and links; OUT is written only
when the id changes, so nothing is rebuilt for nothing."""
import hashlib
import os
import sys

EXTS = ('.c', '.h', '.inc', '.cpp', '.hpp')


def main():
    out = sys.argv[1]
    files = []
    for arg in sys.argv[2:]:
        root, sub = arg.rsplit(':', 1) if ':' in arg[2:] else (arg, '')
        base = os.path.join(root, sub)
        for d, dirs, names in os.walk(base):
            dirs.sort()
            for n in names:
                if n.endswith(EXTS):
                    p = os.path.join(d, n)
                    files.append((os.path.relpath(p, root).replace('\\', '/'), p))
    files.sort()
    h = hashlib.blake2b(digest_size=8)
    for rel, p in files:
        h.update(rel.encode() + b'\0')
        with open(p, 'rb') as f:
            data = f.read().replace(b'\r\n', b'\n')
        h.update(len(data).to_bytes(8, 'little') + data)
    h = int.from_bytes(h.digest(), 'little')
    text = ('/* game_id.h  by port/tools/game_id.py: the netplay\'s build id, from %d files */\n'
            '#define CFJ_GAME_ID 0x%016XULL\n' % (len(files), h))
    try:
        with open(out) as f:
            if f.read() == text:
                return
    except OSError:
        pass
    with open(out, 'w', newline='\n') as f:
        f.write(text)


if __name__ == '__main__':
    main()
