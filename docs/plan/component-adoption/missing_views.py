"""Prepare render inputs for uncovered hosts and parameters. This emits no test results."""
import argparse
from collections import Counter
from hashlib import sha256
from itertools import product
import json
from pathlib import Path

from check_frames import check_jobs, context_gaps, identity, read


def plan(directory, jobs, prefix):
    check_jobs(jobs)
    scope = read(directory / (prefix + 'scope.json'))
    gaps = context_gaps(directory, jobs, prefix)
    if gaps['wrong_route']:
        raise ValueError('Reconcile changed route identities before scheduling replacements')
    removed = {identity(case) for case in gaps['extra']}
    changed = [case for case in jobs['cases']
               if identity(case) not in removed and
               jobs['sources'][case['destination']] != scope['destinations'][case['destination']]]
    cases = gaps['missing'] + changed
    if jobs['presets'] != scope['presets']:
        raise ValueError('Rebuild the preset matrix before scheduling incremental captures')
    sources = {c['destination']:scope['destinations'][c['destination']] for c in cases}
    root = Path(__file__).resolve().parents[3]
    stale = []
    with (directory / (prefix + 'screens.jsonl')).open() as stream:
        for row in map(json.loads, stream):
            if row['scope'] not in {'operator', 'demo', 'example'}:
                continue
            path = root / row['source']
            if not path.is_file() or sha256(path.read_bytes()).hexdigest() != row['sha256']:
                stale.append(row['source'])
    return dict(cases=cases, sources=sources, stale=stale,
                presets=scope['presets'], tasks=list(product(range(len(cases)), range(len(scope['presets'])))),
                missing_count=len(gaps['missing']), changed_count=len(changed), removed=gaps['extra'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('inventory', type=Path)
    parser.add_argument('jobs', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--prefix', default='current-')
    args = parser.parse_args()
    result = plan(args.inventory, read(args.jobs), args.prefix)
    check_jobs(result)
    if not result['stale']:
        with args.output.open('x') as out:
            json.dump(result, out, indent=2)
    print(json.dumps(dict(type='warning' if result['stale'] else 'summary',
                          path=None if result['stale'] else str(args.output), tasks=len(result['tasks']),
                          missing=result['missing_count'], changed=result['changed_count'],
                          stale=result['stale'], removed=len(result['removed']),
                          hosts=Counter(c['host'] for c in result['cases']))))
    if result['stale']:
        raise SystemExit('Regenerate inventory before rendering stale destinations')
