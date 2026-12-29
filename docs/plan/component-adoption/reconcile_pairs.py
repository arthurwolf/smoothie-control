"""Reconcile a fresh inventory in isolation. Never close a decision on new evidence."""
import csv
import json
from collections import defaultdict
from itertools import product
from pathlib import Path
import sys


def load_scope(folder, prefix):
    data = json.loads((folder / (prefix + 'scope.json')).read_text())
    routes = defaultdict(list)
    resolved = {}
    screens = {row['source']: row['sha256'] for row in
               map(json.loads, (folder / (prefix + 'screens.jsonl')).open())}
    for route in map(json.loads, (folder / (prefix + 'routes.jsonl')).open()):
        source = route['source']
        target = route['destination']
        if resolved.setdefault(source, target) != target:
            raise ValueError(f'Inconsistent destination for {source}')
        if screens[target] != data['destinations'][target]:
            raise ValueError(f'Stale destination {target}')
        routes[target].append([route, screens[source]])
    with (folder / (prefix + 'contexts.csv')).open() as stream:
        for edge in csv.DictReader(stream):
            if not edge['resolved']:
                raise ValueError(f'Unresolved link: {edge}')
            routes[resolved[edge['resolved']]].append([edge, screens[edge['caller']]])
    data['contexts'] = {
        key: sorted(json.dumps(r, sort_keys=True) for r in rows)
        for key, rows in routes.items()
    }
    return data


def reconcile(previous, fresh, rows):
    old = {(row['destination'], row['kind']): row for row in rows}
    if len(old) != len(rows) or old.keys() != set(product(previous['destinations'], previous['components'])):
        raise ValueError('Previous ledger has missing, duplicate or unexpected pairs')
    removed = {key: sorted(previous[key].keys() - fresh[key].keys())
               for key in ('destinations', 'components')}
    if any(removed.values()):
        raise ValueError(f'Preserve and review retired sources before proceeding: {removed}')
    changed = {path for path, digest in previous['destinations'].items()
               if fresh['destinations'][path] != digest or
               previous['contexts'].get(path) != fresh['contexts'].get(path)}
    kinds = {kind for kind, digest in previous['components'].items()
             if fresh['components'][kind] != digest or
             previous['proposals'].get(kind) != fresh['proposals'].get(kind)}
    if any(previous[key] != fresh[key] for key in ('presets', 'controls', 'themes')):
        raise ValueError('Review global display, theme or input changes before reusing decisions')
    if previous['registry'] != fresh['registry'] and previous['components'] == fresh['components']:
        raise ValueError('Registry changed without a component-definition change')
    result, reopened = [], []
    for path, kind in product(sorted(fresh['destinations']), sorted(fresh['components'])):
        row = old.get((path, kind))
        if row and path not in changed and kind not in kinds:
            result.append(row)
            continue
        if row and row['status'] != 'unreviewed':
            reopened.append(dict(row, source_before=previous['destinations'][path],
                                 source_after=fresh['destinations'][path],
                                 context_changed=previous['contexts'].get(path) != fresh['contexts'].get(path),
                                 contract_changed=kind in kinds))
        result.append(dict(destination=path, kind=kind, status='unreviewed', decision_reference=''))
    return result, reopened


if __name__ == '__main__':
    ledger, snapshot, output = map(Path, sys.argv[1:])
    with (ledger / 'pairs.csv').open() as stream:
        prior = list(csv.DictReader(stream))
    pairs, history = reconcile(load_scope(ledger, 'current-'), load_scope(snapshot, ''), prior)
    with (output / 'reopened.jsonl').open('x') as stream:
        for item in history:
            print(json.dumps(item), file=stream)
    with (output / 'pairs.csv').open('x', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=list(prior[0]))
        writer.writeheader()
        writer.writerows(pairs)
    print(json.dumps(dict(type='summary', added=len(pairs)-len(prior), reopened=len(history),
                          total=len(pairs), pending=sum(r['status']=='unreviewed' for r in pairs))))
