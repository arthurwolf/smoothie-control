"""Expand the recorded routes into display requirements. These are inputs, never test results."""
from collections import Counter, defaultdict
import csv
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[3]
ROUND = ('chord', 'safe_square', 'fractal-1', 'fractal-2', 'fractal-3', 'fractal-4')
# Shipping ranges in examples/interface-sets/README.md. The old authoring
# scripts no longer determine which layouts are supported.
WORKSPACE_MINIMUM = (600, 400)


def supported_display(family, width, height, shape):
    workspace = shape == 'rect' and width >= WORKSPACE_MINIMUM[0] and height >= WORKSPACE_MINIMUM[1]
    if family == 'universal-large':
        return workspace
    if family == 'universal-small':
        return not workspace
    return True


def boundaries(row, presets, thresholds, rail):
    """Include both sides of each authored selector and keep the other dimension in range."""
    sizes = {(int(w), int(h), s) for _,w,h,s in presets}
    sizes.update({(240,240,'round'), (480,480,'round'), (800,600,'rect'), (1024,600,'rect')})
    for w,h in (thresholds, rail):
        sizes.update((w+dx,h+dy,'rect') for dx in (-1,0,1) for dy in (-1,0,1))
    for variant in row['variants']:
        min_w, min_h = (variant.get('min_'+dim, 1) for dim in ('width','height'))
        max_w, max_h = (variant.get('max_'+dim, 16777216) for dim in ('width','height'))
        w = min(max_w,max(min_w,800))
        h = min(max_h,max(min_h,480))
        if variant.get('shape') != 'round':
            sizes.add((w,h,'rect'))
        for field in ('min_width','max_width','min_height','max_height'):
            if field not in variant:
                continue
            for value in range(max(1,variant[field]-1),variant[field]+2):
                if variant.get('shape') != 'round':
                    sizes.add((value,h,'rect') if field.endswith('width') else (w,value,'rect'))
                if variant.get('shape') != 'rect' and max(min_w,min_h)<=min(max_w,max_h):
                    sizes.add((value,value,'round'))
    return sorted(sizes)


def build(folder):
    scope = json.loads((folder/'scope.json').read_text())
    limits = WORKSPACE_MINIMUM
    source = (ROOT/'native/core/src/short_display.hpp').read_text()
    rail = tuple(int(re.search(r'constexpr double '+key+r' = (\d+);',source)[1]) for key in ('width','height'))
    rows = {r['source']:r for r in map(json.loads,(folder/'screens.jsonl').open())}
    packages = defaultdict(set)
    for edge in csv.DictReader((folder/'contexts.csv').open()):
        packages[edge['resolved']].add(edge['package'])
    routes = list(map(json.loads,(folder/'routes.jsonl').open()))
    catalog = {}
    counts = Counter()
    plans = []
    for route in routes:
        dest = route['destination']
        if dest not in catalog:
            catalog[dest] = boundaries(rows[dest],scope['presets'],limits,rail)
        hosts = packages[route['source']] if route['source'].startswith('examples/shared-screens/') else set()
        for host in sorted(hosts or [route['directory']]):
            family = Path(host).name
            accepted = []
            excluded = []
            for index,(w,h,shape) in enumerate(catalog[dest]):
                if not supported_display(family, w, h, shape):
                    excluded.append(index)
                    continue
                accepted.append(index)
                counts['display_cases'] += len(ROUND) if shape=='round' else 1
            plans.append(dict(**route,host=host,display_indices=accepted,excluded_by_family=excluded))
            counts['excluded_sizes'] += len(excluded)
    counts.update(routes=len(routes),contexts=len(plans),destinations=len(catalog))
    counts['theme_control_cases'] = counts['display_cases']*len(scope['themes'])*len(scope['controls'])
    return dict(counts=counts,round_layouts=ROUND,controls=scope['controls'],themes=scope['themes'],
                large_minimum=limits,short_rail=rail,sizes=catalog,contexts=plans)


if __name__ == '__main__':
    result = build(Path(sys.argv[1]))
    target = Path(sys.argv[2])
    with target.open('x') as out:
        json.dump(result,out,separators=(',',':'))
    print(json.dumps(dict(type='summary',output=str(target),**result['counts'])))
