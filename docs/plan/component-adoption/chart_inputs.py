"""List potential chart inputs per layout and identify the controls consuming them."""
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import sys

from inventory import ROOT, ScreenLoader, yaml
from observations import references
from series import arrays


def walk(value, path, owner=None):
    """Keep the original node ID when descending into event arguments or bindings."""
    if isinstance(value, dict):
        if 'id' in value and 'kind' in value:
            owner = value['id']
        yield path, owner, value
        for key, child in value.items():
            yield from walk(child, f'{path}/{key}', owner)
    elif isinstance(value, list):
        for index, child in enumerate(value):
            yield from walk(child, f'{path}/{index}', owner)


def inspect_layout(layout):
    inputs = []
    kinds = Counter()
    for path, owner, item in walk(layout, ''):
        if isinstance(item.get('kind'), str):
            kinds[item['kind']] += 1
        if item.get('kind') in ('set_state', 'set_setting', 'run_plugin'):
            inputs.append(dict(path=path, node=owner, action=item))
        if 'repeat' in item:
            inputs.append(dict(path=path, node=owner, repeat=item['repeat']))
        for key, value in item.items():
            if key in ('series_key', 'series_key_2', 'series_key_3', 'target_series_key'):
                inputs.append(dict(path=f'{path}/{key}', node=owner, series=value))
            if isinstance(value, list) and (not value or any(v is None for v in value)):
                inputs.append(dict(path=f'{path}/{key}', node=owner, length=len(value),
                                   missing=[i for i,v in enumerate(value) if v is None]))
            if not isinstance(value, str):
                continue
            paths = sorted(set(references(value)))
            if paths:
                inputs.append(dict(path=f'{path}/{key}', node=owner, reads=paths))
    return dict(kinds=kinds, inputs=inputs, arrays=list(arrays(layout)))


def inspect(path, expected):
    filename, _, factory = path.partition('#')
    source = (ROOT / filename).read_bytes()
    if sha256(source).hexdigest() != expected:
        raise ValueError(f'Stale chart input: {path}')
    record = dict(destination=path, sha256=expected)
    if factory:
        return dict(record, factory=factory, requires_runtime_review=True)
    screen = yaml.load(source, Loader=ScreenLoader)
    common = {k:v for k,v in screen.items() if k not in ('root','variants')}
    layouts = [dict(root=screen['root']), *screen.get('variants', [])]
    return dict(record, common=inspect_layout(common), layouts=[
        dict(selector={k:v for k,v in layout.items() if k != 'root'}, **inspect_layout(layout))
        for layout in layouts
    ])


if __name__ == '__main__':
    scope, output = map(Path, sys.argv[1:])
    destinations = json.loads(scope.read_text())['destinations']
    with output.open('x') as out:
        for path, expected in sorted(destinations.items()):
            print(json.dumps(inspect(path, expected), separators=(',', ':')), file=out)
    print(json.dumps(dict(type='summary', destinations=len(destinations), output=str(output))))
