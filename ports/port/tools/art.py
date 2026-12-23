"""The game's logo and icon (port/data/art) as the packages want them.

usage: art.py KIND OUT

KIND             OUT
win-ico          the Windows programs' icon: 16, 24, 32, 48 and 64 as bitmaps, 256 as a PNG. port/data/art/cfj.ico is
                 this one's, kept: Python's zlib differs between machines, and a release must build the same on each
c-logo           the logo 88 high as a C header, for the launcher (port/pc/pc_screen.c)
ctr-icon         the 3DS's icon, 48x48 PNG
ctr-banner       the CIA's banner, 256x128 PNG
ctr-wav          the banner's sound: half a second of silence
"""
import os
import struct
import sys
import zlib

ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'art')
BACK = (0x10, 0x13, 0x1A)       # LOOK_TINT (port/front/menu_look.h), the menus' ground


def png_read(path):
    """an 8-bit RGBA PNG's width, height and rows of R, G, B, A bytes"""
    d = open(path, 'rb').read()
    i, idat = 8, b''
    while i < len(d):
        n, t = struct.unpack_from('>I4s', d, i)
        if t == b'IHDR':
            w, h, depth, kind, _, _, lace = struct.unpack_from('>IIBBBBB', d, i + 8)
            assert depth == 8 and kind == 6 and not lace, path
        elif t == b'IDAT':
            idat += d[i + 8:i + 8 + n]
        i += 12 + n
    raw, stride, rows = zlib.decompress(idat), w * 4, []
    prev = bytearray(stride)
    for y in range(h):
        f, line = raw[y * (stride + 1)], bytearray(raw[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for x in range(stride):
            a = line[x - 4] if x >= 4 else 0
            b = prev[x]
            c = prev[x - 4] if x >= 4 else 0
            if f == 1:
                line[x] = (line[x] + a) & 255
            elif f == 2:
                line[x] = (line[x] + b) & 255
            elif f == 3:
                line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(line)
        prev = line
    return w, h, rows


def png_bytes(w, h, px):
    """px: w*h (R, G, B, A) tuples"""
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for r, g, b, a in px[y * w:(y + 1) * w]:
            raw += bytes((r, g, b, a))

    def chunk(t, b):
        return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xFFFFFFFF)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b''))


def premultiplied(path):
    w, h, rows = png_read(path)
    px = []
    for line in rows:
        for x in range(w):
            r, g, b, a = line[x * 4:x * 4 + 4]
            px.append((r * a / 255, g * a / 255, b * a / 255, a / 1.0))
    return w, h, px


def resize(w, h, px, nw, nh):
    """premultiplied pixels to nw by nh: each new pixel the mean of the old ones it covers (bilinear when larger)"""
    def weights(n, nn):
        out, s = [], n / nn
        for i in range(nn):
            if s >= 1:
                a, b, ws = i * s, (i + 1) * s, []
                for j in range(int(a), min(n, int(b) + 1)):
                    c = min(b, j + 1) - max(a, j)
                    if c > 0:
                        ws.append((j, c / s))
            else:
                p = max(0.0, min(n - 1.0, (i + 0.5) * s - 0.5))
                j = min(int(p), n - 2)
                ws = [(j, 1 - (p - j)), (j + 1, p - j)]
            out.append(ws)
        return out
    wx, wy = weights(w, nw), weights(h, nh)
    rows = []
    for y in range(h):
        line = px[y * w:(y + 1) * w]
        rows.append([tuple(sum(line[j][k] * c for j, c in ws) for k in range(4)) for ws in wx])
    out = []
    for ws in wy:
        for x in range(nw):
            out.append(tuple(sum(rows[j][x][k] * c for j, c in ws) for k in range(4)))
    return out


def over(base, w, layer, lw, lh, x0, y0):
    """premultiplied layer laid on premultiplied base at x0, y0"""
    for y in range(lh):
        for x in range(lw):
            r, g, b, a = layer[y * lw + x]
            if a <= 0:
                continue
            i = (y0 + y) * w + x0 + x
            k = 1 - a / 255
            br, bg, bb, ba = base[i]
            base[i] = (r + br * k, g + bg * k, b + bb * k, a + ba * k)


