"""Reconcile a saved --components --details --locate stream without reopening screens."""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re
import sys

from inventory_evidence import SELECTOR, records


def unique(table, key, value):
    if key in table:
        raise ValueError(f'Duplicate row: {key}')
    table[key] = value


def count(row, key, expected):
    if type(row[key]) is not int or row[key] != expected:
        raise ValueError(f'{row.get("kind", row["type"])}: expected {expected} for {key}, got {row[key]!r}')


def layout_order(label):
    if label == 'base':
        return 0
    if not isinstance(label, str) or not re.fullmatch(r'variant:[1-9][0-9]*', label):
        raise ValueError(f'Invalid layout {label!r}')
    return int(label.split(':')[1])


def check_site(site, located, families):
    source = site['source']
    if site['kind'] != located or site['families'] != families or sorted(site['entry_paths']) != families:
        raise ValueError(f'{source}: incorrect site membership')
    expected = ('examples/shared-screens/' + source[7:] if source.startswith('shared/')
                else 'examples/interface-sets/' + source)
    if site['file'] != expected:
        raise ValueError(f'{source}: incorrect file path')
    match = SELECTOR.fullmatch(site['selector'])
    if not match:
        raise ValueError(f'{source}: invalid selector')
    index = match.group(1)
    if layout_order(site['layout']) != (0 if index is None else int(index) + 1):
        raise ValueError(f'{source}: selector disagrees with layout')


def reconcile(rows):
    packages, components, sites, groups = {}, {}, {}, {}
    summary = None
    for row in rows:
        if summary is not None:
            raise ValueError('Record after coverage summary')
        category = row['type']
        if category == 'result':
            if type(row['bodies']) is not int or row['bodies'] < 0:
                raise ValueError(f'Invalid body count for {row["family"]}')
            unique(packages, row['family'], row)
        elif category == 'component':
            unique(components, row['kind'], row)
        elif category == 'component_family':
            unique(groups, (row['kind'], row['family']), row)
        elif category == 'component_site':
            unique(sites, (row['file'], row['selector']), row)
        elif category == 'summary':
            summary = row
        else:
            raise ValueError(f'Unexpected inventory row: {category}')
    if not summary or not packages or not components:
        raise ValueError('Incomplete coverage stream')
    located = summary['located_kind']
    if located not in components:
        raise ValueError(f'Unknown search kind {located}')
    count(summary, 'local', sum(row['bodies'] for row in packages.values()))
    count(summary, 'registered', len(components))
    count(summary, 'matched_sites', len(sites))
    layouts = defaultdict(dict)
    consumers = defaultdict(set)
    families_by_kind = defaultdict(set)
    for (kind, family), group in groups.items():
        if family not in packages or kind not in components or not group['layouts']:
            raise ValueError(f'Unexpected coverage group {family}/{kind}')
        count(group, 'bodies', len(group['layouts']))
        for path, labels in group['layouts'].items():
            if not path.startswith((family + '/', 'shared/')):
                raise ValueError(f'{family}: foreign source {path}')
            if not labels or sorted(set(labels), key=layout_order) != labels:
                raise ValueError(f'{path}: invalid layout sequence')
            if layouts[kind].setdefault(path, labels) != labels:
                raise ValueError(f'{path}: conflicting layouts for {kind}')
            consumers[kind, path].add(family)
            families_by_kind[kind].add(family)
    count(summary, 'components', len(layouts))
    if summary['unused'] != sorted(components.keys() - layouts.keys()):
        raise ValueError('Incorrect unused component list')
    for kind, row in components.items():
        paths = layouts.get(kind, {})
        count(row, 'bodies', len(paths))
        if row['sources'] != sorted(paths) or row['families'] != sorted(families_by_kind[kind]):
            raise ValueError(f'{kind}: family rows disagree with component coverage')
        if row['variant_only'] != sorted(path for path, labels in paths.items() if 'base' not in labels):
            raise ValueError(f'{kind}: incorrect variant-only coverage')
    expected = {(path, label) for path, labels in layouts.get(located, {}).items() for label in labels}
    observed = set()
    for site in sites.values():
        path = site['source']
        check_site(site, located, sorted(consumers[located, path]))
        observed.add((path, site['layout']))
    if expected != observed:
        raise ValueError(f'{located}: inconsistent site layouts {sorted(expected ^ observed)[:3]}')
    return dict(type='summary', families=len(packages), registered=len(components),
                used=len(layouts), unused=summary['unused'], family_rows=len(groups),
                located_kind=located, sites=len(sites), source_layouts=len(expected))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('components', type=Path)
    try:
        print(json.dumps(reconcile(records(parser.parse_args().components))))
    except (OSError, ValueError, KeyError, TypeError, AttributeError) as exc:
        print(json.dumps(dict(type='error', error=str(exc))))
        sys.exit(1)
