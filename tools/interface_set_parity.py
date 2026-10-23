#!/usr/bin/env python3
"""Migration check for examples/interface-sets: the retired screen `variants` against the new per-size files.

The old generator output (`--old-root`, e.g. the pre-migration generator run on a snapshot of HEAD) holds one
document per screen with `variants`, some of them gated by `when`. The new package holds flat per-size files whose
gated alternatives are sibling roots with complementary `visible_when`. For every family, screen, machine-profile
scenario and viewport the check resolves both sides to one root and requires them to be identical (node ids of the
second and later alternatives are compared without their `altN-` prefix):

* scenario = the set of old `when` expressions that are true (none, exactly one of the gated alternatives);
* viewports = the authored size of every shipped file, the smallest viewport of every old region and the old
  predicate boundaries (128x64, 240x320, 320x240, 480x320, 800x480, 1024x600, ...); selection uses
  tools/screen_build.py `select()` over the package manifest `screens` entries.

Round viewports are reported, not failed: the retired rule ignored the shape, the new package serves them from the bare
fallback file. Output is JSONL (`parity` per family, `mismatch` and `round` records, one `summary`); exit status 1 on any
mismatch. Read-only.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools import screen_build as SB  # noqa: E402
from tools.variant_parity import old_select, first_difference  # noqa: E402

LOADER = getattr(yaml, 'CSafeLoader', yaml.SafeLoader)
PROBES = [(128, 64), (128, 159), (128, 160), (240, 320), (319, 400), (320, 159), (320, 160), (320, 240), (480, 320),
          (699, 400), (700, 159), (700, 160), (800, 480), (1000, 100), (1024, 600), (1920, 1080)]
ALT_PREFIX = re.compile(r'^alt[0-9]+-')


def load(path: Path):
    return yaml.load(path.read_bytes(), Loader=LOADER)


def strip_prefix(node):
    """A copy of `node` without the alternative prefix on ids."""
    copy = dict(node)
    copy['id'] = ALT_PREFIX.sub('', copy['id'])
    if 'children' in copy:
        copy['children'] = [strip_prefix(child) for child in copy['children']]
    return copy


def not_true(condition: str) -> str:
    return '!((' + condition + ') ?? false)'


def adopt_ids(node: dict, reference: dict):
    """Copy node ids from the reference subtree onto the same positions of node (ids only; structure is compared later)."""
    node = dict(node)
    if 'id' in reference:
        node['id'] = reference['id']
    children = node.get('children', [])
    reference_children = reference.get('children', [])
    if 'children' in node:
        node['children'] = [adopt_ids(child, reference_children[i]) if i < len(reference_children) else child for i, child in enumerate(children)]
    return node


def resolve_new(root: dict, true_whens: set[str], all_whens: list[str], expected: dict | None = None):
    """The single root a host shows: the wrapper's visible alternative, or the root itself.

    A `frame` root (the conditional dashboards of the universal homes) holds the alternatives wrapper plus one
    unguarded footer so the Setup button stays reachable; the retired root was the alternative with that footer last
    and the frame's own padding, gap and surface."""
    if root.get('id') == 'frame':
        wrapper, footer = root['children']
        alternative = resolve_new(wrapper, true_whens, all_whens)
        alternative = dict(alternative, layout=root['layout'], style=root.get('style', {}))
        # The one shared footer keeps the ids of the first dashboard; the retired roots numbered their own footer.
        if expected is not None and expected.get('children'):
            footer = adopt_ids(footer, expected['children'][-1])
        alternative['children'] = list(alternative['children']) + [footer]
        return alternative
    if root.get('id') != 'alternatives':
        return root
    visible = []
    unknown_profile = ' && '.join(not_true(when) for when in all_whens)
    negated = {not_true(when): when for when in all_whens}
    for child in root['children']:
        condition = child.get('visible_when')
        if condition is None:
            shown = True
        elif condition == unknown_profile:
            shown = not true_whens
        elif condition in all_whens:
            shown = condition in true_whens
        elif condition in negated:
            shown = negated[condition] not in true_whens
        else:
            raise ValueError('unrecognised visible_when: ' + condition[:80])
        if shown:
            visible.append(strip_prefix(child))
            visible[-1].pop('visible_when', None)  # the alternative's own gate is not part of the root
    if len(visible) != 1:
        raise ValueError('%d visible alternatives (expected exactly one)' % len(visible))
    return visible[0]


