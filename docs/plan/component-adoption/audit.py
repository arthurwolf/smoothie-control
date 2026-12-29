"""Independently check the rollout ledger, source freshness and comparison evidence."""
from collections import Counter
import csv
from hashlib import sha256
from itertools import product
import json
from pathlib import Path
import re
import sys
from PIL import Image, ImageChops
from inventory import ScreenLoader, nodes, yaml
from check_frames import check_ledger
from display_cases import supported_display
from import_screen_matrix import DISPOSITION_STATUS, parse_pair_decisions

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
LEDGER = HERE/'rollout'
GALLERY = ROOT/'docs/component-adoption-gallery'
PAIR_REVIEW_MISS_RATE = 0.05
REVIEWED_PAIR_STATUSES = {'unsuitable', 'adequate', 'verified', 'pending_improvement'}
PENDING_IMPLEMENTATION_STATUS = 'pending_improvement'


def digest(path):
    return sha256(path.read_bytes()).hexdigest() if path.is_file() else None


def differences(expected, actual):
    counts = Counter(actual)
    return dict(missing=len(expected-counts.keys()), extra=len(counts.keys()-expected),
                duplicates=sum(v-1 for v in counts.values()))


def pair_review_over_limit(total, missed):
    return missed > total * PAIR_REVIEW_MISS_RATE

def reviewed_pair_status(status):
    return status in REVIEWED_PAIR_STATUSES

def pending_implementation_count(pairs):
    return sum(pair['status'] == PENDING_IMPLEMENTATION_STATUS for pair in pairs)


def changed_pixels(before, after):
    """Compare the changed region without counting unchanged surrounding content."""
    bounds = ImageChops.difference(before, after).getbbox()
    if bounds is None:
        raise ValueError('unchanged image')
    a, b = (image.crop(bounds) for image in (before, after))
    # Keep both signs without wrapping the channel difference at 255.
    return (a.size, sha256(ImageChops.subtract(a, b).tobytes()).hexdigest(),
            sha256(ImageChops.subtract(b, a).tobytes()).hexdigest())


def image_pair(row, directory=GALLERY):
    pixels = []
    frames = []
    for side in ('before', 'after'):
        path = directory/row[side]
        if path.parent != directory or not path.is_file():
            raise ValueError('broken link')
        if digest(path) != row[side+'_image']:
            raise ValueError('stale image')
        with Image.open(path) as image:
            frames.append(image.convert('RGB'))
            pixels.append((image.size,sha256(frames[-1].tobytes()).hexdigest()))
    if pixels[0][0] != pixels[1][0] or pixels[0] == pixels[1]:
        raise ValueError('unmatched dimensions or unchanged image')
    if row.get('size') != ' × '.join(map(str, pixels[0][0])):
        raise ValueError('incorrect display dimensions')
    return tuple(pixels), changed_pixels(*frames)


def revision_links(current, previous):
    """Return each historical anchor's unique successor after tracing every current record."""
    identifiers = {r['id'] for r in current + previous}
    if len(identifiers) != len(current) + len(previous):
        raise ValueError('Duplicate revision ID')
    history = {r['id']: r for r in previous}
    visited = set()
    successors = {}
    for row in current:
        while 'supersedes' in row:
            name = row['supersedes']
            if name in visited or name not in history:
                raise ValueError(f'Broken or shared history link: {name}')
            earlier = history[name]
            if any(row[key] != earlier[key] for key in ('route','kind')):
                raise ValueError(f'History changes route or kind: {name}')
            successors[name] = row
            visited.add(name)
            row = earlier
    if visited != history.keys():
        raise ValueError('Unreachable historical comparison')
    return successors


def stale(row):
    return digest(ROOT/row['route']) != row['after_source']


def negative_checks(rows):
    sample = rows[0]
    pair = image_pair(sample)
    checks = dict(missing_pair=differences({('route','kind')},[])['missing']==1,
                  duplicate_comparison=differences({pair},[pair,pair])['duplicates']==1,
                  stale_source=stale(dict(sample,after_source='0'*64)))
    try:
        image_pair(dict(sample,before='missing-evidence.png'))
    except ValueError as error:
        checks['broken_link'] = str(error)=='broken link'
    a = Image.new('RGB', (4, 4), 'white')
    b = Image.new('RGB', (6, 6), 'black')
    variants = []
    for image, offset in [(a, 1), (b, 3)]:
        image.putpixel((offset, offset), (20, 0, 0))
        revised = image.copy()
        revised.putpixel((offset, offset), (50, 0, 0))
        variants.append(changed_pixels(image, revised))
    checks['translated_change'] = variants[0] == variants[1]
    if len(checks)!=5 or not all(checks.values()):
        raise RuntimeError(checks)
    return checks


