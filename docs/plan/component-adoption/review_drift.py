"""Show which recorded facts changed for each reopened pair. Never update decisions here."""
import argparse
import json
from collections import Counter
from pathlib import Path
from audit import ROOT, digest


def index(records):
    result = {}
    for r in records:
        if r['destination'] in result:
            raise ValueError('Duplicate evidence for '+r['destination'])
        result[r['destination']] = r
    return result


def compare(pair, facts):
    path = pair['destination']
    current = digest(ROOT / path)
    result = dict(type='result', destination=path, kind=pair['kind'], current=current,
                  prior=pair['source_before'], decision=pair['decision_reference'])
    if path not in facts:
        return dict(result, issue='missing rescan')
    scan = facts[path]
    if current != pair['source_after'] or current != scan['sha256']:
        return dict(result, issue='changed since rescan')
    if scan['prior'] != pair['source_before'] or not scan['prior_available']:
        return dict(result, issue='no matching earlier snapshot')
    if not all(scan[k]['sha256']==current and scan[k]['destination']==path
               for k in ('inputs','observations','series')):
        return dict(result, issue='inconsistent source hashes')
    sections = [scan[k]['layouts'] for k in ('inputs','observations','series')]
    if not scan['layouts'] or any(len(group)!=len(scan['layouts']) for group in sections):
        return dict(result, issue='incomplete variants')
    return dict(result, issue='different facts' if scan['differences'] else 'same scanned facts',
                differences=scan['differences'], variants=len(scan['layouts']))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reopened',required=True,type=Path)
    parser.add_argument('--facts',required=True,type=Path)
    parser.add_argument('--output',required=True,type=Path)
    args = parser.parse_args()
    facts = index(map(json.loads,args.facts.open()))
    seen = set()
    counts = Counter()
    with args.output.open('x') as out:
        for pair in map(json.loads,args.reopened.open()):
            key = pair['destination'],pair['kind']
            if key in seen:
                raise ValueError(f'Duplicate pair {key}')
            seen.add(key)
            result = compare(pair,facts)
            counts[result['issue']] += 1
            print(json.dumps(result),file=out)
    print(json.dumps(dict(type='summary',pairs=len(seen),counts=counts,output=str(args.output))))


if __name__ == '__main__':
    main()
