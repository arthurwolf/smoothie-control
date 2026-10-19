"""Independent analytical alternatives, never additive route or composite demand."""
import argparse
import hashlib
import json
import math
from pathlib import Path

from phase_partition import effective_profile, monthly_phase_slices


TARGET_TASK_IDS = frozenset(('cancel', 'emergency', 'exclude-object', 'fdm-dynamics',
    'machine-limits', 'mdi', 'network-address', 'panel-input', 'pnp-vision',
    'production-reports', 'program-archive', 'resin-exposure-diagnosis',
    'rotary-register', 'sensors', 'software-update'))
_PHASES = frozenset(('setup', 'day-to-day', 'debugging', 'maintenance'))
_INPUTS = ('phase-gap-review.json', 'tasks.json', 'supplemental-model.json')


def _index(rows, key):
    if not isinstance(rows, list):
        raise ValueError(f'{key} inventory must be a list')
    result = {}
    for row in rows:
        identifier = row.get(key) if isinstance(row, dict) else None
        if not isinstance(identifier, str) or not identifier or identifier in result:
            raise ValueError(f'Invalid or duplicate {key}')
        result[identifier] = row
    return result


def _commissioning(profile, applicable):
    if 'setup' not in applicable:
        return {'status': 'not-applicable-by-canonical-phase', 'units': 'per commissioning episode'}
    result = {'status': 'unknown', 'units': 'per commissioning episode'}
    if 'commissioning_episode_count' not in profile:
        return result
    pair = profile['commissioning_episode_count']
    if (not isinstance(pair, (list, tuple)) or len(pair) != 2
            or any(isinstance(v, bool) or not isinstance(v, (int, float)) for v in pair)):
        raise ValueError('Commissioning count requires a finite nonboolean interval')
    try:
        valid = all(math.isfinite(v) for v in pair) and 0 <= pair[0] <= pair[1]
    except OverflowError:
        valid = False
    if not valid:
        raise ValueError('Invalid commissioning count interval')
    panel = []
    for index in (0, 1):
        factors = (pair[index], profile['minutes'][index], profile['panel_fraction'][index])
        if 0 in factors:
            panel.append(0.0)
            continue
        scaled = [math.frexp(value) for value in factors]
        try:
            value = math.ldexp(math.prod(v[0] for v in scaled), sum(v[1] for v in scaled))
        except OverflowError as error:
            raise ValueError('Commissioning panel minutes must remain finite') from error
        if not math.isfinite(value):
            raise ValueError('Commissioning panel minutes must remain finite')
        panel.append(value)
    result.update(status='explicit-existing-assumption',
                  commissioning_episode_count=list(pair), expected_panel_minutes=panel)
    return result


def _vectors(phases):
    vectors = [('vertex:' + selected, {phase: int(phase == selected) for phase in phases})
               for selected in phases]
    if len(phases) > 1:
        vectors.append(('equal-shares', {phase: 1 / len(phases) for phase in phases}))
    return vectors


