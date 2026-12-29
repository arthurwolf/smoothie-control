"""Reject drift and invalid component instances before scheduling screen renders."""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import sys

from audit import binding_conflicts, missing_component_ids
from inventory import ROOT, ScreenLoader, yaml


def inspect_document(raw, registry):
    document = yaml.load(raw, Loader=ScreenLoader)
    for location, kind in missing_component_ids(document, registry):
        yield dict(error='missing_component_id', pointer=location, kind=kind)
    for index, node, kind, prop in binding_conflicts(document, registry):
        yield dict(error='set_and_bound', layout=index, node=node, kind=kind, prop=prop)


def check_snapshot(root, rows, scope, registry):
    """Include callers and aliases, even when only their target is rendered."""
    expected = {}
    for row in rows:
        if row['scope'] not in {'operator', 'demo', 'example'}:
            continue
        path = row['source']
        if path in expected:
            yield dict(source=path, error='duplicate_source')
        expected[path] = row['sha256']
    for destination, revision in scope['destinations'].items():
        path, marker, _ = destination.partition('#')
        if not marker and expected.get(path) != revision:
            yield dict(source=path, error='scope_mismatch')
        if marker:
            if path in expected and expected[path] != revision:
                yield dict(source=path, error='runtime_revision_mismatch')
            expected[path] = revision
    for path, revision in sorted(expected.items()):
        if Path(path).is_absolute() or '..' in Path(path).parts:
            yield dict(source=path, error='invalid_path')
            continue
        try:
            raw = (root / path).read_bytes()
            current = sha256(raw).hexdigest()
            if current != revision:
                yield dict(source=path, error='changed', expected=revision, actual=current)
            if path.endswith(('.yaml', '.yml')):
                for issue in inspect_document(raw, registry):
                    yield dict(source=path, **issue)
        except (OSError, ValueError, yaml.YAMLError) as exc:
            yield dict(source=path, error='unreadable', detail=str(exc))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('snapshot', type=Path)
    snapshot = parser.parse_args().snapshot
    scope = json.loads((snapshot / 'scope.json').read_text())
    raw = (ROOT / 'contracts/components/registry.json').read_bytes()
    registry = json.loads(raw)['components']
    errors = Counter()
    with (snapshot / 'screens.jsonl').open() as stream:
        rows = list(map(json.loads, stream))
    output = snapshot / 'source-issues.jsonl'
    with output.open('x') as out:
        def report(issue):
            errors[issue['error']] += 1
            print(json.dumps(dict(type='error', **issue)), file=out)

        if sha256(raw).hexdigest() != scope['registry']:
            report(dict(source='contracts/components/registry.json', error='changed'))
        for issue in check_snapshot(ROOT, rows, scope, registry):
            report(issue)
    print(json.dumps(dict(type='summary', errors=errors, output=str(output))))
    return int(bool(errors))


if __name__ == '__main__':
    sys.exit(main())
