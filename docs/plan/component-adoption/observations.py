"""Index references to host inputs and state by layout, without assigning decisions."""
import hashlib
import json
import re
from pathlib import Path

from inventory import ROOT, ScreenLoader, yaml, nodes


LEDGER = Path(__file__).parent / 'rollout'
REFERENCE = re.compile(
    r'(?<![\w.])(?:machine|live|network|settings|capabilities|session|screen|parameters|page|time)'
    r'(?:\.[a-zA-Z_][\w]*)+')


def references(value):
    """Include nested expressions, event arguments, repeats and variant predicates."""
    if isinstance(value, dict):
        for item in value.values():
            yield from references(item)
    elif isinstance(value, list):
        for item in value:
            yield from references(item)
    elif isinstance(value, str):
        yield from REFERENCE.findall(value)


def inspect(destination):
    """Retain the source identity and distinguish runtime factories from authored layouts."""
    path, _, factory = destination.partition('#')
    raw = (ROOT / path).read_bytes()
    result = dict(destination=destination, sha256=hashlib.sha256(raw).hexdigest())
    if factory:
        return dict(**result, factory=factory, file_references=sorted(set(references(raw.decode()))))
    return from_document(yaml.load(raw, Loader=ScreenLoader), result)


def from_document(doc, result):
    common = {k:v for k,v in doc.items() if k not in ('root', 'variants')}
    layouts = []
    for variant in [{'root': doc['root']}, *doc.get('variants', [])]:
        items = list(nodes(variant['root']))
        layouts.append(dict(selector={k:v for k,v in variant.items() if k != 'root'},
                            references=sorted(set(references(variant))),
                            indicators=[n['id'] for n in items if n['kind'] in ('power_status','sd_status')],
                            actions=sorted({n['intent']['kind'] for n in items if n['kind']=='machine_request'})))
    return dict(**result, common=sorted(set(references(common))), layouts=layouts)


if __name__ == '__main__':
    destinations = json.loads((LEDGER/'scope.json').read_text())['destinations']
    for destination in sorted(destinations):
        print(json.dumps(dict(type='result', **inspect(destination)), ensure_ascii=False))
