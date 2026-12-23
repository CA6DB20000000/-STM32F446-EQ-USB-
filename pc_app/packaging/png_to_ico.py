# Copyright (c) 2026 SURA_
# SPDX-License-Identifier: GPL-3.0-or-later
# AI-generated code, reviewed and maintained by SURA_.

"""Convert an RGBA PNG into a multi-size Windows ICO using only the stdlib."""
import struct
import sys
import zlib


def read_png(path):
    data = open(path, 'rb').read()
    assert data[:8] == b'\x89PNG\r\n\x1a\n', 'not a PNG'
    pos = 8
    idat = bytearray()
    w = h = bd = ct = None
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos + 4])[0]
        typ = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, bd, ct = struct.unpack('>IIBB', chunk[:10])
        elif typ == b'IDAT':
            idat += chunk
        elif typ == b'IEND':
            break
    assert bd == 8 and ct == 6, 'expected 8-bit RGBA PNG, got bd=%s ct=%s' % (bd, ct)
    raw = zlib.decompress(bytes(idat))
    bpp = 4
    stride = w * bpp
    out = bytearray(h * stride)
    prev = bytearray(stride)
    i = 0
    for y in range(h):
        f = raw[i]
        i += 1
        row = bytearray(raw[i:i + stride])
        i += stride
        if f == 1:
            for x in range(bpp, stride):
                row[x] = (row[x] + row[x - bpp]) & 0xFF
        elif f == 2:
            for x in range(stride):
                row[x] = (row[x] + prev[x]) & 0xFF
        elif f == 3:
            for x in range(stride):
                a = row[x - bpp] if x >= bpp else 0
                row[x] = (row[x] + ((a + prev[x]) >> 1)) & 0xFF
        elif f == 4:
            for x in range(stride):
                a = row[x - bpp] if x >= bpp else 0
                b = prev[x]
                c = prev[x - bpp] if x >= bpp else 0
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                row[x] = (row[x] + pr) & 0xFF
        elif f != 0:
            raise ValueError('unsupported PNG filter %d' % f)
        out[y * stride:(y + 1) * stride] = row
        prev = row
    return w, h, out


def box_resize(w, h, rgba, n):
    """Area-average downsample with alpha preserved."""
    out = bytearray(n * n * 4)
    for oy in range(n):
        y0 = oy * h // n
        y1 = max(y0 + 1, (oy + 1) * h // n)
        for ox in range(n):
            x0 = ox * w // n
            x1 = max(x0 + 1, (ox + 1) * w // n)
            r = g = b = a = cnt = 0
            for y in range(y0, y1):
                base = y * w * 4
                for x in range(x0, x1):
                    p = base + x * 4
                    r += rgba[p]
                    g += rgba[p + 1]
                    b += rgba[p + 2]
                    a += rgba[p + 3]
                    cnt += 1
            q = (oy * n + ox) * 4
            out[q] = r // cnt
            out[q + 1] = g // cnt
            out[q + 2] = b // cnt
            out[q + 3] = a // cnt
    return out


def png_chunk(typ, data):
    return (struct.pack('>I', len(data)) + typ + data
            + struct.pack('>I', zlib.crc32(typ + data) & 0xFFFFFFFF))


def encode_png(n, rgba):
    raw = bytearray()
    stride = n * 4
    for y in range(n):
        raw.append(0)
        raw += rgba[y * stride:(y + 1) * stride]
    return (b'\x89PNG\r\n\x1a\n'
            + png_chunk(b'IHDR', struct.pack('>IIBBBBB', n, n, 8, 6, 0, 0, 0))
            + png_chunk(b'IDAT', zlib.compress(bytes(raw), 9))
            + png_chunk(b'IEND', b''))


def make_ico(src, dst, sizes=(16, 32, 48, 64, 128, 256)):
    w, h, rgba = read_png(src)
    print('source:', w, 'x', h, '| corner RGBA:', tuple(rgba[0:4]))
    images = [(s, encode_png(s, box_resize(w, h, rgba, s))) for s in sizes]
    off = 6 + 16 * len(images)
    head = struct.pack('<HHH', 0, 1, len(images))
    entries = bytearray()
    body = bytearray()
    for s, png in images:
        d = 0 if s == 256 else s
        entries += struct.pack('<BBBBHHII', d, d, 0, 0, 1, 32, len(png), off)
        body += png
        off += len(png)
    with open(dst, 'wb') as f:
        f.write(head + bytes(entries) + bytes(body))
    print('wrote', dst, '| bytes:', 6 + len(entries) + len(body))


if __name__ == '__main__':
    make_ico(sys.argv[1], sys.argv[2])
