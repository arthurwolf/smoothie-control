#!/usr/bin/env python3
"""Pack part of the staged SD tree into the read-only flash overlay of the emulated card (emulation only).

Layout (little-endian): 16-byte header `SCROFS1\\0`, u32 entry_count, u32 index_bytes; the index (from byte 16) holds per
entry u8 is_dir, u8 writable, u16 path_length, u32 data_offset, u32 size, path (card-absolute, no NUL); file data follows the
index, 16-byte aligned, offsets measured from the start of the image.
"""
import argparse
import struct
import sys
from pathlib import Path

MAGIC = b"SCROFS1\0"


def pack(root, subtrees, capacity, writable_files=()):
    entries = []  # (path, is_dir, bytes)
    seen = set()
    for subtree in subtrees:
        base = root / subtree
        if not base.is_dir():
            raise SystemExit(f"missing subtree {subtree} under {root}")
        parts = subtree.split("/")
        for depth in range(1, len(parts) + 1):
            path = "/" + "/".join(parts[:depth])
            if path not in seen:
                seen.add(path)
                entries.append((path, True, b""))
        for item in sorted(base.rglob("*")):
            relative = item.relative_to(root).as_posix()
            path = "/" + relative
            if item.is_symlink():
                raise SystemExit(f"symlink not allowed: {path}")
            if item.is_dir():
                entries.append((path, True, b""))
            else:
                entries.append((path, False, item.read_bytes()))
    index_bytes = sum(12 + len(p.encode()) for p, _, _ in entries)
    cursor = (16 + index_bytes + 15) & ~15
    index = bytearray()
    body = bytearray()
    for path, is_dir, data in entries:
        raw = path.encode()
        offset = cursor + len(body) if not is_dir else 0
        writable = not is_dir and path[1:] in writable_files
        index += struct.pack("<BBHII", int(is_dir), int(writable), len(raw), offset, len(data)) + raw
        if not is_dir:
            body += data
            body += b"\0" * (-len(body) % 16)
    image = bytearray(MAGIC + struct.pack("<II", len(entries), index_bytes)) + index
    image += b"\0" * (cursor - len(image)) + body
    if len(image) > capacity:
        raise SystemExit(f"overlay is {len(image)} bytes, partition holds {capacity}")
    return bytes(image)


def unpack(image):
    """Inverse of pack(), for the self-test: {path: (is_dir, bytes)}."""
    if image[:8] != MAGIC:
        raise ValueError("bad magic")
    count, index_bytes = struct.unpack_from("<II", image, 8)
    out, cursor = {}, 16
    for _ in range(count):
        is_dir, _, length, offset, size = struct.unpack_from("<BBHII", image, cursor)
        path = image[cursor + 12:cursor + 12 + length].decode()
        out[path] = (bool(is_dir), image[offset:offset + size])
        cursor += 12 + length
    assert cursor == 16 + index_bytes
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", required=True, type=Path, help="staged SD tree")
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--subtree", action="append", required=True, help="card-relative directory, e.g. interfaces/demo")
    parser.add_argument("--writable-file", action="append", default=[], help="card-relative source always read from the SD host")
    parser.add_argument("--capacity", type=lambda v: int(v, 0), default=0xAE0000)
    args = parser.parse_args()
    image = pack(args.root, args.subtree, args.capacity, set(args.writable_file))
    args.out.write_bytes(image)
    print(f'{{"type": "result", "out": "{args.out}", "bytes": {len(image)}, "subtrees": {len(args.subtree)}}}')


if __name__ == "__main__":
    sys.exit(main())