def unpremultiplied(px):
    out = []
    for r, g, b, a in px:
        if a <= 0:
            out.append((0, 0, 0, 0))
        else:
            out.append(tuple(max(0, min(255, round(v * 255 / a))) for v in (r, g, b)) + (max(0, min(255, round(a))),))
    return out


def picture(name, w, h, size, back):
    """port/data/art/NAME.png, less its clear edges, as large as size (its larger side) in the middle of w by h"""
    pw, ph, px = premultiplied(os.path.join(ART, name))
    rows = [y for y in range(ph) if any(px[y * pw + x][3] > 0 for x in range(pw))]
    cols = [x for x in range(pw) if any(px[y * pw + x][3] > 0 for y in rows)]
    cw, ch = cols[-1] - cols[0] + 1, rows[-1] - rows[0] + 1
    px = [px[y * pw + x] for y in range(rows[0], rows[-1] + 1) for x in range(cols[0], cols[-1] + 1)]
    k = size / max(cw, ch)
    nw, nh = max(1, round(cw * k)), max(1, round(ch * k))
    out = [back + (255.0,) if back is not None else (0, 0, 0, 0)] * (w * h)
    over(out, w, resize(cw, ch, px, nw, nh), nw, nh, (w - nw) // 2, (h - nh) // 2)
    return unpremultiplied(out)


def win_ico():
    files = []
    for n in (16, 24, 32, 48, 64, 256):
        px = picture('cfj_icon.png', n, n, n, None)
        if n == 256:
            files.append((n, png_bytes(n, n, px)))
            continue
        # a bitmap: its header with twice the height, the rows from the bottom as B, G, R, A, then the mask
        b = struct.pack('<IiiHHIIiiII', 40, n, n * 2, 1, 32, 0, 0, 0, 0, 0, 0)
        for y in range(n - 1, -1, -1):
            b += b''.join(bytes((c[2], c[1], c[0], c[3])) for c in px[y * n:(y + 1) * n])
        for y in range(n - 1, -1, -1):
            wide = (n + 31) // 32 * 32
            bits = sum((px[y * n + x][3] == 0) << (wide - 1 - x) for x in range(n))
            b += bits.to_bytes(wide // 8, 'big')
        files.append((n, b))
    out, at = struct.pack('<HHH', 0, 1, len(files)), 6 + 16 * len(files)
    for n, b in files:
        out += struct.pack('<BBBBHHII', n & 255, n & 255, 0, 0, 1, 32, len(b), at)
        at += len(b)
    return out + b''.join(b for _, b in files)


def c_logo(h):
    lw, lh, px = premultiplied(os.path.join(ART, 'cfj_logo.png'))
    w = round(lw * h / lh)
    px = unpremultiplied(resize(lw, lh, px, w, h))
    out = ['/* the logo, %dx%d, as 0xAARRGGBB: made by port/tools/art.py c-logo */' % (w, h),
           '#define LOGO_W %d' % w, '#define LOGO_H %d' % h, 'static const unsigned logo_pixels[LOGO_W * LOGO_H] = {']
    for i in range(0, len(px), 10):
        out.append('    ' + ' '.join('0x%02X%02X%02X%02X,' % (a, r, g, b) for r, g, b, a in px[i:i + 10]))
    return ('\n'.join(out + ['};', ''])).encode()


def silence():
    rate, n = 22050, 11025
    return (b'RIFF' + struct.pack('<I', 36 + n * 2) + b'WAVEfmt ' +
            struct.pack('<IHHIIHH', 16, 1, 1, rate, rate * 2, 2, 16) + b'data' + struct.pack('<I', n * 2) + bytes(n * 2))


KINDS = {
    'win-ico': win_ico,
    'c-logo': lambda: c_logo(88),
    'ctr-icon': lambda: png_bytes(48, 48, picture('cfj_icon.png', 48, 48, 44, BACK)),
    'ctr-banner': lambda: png_bytes(256, 128, picture('cfj_logo.png', 256, 128, 200, BACK)),
    'ctr-wav': silence,
}

if __name__ == '__main__':
    if len(sys.argv) != 3 or sys.argv[1] not in KINDS:
        sys.exit(__doc__)
    data = KINDS[sys.argv[1]]()
    os.makedirs(os.path.dirname(os.path.abspath(sys.argv[2])), exist_ok=True)
    with open(sys.argv[2], 'wb') as f:
        f.write(data)
