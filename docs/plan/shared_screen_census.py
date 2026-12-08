"""Snapshot the current screen inventory and contextual route references for migration."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'firmware/tools'))
from audit_sd_links import LOADER, yaml
from content_tree import content_files, interface_sources

ALIAS = 'smoothie-control:route-alias'
PLAN = ROOT / 'docs/plan/2026-12-07-shared-screen-migration.md'


class ScreenLoader(LOADER):
    """Treat on/off and yes/no as strings, including inside action maps."""


ScreenLoader.yaml_implicit_resolvers = {
    key: [(tag, pattern) for tag, pattern in rules if tag != 'tag:yaml.org,2002:bool']
    for key, rules in LOADER.yaml_implicit_resolvers.items()
}
ScreenLoader.add_implicit_resolver('tag:yaml.org,2002:bool', re.compile(r'^(?:true|false)$', re.I), 'tTfF')


def digest(data):
    return hashlib.sha256(data).hexdigest()


def encode(value):
    return json.dumps(value, sort_keys=True, ensure_ascii=False, default=str)


def edges(value, location=(), guards=(), ancestors=frozenset()):
    """Keep distinct event and variant paths even for YAML anchors."""
    if not isinstance(value, (dict, list)) or id(value) in ancestors:
        return
    ancestors = ancestors | {id(value)}
    if isinstance(value, dict):
        predicates = {key: value[key] for key in ('when', 'if', 'visible_when', 'enabled_when') if key in value}
        bindings = value.get('bindings')
        if isinstance(bindings, dict):
            predicates.update({f'bindings.{key}': bindings[key] for key in ('visible', 'enabled') if key in bindings})
        if len(location) == 2 and location[0] == 'variants':
            predicates.update({key: field for key, field in value.items() if key != 'root'})
        guards = guards + tuple((location, key, field) for key, field in predicates.items())
        kind = value.get('kind')
        reference = {}
        if kind in ('navigate', 'back', 'run_plugin'):
            reference = value
        elif 'asset' in value or 'wasm_path' in value:
            reference = {key: value[key] for key in ('kind', 'id', 'asset', 'wasm_path') if key in value}
        elif not location:
            reference = {key: value[key] for key in ('theme', 'frame', 'entry_screen', 'extends') if key in value}
        if reference:
            yield {'location': location, 'guards': guards, 'reference': reference}
        children = value.items()
    else:
        children = enumerate(value)
    for key, child in children:
        yield from edges(child, location + (key,), guards, ancestors)


def snapshot(output):
    sources = interface_sources(ROOT)
    families = sources.keys() - {'demo'}
    sources.update({'shared': ROOT / 'examples/shared-screens',
                    'system': ROOT / 'firmware/content/system'})
    for folder in sorted((ROOT / 'examples').iterdir()):
        if folder.is_dir() and folder.name not in {'interface-sets', 'shared-screens'}:
            sources['example/' + folder.name] = folder
    for folder in sorted((ROOT / 'demos').iterdir()):
        if folder.is_dir() and folder.name != '3d-printer':
            sources['demo/' + folder.name] = folder

    historical = PLAN.read_text().split('## Retirement register', 1)[1]
    retired = historical.split('```text\n', 1)[1].split('```', 1)[0].split()
    assert len(set(retired)) == len(retired) == 45

    counts = Counter()
    seen = set()
    with (output / 'baseline.pending.jsonl').open('x') as baseline:
        for consumer, folder in sources.items():
            for route in content_files(folder):
                raw = (folder / route).read_bytes()
                row = dict(consumer=consumer, route=route, source=str((folder / route).relative_to(ROOT)),
                           bytes=len(raw), sha256=digest(raw))
                if route.endswith(('.yaml', '.yml')):
                    try:
                        document = json.loads(raw) if raw.lstrip().startswith(b'{') else yaml.load(raw, Loader=ScreenLoader)
                    except json.JSONDecodeError:
                        document = yaml.load(raw, Loader=ScreenLoader)
                    if isinstance(document, dict):
                        if route == 'package.yaml':
                            row['required_content'] = document.get('required_content', [])
                        alias = (document.get('extensions') or {}).get(ALIAS)
                        if alias or (isinstance(document.get('root'), dict) and isinstance(document.get('id'), str)):
                            row.update(kind='alias' if alias else 'screen',
                                       semantic=digest(encode({k: v for k, v in document.items() if k != 'id'}).encode()),
                                       alias=alias, parameters=document.get('parameters', {}),
                                       line_root=bool(re.search(rb'^root\s*:', raw, re.MULTILINE)))
                        references = list(edges(document))
                        if references:
                            row['references'] = references
                row.setdefault('kind', 'resource')
                counts[consumer, row['kind']] += 1
                seen.add((consumer, route))
                baseline.write(encode(row) + '\n')
        for family in sorted(families):
            for name in retired:
                route = name + '.yaml'
                if (family, route) in seen:
                    raise ValueError(f'Retired route reappeared: {family}/{route}')
                baseline.write(encode(dict(consumer=family, route=route, kind='retired')) + '\n')
    (output / 'baseline.pending.jsonl').replace(output / 'baseline.jsonl')
    print(encode({'counts': {f'{c}:{k}': n for (c, k), n in counts.items()},
                  'retired': len(retired) * len(families)}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    snapshot(parser.parse_args().output)
