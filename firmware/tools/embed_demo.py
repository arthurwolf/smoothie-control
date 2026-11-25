#!/usr/bin/env python3
"""Embed an authored demo folder, without rewriting its YAML.

The folder is the inventory (plan U9): package.yaml lists no files. Members are
package.yaml first, then every content file of the folder (content_tree.py rule:
no dot-names, source/, tests/, __pycache__/, *.py, *.pyc or *.md), then, when any
member text mentions "shared/", the whole shared library from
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
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
from content_tree import content_files, reject_local_shared, safe_member  # noqa: E402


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
    members = [("package.yaml", safe_member(source, "package.yaml").read_bytes())]
    members += [(name, safe_member(source, name).read_bytes()) for name in files if name != "package.yaml"]
    if any(b"shared/" in data for _, data in members):
        # Gesture utilities are opened by fixed shared/ paths from the runtime, so a
        # demo that uses the library at all embeds all of it (about 360 KB).
        members += [("shared/" + name, safe_member(library, name).read_bytes()) for name in content_files(library)]
    return members


STORED = {"members": 0, "packs": 0}  # flash bytes of the last generate(), for the size report
SYSTEM_SCREENS = Path(__file__).resolve().parents[1] / "content/system"


BUILTIN_FOLDER = "demo"


def pack_key(member):
    """Source path below src/ of an embedded member: the demo is the interface folder "demo", the library is shared/."""
    return member if member.startswith("shared/") else BUILTIN_FOLDER + "/" + member


def compile_packs(members, compiler: Path, target: str):
    """Compile the members plus the system screens for one target; return [(source path below src/, pack bytes)]."""
    with tempfile.TemporaryDirectory(prefix="embed-demo-") as staging:
        root = Path(staging)
        for name, data in members:
            path = root / "src" / pack_key(name)
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        for screen in sorted(SYSTEM_SCREENS.glob("*.yaml")):
            path = root / "src/system" / screen.name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(screen.read_bytes())
        run = subprocess.run([str(compiler), "--src", staging, "--out", staging, "--target", target, "--jsonl"],
                             capture_output=True, text=True)
        lines = [json.loads(line) for line in run.stdout.splitlines() if line.startswith("{")]
        errors = [line for line in lines if line.get("type") == "error"]
        if run.returncode != 0 or errors:
            raise ValueError("sc-compile failed (exit %d): %s %s" % (run.returncode, json.dumps(errors[:5]), run.stderr[-2000:]))
        packs = [(line["source"], (root / line["pack"]).read_bytes()) for line in lines if line.get("type") == "result"]
    return sorted(packs)


def write_array(target, name, stored):
    target.write('static const uint8_t ' + name + '[] = {\n')
    for offset in range(0, len(stored), 32):
        target.write(','.join(str(b) for b in stored[offset:offset+32]) + ',\n')
    target.write('};\n')


def stored_form(name, data, compress):
    """(bytes to embed, packed length or 0): members are compressed independently, never package.yaml."""
    packed = zlib.compress(data, 9) if compress and name != "package.yaml" else data
    return (packed, len(packed)) if len(packed) < len(data) else (data, 0)


def generate(source: Path, output: Path, compact: bool = False, compress: bool = False, compiler: Path = None,
             target_key: str = None):
    source = source.resolve(strict=True)
    library = source.parents[1] / "examples/shared-screens"
    collected = collect(source, library)
    identity = hashlib.sha256()
    members = []
    for name, data in collected:
        # The revision changes whenever any embedded path or byte changes.
        identity.update(name.encode() + b"\0" + str(len(data)).encode() + b"\0" + data)
        members.append((name, data, hashlib.sha256(data).hexdigest()))
    digest = identity.hexdigest()
    packs = compile_packs(collected, compiler, target_key) if compiler else []
    if sum(len(data) for _, data, _ in members) + sum(len(data) for _, data in packs) > 4 * 1024 * 1024:
        raise ValueError("Embedded demo exceeds reserved application budget")
    theme = (source.parents[1] / "themes/material-dark.yaml").read_bytes()
    if compact:
        theme = compact_theme(theme)
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w") as target:
        target.write('// Generated by firmware/tools/embed_demo.py from ' + source.name + '; do not edit.\n')
        target.write('namespace smoothie_control::platform {\n')
        target.write('static constexpr char demo_revision[] = "builtin-demo-' + digest[:16] + '";\n')
        packed_lengths = []
        for index, (name, data, _) in enumerate(members):
            stored, packed = stored_form(name, data, compress)
            packed_lengths.append(packed)
            STORED["members"] += len(stored)
            write_array(target, 'demo_' + str(index), stored)
        target.write('static const uint8_t demo_theme_data[] = {' + ','.join(str(b) for b in theme) + '};\n')
        target.write('static const BuiltinFile demo_theme = {"material-dark.yaml",demo_theme_data,' + str(len(theme)) + ',"' + hashlib.sha256(theme).hexdigest() + '"};\n')
        target.write('static const BuiltinFile demo_files[] = {\n')
        for index, (name, data, sha) in enumerate(members):
            target.write('{' + json.dumps(name) + ',demo_' + str(index) + ',' + str(len(data)) + ',"' + sha + '",' + str(packed_lengths[index]) + '},\n')
        target.write('};\n')
        # Packs of the firmware's own target, keyed by source path below src/ (absent without --compiler).
        target.write('static constexpr char demo_pack_target[] = ' + json.dumps(target_key or "") + ';\n')
        target.write('static constexpr size_t demo_pack_count = ' + str(len(packs)) + ';\n')
        if packs:
            pack_lengths = []
            for index, (name, data) in enumerate(packs):
                stored, packed = stored_form(name, data, compress)
                pack_lengths.append(packed)
                STORED["packs"] += len(stored)
                write_array(target, 'demo_pack_' + str(index), stored)
            target.write('static const BuiltinFile demo_packs[] = {\n')
            for index, (name, data) in enumerate(packs):
                target.write('{' + json.dumps(name) + ',demo_pack_' + str(index) + ',' + str(len(data)) + ',"' + hashlib.sha256(data).hexdigest() + '",' + str(pack_lengths[index]) + '},\n')
            target.write('};\n')
        else:
            target.write('static const BuiltinFile* const demo_packs = nullptr;\n')
        target.write('}\n')
    return len(members), sum(len(data) for _, data, _ in members), len(packs), sum(len(data) for _, data in packs)
    return len(members), sum(len(data) for _, data, _ in members)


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
