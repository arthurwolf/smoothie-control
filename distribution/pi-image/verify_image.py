"""Check an installation archive against its trusted record without writing a card."""
import argparse
import hashlib
import io
import json
import lzma
import os
from pathlib import Path
import sys

from prepare_update import data_extent, file_identity, image, installation_record, reference_plugin, require_unchanged, span


NAMES = {"lite": "smoothie-control-pi.img.xz", "desktop": "smoothie-control-pi-desktop.img.xz"}


def check_readback(path, size, expected, card_bytes):
    """Compare only the factory extent of an offline card copy before first boot."""
    with image(path) as source:
        identity = file_identity(os.fstat(source.fileno()))
        available = identity[2]
        if available < size or available % 512:
            raise ValueError("Readback must contain the complete factory image in whole sectors")
        if card_bytes is not None and available not in (size, card_bytes):
            raise ValueError("Read back the image extent or the whole measured card")
        actual = span(source, 0, size)
        require_unchanged(source, path, identity)
        if actual != expected:
            raise ValueError("Card copy differs from the factory image. Check it before first boot")
    return dict(file=str(path), file_bytes=available, checked_bytes=size,
                unchecked_tail_bytes=available - size, sha256=actual)


def verify(archive, record, card_bytes=None, *, readback=None):
    if not isinstance(record, dict) or NAMES.get(record.get("variant")) != archive.name:
        raise ValueError("Wrong archive name or image variant")
    plugin = reference_plugin(record)
    size = record.get("minimum_card_bytes")
    if type(size) is not int or size <= 0 or size % 512:
        raise ValueError("Invalid factory disk size")
    if card_bytes is not None and (type(card_bytes) is not int or card_bytes < size):
        raise ValueError(f"Card must hold at least {size} bytes")
    packed, raw = hashlib.sha256(), hashlib.sha256()
    decoder = lzma.LZMADecompressor(format=lzma.FORMAT_XZ, memlimit=128 << 20)
    header = bytearray()
    count = 0
    with image(archive) as source:
        identity = file_identity(os.fstat(source.fileno()))
        while not decoder.eof:
            block = b""
            if decoder.needs_input:
                block = source.read(1 << 20)
                if not block:
                    raise ValueError("Truncated installation archive")
                packed.update(block)
            data = decoder.decompress(block, max_length=min(1 << 20, size + 1 - count))
            count += len(data)
            if count > size:
                raise ValueError("Expanded disk exceeds the recorded size")
            raw.update(data)
            if len(header) < 512:
                header.extend(data[:512 - len(header)])
        if decoder.unused_data or source.read(1):
            raise ValueError("Unexpected data after the installation archive")
        require_unchanged(source, archive, identity)
    if packed.hexdigest() != record.get("archive_sha256"):
        raise ValueError("Archive checksum mismatch")
    if count != size or raw.hexdigest() != record.get("disk_sha256"):
        raise ValueError("Expanded disk does not match the installation record")
    offset, length = data_extent(io.BytesIO(header))
    if offset + length + 1048576 != count:
        raise ValueError("Unexpected factory partition extent")
    storage = record.get("operator_storage")
    if not isinstance(storage, dict) or any(type(storage.get(key)) is not int for key in
            ("available_bytes", "free_bytes", "total_bytes", "free_inodes")) or not (
            0 < storage["available_bytes"] <= storage["free_bytes"] <= storage["total_bytes"] <= length
            and storage["free_inodes"] > 0):
        raise ValueError("Invalid operator storage capacity")
    result = dict(type="result", archive=str(archive), variant=record["variant"], minimum_card_bytes=count,
                  card_bytes=card_bytes, archive_sha256=packed.hexdigest(), disk_sha256=raw.hexdigest(),
                  data_partition_bytes=length, reference_plugin_enabled=plugin is not None,
                  reference_plugin=plugin)
    if readback is not None:
        result["readback"] = check_readback(readback, count, raw.hexdigest(), card_bytes)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("--record", type=Path, help="Trusted installation.json (defaults to adjacent file)")
    parser.add_argument("--card-bytes", type=int, help="Actual card size in bytes, if measured")
    parser.add_argument("--readback", type=Path,
                        help="Offline raw card copy before first boot. Only the image extent is compared")
    args = parser.parse_args()
    try:
        record = installation_record(args.record or args.archive.with_name("installation.json"))
        result = verify(args.archive, record, args.card_bytes, readback=args.readback)
        print(json.dumps(result))
    except (ValueError, TypeError, OSError, lzma.LZMAError) as error:
        print(json.dumps(dict(type="error", message=str(error))), file=sys.stderr)
        sys.exit(1)