def discover():
    # Resolve membership from authored roots independently of route expansion.
    roots = ['examples','demos','docs/ui-manual/examples','firmware/content']
    for folder in roots:
        for path in (ROOT/folder).rglob('*.y*ml'):
            name = path.relative_to(ROOT).as_posix()
            if name.startswith(('examples/component-lab/', 'demos/c6-compact/')):
                continue
            raw = path.read_bytes()
            body = raw[re.match(rb'(?:#[^\n]*\n|\s)*',raw).end():]
            if body.startswith(b'{'):
                doc = json.loads(body)
                if 'root' not in doc or 'id' not in doc:
                    continue
            elif not (re.search(rb'^root\s*:',raw,re.M) and re.search(rb'^id\s*:',raw,re.M)):
                continue
            if raw:
                yield name, b'smoothie-control:route-alias' in raw, sha256(raw).hexdigest()


def decision_errors(pairs, sources):
    """Resolve closed decisions and count unique pairs with missing evidence."""
    headings = {'decisions.md#' + title.lower().replace(' ', '-')
                for title in re.findall(r'^## (.+)$', (LEDGER/'decisions.md').read_text(), re.M)}
    documents = {}
    matrix = {}
    kinds = {pair['kind'] for pair in pairs}
    hashes = {name: h for name, (_, h) in sources.items()}
    errors = Counter()
    diagnostics = Counter()
    missing_pairs = set()
    for pair in pairs:
        identity = (pair['destination'], pair['kind'])
        if not reviewed_pair_status(pair['status']):
            diagnostics['open_pairs'] += 1
            missing_pairs.add(identity)
            continue
        section, _, filename = pair['decision_reference'].partition(' | ')
        if section not in headings or not re.fullmatch(r'[a-z0-9-]+\.jsonl', filename) or not (LEDGER/filename).is_file():
            diagnostics['broken_decision_link'] += 1
            missing_pairs.add(identity)
            continue
        if filename not in documents:
            records = documents[filename] = {}
            with (LEDGER/filename).open() as stream:
                for record in map(json.loads, stream):
                    key = record['destination']
                    if key in records:
                        errors['duplicate_member'] += 1
                    records[key] = record
                    if 'pair_decisions' in record or filename.startswith('screen-matrix-evidence-'):
                        try:
                            matrix[filename, key] = parse_pair_decisions(record.get('pair_decisions', []), kinds)
                        except (AttributeError, TypeError, ValueError):
                            errors['malformed_pair_evidence'] += 1
                            matrix[filename, key] = {}
        destination = pair['destination']
        path = destination.partition('#')[0]
        if path not in hashes:
            hashes[path] = digest(ROOT/path)
        member = documents[filename].get(destination)
        if not member or not hashes[path] or member.get('sha256') != hashes[path]:
            diagnostics['missing_or_stale_member_pairs'] += 1
            missing_pairs.add(identity)
            continue
        decisions = matrix.get((filename, destination))
        if decisions is not None:
            decision = decisions.get(pair['kind'])
            if not decision or DISPOSITION_STATUS[decision['disposition']] != pair['status']:
                # A recommendation alone cannot certify implementation.
                diagnostics['unsupported_pair_disposition'] += 1
                missing_pairs.add(identity)
                if pair['status'] == 'verified':
                    errors['unproved_implementation'] += 1
    return errors, diagnostics, len(missing_pairs)


def references(roots, registry):
    remaining = list(roots)
    counts = Counter()
    while remaining:
        value = remaining.pop()
        if isinstance(value, list):
            remaining.extend(value)
        elif isinstance(value, dict):
            remaining.extend(value.values())
            kind = value.get('kind')
            if isinstance(kind, str) and kind in registry:
                counts[kind] += 1
    return counts


