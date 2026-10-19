"""Resolve supplemental assumptions without adding them to composite timelines."""
import math
from phase_partition import effective_profile


def resolve_scenarios(model, usage, supplemental, mapping):
    assert model['owner_ledger'] == 'canonical-exclusive'
    task_id = model['usage_task_id']
    represented = {task for row in mapping['timeline_tasks'] for task in row['canonical_task_ids']}
    assert task_id not in represented, 'Canonical task is already represented in composite mappings'
    matches = [row for row in supplemental['canonical_task_models'] if row['task_id'] == task_id]
    assert len(matches) == 1, 'Require exactly one supplemental owner'
    task = matches[0]
    assert model['phase'] == task['phase'], 'Canonical owner phase mismatch'
    assert model['machine_id'] in task['machine_ids'], 'Canonical owner machine mismatch'
    results = []
    for original in usage['scenarios']:
        if original['machine_id'] != model['machine_id']:
            continue
        assert original['user_profile_id'] in task['profiles'], 'Unknown canonical workload profile'
        profile_id = original['user_profile_id']
        profile = effective_profile(task, model['machine_id'], profile_id)
        for field in ['frequency', 'minutes', 'panel_fraction']:
            pair = profile[field]
            assert len(pair) == 2 and all(math.isfinite(value) for value in pair)
            assert 0 <= pair[0] <= pair[1]
        assert profile['panel_fraction'][1] <= 1
        scenario_id = 'canonical-exclusive:' + original['id']
        action_id = ':'.join([scenario_id, task['phase'], task_id])
        action = {
            'task_id': task_id, 'task_label': task_id,
            'action_instance_id': action_id,
            'occurrences_per_30_days': list(profile['frequency']),
            'active_minutes_per_occurrence': list(profile['minutes']),
            'panel_fraction_range': list(profile['panel_fraction']),
            'owner_ledger': 'canonical-exclusive',
            'aggregation_rule': 'Never add to composite timeline budgets',
            'assumption_status': task['basis'],
        }
        if task['phase'] == 'setup':
            assert 'commissioning_episode_count' in profile, 'Setup owner lacks commissioning count; monthly cadence cannot become an episode count'
            pair = profile['commissioning_episode_count']
            assert len(pair) == 2 and all(math.isfinite(value) for value in pair)
            assert 0 <= pair[0] <= pair[1]
            action['occurrences_per_commissioning_episode'] = list(pair)
        results.append({**original, 'id': scenario_id,
                        'owner_ledger': 'canonical-exclusive',
                        'timelines': {task['phase']: [action]}})
    assert results, 'No applicable canonical workload profiles'
    assert len({row['user_profile_id'] for row in results}) == len(results)
    return results
