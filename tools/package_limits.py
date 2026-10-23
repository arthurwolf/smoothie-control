#!/usr/bin/env python3
"""Report package sizes against the default admission limits (packages/contracts/src/common.ts DEFAULT_LIMITS).

For each package directory (one holding package.yaml) print one JSONL `package` record: file count, total bytes,
package.yaml bytes (the manifest is bounded by max_package_bytes together with the files it lists, not by max_document_bytes), largest screen document in bytes, largest node count in one screen document, depth, and which limits are exceeded.
Exit status 1 when any limit is exceeded. Read-only; the limits are copied here and must follow common.ts.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

import yaml

LIMITS = {'max_package_files': 1048576, 'max_package_bytes': 67108864, 'max_document_bytes': 262144, 'max_nodes': 1024, 'max_depth': 32}
LOADER = getattr(yaml, 'CSafeLoader', yaml.SafeLoader)


def measure(node, depth=1):
    count, deepest = 1, depth
    for child in node.get('children') or []:
        c, d = measure(child, depth + 1)
        count, deepest = count + c, max(deepest, d)
    return count, deepest


def check(directory: Path) -> dict:
    manifest_raw = (directory / 'package.yaml').read_bytes()
    manifest = yaml.load(manifest_raw, Loader=LOADER)
    files = manifest['files']
    total = sum(entry['byte_length'] for entry in files)
    # package.yaml is part of the package: the decoder bounds it by max_package_bytes, not max_document_bytes.
    total += len(manifest_raw)
    largest = (0, '')
    most_nodes = (0, '')
    deepest = (0, '')
    for entry in files:
        if not entry['path'].endswith('.yaml') or entry['path'] in ('theme.yaml', 'interface.yaml'):
            continue
        raw = (directory / entry['path']).read_bytes() if (directory / entry['path']).exists() else None
        if raw is None:
            continue
        largest = max(largest, (len(raw), entry['path']))
        document = yaml.load(raw, Loader=LOADER)
        if isinstance(document, dict) and 'root' in document:
            nodes, depth = measure(document['root'])
            most_nodes = max(most_nodes, (nodes, entry['path']))
            deepest = max(deepest, (depth, entry['path']))
    values = {'max_package_files': len(files), 'max_package_bytes': total, 'max_document_bytes': largest[0], 'max_nodes': most_nodes[0], 'max_depth': deepest[0]}
    return {'type': 'package', 'package': str(directory), 'files': len(files), 'bytes': total, 'manifest_bytes': len(manifest_raw), 'largest_document_bytes': largest[0], 'largest_document': largest[1],
            'max_nodes_in_document': most_nodes[0], 'max_nodes_document': most_nodes[1], 'max_depth': deepest[0],
            'exceeded': {name: {'value': values[name], 'limit': LIMITS[name]} for name in LIMITS if values[name] > LIMITS[name]}}


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('packages', nargs='+', help='package directories')
    args = parser.parse_args(argv)
    failed = False
    for name in args.packages:
        record = check(Path(name))
        failed = failed or bool(record['exceeded'])
        print(json.dumps(record))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main())
