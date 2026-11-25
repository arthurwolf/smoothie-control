#!/usr/bin/env python3
"""Stage the adaptive screen packs and trusted digest index for the web build."""

import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import struct


def read_identity(payload: bytes) -> tuple[str, list[str]]:
    """Read the source and dependency paths from a compiler-produced SCPK."""
    if len(payload) < 192 or payload[:4] != b'SCPK' or payload[8] != 1:
        raise ValueError('expected a compiled screen pack')
    version, header_size = struct.unpack_from('<HH', payload, 4)
    target, source = struct.unpack_from('<II', payload, 16)
    dependencies, links, body, body_bytes, table, count = struct.unpack_from('<6I', payload, 40)
    text = table + count * 8
    if (version != 1 or header_size != 192 + 52 * dependencies + 4 * links
            or header_size != table or text > body or body + body_bytes != len(payload)):
        raise ValueError('invalid compiled pack layout')
    if hashlib.sha256(payload[table:]).digest() != payload[header_size - 32:header_size]:
        raise ValueError('corrupt compiled pack body')

    def string(index: int) -> str:
        if index >= count:
            raise ValueError('pack string index out of range')
        offset, size = struct.unpack_from('<II', payload, table + 8 * index)
        if text + offset + size > body:
            raise ValueError('invalid pack string range')
        return payload[text + offset:text + offset + size].decode()

    if string(target) != 'adaptive':
        raise ValueError('expected an adaptive pack')
    return string(source), [
        string(struct.unpack_from('<I', payload, 160 + 52 * i)[0])
        for i in range(dependencies)
    ]


def stage(pack_root: Path, output: Path, registry: Path) -> int:
    """Write a fresh asset tree from qualified compiler output."""
    registry_digest = hashlib.sha256(registry.read_bytes()).digest()
    index = {}
    output.mkdir()
    for pack in sorted(pack_root.rglob('*.scpk')):
        payload = pack.read_bytes()
        if payload[:4] == b'SCPK' and payload[8:9] != b'\x01':
            continue
        source, dependencies = read_identity(payload)
        relative = pack.relative_to(pack_root)
        if relative.as_posix() != PurePosixPath(source).with_suffix('.scpk').as_posix():
            raise ValueError(f'{pack}: source path does not match output path')
        if payload[64:96] != registry_digest:
            raise ValueError(f'{pack}: build registry does not match pack registry')
        target = output / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(payload)
        index[source] = {
            'bytes': len(payload),
            'sha256': hashlib.sha256(payload).hexdigest(),
            'source_sha256': payload[128:160].hex(),
            'registry_sha256': registry_digest.hex(),
            'dependencies': dependencies,
        }
    if not index:
        raise ValueError('no adaptive screen packs found')
    (output / 'index.json').write_text(json.dumps(index, sort_keys=True, separators=(',', ':')) + '\n')
    return len(index)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('compiled_adaptive', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--registry', type=Path, default=Path('contracts/components/out/component-registry.screg'))
    args = parser.parse_args()
    count = stage(args.compiled_adaptive, args.output, args.registry)
    print(json.dumps({'type': 'artifact', 'path': str(args.output), 'packs': count}))


if __name__ == '__main__':
    main()
