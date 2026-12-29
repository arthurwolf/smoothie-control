#!/usr/bin/env python3
"""Embed an authored demo folder, without rewriting its YAML.

The folder is the inventory (plan U9): package.yaml lists no files. Members are
package.yaml first, then every content file of the folder (content_tree.py rule:
no dot-names, source/, tests/, __pycache__/, *.py, *.pyc or *.md), then, when any
member text mentions "shared/", the common shared library from
examples/shared-screens as shared/<path> (the same single copy build_sd_content.py
stages). A demo folder may not carry its own shared/ tree. Runtime admission still
uses the canonical YAML decoder; the per-file sha256 written here is computed from
the embedded bytes, never parsed from a manifest.

With --compiler and --target (plan Task 4.4), every screen member and the built-in
system screens of firmware/content/system are also compiled by sc-compile for that one
target and embedded as SCPK packs keyed by their path below src/ ("demo/home.yaml",
"shared/...", "system/compiling.yaml": the compiler needs <folder>/<file> paths); the runtime reads them as builtin: packs. The
YAML members stay embedded for the readers that still use them.
"""
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from typing import NamedTuple
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
from content_tree import bundled_library, content_files, read_content_members, reject_local_shared  # noqa: E402


def compact_theme(text: bytes) -> bytes:
    """Drop the per-component override section: decoding it needs several hundred KiB of heap, more than a no-PSRAM target has."""
    lines = text.split(b"\n")
    kept, skipping = [], False
    for line in lines:
        if line.startswith(b"components:"):
            skipping = True
            continue
        if skipping and line and not line.startswith((b" ", b"#")):
            skipping = False
        if not skipping:
            kept.append(line)
    return b"\n".join(kept)


def collect(source: Path, library: Path):
    """Return [(logical path, bytes)] for the embedded members, package.yaml first."""
    files = content_files(source)
    if "package.yaml" not in files:
        raise ValueError("Demo folder has no package.yaml")
    reject_local_shared(source, files)
    files.remove("package.yaml")
    members = read_content_members(source, ["package.yaml", *files])
    if any(b"shared/" in data for _, data in members):
        members.extend(("shared/" + name, data) for name, data in bundled_library(library, members))
    return members


STORED = {"members": 0, "packs": 0}  # flash bytes of the last generate(), for the size report
APPLICATION_BUDGET = 4 * 1024 * 1024
SYSTEM_SCREENS = Path(__file__).resolve().parents[1] / "content/system"


BUILTIN_FOLDER = "demo"


def pack_key(member):
    """Source path below src/ of an embedded member: the demo is the interface folder "demo", the library is shared/."""
    return member if member.startswith("shared/") else BUILTIN_FOLDER + "/" + member


class CompiledPack(NamedTuple):
    name: str
    length: int
    sha: bytes
    stored: bytes
    packed_length: int


def compile_packs(members, compiler: Path, target: str, compress: bool):
    """Keep compressed bytes and metadata, never a second set of all raw packs."""
    with tempfile.TemporaryDirectory(prefix="embed-demo-") as staging:
        root = Path(staging)
        folders = set()

        def stage(name, data):
            path = root / 'src' / name
            if path.parent not in folders:
                path.parent.mkdir(parents=True, exist_ok=True)
                folders.add(path.parent)
            path.write_bytes(data)
            # Built-in sources have no card modification time. The compiler
            # stores the staging mtime in every source and dependency stamp.
            os.utime(path, (0, 0))

        for name, data in members:
            stage(pack_key(name), data)
        for screen in sorted(SYSTEM_SCREENS.glob("*.yaml")):
            stage('system/' + screen.name, screen.read_bytes())
        run = subprocess.run([str(compiler), "--src", staging, "--out", staging, "--target", target, "--jsonl"],
                             capture_output=True, text=True)
        lines = [json.loads(line) for line in run.stdout.splitlines() if line.startswith("{")]
        errors = [line for line in lines if line.get("type") == "error"]
        if run.returncode != 0 or errors:
            raise ValueError("sc-compile failed (exit %d): %s %s" % (run.returncode, json.dumps(errors[:5]), run.stderr[-2000:]))
        reports = [line for line in lines if line.get("type") == "result"]
        if not lines or lines[-1] != {"type": "summary", "compiled": len(reports), "failed": 0}:
            raise ValueError("Incomplete sc-compile result")
        packs = []
        for line in sorted(reports, key=lambda report: report['source']):
            name = line['source']
            if packs and name == packs[-1].name:
                raise ValueError(f"Duplicate compiled screen: {name}")
            raw = (root / line['pack']).read_bytes()
            if line['target'] != target or line['bytes'] != len(raw):
                raise ValueError(f"Compiled screen differs from its report: {name}")
            stored, packed = stored_form(name, raw, compress)
            packs.append(CompiledPack(name, len(raw), hashlib.sha256(raw).digest(), stored, packed))
        return packs


@contextmanager
def publish_header(output):
    """Preserve the previous header until an entire replacement is available."""
    temporary = None
    try:
        with tempfile.NamedTemporaryFile('w', dir=output.parent, delete=False, encoding='utf-8') as stream:
            temporary = Path(stream.name)
            yield stream
        if output.is_file() and output.stat().st_size == temporary.stat().st_size:
            with output.open('rb') as previous, temporary.open('rb') as candidate:
                while True:
                    block = candidate.read(65536)
                    if block != previous.read(65536):
                        break
                    if not block:
                        return
        temporary.replace(output)
        temporary = None
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


_DECIMAL_BYTES = tuple(map(str, range(256)))


