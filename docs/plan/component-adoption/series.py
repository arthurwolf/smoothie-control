"""Inventory possible chart sources. Record data, never assign a verdict."""
from collections import Counter
import hashlib
import json
from pathlib import Path
from inventory import ROOT, ScreenLoader, yaml, nodes

FOLDER = Path(__file__).resolve().parent / 'rollout'


def arrays(value, path=''):
    """Locate numeric vectors and potential tables, including nested defaults."""
    if isinstance(value, dict):
        for key, child in value.items():
            yield from arrays(child, f'{path}/{key}')
    elif isinstance(value, list):
        if value and all(type(item) in (float, int) for item in value):
            yield dict(path=path, count=len(value), sample=value[:4])
        for i, child in enumerate(value):
            yield from arrays(child, f'{path}/{i}')


def inspect(destination):
    source = (ROOT / destination.split('#')[0]).read_bytes()
    record = dict(destination=destination, sha256=hashlib.sha256(source).hexdigest())
    if '#' in destination:
        return dict(**record, runtime=destination.split('#')[1])
    return from_document(yaml.load(source, Loader=ScreenLoader), record)


def from_document(doc, record):
    writes = {}
    for action in nodes(doc):
        if action['kind'] == 'set_state':
            key = action.get('scope', 'screen') + '.' + action['key']
            value = action.get('value', action.get('value_expr'))
            if isinstance(value, dict):
                value = value.get('expr', value)
            text = json.dumps(value, ensure_ascii=False)
            if text not in writes.setdefault(key, []):
                writes[key].append(text)
    layouts = []
    for layout in [doc, *doc.get('variants', [])]:
        elements = list(nodes(layout['root']))
        layouts.append(dict(kinds=Counter(e['kind'] for e in elements),
                            repeat=[e['repeat']['items'] for e in elements if isinstance(e.get('repeat'), dict)],
                            bound_lists=[e['bindings']['items'] for e in elements if 'items' in e.get('bindings', {})]))
    return dict(**record, layouts=layouts, numeric_arrays=list(arrays(doc)), writes=writes,
                triggers=doc.get('on_change', []), defaults=list(doc.get('state_defaults', {})))


if __name__ == '__main__':
    for destination in sorted(json.loads((FOLDER/'scope.json').read_text())['destinations']):
        print(json.dumps(dict(type='result', **inspect(destination)), ensure_ascii=False))
