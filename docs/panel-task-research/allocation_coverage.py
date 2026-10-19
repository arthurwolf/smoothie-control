#!/usr/bin/env python3
"""Audit individual-state allocation coverage without equating reachability to use."""
import argparse
from collections import Counter, defaultdict
import hashlib
import html
import json
import re
from pathlib import Path


def generate():
    folder = Path(__file__).resolve().parent
    names = ['catalog.json', 'route-inventory.json', 'screen-allocation-pilot.json', 'usage-model.json']
    catalog, routes, allocation, usage = [json.loads((folder / name).read_text()) for name in names]
    key = lambda row: (row['interface_id'], row['screen_id'])
    route_by_state = {key(row): row for row in routes['states']}
    covered = defaultdict(set)
    for item in allocation['models']:
        model = item['model']
        for configuration in item['configurations']:
            for state in configuration['state_sequence']:
                covered[(model['interface_id'], state)].add(model['id'])
    records = []
    for screen in catalog['screens']:
        identity = key(screen)
        route = route_by_state[identity]
        models = sorted(covered.get(identity, set()))
        is_reference = screen.get('entity_kind') == 'physical-reference'
        assert not (is_reference and models), 'Physical reference received screen allocation: ' + str(identity)
        records.append({
            'interface_id': identity[0], 'screen_id': identity[1],
            'machine_type': screen['machine_type'], 'type_id': screen['type_id'],
            'partial_workflow_models': models,
            'entity_kind': screen.get('entity_kind', 'screen-state'),
            'allocation_status': 'not applicable: physical reference' if is_reference else ('partial isolated route only' if models else 'no individual task allocation'),
            'recorded_path_status': route['route_status'],
            'remaining_requirements': [] if is_reference else [
                'Complete applicable canonical-task inventory for this state',
                'Resolve installed version, module and configuration applicability',
                'Establish task route ownership and shared-encounter accounting',
                'Allocate or explicitly retain unresolved task attention',
                'Verify rendered presentation through permitted browser access',
            ],
            'screen_score': None,
        })
    identities = {key(row) for row in records}
    assert len(identities) == len(records)
    assert set(covered) <= identities
    counts = Counter(row['allocation_status'] for row in records)
    interfaces = []
    for interface in catalog['interfaces']:
        members = [row for row in records if row['interface_id'] == interface['id']]
        interfaces.append({'interface_id': interface['id'], 'states': len(members),
                           'partially_allocated_states': sum(bool(row['partial_workflow_models']) for row in members),
                           'complete_scores': 0})
    assert sum(row['states'] for row in interfaces) == len(records)
    action_models = defaultdict(set)
    for item in allocation['models']:
        for result in item['results']:
            if result['states']:
                action_models[result['owner_action_instance_id']].add(item['model']['id'])
    actions = []
    logical_actions = defaultdict(set)
    for scenario in usage['scenarios']:
        for phase, timeline in scenario['timelines'].items():
            for action in timeline:
                models = sorted(action_models.get(action['action_instance_id'], set()))
                logical_key = (scenario['machine_id'], phase, action['task_id'])
                logical_actions[logical_key].update(models)
                actions.append({'scenario_id': scenario['id'], 'machine_id': scenario['machine_id'],
                                'phase': phase, 'task_id': action['task_id'],
                                'action_instance_id': action['action_instance_id'],
                                'task_label': action['task_label'], 'partial_workflow_models': models,
                                'coverage': 'some conditional interface routes only' if models else 'no individual screen allocation',
                                'complete_screen_allocation': False})
    assert len({action['action_instance_id'] for action in actions}) == len(actions)
    assert set(action_models) <= {action['action_instance_id'] for action in actions}
    phase_groups = []
    for machine, phase in sorted({key[:2] for key in logical_actions}):
        members = [models for key, models in logical_actions.items() if key[:2] == (machine, phase)]
        phase_groups.append({'machine_id': machine, 'phase': phase, 'logical_actions': len(members),
                             'actions_with_partial_routes': sum(bool(models) for models in members),
                             'actions_without_individual_allocation': sum(not models for models in members)})
    return {'method': 'Unique catalog identities, never summed configuration/profile rows. A partial route does not establish complete importance. Recorded graph paths are navigation evidence only.',
            'input_sha256': {name: hashlib.sha256((folder / name).read_bytes()).hexdigest() for name in names},
            'summary': {'states': len(records), 'physical_reference_records': sum(row['entity_kind'] == 'physical-reference' for row in records), 'operational_candidate_records': sum(row['entity_kind'] != 'physical-reference' for row in records), 'interfaces': len(interfaces), **counts, 'complete_scores': 0,
                        'scenario_action_instances': len(actions), 'logical_actions': len(logical_actions),
                        'logical_actions_with_partial_routes': sum(bool(models) for models in logical_actions.values())},
            'interfaces': interfaces, 'states': records, 'scenario_actions': actions, 'machine_phase_coverage': phase_groups}


def render(result):
    rows = []
    for group in result['machine_phase_coverage']:
        cells = [group['machine_id'], group['phase'], str(group['logical_actions']),
                 str(group['actions_with_partial_routes']), str(group['actions_without_individual_allocation'])]
        rows.append('<tr>' + ''.join('<td>' + html.escape(cell) + '</td>' for cell in cells) + '</tr>')
    return '<!-- action-coverage:start --><section class="findings"><h2>Where task-to-screen allocation is still missing</h2><p>A task counted below has at least one conditional route on some documented interface. That does not cover every interface, user profile or step of the task. Tasks without an allocation are unknown, not unused. The three workload profiles repeat the same logical action inventory and are not counted three times here.</p><details><summary>Coverage by machine family and usage phase</summary><div style="overflow-x:auto"><table><thead><tr><th>Machine family</th><th>Phase</th><th>Logical actions</th><th>Some partial routes</th><th>No individual allocation</th></tr></thead><tbody>' + ''.join(rows) + '</tbody></table></div></details><p><a href="panel-task-research/allocation-coverage.json" download>Inspect per-action, per-interface and per-state gaps</a></p></section><!-- action-coverage:end -->'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args()
    output = Path(__file__).resolve().parent / 'allocation-coverage.json'
    result = generate()
    document = output.parent.parent / 'panel-task-research.html'
    text = document.read_text()
    rendered = render(result)
    if args.verify_only:
        assert json.loads(output.read_text()) == result, 'Allocation coverage is stale'
        assert rendered in text, 'Task coverage presentation is stale'
    else:
        output.write_text(json.dumps(result, indent=2, ensure_ascii=False) + '\n')
        if '<!-- action-coverage:start -->' in text:
            text, count = re.subn(r'<!-- action-coverage:start -->.*?<!-- action-coverage:end -->', lambda match: rendered, text, flags=re.S)
            assert count == 1
        else:
            assert text.count('<main id="research-app">') == 1
            text = text.replace('<main id="research-app">', rendered + '<main id="research-app">')
        document.write_text(text)
    print(json.dumps({'type': 'result', 'status': 'pass', **result['summary']}))


if __name__ == '__main__':
    main()
