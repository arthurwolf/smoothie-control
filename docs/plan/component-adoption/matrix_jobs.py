"""Rebuild the authored render plan when a renderer change invalidates every frame."""
import csv
import json
from hashlib import sha256
from itertools import product
from pathlib import Path
import sys

from check_frames import batch_indices, capture_inputs, check_jobs, expected_contexts, read


def plan(scope, routes, edges, bundle):
    """Keep the caller and alias evidence for each shared render."""
    groups = expected_contexts(routes, edges)
    if not groups or not scope['presets']:
        raise ValueError('No contexts or displays')
    cases = []
    aliases = []
    for key in sorted(groups):
        members = sorted(groups[key], key=lambda row: row['source'])
        cases.append(members[0])
        aliases.append(sorted({row['source'] for row in members}))
    authored = {k: v for k, v in scope['destinations'].items() if '#' not in k}
    result = dict(cases=cases, sources=authored, presets=scope['presets'], bundle=bundle,
                  aliases=aliases, tasks=list(product(range(len(cases)), range(len(scope['presets'])))))
    check_jobs(result)
    return result


def batches(jobs, limit):
    """Keep all displays of a case together and preserve the original task indices."""
    check_jobs(jobs)
    width = len(jobs['presets'])
    if not width or limit < width:
        raise ValueError('A batch must fit at least one full set of displays')
    per_batch = limit // width
    by_case = [[] for _ in jobs['cases']]
    for index, (case, _) in enumerate(jobs['tasks']):
        by_case[case].append(index)
    for start in range(0, len(by_case), per_batch):
        yield [index for indices in by_case[start:start+per_batch] for index in indices]


def requests(jobs, indices, root, renderer):
    """Resolve each request against the exact saved body and renderer before dispatch."""
    if not jobs['bundle'] or jobs['bundle'] != sha256(renderer.read_bytes()).hexdigest():
        raise ValueError('Renderer changed since planning')
    if len(set(indices)) != len(indices):
        raise ValueError('Repeated render index')
    verified = set()
    for index in indices:
        if not 0 <= index < len(jobs['tasks']):
            raise ValueError('Unknown render index')
        case, display = jobs['tasks'][index]
        context = jobs['cases'][case]
        destination = context['destination']
        path = root / destination
        if destination not in verified:
            if sha256(path.read_bytes()).hexdigest() != jobs['sources'][destination]:
                raise ValueError('Screen changed since planning: ' + destination)
            verified.add(destination)
        host = root / context['host']
        if destination.startswith('examples/shared-screens/'):
            route = 'shared/' + destination.removeprefix('examples/shared-screens/')
        elif (host / 'package.yaml').is_file():
            route = path.relative_to(host).as_posix()
        else:
            route = 'shared/' + path.name
        _, width, height, shape = jobs['presets'][display]
        yield dict(context, index=index, id=case, display=display, path=route,
                   size=[int(width), int(height)], shape=shape,
                   sha256=jobs['sources'][destination])


def staged_batch(jobs, group, assets, renderer, project):
    """Dispatch only frozen bytes. Report subsequent edits separately from capture failures."""
    indices = batch_indices(jobs, group)
    batch = list(requests(jobs, indices, assets, renderer))
    changed = {}
    for destination in sorted({item['destination'] for item in batch}):
        source = project / destination
        current = sha256(source.read_bytes()).hexdigest() if source.is_file() else None
        frozen = jobs['sources'][destination]
        if current != frozen:
            changed[destination] = {'frozen': frozen, 'current': current}
    return batch, changed


def stage_assets(jobs, project, folder):
    """Freeze the actual inputs used by the idle renderer, without packaging unrelated files."""
    project = project.resolve()
    assets = folder / 'assets'
    assets.mkdir()

    def checked(name):
        source = project / name
        if Path(name).is_absolute() or '..' in Path(name).parts or not source.resolve().is_relative_to(project):
            raise ValueError(f'Asset outside the project: {name}')
        return source

    names = set(jobs['sources'])
    hosts = {case['host'] for case in jobs['cases']} | {'examples/shared-screens'}
    for host in sorted(hosts):
        directory = checked(host)
        if not directory.is_dir():
            raise ValueError(f'Unknown host: {host}')
        for path in directory.rglob('*.png'):
            names.add(path.relative_to(project).as_posix())
        for filename in ('theme.yaml', 'package.yaml'):
            path = directory / filename
            if path.is_file():
                names.add(path.relative_to(project).as_posix())
    for name in sorted(names):
        raw = checked(name).read_bytes()
        if name in jobs['sources'] and sha256(raw).hexdigest() != jobs['sources'][name]:
            raise ValueError(f'Screen changed before staging: {name}')
        target = assets / name
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open('xb') as out:
            out.write(raw)
    jobs['capture_inputs'] = capture_inputs(folder)
    return len(names)


if __name__ == '__main__':
    folder, renderer, output = map(Path, sys.argv[1:4])
    with (folder/'current-routes.jsonl').open() as routes, (folder/'current-contexts.csv').open() as edges:
        jobs = plan(read(folder/'current-scope.json'), map(json.loads, routes), csv.DictReader(edges),
                    sha256(renderer.read_bytes()).hexdigest())
    jobs['batches'] = list(batches(jobs, int(sys.argv[4])))
    with output.open('x') as stream:
        json.dump(jobs, stream)
    print(json.dumps(dict(type='summary', cases=len(jobs['cases']), tasks=len(jobs['tasks']),
                          batches=len(jobs['batches']), output=str(output))))