def check_family(arguments):
    family, old_root, new_root = arguments
    old_dir, new_dir = Path(old_root) / family, Path(new_root) / family
    package = load(new_dir / 'package.yaml')
    entries = {entry['logical']: entry['files'] for entry in package['screens']}
    totals = {'family': family, 'screens': 0, 'files': 0, 'comparisons': 0, 'mismatches': 0, 'round_differences': 0, 'sized_files': 0}
    problems = []
    for old_path in sorted(old_dir.glob('*.yaml')):
        if old_path.name in ('package.yaml', 'interface.yaml', 'theme.yaml'):
            continue
        old = load(old_path)
        files = entries.get(old_path.name)
        if files is None:
            problems.append(old_path.name + ': no manifest screens entry')
            continue
        totals['screens'] += 1
        totals['files'] += len(files)
        totals['sized_files'] += sum(1 for item in files if not item.get('fallback'))
        documents = {item['path']: load(new_dir / item['path']) for item in files}
        for path, document in documents.items():
            if 'variants' in document:
                problems.append(path + ': still has variants')
            for key in ('schema_version', 'id', 'title', 'session_defaults'):
                if old.get(key) != document.get(key):
                    problems.append('%s: %s differs' % (path, key))
        # A literal `false` condition never selects its variants and leaves no alternative in the new file.
        whens = list(dict.fromkeys(variant['when'] for variant in old.get('variants', []) if 'when' in variant and variant['when'] != 'false'))
        scenarios = [set()] + [{when} for when in whens]
        viewports = [{'shape': 'rect', 'width': item['size'][0], 'height': item['size'][1]} for item in files if not item.get('fallback')]
        viewports += [{'shape': 'rect', 'width': w, 'height': h} for w, h in PROBES]
        for scenario in scenarios:
            truth = lambda expression, scenario=scenario: expression in scenario  # noqa: E731
            for viewport in viewports:
                chosen = SB.select(files, viewport)
                if chosen is None:
                    problems.append('%s %dx%d: missing_file' % (old_path.name, viewport['width'], viewport['height']))
                    continue
                expected = old_select(old, viewport, truth)
                try:
                    actual = resolve_new(documents[chosen]['root'], scenario, whens, expected)
                except ValueError as error:
                    problems.append('%s %dx%d %s: %s' % (old_path.name, viewport['width'], viewport['height'], chosen, error))
                    continue
                totals['comparisons'] += 1
                difference = first_difference(expected, actual)
                if difference:
                    problems.append('%s %dx%d scenario=%d %s: %s' % (old_path.name, viewport['width'], viewport['height'], len(scenario), chosen, difference))
            for diameter in (240, 466):
                viewport = {'shape': 'round', 'width': diameter, 'height': diameter}
                chosen = SB.select(files, viewport)
                expected = old_select(old, {'shape': 'rect', 'width': diameter, 'height': diameter}, truth)
                if chosen is not None and first_difference(expected, resolve_new(documents[chosen]['root'], scenario, whens, expected)):
                    totals['round_differences'] += 1
    totals['mismatches'] = len(problems)
    return totals, problems[:8]


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--old-root', required=True, help='directory holding the old per-family output (families as subdirectories)')
    parser.add_argument('--new-root', default=str(ROOT / 'examples/interface-sets'))
    parser.add_argument('--jobs', type=int, default=4)
    parser.add_argument('--family', action='append')
    args = parser.parse_args(argv)
    families = args.family or sorted(path.name for path in Path(args.new_root).iterdir() if (path / 'package.yaml').exists())
    total = {'families': 0, 'screens': 0, 'files': 0, 'comparisons': 0, 'mismatches': 0, 'round_differences': 0}
    with ProcessPoolExecutor(max_workers=args.jobs) as pool:
        for totals, problems in pool.map(check_family, [(family, args.old_root, args.new_root) for family in families]):
            print(json.dumps({'type': 'parity', **totals}))
            for problem in problems:
                print(json.dumps({'type': 'mismatch', 'family': totals['family'], 'detail': problem}))
            total['families'] += 1
            for key in ('screens', 'files', 'comparisons', 'mismatches', 'round_differences'):
                total[key] += totals[key]
    print(json.dumps({'type': 'summary', **total}))
    return 1 if total['mismatches'] else 0


if __name__ == '__main__':
    sys.exit(main())
