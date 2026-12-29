#!/usr/bin/env python3
"""Pack part of the staged SD tree into the read-only flash overlay of the emulated card (emulation only).

Layout (little-endian): 16-byte header `SCROFS1\\0`, u32 entry_count, u32 index_bytes; the index (from byte 16) holds per
entry u8 is_dir, u8 writable, u16 path_length, u32 data_offset, u32 size, path (card-absolute, no NUL); file data follows the
index, 16-byte aligned, offsets measured from the start of the image.
"""
import argparse
import json
import stat
import tempfile
import os
import struct
import sys
from io import BytesIO
from pathlib import Path

if __package__:
    from .content_tree import inspect_member, read_snapshot
else:
    from content_tree import inspect_member, read_snapshot

MAGIC = b"SCROFS1\0"
OVERLAY_CAPACITY = 0x9E0000  # content in firmware/partitions/qemu-16mb.csv


def _host_files(entries, first, capacity, subtrees, writable_files):
    """Keep the complete directory index, using host reads for the fewest optional files."""
    # The common case needs no candidate list or filename inspection.
    budget = capacity - first - sum((info.st_size + 15) & ~15
                                    for _, source, info in entries if source is not None)
    if budget >= 0:
        return set()
    prefixes = tuple('/' + name.rstrip('/') + '/' for name in subtrees)
    candidates = []
    for path, source, info in entries:
        if source is None:
            continue
        if path.startswith(prefixes) and os.path.basename(source) not in ('package.yaml', 'interface.yaml', 'home.yaml'):
            # Writable entries already read from the host, so omitting
            # their duplicate bytes incurs no additional host requests.
            candidates.append((path[1:] in writable_files, (info.st_size + 15) & ~15, path))
    deferred = set()
    candidates.sort(reverse=True)
    for _, size, path in candidates:
        if budget >= 0:
            break
        deferred.add(path)
        budget += size
    if budget < 0:
        raise SystemExit(f"overlay is {capacity - budget} bytes, partition holds {capacity}")
    return deferred


def _members(directory, prefix):
    """Emit the same component-wise order as sorted Path objects without a full recursive glob."""
    with os.scandir(directory) as entries:
        children = sorted(entries, key=lambda entry: entry.name)
    for entry in children:
        path = prefix + "/" + entry.name
        if entry.is_symlink():
            raise SystemExit(f"symlink not allowed: {path}")
        if entry.is_dir(follow_symlinks=False):
            yield path, None, None
            yield from _members(entry.path, path)
        else:
            info = entry.stat(follow_symlinks=False)
            if not stat.S_ISREG(info.st_mode):
                raise SystemExit(f"not a regular file: {path}")
            yield path, entry.path, info


def _inventory(root, subtrees):
    entries = []
    directories = set()
    listings = {}
    # Validate every explicit request, even a missing child covered by a
    # later parent. Walk only the outermost roots, in requested order.
    selected = {}
    for subtree in subtrees:
        try:
            base, info = inspect_member(root, subtree, listings=listings)
        except ValueError as exc:
            raise SystemExit(str(exc)) from exc
        if info is None or not stat.S_ISDIR(info.st_mode):
            raise SystemExit(f"missing subtree {subtree} under {root}")
        selected[subtree] = base
    for subtree, base in selected.items():
        parts = subtree.split("/")
        if any("/".join(parts[:n]) in selected for n in range(1, len(parts))):
            continue
        for depth in range(1, len(parts) + 1):
            path = "/" + "/".join(parts[:depth])
            if path not in directories:
                directories.add(path)
                entries.append((path, None, None))
        entries.extend(_members(base, "/" + subtree))
    return entries


def _write_image(image, entries, capacity, writable_files, defer_subtrees):
    index_bytes = sum(12 + len(path.encode()) for path, _, _ in entries)
    first = (16 + index_bytes + 15) & ~15
    deferred = _host_files(entries, first, capacity, defer_subtrees, writable_files)
    image.write(MAGIC)
    image.write(struct.pack("<II", len(entries), index_bytes))
    next_offset = first
    for path, source, info in entries:
        is_dir = source is None
        raw = path.encode()
        local = not is_dir and path not in deferred
        offset = next_offset if local else 0
        size = info.st_size if local else 0
        writable = path in deferred or (not is_dir and path[1:] in writable_files)
        image.write(struct.pack("<BBHII", is_dir, writable, len(raw), offset, size))
        image.write(raw)
        next_offset += (size + 15) & ~15
    image.write(bytes(first - image.tell()))
    for path, source, info in entries:
        if source is None or path in deferred:
            continue
        read_snapshot(source, info, destination=image)
        image.write(bytes(-info.st_size % 16))
    if image.tell() != next_offset or next_offset > capacity:
        raise ValueError("overlay size differs from the planned layout")
    return next_offset


def pack(root, subtrees, capacity, writable_files=(), *, defer_subtrees=()):
    image = BytesIO()
    _write_image(image, _inventory(root, subtrees), capacity, writable_files, defer_subtrees)
    return image.getvalue()


def pack_to_file(output, root, subtrees, capacity, writable_files=(), *, defer_subtrees=()):
    """Publish only a complete image. Keep the existing one if a source changes."""
    entries = _inventory(root, subtrees)
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=output.parent, delete=False) as image:
            temporary = Path(image.name)
            size = _write_image(image, entries, capacity, writable_files, defer_subtrees)
        temporary.replace(output)
        return size
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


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
    parser.add_argument("--capacity", type=lambda v: int(v, 0), default=OVERLAY_CAPACITY)
    parser.add_argument("--defer-subtree", action="append", default=[],
                        help="allow host reads under this card directory only if flash would overflow")
    args = parser.parse_args()
    size = pack_to_file(args.out, args.root, args.subtree, args.capacity, set(args.writable_file),
                        defer_subtrees=args.defer_subtree)
    print(json.dumps({"type": "result", "out": str(args.out), "bytes": size, "subtrees": len(args.subtree)}))


if __name__ == "__main__":
    sys.exit(main())
