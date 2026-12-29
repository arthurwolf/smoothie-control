"""Replay saved component selectors and literal routes against the authored files."""
import argparse
from collections import Counter, defaultdict
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import re
import sys

import yaml

from screen_packages import (FAMILY_ROOT, LOADER, ROOT, SHARED_LIBRARY, references,
                             route_destination)
from content_tree import check_path_text, safe_member
from pi_action_inventory import gesture_routes, outgoing

SELECTOR = re.compile(r'(?:(?:variants\[([0-9]+)\])\.)?root((?:\.children\[[0-9]+\])*)')


def selection(document, selector):
    match = SELECTOR.fullmatch(selector)
    if not match:
        raise ValueError(f'Unsupported node selector {selector!r}')
    variant, children = match.groups()
    try:
        if variant is None:
            layout = document
            label = 'base'
        else:
            layout = document['variants'][int(variant)]
            label = f'variant:{int(variant)+1}'
        node = layout['root']
        path = selector.removesuffix(children)
        lineage = [(path, node)]
        for index in re.findall(r'\[([0-9]+)\]', children):
            node = node['children'][int(index)]
            path += f'.children[{index}]'
            lineage.append((path, node))
    except (KeyError, TypeError, IndexError) as exc:
        raise ValueError(f'No node at {selector}') from exc
    if not isinstance(node, dict):
        raise ValueError(f'Expected a node mapping at {selector}')
    return label, layout, lineage


def conditions(layout, label, lineage):
    criteria = ('when', 'priority', 'min_width', 'max_width', 'min_height', 'max_height', 'shape', 'density')
    variant = {} if label == 'base' else {k: layout[k] for k in criteria if k in layout}
    guards = []
    for path, node in lineage:
        fields = {k: node[k] for k in ('visible_when', 'enabled_when', 'visible', 'enabled') if k in node}
        bindings = node.get('bindings', {})
        if not isinstance(bindings, dict):
            raise ValueError(f'{path}: invalid bindings')
        for field in ('visible', 'enabled'):
            if field in bindings:
                fields['bindings.' + field] = bindings[field]
        if fields:
            guards.append(dict(selector=path, node_id=node.get('id'), fields=fields))
    return dict(variant=variant, guards=guards)


def records(path):
    with path.open(encoding='utf-8') as stream:
        for index, line in enumerate(stream, 1):
            try:
                row = json.loads(line)
            except ValueError as exc:
                raise ValueError(f'{path.name}:{index}: {exc}') from exc
            if not isinstance(row, dict) or not isinstance(row.get('type'), str):
                raise ValueError(f'{path.name}:{index}: invalid record')
            if row['type'] == 'error':
                raise ValueError(f'{path.name}:{index}: {row.get("error")}')
            yield row


def physical_path(family, member):
    check_path_text(family)
    check_path_text(member)
    if '/' in family:
        raise ValueError(f'Invalid family {family!r}')
    if member.startswith('shared/'):
        return safe_member(SHARED_LIBRARY, member[7:])
    return safe_member(FAMILY_ROOT, family + '/' + member)


@lru_cache(maxsize=256)
def read_page(path):
    raw = path.read_bytes()
    return yaml.load(raw, Loader=LOADER), hashlib.sha256(raw).hexdigest()


def replay_route(family, target, route, load, *, include_gestures=False):
    if route is None:
        return False
    if not isinstance(route, list) or not route or not all(isinstance(p, str) for p in route):
        raise ValueError(f'{family}: expected a nonempty route')
    if len(set(route)) != len(route):
        raise ValueError(f'{family}: route contains a cycle')
    if route[0] != load('package.yaml')['entry_screen'] or route[-1] != target:
        raise ValueError(f'{family}: wrong route endpoints for {target}')
    for page, successor in zip(route, route[1:]):
        document = load(page)
        alias = route_destination(document)
        if include_gestures:
            linked = successor in outgoing(document)
        elif alias is not None:
            linked = successor == alias
        else:
            linked = any(kind == 'navigation' and value == successor
                         for kind, value in references(document))
        if not linked:
            raise ValueError(f'{family}: missing edge {page} -> {successor}')
    return True


def check_source(trace, sources, *, lines_required=True):
    name = trace['path']
    if not isinstance(name, str) or not name.startswith(('native/', 'contracts/native/')):
        raise ValueError(f'Unexpected host evidence path: {name!r}')
    if name not in sources:
        # The producer hashes text with normalized line endings for host sources.
        text = safe_member(ROOT, name).read_text(encoding='utf-8')
        sources[name] = hashlib.sha256(text.encode()).hexdigest(), len(text.splitlines())
    digest, length = sources[name]
    if trace['sha256'] != digest:
        raise ValueError(f'{name}: stale host source digest')
    if lines_required:
        lines = trace['lines']
        if not isinstance(lines, list) or not lines or any(
                type(line) is not int or not 1 <= line <= length for line in lines):
            raise ValueError(f'{name}: invalid host source lines')