def missing_component_ids(document, registry):
    """Locate instances that cannot enter Expander::build_scope, including slot children."""
    def visit(value, path):
        if isinstance(value, list):
            for position, item in enumerate(value):
                yield from visit(item, f'{path}/{position}')
        elif isinstance(value, dict):
            kind = value.get('kind')
            if isinstance(kind, str) and kind in registry and (
                    not isinstance(value.get('id'), str) or not value['id']):
                yield path, kind
            for key, item in value.items():
                if isinstance(item, (dict, list)):
                    yield from visit(item, f'{path}/{key}')

    yield from visit(document.get('root'), '/root')
    for index, variant in enumerate(document.get('variants', [])):
        yield from visit(variant.get('root'), f'/variants/{index}/root')


def binding_conflicts(document, registry):
    """Match the component decoder's set-and-bound check, excluding primitive nodes."""
    for index, layout in enumerate([document, *document.get('variants', [])]):
        for node in nodes(layout.get('root')):
            definition = registry.get(node['kind'])
            if not definition or not isinstance(node.get('bindings'), dict):
                continue
            shared = node.keys() & node['bindings'].keys() & definition.get('props', {}).keys()
            for name in sorted(shared):
                yield index, node.get('id'), node['kind'], name


def current_counts(path, dependencies):
    document = yaml.load((ROOT/path).read_bytes(), Loader=ScreenLoader)
    roots = [layout.get('root') for layout in [document, *document.get('variants', [])]]
    direct = references(roots, dependencies)
    level = direct
    nested = Counter()
    for depth in range(len(dependencies)):
        if not level:
            return {'direct': direct, 'nested': nested}
        children = Counter()
        for parent, count in level.items():
            for kind, multiplicity in dependencies[parent].items():
                children[kind] += count * multiplicity
        nested.update(children)
        level = children
    if level:
        raise ValueError('Cyclic expansion in ' + path)
    return {'direct': direct, 'nested': nested}


def route_errors(sources, cases):
    """Resolve the live alias chain and enumerate the full declared parameter product."""
    errors = Counter()
    screens = list(map(json.loads, (LEDGER/'current-screens.jsonl').open()))
    active = {r['source']:r for r in screens if r['scope'] in ('operator','example','demo')}
    errors['inventory_members'] = len(active.keys() ^ sources.keys())
    aliases = {}
    parameters = {}
    for path, (alias, fingerprint) in sources.items():
        doc = yaml.load((ROOT/path).read_bytes(), Loader=ScreenLoader)
        link = doc.get('extensions', {}).get('smoothie-control:route-alias', {})
        row = active.get(path, {})
        parameters[path] = doc.get('parameters', {})
        if (row.get('sha256') != fingerprint or row.get('alias') != link or
                parameters[path] != row.get('parameters') or bool(link) != alias):
            errors['stale_route_inventory'] += 1
        if link:
            aliases[path] = link
    expected = set()
    for source in sources:
        path, seen, fixed = source, set(), {}
        while path in aliases:
            if path in seen:
                errors['alias_loop'] += 1
                break
            seen.add(path)
            link = aliases[path]
            fixed.update(link.get('arguments', {}))
            target = link['target']
            path = ('examples/shared-screens/' + target[7:] if target.startswith('shared/')
                    else str(Path(path).parent / target))
        if path not in parameters or path in aliases:
            errors['unresolved_alias'] += 1
            continue
        spec = parameters[path]
        for values in product(*(v['values'] for v in spec.values())):
            args = dict(zip(spec, values))
            if any(k in args and args[k] != value for k,value in fixed.items()):
                continue
            expected.add((source,path,str(Path(source).parent),json.dumps(args | fixed,sort_keys=True)))
    actual = [(r['source'],r['destination'],r['directory'],json.dumps(r['parameters'],sort_keys=True)) for r in cases]
    errors.update({'routes_'+k:v for k,v in differences(expected,actual).items()})
    return errors


