#!/usr/bin/env python3
"""Expose canonical owner gaps without combining alternative demand ledgers."""
import argparse
from collections import defaultdict
import hashlib
import html
import json
import math
from pathlib import Path
import re
from phase_partition import effective_profile
from task_evidence import validate_task_evidence


def owner_panel_demand(task, assumption):
    """Classify modeled attention, never infer applicability from interaction_mode."""
    def valid_pair(pair, maximum=None):
        return (isinstance(pair, (list, tuple)) and len(pair) == 2
                and all(isinstance(value, (int, float)) and not isinstance(value, bool)
                        and math.isfinite(value) for value in pair)
                and 0 <= pair[0] <= pair[1] and (maximum is None or pair[1] <= maximum))

    rows = []
    for machine in assumption['machine_ids']:
        for profile_id in assumption['profiles']:
            try:
                profile = effective_profile(assumption, machine, profile_id)
                override = assumption.get('machine_profile_overrides', {}).get(machine, {}).get(profile_id, {})
            except ValueError:
                profile, override = {}, None
            frequency = profile.get('commissioning_episode_count' if assumption['phase'] == 'setup' else 'frequency')
            duration = profile.get('minutes')
            fraction = profile.get('panel_fraction')
            valid = valid_pair(frequency) and valid_pair(duration) and valid_pair(fraction, 1)
            budget = [frequency[i] * duration[i] * fraction[i] for i in (0, 1)] if valid else None
            # Even finite inputs can overflow; missing assumptions must not imply zero.
            valid = valid and all(math.isfinite(value) for value in budget)
            status = 'unknown' if not valid else 'explicit-zero' if budget[1] == 0 else 'positive-upper'
            rows.append({'machine_id': machine, 'profile_id': profile_id, 'phase': assumption['phase'],
                         'frequency_units': 'per commissioning episode' if assumption['phase'] == 'setup' else 'per 30 days',
                         'frequency_assumption_valid': valid_pair(frequency),
                         'panel_minutes': budget if valid else None, 'panel_fraction': fraction if valid else None,
                         'demand_status': status, 'machine_override_applied': bool(override)})
    compatible = assumption['phase'] in task['phases']
    status = ('no-compatible-phase' if not compatible else
              'unknown' if not rows or any(row['demand_status'] == 'unknown' for row in rows) else
              'positive-upper' if any(row['demand_status'] == 'positive-upper' for row in rows) else
              'explicit-zero')
    return {'panel_demand_status': status, 'panel_route_not_applicable': status == 'explicit-zero',
            'phase_contract_status': 'compatible' if compatible else 'supplemental phase absent from canonical task phases',
            'canonical_task_phases': task['phases'],
            'missing_task_phase_models': sorted(set(task['phases']) - {assumption['phase']}),
            'effective_profile_rows': len(rows), 'profile_rows': rows,
            'demand_basis': 'Existing effective supplemental machine/profile assumptions; not observed use or physical task completion.'}


