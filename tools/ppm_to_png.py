#!/usr/bin/env python3
"""Converts a binary P6 PPM image to a lossless RGB PNG using pure Python stdlib."""

import argparse
from pathlib import Path
import struct
import zlib


def chunk(ctype: bytes, data: bytes) -> bytes:
    crc = zlib.crc32(ctype + data) & 0xFFFFFFFF
    return struct.pack(">I", len(data)) + ctype + data + struct.pack(">I", crc)


def read_ppm_p6(path: Path) -> tuple[int, int, bytes]:
    raw = path.read_bytes()
    idx = 0
    tokens: list[bytes] = []
    while len(tokens) < 4:
        while idx < len(raw) and raw[idx] in b" \t\r\n":
            idx += 1
        if idx < len(raw) and raw[idx] == ord("#"):
            while idx < len(raw) and raw[idx] != ord("\n"):
                idx += 1
            continue
        start = idx
        while idx < len(raw) and raw[idx] not in b" \t\r\n":
            idx += 1
        tokens.append(raw[start:idx])
    if tokens[0] != b"P6":
        raise ValueError(f"Unsupported PPM magic: {tokens[0]!r}")
    w = int(tokens[1])
    h = int(tokens[2])
    maxval = int(tokens[3])
    if maxval != 255:
        raise ValueError(f"Unsupported PPM maxval: {maxval}")
    if idx < len(raw) and raw[idx] in b" \t\r\n":
        idx += 1
    pixels = raw[idx:]
    expected = w * h * 3
    if len(pixels) != expected:
        raise ValueError(f"Pixel byte count mismatch: got {len(pixels)}, expected {expected}")
    return w, h, pixels


def write_png_rgb(path: Path, w: int, h: int, pixels: bytes) -> None:
    stride = w * 3
    rows = bytearray()
    for y in range(h):
        rows.append(0)  # filter type 0 (None)
        rows.extend(pixels[y * stride:(y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)  # 8-bit truecolor RGB
    idat = zlib.compress(bytes(rows), level=6)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("input", help="Input P6 PPM file")
    ap.add_argument("output", help="Output PNG file")
    args = ap.parse_args()
    w, h, px = read_ppm_p6(Path(args.input))
    write_png_rgb(Path(args.output), w, h, px)
    print(f"PPM_TO_PNG_OK {args.output} {w}x{h}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