def pi_screens(path):
    screens = {}
    finished = set()
    observed = defaultdict(Counter)
    sources = {}
    for row in records(path):
        kind = row['type']
        if row.get('family') in finished:
            raise ValueError(f'Unexpected record after summary for {row["family"]}')
        if kind == 'host_operation':
            check_source(row['source'], sources)
            if 'wire' in row:
                check_source(row['wire'], sources)
            for stage in row.get('stages', []):
                check_source(stage, sources)
        elif kind == 'plugin_contract':
            check_source(dict(path=row['source'], sha256=row['sha256']), sources, lines_required=False)
        if kind not in ('screen', 'summary'):
            continue
        family = row['family']
        if kind == 'summary':
            expected = {key: count for key, count in row['counts'].items()
                        if key.endswith('.screens')}
            if expected != dict(observed[family]):
                raise ValueError(f'{family}: screen rows disagree with Pi summary')
            finished.add(family)
            continue
        key = family, row['page']
        if key in screens:
            raise ValueError(f'Duplicate Pi page {key}')
        observed[family][row['group'] + '.screens'] += 1
        screens[key] = row
    if finished != {'cnc', 'laser', 'printer'} or {k[0] for k in screens} != finished:
        raise ValueError('Incomplete Pi screen inventory')
    return screens, finished


def replay_site(site, pi, pi_families, explanations):
    source = site['source']
    families = site['families']
    paths = site['entry_paths']
    if not families or sorted(paths) != families:
        raise ValueError(f'{source}: entry paths disagree with consuming families')
    linked = corroborated = 0
    for family in families:
        if not source.startswith(('shared/', family + '/')):
            raise ValueError(f'{source}: not a member of {family}')
        member = source.removeprefix(family + '/')
        path = physical_path(family, member)
        if site['file'] != path.relative_to(ROOT).as_posix():
            raise ValueError(f'{source}: unexpected source file')
        document, digest = read_page(path)
        if route_destination(document) is not None:
            raise ValueError(f'{source}: alias fallback counted as a control')
        label, layout, lineage = selection(document, site['selector'])
        node = lineage[-1][1]
        actual = label, node.get('kind'), node.get('id')
        expected = site['layout'], site['kind'], site['node_id']
        if actual != expected:
            raise ValueError(f'{source} {site["selector"]}: expected {expected}, found {actual}')
        def load(name):
            return read_page(physical_path(family, name))[0]

        found = replay_route(family, member, paths[family], load)
        linked += found
        if family in pi_families:
            row = pi.get((family, member))
            if not row or row['sha256'] != digest or (found and not row['home']):
                raise ValueError(f'{family}/{member}: Pi inventory disagrees with authored route or bytes')
            home = row['home']
            try:
                replay_route(family, member, home, load, include_gestures=True)
            except (ValueError, OSError) as exc:
                raise ValueError(f'{family}/{member}: invalid Pi home route: {exc}') from exc
            corroborated += 1
    if explanations is not None:
        explanations.append(dict(type='authored_conditions', file=site['file'], selector=site['selector'],
                                 families=families, node_id=site['node_id'], sha256=digest,
                                 **conditions(layout, label, lineage)))
    return linked, corroborated


def replay(components, pi_path, *, explain=False):
    read_page.cache_clear()
    gesture_routes.cache_clear()
    pi, pi_families = pi_screens(pi_path)
    summary = None
    seen = set()
    kinds = set()
    explanations = [] if explain else None
    linked = corroborated = 0
    for row in records(components):
        if summary is not None:
            raise ValueError('Unexpected record after component summary')
        if row['type'] == 'summary':
            summary = row
        elif row['type'] == 'component_site':
            key = row['file'], row['selector']
            if key in seen:
                raise ValueError(f'Duplicate location {key}')
            seen.add(key)
            kinds.add(row['kind'])
            routes, checks = replay_site(row, pi, pi_families, explanations)
            linked += routes
            corroborated += checks
    if not summary or summary.get('matched_sites') != len(seen) or kinds != {summary.get('located_kind')}:
        raise ValueError('Expected a complete --locate result with at least one match')
    result = dict(type='summary', kind=summary['located_kind'], sites=len(seen),
                  literal_family_routes=linked, pi_family_comparisons=corroborated)
    if explain:
        result['conditions'] = explanations
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--components', type=Path, required=True)
    parser.add_argument('--pi', type=Path, required=True)
    parser.add_argument('--explain', action='store_true',
                        help='Include variant selection and inherited visibility and enabled conditions without evaluating them')
    args = parser.parse_args()
    try:
        result = replay(args.components, args.pi, explain=args.explain)
        rows = result.pop('conditions', [])
        print('\n'.join(json.dumps(row, allow_nan=False) for row in [*rows, result]))
    except (OSError, KeyError, TypeError, ValueError, yaml.YAMLError) as exc:
        print(json.dumps(dict(type='error', error=str(exc))))
        sys.exit(1)
