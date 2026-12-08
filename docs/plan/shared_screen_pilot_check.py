"""Verify the isolated two-family migration candidate against the live baseline."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys

from shared_screen_census import ROOT, ScreenLoader, yaml

sys.path.insert(0, str(ROOT / 'examples/interface-sets'))
sys.path.insert(0, str(ROOT / 'examples'))
from parametric_nodes import route_alias
from shared_tasks import SharedTaskPilot


def verify(baseline, generated, candidate, *, information=False, preferences=False, utilities=False, previous=None, frozen=None,
           processes=False, workflows=False, preserve_live_callers=False):
    pilot = SharedTaskPilot(information=information, preferences=preferences, utilities=utilities,
                            processes=processes, workflows=workflows)
    authored = {}
    counts = Counter()
    baseline_by_path = {}
    for line in baseline.read_text().splitlines():
        row = json.loads(line)
        if row.get('source', '').startswith('examples/interface-sets/'):
            baseline_by_path[row['source']] = row

    def live_baseline(source):
        live = (ROOT / source).read_bytes()
        expected = baseline_by_path[source]['sha256']
        if hashlib.sha256(live).hexdigest() == expected:
            return live
        if previous is not None and (previous / source).read_bytes() == live:
            local = Path(source).relative_to('examples/interface-sets')
            original = (frozen / local).read_bytes()
            if hashlib.sha256(original).hexdigest() == expected:
                return original
        raise ValueError(f'Live source changed after census: {source}')

    changes = []
    preserved_callers = []
    for path in sorted((candidate / 'examples/interface-sets').glob('**/*')):
        if not path.is_file():
            continue
        source = path.relative_to(candidate).as_posix()
        before = (generated / source).read_bytes()
        new = path.read_bytes()
        if before == new:
            continue
        live = live_baseline(source)
        document = yaml.load(live, Loader=ScreenLoader)
        if path.name == 'package.yaml':
            continue
        expected = pilot.relocate(path.parent.name, path.stem, document, route_alias)
        actual = yaml.load(new, Loader=ScreenLoader)
        if actual != expected:
            is_stub = 'smoothie-control:route-alias' in expected.get('extensions', {})
            if not preserve_live_callers or is_stub or 'root' not in expected:
                raise ValueError(f'Pilot candidate alters baseline behavior: {source}')
            if expected == yaml.load(live, Loader=ScreenLoader):
                raise ValueError(f'Generated change has no corresponding live route: {source}')
            new = (json.dumps(expected, ensure_ascii=False, separators=(',', ':')) + '\n').encode()
            if yaml.load(new, Loader=ScreenLoader) != expected:
                raise ValueError(f'Live caller could not round-trip: {source}')
            path.write_bytes(new)
            actual = expected
            preserved_callers.append(source)
        authored[source] = (live, new)
        changes.append(source)
        counts['stubs' if 'smoothie-control:route-alias' in actual.get('extensions', {}) else 'callers'] += 1
    for target, expected in pilot.definitions():
        source = 'examples/shared-screens/' + target.removeprefix('shared/') + '.yaml'
        new = (candidate / source).read_bytes()
        if yaml.load(new, Loader=ScreenLoader) != expected:
            raise ValueError(f'Shared source differs from its live consumer definitions: {source}')
        authored[source] = (b'', new)
        changes.append(source)
        counts['shared'] += 1
    for family in sorted({Path(source).parent.name for source in authored if source.startswith('examples/interface-sets/')}):
        source = f'examples/interface-sets/{family}/package.yaml'
        live = live_baseline(source)
        expected = yaml.load(live, Loader=ScreenLoader)
        expected['required_content'] = pilot.requirements(family)
        new = (candidate / source).read_bytes()
        if yaml.load(new, Loader=ScreenLoader) != expected:
            raise ValueError(f'Pilot candidate alters unrelated package metadata: {source}')
        authored[source] = (live, new)
        changes.append(source)
        counts['metadata'] += 1
    print(json.dumps(dict(counts=counts, files=changes,
                          byte_delta=sum(len(new) - len(old) for old, new in authored.values()),
                          preserved_live_callers=preserved_callers),
                     sort_keys=True))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('generated', type=Path)
    parser.add_argument('candidate', type=Path)
    parser.add_argument('--information', action='store_true')
    parser.add_argument('--preferences', action='store_true')
    parser.add_argument('--utilities', action='store_true')
    parser.add_argument('--processes', action='store_true')
    parser.add_argument('--workflows', action='store_true')
    parser.add_argument('--previous', type=Path, help='candidate already published to the checkout')
    parser.add_argument('--frozen', type=Path, help='source directory of the baseline card staging')
    parser.add_argument('--preserve-live-callers', action='store_true',
                        help='repair known generator drift in isolated caller files before comparing')
    args = parser.parse_args()
    if (args.previous is None) != (args.frozen is None):
        parser.error('--previous and --frozen must be supplied together')
    if args.preserve_live_callers and args.candidate.resolve().is_relative_to(ROOT):
        parser.error('Live caller overlays require an isolated candidate directory')
    verify(args.baseline, args.generated, args.candidate, information=args.information,
           preferences=args.preferences, utilities=args.utilities, previous=args.previous, frozen=args.frozen,
           processes=args.processes, workflows=args.workflows, preserve_live_callers=args.preserve_live_callers)
