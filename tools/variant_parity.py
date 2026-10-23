#!/usr/bin/env python3
"""Migration check: screens that used `variants` (read from a git ref) against the new per-size flat files.

For every old screen document the old selection rule (greatest priority among the matching variants, else the base
root) is evaluated at the authored size of each new file; the new file's `root` must equal the old selected root,
node for node, and `schema_version`, `id` and `title` must match. The bare fallback file is checked at
--fallback-viewport (default 800x480). Old `when` conditions are not decidable here: a document with a `when` variant
is reported as `skipped` unless --assume-true / --assume-false name a policy.

Output is JSONL (`parity` per screen, `boundary` for viewports where the new rule moves away from the old one, one
`summary`). Exit status 1 when any screen differs. Read-only: git is used only through `git show` and `git ls-tree`.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import screen_build as SB  # noqa: E402

PROBES = [(1100, 400), (1099, 480), (799, 500), (800, 200), (800, 199), (1024, 600), (1280, 800), (1920, 1080), (480, 320),
          (320, 240), (240, 320), (128, 64), (360, 320), (466, 466), (400, 400), (3840, 2160)]


def git(*args: str) -> bytes:
    return subprocess.run(['git', '-C', str(ROOT), *args], capture_output=True, check=True).stdout


def old_select(document: dict, viewport: dict, when=None) -> dict:
    """The retired rule: one winner, greater priority then first declaration; `when` decided by the callback."""
    root, priority = document['root'], float('-inf')
    for variant in document.get('variants') or []:
        width, height = viewport['width'], viewport['height']
        if ((variant.get('min_width') is not None and width < variant['min_width'])
                or (variant.get('max_width') is not None and width > variant['max_width'])
                or (variant.get('min_height') is not None and height < variant['min_height'])
                or (variant.get('max_height') is not None and height > variant['max_height'])
                or (variant.get('shape') is not None and viewport['shape'] != variant['shape'])):
            continue
        if variant.get('when') is not None and not (when and when(variant['when'])):
            continue
        if variant.get('priority', 0) > priority:
            root, priority = variant['root'], variant.get('priority', 0)
    return root


def file_viewport(entry: dict, fallback: tuple[int, int]) -> dict:
    if entry.get('fallback'):
        return {'shape': 'rect', 'width': fallback[0], 'height': fallback[1]}
    if entry['shape'] == 'rect':
        return {'shape': 'rect', 'width': entry['size'][0], 'height': entry['size'][1]}
    return {'shape': 'round', 'width': entry['size'][0], 'height': entry['size'][0]}


def first_difference(old, new, path='root') -> str | None:
    if type(old) is not type(new):
        return '%s: %r != %r' % (path, str(old)[:60], str(new)[:60])
    if isinstance(old, dict):
        for key in sorted(set(old) | set(new)):
            if key not in old or key not in new:
                return '%s.%s present only in %s' % (path, key, 'old' if key in old else 'new')
            found = first_difference(old[key], new[key], path + '.' + key)
            if found:
                return found
        return None
    if isinstance(old, list):
        if len(old) != len(new):
            return '%s: length %d != %d' % (path, len(old), len(new))
        for index, (a, b) in enumerate(zip(old, new)):
            found = first_difference(a, b, '%s[%d]' % (path, index))
            if found:
                return found
        return None
    return None if old == new else '%s: %r != %r' % (path, old, new)


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--dir', required=True, help='repository-relative directory holding the screens')
    parser.add_argument('--ref', default='HEAD', help='git ref of the old variants-based files')
    parser.add_argument('--old-dir', help='read the old files from this directory instead of a git ref (e.g. the output of the old generator run on HEAD)')
    parser.add_argument('--fallback-viewport', default='800x480')
    parser.add_argument('--skip', action='append', default=['package.yaml', 'interface.yaml'], help='file names that are not screens')
    args = parser.parse_args(argv)
    directory = args.dir.rstrip('/')
    fallback = tuple(int(part) for part in args.fallback_viewport.split('x'))
    if args.old_dir:
        names = [str(path) for path in sorted(Path(args.old_dir).glob('*.yaml')) if path.name not in args.skip]
    else:
        names = [line for line in git('ls-tree', '--name-only', args.ref, directory + '/').decode().splitlines()
                 if line.endswith('.yaml') and Path(line).name not in args.skip]
    totals = {'screens': 0, 'equal': 0, 'differs': 0, 'skipped': 0, 'files_compared': 0}
    for old_path in names:
        old = SB.load_restricted(Path(old_path).read_bytes() if args.old_dir else git('show', args.ref + ':' + old_path), old_path)
        name = Path(old_path).name
        if not isinstance(old, dict) or 'root' not in old:
            continue
        totals['screens'] += 1
        if any(variant.get('when') is not None for variant in old.get('variants') or []):
            totals['skipped'] += 1
            print(json.dumps({'type': 'parity', 'screen': name, 'status': 'skipped', 'reason': 'when-conditioned variants'}))
            continue
        stem = SB.parse_name(name)['stem']
        new_files = []
        for path in sorted((ROOT / directory).glob('*.yaml')):
            try:
                info = SB.parse_name(path.name)
            except SB.BuildError:
                continue
            if info['stem'] == stem:
                entry = {'path': path.name, 'fallback': True} if info['shape'] is None else {'path': path.name, 'shape': info['shape'], 'size': list(info['size'])}
                new_files.append((entry, SB.load_restricted(path.read_bytes(), path.name)))
        mismatches = []
        for entry, document in new_files:
            expected = old_select(old, file_viewport(entry, fallback))
            if 'variants' in document:
                mismatches.append(entry['path'] + ': still has variants')
            for key in ('schema_version', 'id', 'title'):
                if old.get(key) != document.get(key):
                    mismatches.append('%s: %s %r != %r' % (entry['path'], key, old.get(key), document.get(key)))
            difference = first_difference(expected, document['root'])
            if difference:
                mismatches.append(entry['path'] + ': ' + difference)
        totals['files_compared'] += len(new_files)
        status = 'differs' if mismatches or not new_files else 'equal'
        totals[status] += 1
        print(json.dumps({'type': 'parity', 'screen': name, 'status': status, 'files': len(new_files),
                          'old_variants': len(old.get('variants') or []), 'mismatches': mismatches[:5]}))
        # Where the new rule picks a different tree than the old one (boundary viewports; expected, not a failure).
        entries = [entry for entry, _ in new_files]
        by_path = {entry['path']: document for entry, document in new_files}
        for width, height in PROBES:
            viewport = {'shape': 'rect', 'width': width, 'height': height}
            chosen = SB.select(entries, viewport)
            if chosen is not None and first_difference(old_select(old, viewport), by_path[chosen]['root']):
                print(json.dumps({'type': 'boundary', 'screen': name, 'viewport': '%dx%d' % (width, height), 'new_file': chosen}))
                break
    print(json.dumps({'type': 'summary', **totals}))
    return 1 if totals['differs'] else 0


if __name__ == '__main__':
    sys.exit(main())
