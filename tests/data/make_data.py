#!/usr/bin/env python3
"""Make the pictures of the Guigfx.mcc tests.

    make_data.py <output directory>

Everything is drawn here, so there is nothing to license. JPEG needs the
macOS sips tool; without it quad.jpg is left out. The pictures are kept in
tests/data so that a build needs neither.
"""
import shutil
import struct
import subprocess
import sys
import zlib
from pathlib import Path

R, G, B, W = (255, 0, 0), (0, 255, 0), (0, 0, 255), (255, 255, 255)


def chunk(name, data):
    return name + struct.pack(">I", len(data)) + data + (b"\0" if len(data) & 1 else b"")


def ilbm(w, h, pixel, palette, masking=0, mask=None, transparent=0):
    """ILBM with two planes; masking 1 adds a mask plane (mask(x, y) true =
    opaque), masking 2 names a transparent pen."""
    planes = 2
    row = ((w + 15) // 16) * 2
    body = bytearray()
    for y in range(h):
        for p in range(planes):
            line = bytearray(row)
            for x in range(w):
                if pixel(x, y) >> p & 1:
                    line[x >> 3] |= 0x80 >> (x & 7)
            body += line
        if masking == 1:
            line = bytearray(row)
            for x in range(w):
                if mask(x, y):
                    line[x >> 3] |= 0x80 >> (x & 7)
            body += line
    bmhd = struct.pack(">HHhhBBBBHBBhh", w, h, 0, 0, planes, masking, 0, 0, transparent, 1, 1, w, h)
    data = b"ILBM" + chunk(b"BMHD", bmhd) + chunk(b"CMAP", bytes(sum(palette, ()))) + chunk(b"BODY", bytes(body))
    return b"FORM" + struct.pack(">I", len(data)) + data


def png(w, h, pixel, alpha=False):
    def pchunk(name, data):
        return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data) & 0xffffffff)
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for x in range(w):
            raw += bytes(pixel(x, y))
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6 if alpha else 2, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + pchunk(b"IHDR", ihdr) + pchunk(b"IDAT", zlib.compress(bytes(raw), 9)) + pchunk(b"IEND", b"")


def quarter(w, h, colours):
    return lambda x, y: colours[(x >= w // 2) + 2 * (y >= h // 2)]


def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    q = lambda w, h: (lambda x, y: (x >= w // 2) + 2 * (y >= h // 2))
    (out / "quad.iff").write_bytes(ilbm(100, 50, q(100, 50), (R, G, B, W)))
    (out / "quad2.iff").write_bytes(ilbm(60, 60, q(60, 60), (W, B, G, R)))
    # the right half is masked out
    (out / "mask.iff").write_bytes(ilbm(100, 50, q(100, 50), (R, G, B, W), 1, lambda x, y: x < 50))
    # pen 2 (blue, bottom left) is transparent
    (out / "key.iff").write_bytes(ilbm(100, 50, q(100, 50), (R, G, B, W), 2, transparent=2))
    (out / "quad.png").write_bytes(png(100, 50, quarter(100, 50, (R, G, B, W))))
    # left half opaque red, right half transparent green
    (out / "alpha.png").write_bytes(png(100, 50, lambda x, y: (255, 0, 0, 255) if x < 50 else (0, 255, 0, 0), True))
    (out / "big.png").write_bytes(png(800, 400, quarter(800, 400, (R, G, B, W))))
    (out / "broken.png").write_bytes(b"\x89PNG\r\n\x1a\nnot a picture")
    if shutil.which("sips"):
        subprocess.run(["sips", "-s", "format", "jpeg", "-s", "formatOptions", "100",
                        str(out / "quad.png"), "--out", str(out / "quad.jpg")],
                       check=True, capture_output=True)


if __name__ == "__main__":
    main()
