"""Reconcile Bun's per-file results against open simulation cases."""
import argparse
from collections import Counter, defaultdict
from hashlib import sha256
import json
from pathlib import Path
import re


def parse(lines):
    source = None
    counts = Counter()
    declared = {}
    cases = defaultdict(list)
    summary = False
    for raw in lines:
        line = re.sub(r'\x1b\[[0-9;]*m', '', raw.rstrip())
        if re.fullmatch(r'\d+ tests? failed:', line):
            # Bun repeats failures without their owning filenames here.
            summary = True
        if match := re.fullmatch(r'\s*(\d+) (pass|fail)', line):
            declared[match[2]] = int(match[1])
        if summary:
            continue
        if match := re.fullmatch(r'(?:\./)?(packages/core/src/test/[^/]+\.test\.ts):', line):
            source = match[1]
        if match := re.fullmatch(r'\((pass|fail)\) (.+?)(?: \[[\d.]+(?:ms|s)\])?', line):
            if not source:
                raise ValueError('Result without test filename')
            counts[match[1]] += 1
            cases[source, match[2]].append(match[1])
    if not cases or any(declared.get(key) != counts[key] for key in ('pass', 'fail')):
        raise ValueError(f'Incomplete simulation log: {counts} vs {declared}')
    return cases


def reconcile(previous, cases):
    """A repeated title only clears when every occurrence passed."""
    prior = defaultdict(list)
    for row in previous:
        prior[row['source'], row['case']].append(row)
    for key in sorted(prior.keys() | cases.keys()):
        outcomes = cases.get(key, [])
        if 'fail' in outcomes:
            status = 'failed'
        elif len(outcomes) < len(prior[key]):
            status = 'unobserved'
        else:
            status = 'passed-in-log'
        yield dict(type='case', source=key[0], case=key[1], prior_failures=len(prior[key]),
                   passed=outcomes.count('pass'), failed=outcomes.count('fail'), status=status)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--log', required=True, type=Path)
    parser.add_argument('--previous', required=True, type=Path)
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    raw = args.log.read_bytes()
    cases = parse(raw.decode().splitlines())
    with args.previous.open() as stream:
        rows = list(reconcile(map(json.loads, stream), cases))
    with args.output.open('x') as out:
        for row in rows:
            print(json.dumps(row, ensure_ascii=False), file=out)
    counts = Counter(row['status'] for row in rows)
    print(json.dumps(dict(type='summary', titles=counts, log_sha256=sha256(raw).hexdigest(),
                          output=str(args.output))))
    return int(bool(counts['failed'] or counts['unobserved']))


if __name__ == '__main__':
    raise SystemExit(main())
