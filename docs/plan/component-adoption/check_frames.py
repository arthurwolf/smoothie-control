"""Validate completed simulated idle render batches and merge exact source refreshes."""
from collections import Counter, defaultdict
import csv
from hashlib import sha256
from itertools import product
import gzip
import io
import json
from pathlib import Path
import re
import sys
from PIL import Image


def read(path):
    return json.loads(path.read_bytes())


def capture_inputs(folder):
    """Fingerprint inputs shared by a batch, excluding individually pinned screen bodies."""
    assets = folder / 'assets'
    files = [folder / name for name in ('fixture.js', 'scene.css', 'light.yaml', 'render.py')]
    files.extend(path for path in assets.rglob('*') if path.is_file() and
                 (path.suffix not in {'.yaml', '.yml'} or path.name in {'package.yaml', 'theme.yaml'}))
    digest = sha256()
    for path in sorted(files):
        digest.update(path.relative_to(folder).as_posix().encode() + b'\0')
        digest.update(sha256(path.read_bytes()).digest())
    return digest.hexdigest()


def identity(case):
    """Alias paths share a render only inside the same host with the same arguments."""
    return case['host'], case['destination'], json.dumps(case['parameters'], sort_keys=True)


def expected_contexts(routes, edges):
    packages = defaultdict(set)
    for edge in edges:
        if not edge['resolved']:
            raise ValueError(f'Unresolved route from {edge["caller"]}')
        packages[edge['resolved']].add(edge['package'])
    contexts = {}
    for route in routes:
        source = route['source']
        hosts = packages[source] if source.startswith('examples/shared-screens/') else set()
        for host in sorted(hosts or [route['directory']]):
            case = dict(route, host=host)
            contexts.setdefault(identity(case), []).append(case)
    return contexts


def context_gaps(directory, jobs, prefix='current-'):
    """List absent host/argument combinations even when every body has been rendered."""
    with (directory/(prefix+'routes.jsonl')).open() as routes, (directory/(prefix+'contexts.csv')).open() as edges:
        required = expected_contexts(map(json.loads, routes), csv.DictReader(edges))
    actual = {identity(c): c for c in jobs['cases']}
    return {
        'missing': [required[k][0] for k in sorted(required.keys() - actual.keys())],
        'extra': [actual[k] for k in sorted(actual.keys() - required.keys())],
        'wrong_route': [actual[k] for k in sorted(required.keys() & actual.keys())
                        if actual[k] not in required[k]],
    }


def check_jobs(jobs):
    expected = set(product(range(len(jobs['cases'])), range(len(jobs['presets']))))
    actual = list(map(tuple, jobs['tasks']))
    if set(actual) != expected or len(actual) != len(expected):
        raise ValueError('Missing, duplicate or extra preset case')
    identities = [identity(c) for c in jobs['cases']]
    if len(identities) != len(set(identities)):
        raise ValueError('Repeated route context')
    if set(jobs['sources']) != {c['destination'] for c in jobs['cases']}:
        raise ValueError('Source coverage differs from render inputs')


def check_ledger(directory, sources):
    """Reconcile the compressed case index against the frozen jobs and live bodies."""
    jobs = read(directory/'current-idle-jobs.json')
    check_jobs(jobs)
    evidence = read(directory/'current-idle-verification.json')
    errors = Counter()
    errors.update({'matrix_context_' + k: len(v) for k, v in context_gaps(directory, jobs).items()})
    errors['matrix_preset_drift'] = int(jobs['presets'] != read(directory/'current-scope.json')['presets'])
    errors['matrix_membership'] = len(sources.keys() ^ jobs['sources'].keys())
    errors['matrix_stale'] = sum(sources.get(path) != digest
                                 for path, digest in jobs['sources'].items())
    seen = {}
    flags = Counter()
    remote = []
    with gzip.open(directory/'current-idle-cases.jsonl.gz', 'rt') as stream:
        for i, (task, line) in enumerate(zip(jobs['tasks'], stream, strict=True)):
            row = json.loads(line)
            if row['index'] != i or [row['case'], row['preset']] != task:
                errors['matrix_identity'] += 1
            if row['nodes'] <= 0 or not all(re.fullmatch('[a-f0-9]{64}', row[k])
                                             for k in ('geometry', 'image')):
                errors['matrix_frame'] += 1
            if row['first_match'] != seen.setdefault(row['image'], i):
                errors['matrix_duplicate_reference'] += 1
            flags.update(issue[1] for issue in row['issues'])
            if row['remote']:
                remote.append(i)
    if (len(jobs['tasks']) != evidence['frames'] or len(seen) != evidence['distinct']
            or dict(flags) != evidence['issues'] or remote != evidence['recovered']):
        errors['matrix_summary'] += 1
    return errors


