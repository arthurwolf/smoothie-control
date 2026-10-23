#!/usr/bin/env python3
"""Validate and embed the existing authored demo, without rewriting its YAML.

This intentionally accepts the repository author's fixed manifest serialization,
not arbitrary YAML. Runtime admission still uses the canonical YAML decoder.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re


def generate(source: Path, output: Path):
    source = source.resolve(strict=True)
    manifest = (source / "package.yaml").read_bytes()
    text = manifest.decode("utf-8")
    # The authoring tool writes one compact flow-style mapping per inventory file (tools/screen_build.py dump_yaml).
    pattern = re.compile(r'(?m)^  - \{path: ("[^"\n]+"), byte_length: ([0-9]+), sha256: "([0-9a-f]{64})", media_type: "[^"\n]+"\}$')
    records = pattern.findall(text)
    if not records or len(records) != len(re.findall(r'(?m)^  - \{path:', text)):
        raise ValueError("Unsupported or empty authored demo manifest")
    digest = hashlib.sha256(manifest).hexdigest()
    members = [("package.yaml", manifest, digest)]
    seen = {"package.yaml"}
    for quoted, length, expected in records:
        name = json.loads(quoted)
        path = Path(name)
        if path.is_absolute() or ".." in path.parts or name in seen:
            raise ValueError("Unsafe or duplicate demo member: " + name)
        # `shared/<library>/...` members keep one physical copy in examples/shared-screens (as build_sd_content.py stages them).
        root = source.parents[1] / "examples/shared-screens" if path.parts[0] == "shared" else source
        candidate = root / (Path(*path.parts[1:]) if root != source else path)
        if any(parent.is_symlink() for parent in (candidate, *candidate.parents) if parent != root and parent.is_relative_to(root)):
            raise ValueError("Demo symlinks are not package members")
        physical = candidate.resolve(strict=True)
        if not physical.is_relative_to(root):
            raise ValueError("Demo member escapes its source")
        data = physical.read_bytes()
        if len(data) != int(length) or hashlib.sha256(data).hexdigest() != expected:
            raise ValueError("Demo manifest digest/length mismatch: " + name)
        members.append((name, data, expected))
        seen.add(name)
    if sum(len(data) for _, data, _ in members) > 4 * 1024 * 1024:
        raise ValueError("Embedded demo exceeds reserved application budget")
    theme = (source.parents[1] / "themes/material-dark.yaml").read_bytes()
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w") as target:
        target.write('// Generated from demos/3d-printer/package.yaml; do not edit.\n')
        target.write('namespace smoothie_control::platform {\n')
        target.write('static constexpr char demo_revision[] = "builtin-demo-' + digest[:16] + '";\n')
        for index, (_, data, _) in enumerate(members):
            target.write('static const uint8_t demo_' + str(index) + '[] = {\n')
            for offset in range(0, len(data), 32):
                target.write(','.join(str(b) for b in data[offset:offset+32]) + ',\n')
            target.write('};\n')
        target.write('static const uint8_t demo_theme_data[] = {' + ','.join(str(b) for b in theme) + '};\n')
        target.write('static const BuiltinFile demo_theme = {"material-dark.yaml",demo_theme_data,' + str(len(theme)) + ',"' + hashlib.sha256(theme).hexdigest() + '"};\n')
        target.write('static const BuiltinFile demo_files[] = {\n')
        for index, (name, data, sha) in enumerate(members):
            target.write('{' + json.dumps(name) + ',demo_' + str(index) + ',' + str(len(data)) + ',"' + sha + '"},\n')
        target.write('};\n}\n')
    return len(members), sum(len(data) for _, data, _ in members)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    count, size = generate(args.source, args.output)
    print(json.dumps({"type": "result", "operation": "embed_existing_demo", "files": count, "bytes": size}))
