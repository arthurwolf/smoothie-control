"""Pair validated before and after frames by their full render context for inspection."""
import argparse
from collections import Counter
import json
from pathlib import Path

from check_frames import check_jobs, frames, identity, read
from display_cases import supported_display


def frame_key(jobs, case, preset):
    context = jobs['cases'][case]
    return (*identity(context), tuple(jobs['presets'][preset]))


def index(folder, jobs, groups):
    check_jobs(jobs)
    results = {}
    for group in groups:
        directory = folder / f'group{group}'
        for (case, preset), frame in frames(directory, jobs, group):
            key = frame_key(jobs, case, preset)
            if key in results:
                raise ValueError(f'Duplicate view: {key}')
            results[key] = (directory, frame)
    return results


def compare(before, after, baseline, current):
    """Keep excluded and unchanged views visible without crediting them to the gallery."""
    for key in sorted(before.keys() | after.keys()):
        host, destination, parameters, preset = key
        _, width, height, shape = preset
        row = dict(host=host, destination=destination, parameters=json.loads(parameters), preset=preset)
        if key not in before or key not in after:
            yield dict(row, status='missing-before' if key not in before else 'missing-after')
            continue
        left, first = before[key]
        right, last = after[key]
        if first['source'] != baseline.get(destination) or last['source'] != current.get(destination):
            raise ValueError(f'Wrong source revision for {destination}')
        if first['viewport'] != last['viewport']:
            raise ValueError(f'Viewport mismatch for {key}')
        if not supported_display(Path(host).name, int(width), int(height), shape):
            status = 'unsupported-size'
        elif first['source'] == last['source']:
            status = 'unchanged-source'
        elif first['sha256'] == last['sha256']:
            status = 'unchanged-image'
        else:
            status = 'needs-inspection'
        yield dict(row, status=status, before=str(left / (first['sha256'] + '.png')),
                   after=str(right / (last['sha256'] + '.png')), before_source=first['source'],
                   after_source=last['source'], before_flags=first['issues'], after_flags=last['issues'])


def match_environment(before, after):
    for field in ('bundle', 'capture_inputs'):
        if not before.get(field) or before[field] != after.get(field):
            raise ValueError(f'Unmatched {field}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for side in ('before', 'after'):
        parser.add_argument('--' + side, type=Path, required=True)
        parser.add_argument('--' + side + '-groups', type=int, nargs='+', required=True)
        parser.add_argument('--' + side + '-scope', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    before = read(args.before / 'jobs.json')
    after = read(args.after / 'jobs.json')
    match_environment(before, after)
    first = index(args.before, before, args.before_groups)
    last = index(args.after, after, args.after_groups)
    counts = Counter()
    with args.output.open('x') as out:
        for row in compare(first, last, read(args.before_scope)['destinations'],
                           read(args.after_scope)['destinations']):
            counts[row['status']] += 1
            print(json.dumps(dict(type='view', **row)), file=out)
    print(json.dumps(dict(type='summary', output=str(args.output), counts=counts)))


if __name__ == '__main__':
    main()