def check_render_input(jobs, index, frame):
    """Reject a valid screenshot returned for a different build, route or argument."""
    case, preset = jobs['tasks'][index]
    context = jobs['cases'][case]
    if frame.get('type') != 'result':
        raise ValueError(f'No successful result at {index}: {frame.get("error", "missing status")}')
    if (frame['index'], frame['id'], frame['display']) != (index, case, preset):
        raise ValueError(f'Wrong frame identity at {index}')
    if not jobs['bundle'] or frame.get('bundle') != jobs['bundle']:
        raise ValueError(f'Wrong renderer at {index}')
    if 'capture_inputs' in jobs and frame.get('capture_inputs') != jobs['capture_inputs']:
        raise ValueError(f'Wrong capture inputs at {index}')
    if frame.get('source') != jobs['sources'][context['destination']]:
        raise ValueError(f'Wrong source at {index}')
    if any(frame.get(key) != context[key] for key in ('host', 'destination', 'parameters')):
        raise ValueError(f'Wrong caller or arguments at {index}')


def batch_indices(jobs, group):
    """Require a complete partition before accepting any individual return."""
    groups = jobs['batches']
    if not 0 <= group < len(groups) or not all(groups):
        raise ValueError('Missing or empty batch')
    indices = [index for batch in groups for index in batch]
    if sorted(indices) != list(range(len(jobs['tasks']))):
        raise ValueError('Missing, duplicate or extra batch index')
    return groups[group]


def frames(root, jobs, group=None):
    check_jobs(jobs)
    indices = range(len(jobs['tasks'])) if group is None else batch_indices(jobs, group)
    if group is not None:
        expected = {f'{i}.json' for i in indices} | {'summary.json'}
        actual = {p.name for p in root.glob('*.json')}
        if actual != expected:
            raise ValueError(f'Unexpected batch membership: {sorted(actual ^ expected)[:10]}')
        if read(root/'summary.json') != {'result': len(indices)}:
            raise ValueError('Batch did not return every requested frame successfully')
    sizes = {}
    for index in indices:
        case, preset = jobs['tasks'][index]
        frame = read(root / f'{index}.json')
        check_render_input(jobs, index, frame)
        image = frame['sha256']
        if frame['count'] <= 0 or not all(re.fullmatch('[a-f0-9]{64}', value)
                                          for value in (image, frame['frame_hash'])):
            raise ValueError(f'Empty or invalid frame at {index}')
        if image not in sizes:
            png = root / (image + '.png')
            data = png.read_bytes()
            if sha256(data).hexdigest() != image:
                raise ValueError(f'Corrupt image at {index}')
            with Image.open(io.BytesIO(data)) as decoded:
                decoded.load()
                sizes[image] = decoded.size
        _, width, height, shape = jobs['presets'][preset]
        viewport = frame['viewport']
        if (viewport['width'], viewport['height'], viewport['shape']) != (int(width), int(height), shape) or sizes[image] != (int(width), int(height)):
            raise ValueError(f'Wrong viewport at {index}')
        yield (case, preset), frame


def merge(roots, output):
    base = read(roots[0]/'jobs.json')
    latest = dict(base['sources'])
    records = {}
    for root in roots:
        jobs = read(root/'jobs.json')
        if jobs['presets'] != base['presets'] or jobs['bundle'] != base['bundle']:
            raise ValueError('Renderer or presets changed')
        if jobs.get('capture_inputs') != base.get('capture_inputs'):
            raise ValueError('Capture inputs changed')
        origin = jobs.get('original', list(range(len(base['cases']))))
        expected = [i for i, c in enumerate(base['cases']) if c['destination'] in jobs['sources']]
        if origin != expected or jobs['cases'] != [base['cases'][i] for i in origin]:
            raise ValueError('Refresh does not cover every affected context')
        latest.update(jobs['sources'])
        for (case, preset), frame in frames(root, jobs):
            records[origin[case], preset] = frame
    stale = [p for p, h in latest.items() if sha256(Path(p).read_bytes()).hexdigest() != h]
    distinct = {}
    issues = Counter()
    with output.open('x') as stream:
        for index, (case, preset) in enumerate(base['tasks']):
            frame = records[case, preset]
            key = frame['sha256']
            issues.update(issue[1] for issue in frame['issues'])
            print(json.dumps(dict(index=index,case=case,preset=preset,image=key,
                                  first_match=distinct.setdefault(key,index),nodes=frame['count'],
                                  geometry=frame['frame_hash'],issues=frame['issues'])),file=stream)
    print(json.dumps(dict(type='summary',path=str(output),frames=len(records),
                          distinct=len(distinct),flags=issues,stale=stale)))


if __name__ == '__main__' and sys.argv[1:2] == ['--batch']:
    _, _, plan, group, folder = sys.argv
    counts = Counter()
    images = set()
    total = 0
    for _, frame in frames(Path(folder), read(Path(plan)), int(group)):
        total += 1
        images.add(frame['sha256'])
        counts.update(issue[1] for issue in frame['issues'])
    print(json.dumps(dict(type='summary', batch=int(group), path=folder, frames=total,
                          distinct=len(images), flags=counts)))
elif __name__ == '__main__':
    merge(list(map(Path, sys.argv[2:])), Path(sys.argv[1]))
