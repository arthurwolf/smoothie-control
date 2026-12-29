"""Count authored component references, retaining aliases and variant predicates separately."""
import argparse
import csv
from collections import Counter
import hashlib
import json
from pathlib import Path
import os
import sys

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'docs/plan'))
from shared_screen_census import ALIAS, ScreenLoader, yaml
from audit_sd_links import yaml_location


def nodes(value):
    if isinstance(value, dict):
        if isinstance(value.get('kind'), str):
            yield value
        for child in value.values():
            yield from nodes(child)
    elif isinstance(value, list):
        for child in value:
            yield from nodes(child)


def classify(path):
    if path.startswith(('examples/interface-sets/', 'examples/shared-screens/', 'firmware/content/')):
        return 'operator'
    if path.startswith('examples/component-lab/'):
        return 'showcase'
    if path.startswith('demos/c6-compact/'):
        return 'unsupported'
    if path.startswith(('docs/ui-manual/', 'examples/')):
        return 'example'
    if path.startswith('demos/'):
        return 'demo'
    if path.startswith('docs/'):
        return 'historical'
    if '/test' in path or '/fixtures/' in path:
        return 'fixture'
    return 'inspect'


def yaml_paths():
    """Use the same discovery rules in a checkout and an isolated Python worker."""
    excluded = {'data/kilo-review', 'docs/ui-manual/_site', 'docs/ui-manual/shots'}
    for folder, dirs, names in os.walk(ROOT):
        relative = Path(folder).relative_to(ROOT)
        dirs[:] = [d for d in dirs if d not in {'.git', 'node_modules', 'dist'}
                   and (relative/d).as_posix() not in excluded]
        for name in names:
            if name.endswith(('.yaml', '.yml')) and not (Path(folder)/name).is_symlink():
                yield (relative/name).as_posix()


def collect(registry, cached):
    invalid = 0
    for path in sorted(yaml_paths()):
        raw = (ROOT/path).read_bytes()
        if b'root' not in raw or classify(path) == 'unsupported':
            continue
        previous = cached.get(path)
        if previous and previous['sha256'] == hashlib.sha256(raw).hexdigest():
            previous['direct'] = Counter(previous['direct'])
            yield previous
            continue
        try:
            # Component definitions, themes and configuration examples also use
            # the word "root". Only screen documents use the runtime scalar rules.
            if classify(path) not in {'operator', 'demo', 'example'}:
                tree = yaml.compose(raw, Loader=ScreenLoader)
                if not isinstance(tree, yaml.MappingNode) or not any(
                    key.value == 'root' for key, _ in tree.value
                ):
                    continue
            doc = yaml.load(raw, Loader=ScreenLoader)
        except (ValueError, yaml.YAMLError) as error:
            invalid += 1
            print(json.dumps(dict(type='error', source=path, error=str(error),
                                  **yaml_location(error))), file=sys.stderr)
            continue
        if not isinstance(doc, dict) or not isinstance(doc.get('root'), dict) or not doc.get('id'):
            continue
        alias = (doc.get('extensions') or {}).get(ALIAS, {})
        variants = doc.get('variants', [])
        roots = [doc['root']] + [v.get('root') for v in variants]
        direct = Counter(n['kind'] for n in nodes(roots) if n['kind'] in registry)
        links = [n for n in nodes(doc) if n['kind'] == 'navigate']
        yield dict(source=path, scope=classify(path), sha256=hashlib.sha256(raw).hexdigest(),
                   title=doc.get('title'), alias=alias, parameters=doc.get('parameters', {}),
                   variants=[{k:v for k,v in variant.items() if k!='root'} for variant in variants],
                   links=links, direct=direct)
    if invalid:
        raise ValueError(f'Cannot publish inventory with {invalid} unreadable YAML sources')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--reuse', type=Path, help='Snapshot from this scanner with identical registered kinds')
    args = parser.parse_args()
    output = args.output
    registry = json.loads((ROOT/'contracts/components/registry.json').read_text())['components']
    proposals = json.JSONDecoder().raw_decode((ROOT/'docs/component-pairs/gallery.js').read_text().split('=',1)[1])[0]
    gallery = {row['k']:row['paths'] for row in proposals}
    cached = {}
    if args.reuse:
        with (args.reuse/'components.csv').open() as stream:
            if {r['kind'] for r in csv.DictReader(stream)} != set(registry):
                raise ValueError('Component set changed. Run without --reuse.')
        with (args.reuse/'screens.jsonl').open() as stream:
            cached = {r['source']:r for r in map(json.loads,stream)}
    rows = list(collect(registry,cached))
    scopes = sorted({row['scope'] for row in rows})
    dependencies = {k:Counter(n['kind'] for n in nodes(v['expand']) if n['kind'] in registry)
                    for k,v in registry.items()}

    def expand(kind, chain=()):
        if kind in chain:
            raise ValueError(chain + (kind,))
        counts = Counter({kind:1})
        for child, number in dependencies[kind].items():
            for key, times in expand(child, chain+(kind,)).items():
                counts[key] += times * number
        return counts

    for row in rows:
        nested = Counter()
        for kind, number in row['direct'].items():
            for key, times in expand(kind).items():
                nested[key] += times * number
        row['nested'] = nested - row['direct']
    with (output/'screens.jsonl').open('x') as stream:
        for row in rows:
            print(json.dumps(row,ensure_ascii=False,default=str),file=stream)
    with (output/'components.csv').open('x') as stream:
        writer = csv.writer(stream)
        writer.writerow(['kind','category','description','proposal_1','proposal_2','dependencies']+
                        [s+'_'+m for s in scopes for m in ('direct','nested','files')])
        for kind, spec in sorted(registry.items()):
            counts = []
            for scope in scopes:
                group = [r for r in rows if r['scope']==scope]
                counts.extend([sum(r[m][kind] for r in group) for m in ('direct','nested')])
                counts.append(sum(kind in r['direct'] or kind in r['nested'] for r in group))
            writer.writerow([kind,spec['category'],spec['description'],*gallery.get(kind,['','']),
                             json.dumps(dependencies[kind]),*counts])
    print(json.dumps(dict(type='summary',output=str(output),scopes=Counter(r['scope'] for r in rows),
                          aliases=sum(bool(r['alias']) for r in rows),components=len(registry))))

if __name__ == '__main__':
    main()