def digest_initializer(digest: bytes) -> str:
    """Emit the fixed-size digest directly in the file index."""
    if len(digest) != 32:
        raise ValueError("Invalid embedded digest length")
    return '{' + ','.join(map(_DECIMAL_BYTES.__getitem__, digest)) + '}'


def write_array(target, name, stored):
    target.write('static const uint8_t ' + name + '[] = {\n')
    for offset in range(0, len(stored), 32):
        target.write(','.join(map(_DECIMAL_BYTES.__getitem__, stored[offset:offset+32])) + ',\n')
    target.write('};\n')


def stored_form(name, data, compress):
    """(bytes to embed, packed length or 0): members are compressed independently, never package.yaml."""
    packed = zlib.compress(data, 9) if compress and name != "package.yaml" else data
    return (packed, len(packed)) if len(packed) < len(data) else (data, 0)


def member_arrays(members, compress, share):
    """Keep the original file order while sharing immutable bytes between identical members."""
    arrays, indices, seen = [], [], {}
    for name, data, _ in members:
        # The package descriptor must always be readable without decompression.
        index = len(arrays)
        if share and name != "package.yaml":
            index = seen.setdefault(data, index)
        if index == len(arrays):
            arrays.append(stored_form(name, data, compress))
        indices.append(index)
    return arrays, indices


def generate(source: Path, output: Path, compact: bool = False, compress: bool = False, compiler: Path = None,
             target_key: str = None):
    source = source.resolve(strict=True)
    library = source.parents[1] / "examples/shared-screens"
    collected = collect(source, library)
    members = [(name, data, hashlib.sha256(data).digest()) for name, data in collected]
    packs = compile_packs(collected, compiler, target_key, compress) if compiler else []
    member_storage, indices = member_arrays(members, compress, share=compress and not compact)
    # This is a flash-space budget. S3 content is compressed independently,
    # and runtime reads enforce their own uncompressed per-file limits.
    if sum(len(data) for data, _ in member_storage) + sum(len(pack.stored) for pack in packs) > APPLICATION_BUDGET:
        raise ValueError("Embedded demo exceeds reserved application budget")
    theme = (source.parents[1] / "themes/material-dark.yaml").read_bytes()
    if compact:
        theme = compact_theme(theme)
    output.parent.mkdir(parents=True, exist_ok=True)
    with publish_header(output) as target:
        target.write('// Generated by firmware/tools/embed_demo.py from ' + source.name + '; do not edit.\n')
        target.write('namespace smoothie_control::platform {\n')
        STORED.update(members=0, packs=0)
        for index, (stored, _) in enumerate(member_storage):
            STORED["members"] += len(stored)
            write_array(target, 'demo_' + str(index), stored)
        stored_theme, packed_size = stored_form("material-dark.yaml", theme, compress)
        write_array(target, 'demo_theme_data', stored_theme)
        target.write(f'static const BuiltinFile demo_theme = {{"material-dark.yaml",demo_theme_data,'
                     f'{len(theme)},{digest_initializer(hashlib.sha256(theme).digest())},{packed_size}}};\n')
        # Preserve listing order. The runtime binary-searches the two sorted ranges after package.yaml.
        shared_begin = next((i for i, (path, _, _) in enumerate(members) if path.startswith("shared/")), len(members))
        target.write(f'static constexpr size_t demo_shared_begin = {shared_begin};\n')
        target.write('static const BuiltinFile demo_files[] = {\n')
        for index, (name, data, sha) in zip(indices, members):
            packed = member_storage[index][1]
            target.write('{' + json.dumps(name) + ',demo_' + str(index) + ',' + str(len(data)) + ',' + digest_initializer(sha) + ',' + str(packed) + '},\n')
        target.write('};\n')
        # Packs of the firmware's own target, keyed by source path below src/ (absent without --compiler).
        target.write('static constexpr char demo_pack_target[] = ' + json.dumps(target_key or "") + ';\n')
        target.write('static constexpr size_t demo_pack_count = ' + str(len(packs)) + ';\n')
        if packs:
            for index, pack in enumerate(packs):
                STORED["packs"] += len(pack.stored)
                write_array(target, 'demo_pack_' + str(index), pack.stored)
            target.write('static const BuiltinFile demo_packs[] = {\n')
            for index, pack in enumerate(packs):
                target.write('{' + json.dumps(pack.name) + ',demo_pack_' + str(index) + ',' +
                             str(pack.length) + ',' + digest_initializer(pack.sha) + ',' + str(pack.packed_length) + '},\n')
            target.write('};\n')
        else:
            target.write('static const BuiltinFile* const demo_packs = nullptr;\n')
        target.write('}\n')
    return len(members), sum(len(data) for _, data, _ in members), len(packs), sum(pack.length for pack in packs)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--compact-theme", action="store_true")
    parser.add_argument("--compress", action="store_true")
    parser.add_argument("--compiler", type=Path, help="sc-compile binary: also embed packs for --target")
    parser.add_argument("--target", help="compiled-pack target key of this firmware (round-360, rect-800x480, ...)")
    args = parser.parse_args()
    if bool(args.compiler) != bool(args.target):
        parser.error("--compiler and --target go together")
    count, size, pack_count, pack_size = generate(args.source, args.output, args.compact_theme, args.compress, args.compiler, args.target)
    print(json.dumps({"type": "result", "operation": "embed_existing_demo", "files": count, "bytes": size,
                      "packs": pack_count, "pack_bytes": pack_size, "stored_member_bytes": STORED["members"],
                      "stored_pack_bytes": STORED["packs"], "target": args.target}))
