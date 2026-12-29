"""Build a private, same-layout Pi update from offline regular files only."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import stat
import re
import subprocess
import sys
import tempfile


def image(path):
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    if not stat.S_ISREG(os.fstat(fd).st_mode):
        os.close(fd)
        raise ValueError("Use unmounted regular image files, never a device")
    return os.fdopen(fd, "rb")


def file_identity(info):
    return info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns


def require_unchanged(stream, path, expected):
    if (file_identity(os.fstat(stream.fileno())) != expected or
            file_identity(os.stat(path, follow_symlinks=False)) != expected):
        raise ValueError("Update input stability check failed")


def reference_plugin(record):
    if "reference_plugin" not in record:
        return None
    plugin = record["reference_plugin"]
    keys = {"module_sha256", "helper_sha256", "manifest_sha256"}
    if (not isinstance(plugin, dict) or set(plugin) != keys or
            any(not isinstance(value, str) or not re.fullmatch("[0-9a-f]{64}", value)
                for value in plugin.values()) or
            plugin["module_sha256"] != "14764c1da7469a053c305caf2079ef2a0b84d5d4f9b9ee881b460e85f6866442"):
        raise ValueError("Invalid reference plugin identity")
    return plugin


def installation_record(path):
    def unique(pairs):
        values = {}
        for key, value in pairs:
            if key in values:
                raise ValueError("Duplicate installation record field")
            values[key] = value
        return values

    with image(path) as stream:
        raw = stream.read(65537)
    if len(raw) > 65536:
        raise ValueError("Oversized installation record")
    record = json.loads(raw, object_pairs_hook=unique)
    if not isinstance(record, dict):
        raise ValueError("Invalid installation record")
    reference_plugin(record)
    return record


def span(stream, offset, length, output=None):
    stream.seek(offset)
    digest = hashlib.sha256()
    while length:
        block = stream.read(min(length, 1024 * 1024))
        if not block:
            raise ValueError("Truncated disk image")
        digest.update(block)
        if output is not None and output.write(block) != len(block):
            raise OSError("Incomplete image write")
        length -= len(block)
    return digest.hexdigest()


def data_extent(stream):
    stream.seek(0)
    sector = stream.read(512)
    if sector[510:] != b"\x55\xaa" or sector[494:510] != bytes(16):
        raise ValueError("Expected a three-partition Pi disk")
    end = 8192
    for offset, kind in ((446, 12), (462, 131), (478, 131)):
        entry = sector[offset:offset + 16]
        start = int.from_bytes(entry[8:12], "little")
        count = int.from_bytes(entry[12:16], "little")
        if entry[4] != kind or start != end or not count:
            raise ValueError("Unexpected Pi partition layout")
        end = start + count
    return start * 512, count * 512


def factory(stream, record):
    size = os.fstat(stream.fileno()).st_size
    offset, length = data_extent(stream)
    if (record.get("variant") not in ("lite", "desktop") or size != record.get("minimum_card_bytes")
            or offset + length + 1048576 != size or span(stream, 0, size) != record.get("disk_sha256")):
        raise ValueError("Factory disk does not match the trusted installation record")
    return offset, length, size


def check_data(path):
    header = subprocess.run(["dumpe2fs", "-h", path], check=True, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, env=dict(os.environ, LC_ALL="C")).stdout
    fields = {}
    for line in header.decode("ascii", errors="replace").splitlines():
        key, _, value = line.partition(":")
        fields[key] = value.strip()
    if (fields.get("Filesystem volume name") != "scdata" or
            fields.get("Filesystem UUID") != "cb076c2c-cdaa-491c-960c-f569658ffbe8" or
            fields.get("Filesystem state") != "clean" or
            "needs_recovery" in fields.get("Filesystem features", "").split()):
        raise ValueError("Expected a clean Smoothie Control data partition")
    subprocess.run(["e2fsck", "-fn", path], check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def prepare(previous, replacement, card, output, scratch, *, verify_only=False):
    """The factory files are (raw image, trusted installation record) pairs."""
    old_record = installation_record(previous[1])
    new_record = installation_record(replacement[1])
    if ("reference_plugin" in old_record) != ("reference_plugin" in new_record):
        raise ValueError("Changing reference plugin support requires a separate migration")
    if old_record.get("variant") != new_record.get("variant"):
        raise ValueError("Changing image variant requires a separate migration")
    if not verify_only and (output.exists() or output.is_symlink()):
        raise FileExistsError("Choose a new destination")
    with image(previous[0]) as old, image(replacement[0]) as new, image(card) as installed:
        inputs = [(stream, path, file_identity(os.fstat(stream.fileno())))
                  for stream, path in ((old, previous[0]), (new, replacement[0]), (installed, card))]
        offset, length, size = factory(old, old_record)
        if factory(new, new_record) != (offset, length, size):
            raise ValueError("Partition sizes changed")
        if span(old, offset, length) != span(new, offset, length):
            raise ValueError("Factory data changed. A version-specific migration is required")
        if data_extent(installed) != (offset, length) or span(installed, 0, offset) != span(old, 0, offset):
            raise ValueError("Card system does not match the previous factory image")
        tail = offset + length
        tail_digest = span(old, tail, size - tail)
        if span(installed, tail, size - tail) != tail_digest:
            raise ValueError("Unexpected data after the operator partition")
        with tempfile.NamedTemporaryFile(dir=scratch) as data:
            operator = span(installed, offset, length, data)
            data.flush()
            check_data(data.name)
            destination = image(output) if verify_only else tempfile.NamedTemporaryFile(
                dir=output.parent, prefix=".pi-update-")
            with destination as staged:
                if verify_only:
                    identity = file_identity(os.fstat(staged.fileno()))
                    if identity[2] != size or any(identity[:2] == source[:2] for _, _, source in inputs):
                        raise ValueError("Expected a separate prepared image of the recorded size")
                    inputs.append((staged, output, identity))
                sink = None if verify_only else staged
                prefix = span(new, 0, offset, sink)
                if span(data, 0, length, sink) != operator:
                    raise ValueError("Operator data changed during staging")
                suffix = span(new, tail, size - tail, sink)
                if not verify_only:
                    staged.flush()
                    os.fsync(staged.fileno())
                if (span(installed, tail, size - tail) != tail_digest
                        or span(installed, 0, offset) != span(old, 0, offset)
                        or span(old, 0, size) != old_record["disk_sha256"]
                        or span(staged, 0, offset) != prefix or span(staged, tail, size - tail) != suffix
                        or span(staged, offset, length) != operator or span(installed, offset, length) != operator
                        or span(new, 0, size) != new_record["disk_sha256"]):
                    raise ValueError("Update readback or input stability check failed")
                digest = span(staged, 0, size)
                for stream, path, expected in inputs:
                    require_unchanged(stream, path, expected)
                if installation_record(previous[1]) != old_record or installation_record(replacement[1]) != new_record:
                    raise ValueError("Installation record changed during staging")
                if not verify_only:
                    require_unchanged(staged, staged.name, file_identity(os.fstat(staged.fileno())))
                    directory = os.open(output.parent, os.O_DIRECTORY)
                    try:
                        os.link(staged.name, output, follow_symlinks=False)
                        try:
                            os.fsync(directory)
                        except OSError as error:
                            raise OSError("Update file exists but directory sync failed. Preserve the original "
                                          "card and run --verify-only before using the file") from error
                    finally:
                        os.close(directory)
    return {"type": "result" if verify_only else "artifact", "verified_existing": verify_only,
            "image": str(output), "sha256": digest,
            "operator_partition_sha256": operator, "bytes": size,
            "previous_disk_sha256": old_record["disk_sha256"],
            "replacement_disk_sha256": new_record["disk_sha256"],
            "reference_plugin_enabled": "reference_plugin" in new_record}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ("previous", "replacement"):
        parser.add_argument("--" + option, nargs=2, required=True, type=Path, metavar=("FACTORY_IMG", "INSTALLATION_JSON"))
    parser.add_argument("--card", required=True, type=Path, help="Offline raw copy of the old card")
    parser.add_argument("--output", required=True, type=Path, help="Private update image file")
    parser.add_argument("--verify-only", action="store_true",
                        help="Check an existing update against both factory images and the original card copy")
    parser.add_argument("--scratch", required=True, type=Path, help="Private work directory")
    args = parser.parse_args()
    try:
        print(json.dumps(prepare(args.previous, args.replacement, args.card, args.output, args.scratch,
                                 verify_only=args.verify_only)))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(json.dumps({"type": "error", "message": str(error)}), file=sys.stderr)
        sys.exit(1)
