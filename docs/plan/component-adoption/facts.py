"""Index source evidence per layout. Keep operation identity and predicates intact."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
from inventory import ScreenLoader, yaml, nodes


def layout(root):
    controls = list(nodes(root))
    relevant = ('id', 'kind', 'text', 'label', 'bindings', 'events', 'enabled_when',
                'visible_when', 'items', 'props', 'state_key', 'value', 'unit', 'min', 'max')
    return dict(kinds=Counter(node['kind'] for node in controls),
                observations=[{k: node[k] for k in relevant if k in node}
                              for node in controls if any(k in node for k in relevant[2:])])


def index(folder, sources):
    records = {r['source']: r for r in map(json.loads, (folder/'screens.jsonl').open())}
    destinations = sorted({r['destination'] for r in map(json.loads, (folder/'routes.jsonl').open())})
    for dest in destinations:
        raw = (sources/dest).read_bytes()
        record = records[dest]
        if hashlib.sha256(raw).hexdigest() != record['sha256']:
            raise ValueError(f'Stale inventory for {dest}')
        doc = yaml.load(raw, Loader=ScreenLoader)
        yield dict(destination=dest, sha256=record['sha256'], title=doc.get('title'),
                   parameters=record['parameters'], layouts=[layout(doc['root'])] + [
                       dict(selector={k:v for k,v in variant.items() if k != 'root'},
                            **layout(variant.get('root'))) for variant in doc.get('variants', [])])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('sources', type=Path)
    args = parser.parse_args()
    for entry in index(args.folder, args.sources):
        print(json.dumps(dict(type='result', **entry), ensure_ascii=False))