def generate(folder):
    """Read three authored inputs and return a deterministic, nonadditive ledger.

    Vertices and the equal-share interior are alternative joint sensitivity
    vectors, not measured frequencies or a selected allocation. Setup never
    enters monthly arithmetic. Existing legacy route owners are not changed.
    """
    folder = Path(folder)
    raw = {name: (folder / name).read_bytes() for name in _INPUTS}
    inputs = {name: json.loads(value) for name, value in raw.items()}
    gaps = _index(inputs['phase-gap-review.json']['deferrals'], 'task_id')
    if set(gaps) != TARGET_TASK_IDS:
        raise ValueError('Phase-gap inventory must contain exactly the retained 15 task IDs')
    tasks = _index(inputs['tasks.json']['tasks'], 'id')
    owners = _index(inputs['supplemental-model.json']['canonical_task_models'], 'task_id')
    if not TARGET_TASK_IDS <= tasks.keys() or not TARGET_TASK_IDS <= owners.keys():
        raise ValueError('Missing canonical task or supplemental owner')
    output = []
    counts = dict(tasks=15, recurring_roots=0, joint_phase_scenarios=0,
                  commissioning_explicit_roots=0, commissioning_unknown_roots=0)
    for identifier in sorted(TARGET_TASK_IDS):
        applicable = tasks[identifier].get('phases')
        if (not isinstance(applicable, list) or not applicable
                or any(not isinstance(p, str) for p in applicable)
                or len(set(applicable)) != len(applicable) or not set(applicable) <= _PHASES):
            raise ValueError(f'Invalid applicability for {identifier}')
        owner = owners[identifier]
        if owner.get('phase') not in applicable:
            raise ValueError(f'Legacy owner phase outside applicability for {identifier}')
        monthly = sorted(set(applicable) - {'setup'})
        if not monthly:
            raise ValueError(f'No recurring applicable phases for {identifier}')
        # Validate ownership maps before sorting/indexing potentially malformed data.
        machines, profiles = owner.get('machine_ids'), owner.get('profiles')
        if not isinstance(machines, list) or not machines or not isinstance(profiles, dict) or not profiles:
            raise ValueError(f'Missing machine/profile inventory for {identifier}')
        effective_profile(owner, machines[0], next(iter(profiles)))
        roots = []
        for machine in sorted(machines):
            for profile_id in sorted(profiles):
                profile = effective_profile(owner, machine, profile_id)
                scenarios = []
                for scenario_id, shares in _vectors(monthly):
                    sliced = monthly_phase_slices(profile, shares, monthly)
                    scenarios.append({'id': scenario_id, 'phase_shares': shares,
                                      'phase_slices': sliced['phase_slices']})
                recurring = {key: sliced[key] for key in ('units', 'provenance', 'root_totals')}
                recurring.update(minutes=profile['minutes'], panel_fraction=profile['panel_fraction'],
                                 scenarios=scenarios)
                commissioning = _commissioning(profile, applicable)
                roots.append(dict(machine_id=machine, profile_id=profile_id,
                                  recurring=recurring, commissioning=commissioning))
                counts['recurring_roots'] += 1
                counts['joint_phase_scenarios'] += len(scenarios)
                if commissioning['status'] == 'unknown':
                    counts['commissioning_unknown_roots'] += 1
                if commissioning['status'] == 'explicit-existing-assumption':
                    counts['commissioning_explicit_roots'] += 1
        output.append(dict(task_id=identifier, legacy_owner_phase=owner['phase'],
                           applicable_phases=sorted(applicable), roots=roots))
    return dict(schema_version=1, provenance='analytical sensitivity, not measured',
                input_sha256={name: hashlib.sha256(raw[name]).hexdigest() for name in _INPUTS},
                scenarios_are_alternatives=True, chosen_default=None,
                add_to_composite_totals=False, summary=counts, tasks=output,
                limits=[
                    'Never sum alternative scenarios or add this ledger to composite totals.',
                    'No chosen default, route integration, new cadence or duration assumptions.',
                    'A zero phase share is a scenario assumption, never evidence of nonapplicability.',
                    'Missing commissioning counts stay unknown; monthly counts are never converted.',
                    'Phase slices share the existing per-occurrence minutes and panel fraction.',
                    'These alternatives do not close phase coverage gaps or establish complete scores.'])


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true')
    args = parser.parse_args(argv)
    folder = Path(__file__).resolve().parent
    output = folder / 'phase-sensitivity.json'
    try:
        ledger = generate(folder)
        if args.verify_only:
            if json.loads(output.read_text()) != ledger:
                raise ValueError('Phase sensitivity ledger is stale')
        else:
            output.write_text(json.dumps(ledger, indent=2, sort_keys=True, allow_nan=False) + '\n')
        print(json.dumps(dict(type='summary', mode='verified' if args.verify_only else 'generated',
                              output=str(output), **ledger['summary']), sort_keys=True))
        return 0
    except (ValueError, OSError, KeyError, TypeError) as error:
        print(json.dumps(dict(type='error', message=str(error)), sort_keys=True))
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