def generate(folder):
    names = ['tasks.json', 'mapping.json', 'supplemental-model.json', 'canonical-allocation.json']
    tasks, mapping, supplemental, allocations = [json.loads((folder / name).read_text()) for name in names]
    represented = {task for row in mapping['timeline_tasks'] for task in row['canonical_task_ids']}
    canonical = {row['id']: row for row in tasks['tasks']}
    assumptions = {row['task_id']: row for row in supplemental['canonical_task_models']}
    evidence = validate_task_evidence(tasks['tasks'], supplemental['canonical_task_models'])
    unknown_usage = set(evidence['unknown_usage_task_ids'])
    assert represented <= canonical.keys()
    models = defaultdict(list)
    for item in allocations['models']:
        model = item['model']
        assert model['owner_ledger'] == 'canonical-exclusive'
        if model['usage_task_id'] in unknown_usage:
            raise ValueError('Cannot allocate a numeric route to a task with unknown usage')
        assert model['usage_task_id'] not in represented
        models[model['usage_task_id']].append(item)
    assert models.keys() <= canonical.keys()
    records = []
    for task_id in sorted(canonical.keys() - represented):
        task = canonical[task_id]
        assumption = assumptions.get(task_id)
        members = models.get(task_id, [])
        states = {(item['model']['interface_id'], state) for item in members
                  for config in item['configurations'] for state in config['state_sequence']}
        demand = owner_panel_demand(task, assumption) if assumption else {
            'panel_demand_status': 'unknown', 'panel_route_not_applicable': False,
            'phase_contract_status': 'no numeric usage model',
            'canonical_task_phases': task['phases'],
            'missing_task_phase_models': sorted(task['phases']),
            'effective_profile_rows': 0, 'profile_rows': [],
            'demand_basis': 'Explicit unknown usage; no numeric owner, frequency, duration or panel fraction established.'}
        lacks_episode = assumption is not None and assumption['phase'] == 'setup' and any(
            not row['frequency_assumption_valid'] for row in demand['profile_rows'])
        records.append({
            'task_id': task_id, 'title': task['title'], 'category_id': task['category_id'],
            **demand,
            'phase': assumption['phase'] if assumption else ', '.join(task['phases']) or 'unknown',
            'interaction_mode': task['interaction_mode'],
            'supplemental_profile_ids': sorted(assumption['profiles']) if assumption else [],
            'machine_ids': assumption['machine_ids'] if assumption else [], 'model_ids': [item['model']['id'] for item in members],
            'interfaces': sorted({item['model']['interface_id'] for item in members}),
            'partial_unique_states_in_this_task_ledger': len(states),
            'owner_status': ('partial alternative routes only' if members else
                             'not applicable: explicit zero-panel model' if demand['panel_route_not_applicable'] else
                             'no compatible owner phase' if demand['panel_demand_status'] == 'no-compatible-phase' else
                             'panel demand unknown' if demand['panel_demand_status'] == 'unknown' else
                             'setup owner lacks commissioning counts' if lacks_episode else
                             'no individual canonical route'),
            'complete_screen_allocation': False,
            'remaining': ('Preserve physical/off-machine work; no panel route required under the explicit zero-panel model. Physical completion is unverified.'
                          if demand['panel_route_not_applicable'] and not members else
                          'Reconcile supplemental owner phase with canonical task phases; do not copy demand to missing phases.'
                          if demand['panel_demand_status'] == 'no-compatible-phase' else
                          'Resolve monthly configuration changes separately from commissioning; do not convert units.'
                          if lacks_episode else
                          'Resolve missing or invalid effective panel-demand assumptions before assigning a route or declaring non-applicability.'
                          if demand['panel_demand_status'] == 'unknown' else
                          'Resolve applicable source routes, configuration, encounters and attention; no complete task allocation established.'),
        })
    return {
        'scope': 'Exact canonical-ID ownership inventory. Alternative canonical estimates never add to composite demand; semantic overlaps remain unresolved.',
        'input_sha256': {name: hashlib.sha256((folder / name).read_bytes()).hexdigest() for name in names},
        'summary': {'canonical_tasks': len(canonical),
                    'numeric_owner_tasks': len(assumptions), 'unknown_usage_tasks': len(unknown_usage), 'named_in_composite_mapping': len(represented),
                    'absent_from_composite_mapping': len(records),
                    'absent_tasks_with_partial_alternative_routes': sum(bool(row['model_ids']) for row in records),
                    'absent_tasks_without_individual_routes': sum(not row['model_ids'] for row in records),
                    'route_less_tasks_zero_panel_not_applicable': sum(not row['model_ids'] and row['panel_demand_status'] == 'explicit-zero' for row in records),
                    'route_less_tasks_positive_panel': sum(not row['model_ids'] and row['panel_demand_status'] == 'positive-upper' for row in records),
                    'route_less_tasks_unknown_panel': sum(not row['model_ids'] and row['panel_demand_status'] == 'unknown' for row in records),
                    'route_less_tasks_no_compatible_phase': sum(not row['model_ids'] and row['panel_demand_status'] == 'no-compatible-phase' for row in records),
                    'absent_tasks_with_missing_phase_models': sum(bool(row['missing_task_phase_models']) for row in records),
                    'complete_canonical_task_allocations': 0},
        'tasks_absent_from_composite_mapping': records,
    }


