"""Recheck facts behind reopened pairs. This never approves a screen or edits the ledger."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

import inputs
import observations
import series
from inventory import ROOT, ScreenLoader, yaml, nodes


def read_previous(paths):
    records = {}
    for path in paths:
        with path.open() as stream:
            for record in map(json.loads, stream):
                key = record['destination'], record['sha256']
                if key in records and records[key] != record:
                    raise ValueError(f'Conflicting evidence for {key}')
                records[key] = record
    return records


def inspect_change(row, previous):
    name = row['destination']
    path = Path(name)
    if path.is_absolute() or '..' in path.parts or '#' in name:
        raise ValueError(name)
    raw = (ROOT/path).read_bytes()
    revision = sha256(raw).hexdigest()
    if revision != row['sha256']:
        raise ValueError(f'Input changed during review: {name}')
    doc = yaml.load(raw, Loader=ScreenLoader)
    record = dict(destination=name, sha256=revision)
    facts = dict(inputs=inputs.from_document(doc, record),
                 observations=observations.from_document(doc, record),
                 series=series.from_document(doc, record))
    old = previous.get((name, row['before']))
    changes = []
    for group, current in facts.items():
        prior = (old or {}).get(group, {})
        for key in sorted((prior.keys() | current.keys()) - {'sha256', 'type'}):
            if key not in prior or key not in current or prior[key] != current[key]:
                changes.append(f'{group}.{key}')
    layouts = []
    for variant in [doc, *doc.get('variants', [])]:
        items = list(nodes(variant['root']))
        layouts.append(dict(controls=[n for n in items if n['kind'] in inputs.INPUTS],
                            events=[dict(id=n.get('id'),events=n['events']) for n in items if 'events' in n],
                            badges=[n for n in items if n['kind']=='badge']))
    if sha256((ROOT/path).read_bytes()).hexdigest() != revision:
        raise ValueError(f'Input changed during review: {name}')
    return dict(type='result', destination=name, sha256=revision, prior=row['before'],
                prior_available=old is not None, differences=changes, layouts=layouts, **facts)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--changes', type=Path, required=True)
    parser.add_argument('--previous', type=Path, nargs='+', required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    if Path.cwd() != ROOT:
        parser.error('Run from the project root')
    previous = read_previous(args.previous)
    rows = json.loads(args.changes.read_text())
    with args.output.open('x') as out:
        for row in rows:
            print(json.dumps(inspect_change(row, previous), separators=(',', ':')), file=out)
    print(json.dumps(dict(type='summary', destinations=len(rows), output=str(args.output))))
