"""Build the provisional migration ledger from a published source census."""
import argparse
from collections import defaultdict
import csv
import json
from pathlib import Path
import sys

FAMILY_NAVIGATION = {'home.yaml', 'main.yaml', 'settings.yaml', 'configuration.yaml',
                     'operations.yaml', 'job-review.yaml'}
LEAF_INFORMATION = {'live-inputs.yaml', 'live-job-time.yaml', 'live-power.yaml'}
PILOT_CONSUMERS = {'cnc', 'laser'}
PILOT_TARGETS = {'preferences.yaml': 'preferences.yaml', 'jobs.yaml': 'jobs/file-browser.yaml'}
HISTORICAL_LEDGER = Path(__file__).with_name('2026-12-02-operator-workflow-route-dispositions.tsv')
sys.path.insert(0, str(HISTORICAL_LEDGER.parents[2] / 'examples/interface-sets'))
from shared_tasks import MACHINE_WORKFLOW_DESTINATIONS, SharedTaskPilot

WORKFLOW_TARGETS = frozenset(MACHINE_WORKFLOW_DESTINATIONS.values())


def classify(baseline, output, *, utilities=False, processes=False, workflows=False):
    with baseline.open() as stream:
        rows = [json.loads(line) for line in stream]
    with HISTORICAL_LEDGER.open() as stream:
        historical = {(row['family'], row['route']): row for row in csv.DictReader(stream, delimiter='\t')}
    families = {row['consumer'] for row in rows if row['kind'] == 'retired'}
    candidates = defaultdict(list)
    for row in rows:
        if row['consumer'] in families and row['kind'] == 'screen':
            candidates[row['semantic']].append(row)
    # A leaf group is an exact match across its geometry variants, effects and
    # bindings. Keep the separately authored compact and wide sources local.
    leaf_groups = {
        group[0]['route']: group for group in candidates.values()
        if len(group) >= 9 and group[0]['route'] in LEAF_INFORMATION
        and all(row['route'] == group[0]['route'] and not row.get('parameters') for row in group)
    }
    members = {(row['consumer'], row['route']) for row in rows if row['kind'] != 'retired'}
    planned_tasks = SharedTaskPilot(
        information=True, preferences=True, utilities=utilities, processes=processes, workflows=workflows,
    )
    approved = {
        (family, key + '.yaml'): (target + '.yaml', tuple(sorted(consumers)))
        for key, target, consumers in planned_tasks.tasks for family in consumers
    }

    def prerequisites_resolve(row):
        for edge in row.get('references', ()):
            for name, value in edge['reference'].items():
                if name not in {'target', 'asset', 'theme', 'frame'} or (name == 'frame' and value == 'none'):
                    continue
                if not isinstance(value, str):
                    return False
                dependency = ('shared', value.removeprefix('shared/')) if value.startswith('shared/') else (row['consumer'], value)
                if dependency not in members:
                    return False
        return True

    leaf_keys = {
        (row['consumer'], route) for route, group in leaf_groups.items()
        if all(prerequisites_resolve(row) for row in group) for row in group
    }

    pending = output.with_suffix('.tmp')
    with pending.open('w') as stream:
        seen = set()
        for row in rows:
            consumer, kind, route = row['consumer'], row['kind'], row['route']
            if consumer not in families or kind not in {'screen', 'alias', 'retired'}:
                continue
            key = f'{consumer}/{route}'
            if key in seen:
                raise ValueError(f'Duplicate baseline key: {key}')
            seen.add(key)
            alias = row.get('alias') or {}
            prior = historical.get((consumer, route), {})
            matches = candidates.get(row.get('semantic'), []) if kind == 'screen' else []
            disposition = {'retired': 'already retired', 'alias': 'compatibility-only',
                           'screen': 'keep local' if route in FAMILY_NAVIGATION else 'unresolved'}[kind]
            canonical = alias.get('target')
            wave = None
            task = approved.get((consumer, route))
            if task and (kind != 'screen' or not prerequisites_resolve(row) or row.get('parameters')):
                raise ValueError(f'Approved source lacks its expected dependencies: {key}')
            if task and consumer in PILOT_CONSUMERS and route in PILOT_TARGETS:
                disposition = 'process-shared' if route == 'jobs.yaml' else 'share unchanged'
                wave = 'pilot'
                evidence_needed = 'Qualify the isolated candidate against the behavioral baseline'
            elif task and (consumer, route) in leaf_keys:
                disposition = 'share unchanged'
                wave = 'leaf information'
                evidence_needed = 'Verify the source byte guard, old route and live rendering'
            elif task and route == 'preferences.yaml':
                disposition = 'share unchanged'
                wave = 'preferences expansion'
                evidence_needed = 'Verify the existing canonical screen in the additional family contexts'
            elif task:
                process_route = route in {'jobs.yaml', 'run-printer.yaml'}
                disposition = 'process-shared' if process_route else 'share unchanged'
                from_workflow = task[0].removesuffix('.yaml') in WORKFLOW_TARGETS
                wave = 'process routes' if process_route else 'machine workflows' if from_workflow else 'machine utilities'
                evidence_needed = 'Verify the legacy path, local dependencies and representative execution'
            elif disposition == 'keep local':
                evidence_needed = 'Family navigation and process review remain package-owned'
            elif kind == 'screen' and row.get('parameters'):
                disposition = 'keep local'
                evidence_needed = ('The one-hop compatibility redirect cannot forward incoming arguments. '
                                   'Verify stored argument tuples and overrides before moving this implementation.')
            elif kind == 'screen' and len(matches) > 1:
                evidence_needed = 'Confirm local callbacks, assets, and legacy route and edit identity'
            elif kind == 'screen':
                evidence_needed = 'Compare full behavior across alternative task names and near-matching variants'
            else:
                evidence_needed = None
            if task:
                canonical, task_consumers = task
            else:
                task_consumers = sorted({member['consumer'] for member in matches}) or [consumer]
            ledger = {
                'key': key, 'baseline_sha256': row.get('sha256'), 'semantic': row.get('semantic'),
                'disposition': disposition, 'canonical': canonical,
                'arguments': alias.get('arguments', {}),
                'consumers': task_consumers,
                'matching_sources': sorted(member['source'] for member in matches if member != row),
                'local_outgoing': [edge for edge in row.get('references', ())
                                   if any(isinstance(target, str) and not target.startswith('shared/')
                                          for name, target in edge['reference'].items()
                                          if name in {'target', 'asset', 'theme', 'frame', 'wasm_path'})],
                'owner': 'examples/interface-sets/generate.py',
                'compatibility': 'Preserve authored fixed arguments' if kind == 'alias' else
                                 'Historical identity' if kind == 'retired' else 'Review route and override identity',
                'wave': wave, 'status': 'pending' if kind != 'retired' else 'absent from baseline',
                'evidence': row.get('source'), 'evidence_needed': evidence_needed, 'failed_check': None,
                'historical_review': ({'sha256': prior.get('source_sha256'), 'reference': prior.get('review_evidence')}
                                      if prior else None),
            }
            stream.write(json.dumps(ledger, ensure_ascii=False, sort_keys=True) + '\n')
    pending.replace(output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--utilities', action='store_true')
    parser.add_argument('--processes', action='store_true')
    parser.add_argument('--workflows', action='store_true')
    args = parser.parse_args()
    classify(args.baseline, args.output, utilities=args.utilities, processes=args.processes, workflows=args.workflows)
