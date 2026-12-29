"""List changed authoring inputs without repeating a validation run."""
import argparse
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import sys

from authoring_checks import INPUTS, ROOT, changes, emit, snapshot
from content_tree import read_snapshot
from inventory_counts import unique_fields


@dataclass(frozen=True)
class Inputs:
    hashes: dict[str, str]
    outcome: str

    @classmethod
    def saved(cls, folder):
        def read(name):
            path = folder / name
            return read_snapshot(path, path.lstat())

        results = json.loads(read('results.json'), object_pairs_hook=unique_fields)
        summary = results['summary']
        raw = read('inputs.json')
        if hashlib.sha256(raw).hexdigest() != summary['input_sha256']:
            raise ValueError(f'{folder}: input list digest mismatch')
        hashes = json.loads(raw, object_pairs_hook=unique_fields)
        if not isinstance(hashes, dict) or not hashes:
            raise ValueError(f'{folder}: expected a nonempty file list')
        for path, digest in hashes.items():
            if not isinstance(digest, str) or not re.fullmatch('[a-f0-9]{64}', digest):
                raise ValueError(f'{path}: invalid file digest')
            if not path or path.startswith('/') or any(p in ('', '.', '..') for p in path.split('/')):
                raise ValueError(f'{folder}: invalid relative input name {path!r}')
        if summary['outcome'] not in ('failed', 'stale', 'passed'):
            raise ValueError(f'{folder}: missing or invalid outcome')
        return cls(hashes, summary['outcome'])

    @classmethod
    def current(cls, root, inputs):
        available = []
        for name in inputs:
            path = root / name
            if path.is_symlink() or path.exists():
                available.append(name)
        return cls(snapshot(root, available), 'not-tested')


def differences(before, after):
    for path in changes(before.hashes, after.hashes):
        old = before.hashes.get(path)
        new = after.hashes.get(path)
        change = 'added' if old is None else 'removed' if new is None else 'modified'
        yield dict(path=path, change=change, before=old, after=new)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('run', type=Path, help='Completed authoring run directory')
    parser.add_argument('--against', type=Path, help='Second saved run instead of the current checkout')
    args = parser.parse_args(argv)
    try:
        before = Inputs.saved(args.run)
        after = Inputs.saved(args.against) if args.against else Inputs.current(ROOT, INPUTS)
        rows = list(differences(before, after))
    except (OSError, ValueError, TypeError, KeyError) as exc:
        emit('error', error=str(exc))
        return 2
    for row in rows:
        emit('difference', **row)
    emit('summary', changed=len(rows), before_files=len(before.hashes), after_files=len(after.hashes),
         before_outcome=before.outcome, after_outcome=after.outcome)
    return int(bool(rows))


if __name__ == '__main__':
    sys.exit(main())
