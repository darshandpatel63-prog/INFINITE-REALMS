#!/usr/bin/env python3
"""Pure-stdlib PNG validator: confirms screenshot exists, is valid PNG, and is non-blank."""

from __future__ import annotations

import struct
import sys
import zlib
from pathlib import Path


def parse_png(path: Path) -> tuple[int, int, int, int, bytes]:
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path}: invalid PNG signature")
    pos = 8
    width = height = bit_depth = color_type = 0
    idat = bytearray()
    while pos + 8 <= len(data):
        length, ctype = struct.unpack(">I4s", data[pos : pos + 8])
        pos += 8
        chunk = data[pos : pos + length]
        pos += length + 4  # skip CRC
        if ctype == b"IHDR":
            width, height, bit_depth, color_type = struct.unpack(">IIBB", chunk[:10])
        elif ctype == b"IDAT":
            idat.extend(chunk)
        elif ctype == b"IEND":
            break
    if width < 320 or height < 200:
        raise ValueError(f"{path}: dimensions too small ({width}x{height})")
    raw = zlib.decompress(bytes(idat))
    return width, height, bit_depth, color_type, raw


def check_file(path: Path) -> str:
    size = path.stat().st_size
    if size < 4096:
        raise ValueError(f"{path}: file too small ({size} bytes) — likely blank/corrupt")
    w, h, bd, ct, raw = parse_png(path)
    # Sample up to 60k bytes across the image to confirm pixels are not all identical.
    step = max(1, len(raw) // 60000)
    sample = raw[::step]
    unique_bytes = len(set(sample))
    if unique_bytes < 4:
        raise ValueError(f"{path}: image appears blank/solid (unique_byte_samples={unique_bytes})")
    return f"PNG_OK {path.name} {w}x{h} bd={bd} ct={ct} bytes={size} unique_samples={unique_bytes}"


def main(argv: list[str]) -> int:
    if len(argv) < 2:
        print("Usage: check_screenshot.py <file1.png> [file2.png ...]", file=sys.stderr)
        return 2
    for arg in argv[1:]:
        p = Path(arg)
        if not p.is_file():
            print(f"MISSING: {p}", file=sys.stderr)
            return 1
        print(check_file(p))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