def render(data):
    summary = data['summary']
    rows = []
    for row in data['tasks_absent_from_composite_mapping']:
        cells = [row['title'], row['phase'], row['interaction_mode'], row['owner_status'], row['panel_demand_status'],
                 ', '.join(row['missing_task_phase_models']) or 'none',
                 str(len(row['model_ids'])), str(row['partial_unique_states_in_this_task_ledger']), row['remaining']]
        rows.append('<tr>' + ''.join('<td>' + html.escape(cell) + '</td>' for cell in cells) + '</tr>')
    return ('<section class="findings"><h2>Canonical task ownership gaps</h2><p>'
            f"Of {summary['canonical_tasks']} canonical tasks ({summary['numeric_owner_tasks']} numeric owners; {summary['unknown_usage_tasks']} explicitly unknown usage), {summary['named_in_composite_mapping']} are named in composite mappings "
            f"and {summary['absent_from_composite_mapping']} are absent. Among absent IDs, "
            f"{summary['absent_tasks_with_partial_alternative_routes']} have some separate alternative routes and "
            f"{summary['absent_tasks_without_individual_routes']} have none. Of those route-less IDs, "
            f"{summary['route_less_tasks_zero_panel_not_applicable']} have an explicit zero-panel model, "
            f"{summary['route_less_tasks_positive_panel']} have positive upper panel demand, "
            f"{summary['route_less_tasks_unknown_panel']} have unknown demand and "
            f"{summary['route_less_tasks_no_compatible_phase']} have no compatible owner phase. "
            f"{summary['absent_tasks_with_missing_phase_models']} absent IDs have at least one task phase without a supplemental model.</p>"
            '<p><strong>This is an ownership audit, not an additive demand total.</strong> An absent ID may still overlap the meaning of a composite action. '
            'Separate ledgers must not be summed. Partial state counts repeat across tasks and are not summed into interface coverage or complete importance. '
            'Physical and off-machine tasks can legitimately lack panel attention; a missing route is not evidence of a missing machine feature.</p>'
            '<div style="overflow-x:auto"><table><thead><tr><th>Task</th><th>Phase</th><th>Interaction</th><th>Owner status</th><th>Modeled panel demand</th><th>Task phases without model</th>'
            '<th>Partial models</th><th>States within this task ledger</th><th>Remaining limitation</th></tr></thead><tbody>'
            + ''.join(rows) + '</tbody></table></div><p><a href="panel-task-research/canonical-coverage.json" download>'
            'Inspect canonical ownership inventory and input hashes</a></p></section>')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    folder = Path(__file__).resolve().parent
    data = generate(folder)
    path = folder / 'canonical-coverage.json'
    document = folder.parent / 'panel-task-research.html'
    section = '<!-- canonical-coverage:start -->' + render(data) + '<!-- canonical-coverage:end -->'
    text = document.read_text()
    if args.verify_only:
        assert json.loads(path.read_text()) == data, 'Canonical coverage is stale'
        assert section in text, 'Canonical coverage presentation is stale'
    else:
        path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n')
        if '<!-- canonical-coverage:start -->' in text:
            text, count = re.subn(r'<!-- canonical-coverage:start -->.*?<!-- canonical-coverage:end -->',
                                  lambda match: section, text, flags=re.S)
            assert count == 1
        else:
            assert text.count('<main id="research-app">') == 1
            text = text.replace('<main id="research-app">', section + '<main id="research-app">')
        document.write_text(text)
    print(json.dumps({'type': 'result', **data['summary']}))


if __name__ == '__main__':
    main()