def usage_errors(sources, baseline, records, categories):
    """Reconstruct counts per scope and check both ends of each recorded edit."""
    expected = {path for path, (alias, current) in sources.items()
                if not alias and current != baseline.get(path)}
    errors = Counter({'changes_' + key: count for key, count in
                      differences(expected, [r['destination'] for r in records]).items()})
    changes = {r['destination']: r for r in records}
    scopes = {'operator', 'demo', 'example'}
    registry = json.loads((ROOT/'contracts/components/registry.json').read_text())['components']
    dependencies = {k: references([v['expand']], registry) for k, v in registry.items()}
    totals = Counter()
    proofs = list(map(json.loads, (LEDGER/'alias-equivalence.jsonl').open()))
    aliases = {r['source']:r for r in proofs}
    errors['duplicate_alias_proofs'] = len(proofs)-len(aliases)
    for path in expected - baseline.keys():
        delta = changes.get(path, {})
        scope = ('operator' if path.startswith(('examples/interface-sets/', 'examples/shared-screens/', 'firmware/content/'))
                 else 'demo' if path.startswith('demos/') else 'example')
        if delta.get('scope') != scope or (
                delta.get('before', '') is not None or delta.get('after') != sources[path][1]):
            errors['unreconciled_new_source'] += 1
            continue
        current = current_counts(path, dependencies)
        for field in ('direct', 'nested'):
            if delta.get(field) != dict(current[field]):
                errors['miscounted_' + field] += 1
            for kind, count in current[field].items():
                totals[scope, kind, field+'_after'] += count
    with (LEDGER/'screens.jsonl').open() as stream:
        for row in map(json.loads, stream):
            scope, path = row['scope'], row['source']
            if scope not in scopes:
                continue
            if row['alias']:
                proof = aliases.pop(path, {})
                if (proof.get('before') != row['sha256'] or sources.get(path) != (True, proof.get('after'))
                        or proof.get('definition') != yaml.load((ROOT/path).read_bytes(), Loader=ScreenLoader)):
                    errors['changed_aliases'] += 1
                continue
            delta = changes.get(path, {})
            if baseline.get(path) != row['sha256'] or (path in changes and (
                    delta['before'] != row['sha256'] or delta['scope'] != scope or
                    sources.get(path) != (False, delta['after']))):
                errors['stale_change_records'] += 1
            current = current_counts(path, dependencies) if path in sources else {}
            for field in ('direct', 'nested'):
                values = row[field]
                edits = delta.get(field, {})
                claimed = Counter(values)
                claimed.update(edits)
                if claimed != current.get(field):
                    errors['miscounted_' + field] += 1
                for kind in values.keys() | edits.keys():
                    before = values.get(kind, 0)
                    after = before + edits.get(kind, 0)
                    if kind not in categories or min(before, after) < 0:
                        errors['invalid_usage'] += 1
                    totals[scope, kind, field+'_before'] += before
                    totals[scope, kind, field+'_after'] += after
    errors['extra_alias_proofs'] = len(aliases)
    with (LEDGER/'usage.csv').open() as stream:
        usage = list(csv.DictReader(stream))
    expected_keys = set(product(scopes, categories))
    keys = [(r['scope'], r['kind']) for r in usage]
    errors.update({'usage_'+k:v for k,v in differences(expected_keys, keys).items()})
    for row in usage:
        kind = row['kind']
        if categories.get(kind) != row['category'] or any(
                row[field] != str(totals[row['scope'], kind, field])
                for field in ('direct_before', 'direct_after', 'nested_before', 'nested_after')):
            errors['incorrect_usage_rows'] += 1
    return errors


def preset_errors(sources):
    """Check the idle preset sweep separately from state and interaction coverage."""
    jobs = json.loads((LEDGER/'baseline-jobs.json').read_text())
    inputs = json.loads((LEDGER/'idle-inputs.json').read_text())
    errors = Counter()
    destinations = {path for path, (alias, _) in sources.items() if not alias}
    errors['idle_source_set'] = len(destinations ^ inputs['sources'].keys())
    for group in ('sources', 'themes', 'assets', 'linked_sources'):
        errors['idle_stale_' + group] = sum(digest(ROOT/path) != expected
                                            for path, expected in inputs[group].items())
    expected = set()
    for case, route in enumerate(jobs['cases']):
        family = Path(route['host']).name
        for preset, (_, w, h, shape) in enumerate(jobs['presets']):
            if supported_display(family, int(w), int(h), shape):
                expected.add((case, preset))
    errors.update({'idle_tasks_'+k:v for k,v in differences(expected, map(tuple, jobs['tasks'])).items()})
    hashes = {}
    with (LEDGER/'baseline-cases.jsonl').open() as before, (LEDGER/'idle-cases.jsonl').open() as after:
        for index, (task, first, last) in enumerate(zip(jobs['tasks'], before, after, strict=True)):
            a, b = json.loads(first), json.loads(last)
            if any(row['index'] != index or [row['case'], row['preset']] != task for row in (a, b)):
                errors['idle_mismatched_cases'] += 1
            if not re.fullmatch('[a-f0-9]{64}', b.get('image', '')) or b.get('nodes', 0) <= 0:
                errors['idle_invalid_frames'] += 1
                continue
            if b['first_match'] != hashes.setdefault(b['image'], index):
                errors['idle_duplicate_index'] += 1
            label = 'recovered' if 'failed' in a else 'identical' if a['image'] == b['image'] else 'changed'
            if label != b['comparison']:
                errors['idle_comparison'] += 1
    return errors


