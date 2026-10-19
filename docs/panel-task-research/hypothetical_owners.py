"""Compile an exclusive canonical hypothetical ledger; never read composite totals."""
import json
import math
from collections import Counter
from pathlib import Path
from phase_partition import effective_profile, monthly_phase_slices
from task_evidence import validate_task_evidence

PHASES = ('setup', 'day-to-day', 'debugging', 'maintenance')


def _finite_number(value):
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        return False
    try:
        return math.isfinite(value)
    except OverflowError:
        return False


def _triple(pair):
    if (not isinstance(pair, (list, tuple)) or len(pair) != 2
            or not all(_finite_number(value) for value in pair)
            or not 0 <= pair[0] <= pair[1]):
        raise ValueError('Expected ordered nonnegative interval')
    return [pair[0], pair[0] / 2 + pair[1] / 2, pair[1]]


def resolve_hypothetical_owners(folder: Path) -> dict:
    """Resolve every task/machine/profile/phase, with setup outside monthly totals."""
    folder = Path(folder)
    load = lambda name: json.loads((folder / name).read_text())
    tasks = load('tasks.json')['tasks']
    source = load('supplemental-model.json')
    registry = load('hypothetical-owner-decisions.json')
    policy = load('hypothetical-phase-policy.json')
    source_ids = [row['task_id'] for row in source['canonical_task_models']]
    if len(source_ids) != len(set(source_ids)):
        raise ValueError('Duplicate supplemental source task ID')
    models = {row['task_id']: row for row in source['canonical_task_models']}
    owners = {row['task_id']: row for row in registry['tasks']}
    evidence = validate_task_evidence(tasks, source['canonical_task_models'])
    unknown_ids = set(evidence['unknown_usage_task_ids'])
    modeled_ids = {task['id'] for task in tasks} - unknown_ids
    if set(owners) != modeled_ids:
        raise ValueError('Modeled tasks and owner decisions must match exactly; unknown tasks have no numerical owner')
    if len(owners) != len(registry['tasks']):
        raise ValueError('Duplicate owner decision')
    for owner in owners.values():
        scale = owner.get('duration_scale')
        if not _finite_number(scale) or scale <= 0:
            raise ValueError('duration_scale must be finite, nonboolean and positive')
    episodes, decisions, authored = [], [], set()
    for task in tasks:
        task_id = task['id']
        if task_id in unknown_ids:
            # Phase slots are coverage questions, not asserted membership or nonuse.
            for machine in source['normalized_machine_ids']:
                for profile in source['profile_definitions']:
                    for phase in PHASES:
                        decisions.append(dict(task_id=task_id, machine_id=machine,
                            profile_id=profile, phase=phase, owner_id='canonical:' + task_id,
                            disposition='held-unknown',
                            semantic_boundary=task.get('description', 'Documentary task; usage unmodelled'),
                            excluded_task_ids=[], basis='documentary task; empirical usage unknown',
                            rationale='Usage frequency and duration are unknown; no numeric episode or nonuse claim. '
                                      + ('Workflow phase is unknown.' if task.get('phase_status') == 'unknown' else 'Declared phases do not establish usage.')))
            continue
        model, owner = models[task_id], owners[task_id]
        recurring = [phase for phase in task['phases'] if phase != 'setup']
        if any(phase not in PHASES for phase in task['phases']):
            raise ValueError('Unknown canonical phase')
        shares = {phase: 1 / len(recurring) for phase in recurring}
        vertices = [{phase: int(phase == selected) for phase in recurring} for selected in recurring]
        for machine in source['normalized_machine_ids']:
            for profile in source['profile_definitions']:
                applicable = machine in model['machine_ids']
                effective = effective_profile(model, machine, profile) if applicable else None
                slices = monthly_phase_slices(effective, shares, recurring) if applicable and recurring else None
                for phase in PHASES:
                    context = dict(task_id=task_id, machine_id=machine, profile_id=profile, phase=phase)
                    decision = {**context, 'owner_id': 'canonical:' + task_id,
                                'semantic_boundary': owner['semantic_boundary'],
                                'excluded_task_ids': owner['excluded_task_ids'],
                                'basis': 'authored hypothetical assumption; empirical values unknown'}
                    # A withheld source-specific template supplies no applicability verdict.
                    if owner.get('intentionally_unmodeled'):
                        decision.update(disposition='held-unknown', rationale=owner['rationale'])
                        decisions.append(decision)
                        continue
                    if not applicable or phase not in task['phases']:
                        decision.update(disposition='inapplicable', rationale='Machine applicability or canonical phase membership excludes this context.')
                        decisions.append(decision)
                        continue
                    root_id = ':'.join((task_id, machine, profile))
                    minutes = [value * owner['duration_scale'] for value in _triple(effective['minutes'])]
                    fraction = _triple(effective['panel_fraction'])
                    if task['interaction_mode'] in ('physical', 'off-machine'):
                        fraction = [0, 0, 0]
                    if phase == 'setup':
                        count = effective.get('commissioning_episode_count')
                        if count is None:
                            count = owner['commissioning_count']
                            authored.add(root_id)
                        frequency = _triple(count)
                        unit, length = 'commissioning_episode', 1
                    else:
                        frequency = _triple(slices['phase_slices'][phase]['frequency'])
                        unit, length = 'day', 30
                    if task_id == 'emergency':
                        frequency = fraction = [0, 0, 0]
                    rationale = owner['rationale'] + ' Effective source machine overrides retained; interval midpoint is a selected reference, not an observation.'
                    row = {**context, 'owner_id': 'canonical:' + task_id,
                           'horizon_unit': unit, 'horizon_length': length,
                           'frequency': frequency, 'active_minutes': minutes,
                           'panel_fraction': fraction, 'basis': decision['basis'],
                           'rationale': rationale, 'semantic_boundary': owner['semantic_boundary']}
                    if phase != 'setup':
                        row.update(recurring_root_id=root_id, root_frequency=([0, 0, 0] if task_id == 'emergency' else _triple(effective['frequency'])),
                                   phase_share=shares[phase], phase_simplex_vertices=vertices)
                    decision.update(disposition=('explicit-nonuse' if task_id == 'emergency' else 'modeled'), rationale=rationale)
                    episodes.append(row)
                    decisions.append(decision)
    return {'episodes': episodes, 'decisions': decisions, 'phase_policy': policy,
            'summary': {'canonical_task_count': len(tasks), 'machine_count': len(source['normalized_machine_ids']),
                        'profile_count': len(source['profile_definitions']), 'episode_count': len(episodes),
                        'decision_count': len(decisions), 'authored_commissioning_root_count': len(authored),
                        'dispositions': dict(Counter(d['disposition'] for d in decisions)),
                        'empirical_frequency': None, 'empirical_duration': None,
                        'composite_totals_imported': False}}
