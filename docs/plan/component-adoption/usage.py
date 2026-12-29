"""Reconcile two inventory.py captures. Never infer replacements from net counts."""
import csv
import json
from collections import Counter
from pathlib import Path
import sys


def screens(folder):
    with (folder / 'screens.jsonl').open() as stream:
        rows = [r for r in map(json.loads, stream) if r['scope'] in ('operator', 'demo', 'example')]
    result = {row['source']: row for row in rows}
    if len(result) != len(rows):
        raise ValueError('Duplicate source')
    return result


def report(current, output=None):
    folder = Path(__file__).resolve().parent / 'rollout'
    output = output or folder
    before, after = screens(folder), screens(current)
    if before.keys() - after.keys():
        raise ValueError(sorted(before.keys() - after.keys()))
    with (current / 'components.csv').open() as stream:
        categories = {r['kind']: r['category'] for r in csv.DictReader(stream)}
    changed = Counter()
    totals = Counter()
    records = []
    for path, new in after.items():
        # A newly authored destination has no baseline image or prior usage.
        old = before.get(path, dict(scope=new['scope'], alias={}, sha256=None, direct={}, nested={}))
        scope = old['scope']
        if scope != new['scope'] or old['alias'] != new['alias']:
            raise ValueError('Reconcile route ' + path)
        if old['alias']:
            continue
        record = dict(destination=path, scope=scope, before=old['sha256'], after=new['sha256'])
        for field in ('direct', 'nested'):
            differences = Counter(new[field])
            differences.subtract(old[field])
            record[field] = {k: v for k, v in differences.items() if v}
            for index, row in enumerate((old, new)):
                for kind, count in row[field].items():
                    totals[scope, kind, field, index] += count
        if record['before'] != record['after']:
            changed[scope] += 1
            records.append(record)
    with (output / 'source-changes.jsonl').open('w') as stream:
        for record in records:
            print(json.dumps(record), file=stream)
    with (output / 'usage.csv').open('w') as stream:
        writer = csv.writer(stream)
        writer.writerow(['scope', 'category', 'kind', 'direct_before', 'direct_after', 'nested_before', 'nested_after'])
        for scope in ('operator', 'demo', 'example'):
            for kind, category in sorted(categories.items()):
                writer.writerow([scope, category, kind] + [totals[scope, kind, field, i]
                                 for field in ('direct', 'nested') for i in (0, 1)])
    print(json.dumps(dict(type='summary', changed=changed,
                          changed_direct=sum(bool(r['direct']) for r in records),
                          expanded=sorted({k for r in records for k, v in r['direct'].items() if v > 0}))))


if __name__ == '__main__':
    report(Path(sys.argv[1]))
