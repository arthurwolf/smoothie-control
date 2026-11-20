#!/usr/bin/env python3
"""One-off migration of an SD card (or a staging folder) to the plain-folder layout.

Plan docs/plan/2026-11-20-compiled-screens-plain-folders.md, Task 1.9:
  interfaces/<x>/        -> data/screens/src/<x>/
  shared/                -> data/screens/src/shared/
  revisions/sc-<hex>/    -> data/screens/src/imported-<first 8 hex>/   (only complete revisions:
                            a folder with a .staging marker is an unfinished upload and is skipped)
Every moved package.yaml loses its `files:` list (the folder is now the inventory) and every moved
interface.yaml gets `id:` equal to its new folder name (the catalogue requires id == folder).
config.yaml and data/fonts stay as they are. Old artefacts (selection.*, sc-platform/,
.smoothie-screen-cache-*) are left in place and reported as safe to delete.
An existing target folder is never overwritten.

Dry run by default; --apply performs the moves. Output: JSONL on stdout, one object per line with
`type` progress | warning | summary | error. Exit 0 on success, 2 when ROOT is not a directory.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import sys
from pathlib import Path

FOLDER = re.compile(r'[a-z][a-z0-9_-]{0,47}\Z')
REVISION = re.compile(r'sc-([0-9a-f]{8,})\Z')
SRC = Path('data/screens/src')
LEFTOVER = re.compile(r'(selection\.\d+|sc-platform|\.smoothie-screen-cache-.*)\Z')


def emit(line_type: str, **fields) -> None:
    print(json.dumps({'type': line_type, **fields}), flush=True)


def strip_files_list(text: str) -> str:
    """Removes the top-level `files:` key and its block (indented lines and `-` items)."""
    out, skipping = [], False
    for line in text.splitlines(keepends=True):
        if skipping:
            if line.strip() == '' or line[0] in ' \t-':
                continue
            skipping = False
        if re.match(r'files\s*:', line):
            skipping = True
            continue
        out.append(line)
    return ''.join(out)


def set_interface_id(text: str, folder: str) -> str:
    replaced, count = re.subn(r'(?m)^id\s*:.*$', f'id: "{folder}"', text, count=1)
    return replaced if count else text


def plan_moves(root: Path) -> list[tuple[Path, Path, str]]:
    """(source, target folder name under data/screens/src, kind) in a stable order; warnings emitted here."""
    moves: list[tuple[Path, Path, str]] = []
    interfaces = root / 'interfaces'
    if interfaces.is_dir():
        for entry in sorted(interfaces.iterdir()):
            if not entry.is_dir() or entry.name.startswith('.'):
                continue
            if not FOLDER.match(entry.name) or entry.name == 'shared':
                emit('warning', reason='invalid_folder', path=str(entry.relative_to(root)),
                     message='Folder names start with a-z and use up to 48 of a-z, 0-9, "_" or "-"; rename it and run again')
                continue
            moves.append((entry, SRC / entry.name, 'interface'))
    shared = root / 'shared'
    if shared.is_dir():
        moves.append((shared, SRC / 'shared', 'shared'))
    revisions = root / 'revisions'
    if revisions.is_dir():
        for entry in sorted(revisions.iterdir()):
            match = REVISION.match(entry.name)
            if not entry.is_dir() or not match:
                continue
            if (entry / '.staging').exists():
                emit('warning', reason='incomplete_revision', path=str(entry.relative_to(root)),
                     message='Unfinished upload (.staging present); not migrated')
                continue
            moves.append((entry, SRC / f'imported-{match.group(1)[:8]}', 'revision'))
    return moves


def rewrite_metadata(folder: Path, name: str, root: Path) -> None:
    package = folder / 'package.yaml'
    if package.is_file():
        text = package.read_text(encoding='utf-8')
        stripped = strip_files_list(text)
        if stripped != text:
            package.write_text(stripped, encoding='utf-8')
            emit('progress', action='strip_files_list', path=str(package.relative_to(root)))
    meta = folder / 'interface.yaml'
    if meta.is_file():
        text = meta.read_text(encoding='utf-8')
        updated = set_interface_id(text, name)
        if updated != text:
            meta.write_text(updated, encoding='utf-8')
            emit('warning', reason='interface_id_changed', path=str(meta.relative_to(root)),
                 message=f'id set to "{name}" to match its folder')
    elif name != 'shared':
        emit('warning', reason='interface_yaml_missing', path=str(folder.relative_to(root)),
             message='No interface.yaml: the panel lists this folder as invalid until one is added')


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('root', help='mounted card or staging directory')
    parser.add_argument('--apply', action='store_true', help='perform the moves (default: dry run)')
    args = parser.parse_args(argv)
    root = Path(args.root)
    if not root.is_dir():
        emit('error', code='root_missing', message=f'{root} is not a directory')
        return 2
    moved = skipped = 0
    for source, target, kind in plan_moves(root):
        destination = root / target
        if destination.exists():
            emit('warning', reason='target_exists', path=str(source.relative_to(root)), target=str(target),
                 message='Target already exists; nothing overwritten')
            skipped += 1
            continue
        emit('progress', action='move', kind=kind, path=str(source.relative_to(root)), target=str(target), applied=args.apply)
        if args.apply:
            destination.parent.mkdir(parents=True, exist_ok=True)
            os.rename(source, destination)
            rewrite_metadata(destination, target.name, root)
        moved += 1
    for entry in sorted(root.iterdir()):
        if LEFTOVER.match(entry.name):
            emit('warning', reason='safe_to_delete', path=entry.name, message='Old-layout artefact, unused by the new firmware')
    for name in ('interfaces', 'revisions'):
        folder = root / name
        if folder.is_dir() and args.apply and not any(folder.iterdir()):
            folder.rmdir()
            emit('progress', action='remove_empty', path=name)
    emit('summary', applied=args.apply, moved=moved if args.apply else 0, planned=moved, skipped=skipped,
         result_root=str(root / SRC))
    return 0


if __name__ == '__main__':
    sys.exit(main())