def audit():
    sources = {name:(alias,h) for name,alias,h in discover()}
    destinations = {name for name,(alias,h) in sources.items() if not alias}
    for path in (ROOT/'native/core/src').glob('*.hpp'):
        for method in re.findall(r'inline std::shared_ptr<const ScreenDefinition> (\w+_screen)\(',path.read_text()):
            destinations.add(path.relative_to(ROOT).as_posix()+'#'+method)
    library = ROOT/'contracts/components'
    kinds = {p.stem for p in library.glob('*/*.yaml') if p.parent.name!='archive'}
    registry = json.loads((library/'registry.json').read_text())['components']
    rows = list(map(json.loads,(GALLERY/'changes.jsonl').open()))
    pairs = list(csv.DictReader((LEDGER/'pairs.csv').open()))
    cases = list(map(json.loads,(LEDGER/'current-routes.jsonl').open()))
    proposals = list(csv.DictReader((LEDGER/'proposals.csv').open()))
    original = json.JSONDecoder().raw_decode((ROOT/'docs/component-pairs/gallery.js').read_text().split('=',1)[1])[0]
    required = {(r['k'],str(i),path) for r in original if r['k'] in kinds for i,path in enumerate(r['paths'],1)}
    comparisons = []
    deltas = []
    errors = Counter()
    history = list(map(json.loads, (GALLERY/'history.jsonl').open()))
    try:
        revision_links(rows, history)
    except ValueError as error:
        errors['gallery_revision_links'] += 1
        print(json.dumps(dict(type='error', error=str(error))), file=sys.stderr)
    for old in history:
        try:
            image_pair(old)
        except (ValueError, OSError, KeyError) as error:
            errors['gallery_history_image'] += 1
            print(json.dumps(dict(type='error', revision=old.get('id'), error=str(error))), file=sys.stderr)
    baseline = json.loads((LEDGER/'scope.json').read_text())['destinations']
    records = list(map(json.loads, (LEDGER/'source-changes.jsonl').open()))
    changes = {r['destination']: r for r in records}
    expanded = {kind for change in changes.values() for kind, delta in change['direct'].items() if delta > 0}
    categories = {p.stem: p.parent.name for p in library.glob('*/*.yaml') if p.parent.name != 'archive'}
    errors.update(usage_errors(sources, baseline, records, categories))
    errors.update(route_errors(sources, cases))
    for path, (alias, _) in sorted(sources.items()):
        if alias:
            continue
        document = yaml.load((ROOT/path).read_bytes(), Loader=ScreenLoader)
        for pointer, kind in missing_component_ids(document, registry):
            errors['missing_component_id'] += 1
            print(json.dumps(dict(type='error', source=path, pointer=pointer,
                                  kind=kind, error='Missing id')), file=sys.stderr)
        for index, node_id, kind, prop in binding_conflicts(document, registry):
            errors['set_and_bound'] += 1
            print(json.dumps(dict(type='error', source=path, layout=index, node=node_id,
                                  kind=kind, prop=prop, error='both set and bound')), file=sys.stderr)
    illustrated = set()
    for row in rows:
        try:
            if stale(row) or baseline.get(row['route'])!=row['before_source']:
                raise ValueError('stale source')
            if row['kind'] not in kinds or not all(row.get(k) for k in ('id','task','benefit','interface','state','size','check')):
                raise ValueError('incomplete evidence')
            shown = [row['kind'], *row.get('also', [])]
            change = changes.get(row['route'], {})
            if len(set(shown)) != len(shown) or any(
                    categories.get(kind) != row['category'].lower() or change.get('direct', {}).get(kind, 0) <= 0
                    for kind in shown):
                raise ValueError('unsupported component attribution')
            pair, delta = image_pair(row)
            comparisons.append(pair)
            deltas.append(delta)
            illustrated.update(shown)
        except ValueError as error:
            errors[str(error)] += 1
    print(json.dumps(dict(type='result',negative_checks=negative_checks(rows),destinations=len(destinations),
                          kinds=len(kinds),distinct_images=len(set(comparisons)),illustrated=len(illustrated))))
    errors['unillustrated_kinds'] = len(expanded - illustrated)
    failures = dict(registry=len(kinds^registry.keys()),routes=len(set(sources)^{r['source'] for r in cases}),
                    ids=len(rows)-len({r['id'] for r in rows}),repeated=len(comparisons)-len(set(comparisons)),
                    repeated_change=len(deltas)-len(set(deltas)),
                    repeated_after=len(comparisons)-len({after for _, after in comparisons}),
                    shortfall=max(0,300-len(set(deltas))),**errors)
    for name,expected,actual in [
        ('pairs',set(product(destinations,kinds)),[(r['destination'],r['kind']) for r in pairs]),
        ('proposals',required,[(r['kind'],r['proposal'],r['route']) for r in proposals])]:
        failures.update({name+'_'+k:v for k,v in differences(expected,actual).items()})
    decision_failures, decision_diagnostics, pair_misses = decision_errors(pairs, sources)
    failures.update(decision_failures)
    pair_allowance = len(pairs) * PAIR_REVIEW_MISS_RATE
    if pair_review_over_limit(len(pairs), pair_misses):
        failures['pair_review_misses_over_5_percent'] = pair_misses
    pending_implementations = pending_implementation_count(pairs)
    if pending_implementations:
        failures['pending_implementations'] = pending_implementations
    failures.update(preset_errors(sources))
    failures.update(check_ledger(LEDGER, {path:h for path,(alias,h) in sources.items() if not alias}))
    console = json.loads((LEDGER/'console-trials.json').read_text())
    failures['changed_console_contracts'] = [
        path for path, expected in console['contracts'].items() if digest(ROOT/path) != expected]
    console_pages = {r['destination'] for r in map(json.loads, (LEDGER/'observations.jsonl').read_text().splitlines())
                     if any('console_command' in layout['actions'] for layout in r.get('layouts', []))}
    expected_console = {(path, width) for path in console_pages for width in (360, 800)
                        if not (width == 360 and '/universal-large/' in path)
                        and not (width == 800 and '/universal-small/' in path)}
    actual_console = [(t['destination'], t['viewport']['width']) for t in console['trials']
                      if t['control'] != t['trial'] and t['code'].keys() == t['console_log'].keys()
                      and t['source'] == digest(ROOT/t['destination'])]
    failures.update({'console_trials_'+key:value for key,value in
                     differences(expected_console, actual_console).items()})
    indicators = json.loads((LEDGER/'host-indicator-trials.json').read_text())
    failures['changed_indicator_contracts'] = [
        path for path, expected in indicators['contracts'].items() if digest(ROOT/path) != expected]
    trials = indicators['trials']
    expected_trials = set(product(['Ready', '0.0 V'], [(360, 360), (800, 480)]))
    observed_trials = [(label, (trial['viewport']['width'], trial['viewport']['height']))
                       for trial in trials if trial['control'] != trial['trial']
                       for label in trial['labels'] if label in {'Ready', '0.0 V'}]
    failures.update({'indicator_trials_'+key:value for key,value in
                     differences(expected_trials, observed_trials).items()})
    failures['open_proposals'] = sum(r['decision'] not in {'unsuitable','adapted','alternative'}
                                     or not r['evidence'].strip() for r in proposals)
    failures['pending_records'] = [name for name in ('matrix.jsonl','verification.jsonl','final/scope.json') if not (LEDGER/name).is_file()]
    remaining = {k:v for k,v in failures.items() if v}
    print(json.dumps(dict(type='summary',pair_review_coverage={
        'total_pairs':len(pairs),'missed_pairs':pair_misses,'allowance_pairs':int(pair_allowance),
        'misses':dict(decision_diagnostics),'pending_implementations':pending_implementations},remaining=remaining)))
    return int(bool(remaining))


if __name__ == '__main__':
    sys.exit(audit())
