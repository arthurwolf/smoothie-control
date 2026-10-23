"""Validate a conditional research illustration, never promote canonical scores."""
import hashlib
import json
import math
from pathlib import Path

LEVELS = ('low', 'reference', 'high')
SWEEPS = ('joint_workload_and_child_levels', 'fixed_reference_host_child_levels')
PROFILES = ('occasional', 'prototype', 'repeat-production')


def number(value):
    if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value) or value < 0:
        raise ValueError('Expected finite nonnegative numeric value')
    return value


def same(actual, expected, label):
    if abs(number(actual) - number(expected)) > 1e-9:
        raise ValueError('Arithmetic/input mismatch: ' + label)


def validate(data, root):
    """Return checked case counts; malformed or stale inputs raise ValueError."""
    try:
        return _validate(data, Path(root).resolve())
    except (KeyError, TypeError, IndexError, OSError, AttributeError) as error:
        raise ValueError('Missing or malformed scenario input: ' + str(error)) from error


def _validate(data, root):
    if data['schema'] != 'fluiddial-tools-analytical-scenario.v1':
        raise ValueError('Unknown schema')
    model = data['analyst_sensitivity_model']
    if data['complete_screen_score'] is not None or model['canonical_score'] is not None:
        raise ValueError('Supplemental scenario cannot supply complete scores')
    if model['levels'] != list(LEVELS) or model['horizon_days'] != 30:
        raise ValueError('Wrong levels or horizon')
    owner = data['semantic_owner']
    if owner['selected_host_usage_action_id'] != 'cnc-router.process' or owner['host_phase'] != 'day-to-day':
        raise ValueError('Wrong conditional host')
    if not data['integration_boundary']['unresolved_reconciliation']:
        raise ValueError('Canonical reconciliation must remain unresolved')
    canonical_files = {
        'docs/panel-task-research/tasks.json',
        'docs/panel-task-research/usage-model.json',
        'docs/panel-task-research/hypothetical-state-assumptions.json',
        'docs/panel-task-research/hypothetical-configurations.json',
        'docs/research/panel-research/data/cnc-fluidnc-or-grbl-pendant.json',
    }
    if set(data['integration_boundary']['canonical_files_unchanged']) != canonical_files:
        raise ValueError('Missing canonical preservation boundary')
    hashes = data['input_sha256']
    if set(hashes) != {'usage-model.json', 'tasks.json', 'frozen_packet'}:
        raise ValueError('Missing input fingerprints')
    checked = 0
    for name in ('usage-model.json', 'tasks.json'):
        actual = hashlib.sha256((root / 'docs/panel-task-research' / name).read_bytes()).hexdigest()
        if actual != hashes[name]:
            raise ValueError('Stale input fingerprint: ' + name)
        checked += 1
    if hashes['frozen_packet'] != data['frozen_packet_sha256'] or len(hashes['frozen_packet']) != 64:
        raise ValueError('Frozen packet fingerprint mismatch')
    locators = data['source_supported']['locators']
    if len(locators) != 4 or len({x['path'] for x in locators}) != 4:
        raise ValueError('Expected four distinct source locators')
    for locator in locators:
        path = (root / locator['path']).resolve()
        if not path.is_relative_to(root) or hashlib.sha256(path.read_bytes()).hexdigest() != locator['sha256']:
            raise ValueError('Stale source fingerprint')
        checked += 1
    usage = json.loads((root / 'docs/panel-task-research/usage-model.json').read_text())
    params = model['analyst_parameters']
    parameter_names = (
        'tools_entry_probability_per_eligible_host_episode',
        'tools_attention_minutes_per_entry',
        'main_entry_attention_minutes_per_entry',
        'T_attempt_probability_given_tools_entry',
    )
    parameters = []
    for name in parameter_names:
        values = params[name + '_low_reference_high']
        if len(values) != 3 or [number(x) for x in values] != sorted(values):
            raise ValueError('Parameter levels must be ordered triples')
        if 'probability' in name and max(values) > 1:
            raise ValueError('Probability exceeds one')
        parameters.append(values)
    profiles = model['profile_results']
    if len(profiles) != 3 or {p['profile_id'] for p in profiles} != set(PROFILES):
        raise ValueError('Expected three distinct profiles')
    cases = 0
    for profile in profiles:
        scenario_id = 'cnc-router--' + profile['profile_id']
        action_id = scenario_id + '/day-to-day/4/cnc-router.process'
        if profile['scenario_id'] != scenario_id or profile['host_action_instance_id'] != action_id:
            raise ValueError('Wrong host action instance')
        scenarios = [s for s in usage['scenarios'] if s['id'] == scenario_id]
        if len(scenarios) != 1:
            raise ValueError('Host scenario must be unique')
        hosts = [a for a in scenarios[0]['timelines']['day-to-day'] if a['action_instance_id'] == action_id]
        if len(hosts) != 1:
            raise ValueError('Host action must be unique')
        host = hosts[0]
        intervals = profile['host_input_intervals']
        interval_names = ('episodes_per_30_days', 'active_minutes_per_episode', 'panel_fraction')
        source_names = ('occurrences_per_30_days', 'active_minutes_per_occurrence', 'panel_fraction_range')
        if set(intervals) != set(interval_names):
            raise ValueError('Wrong host interval fields')
        for name, source in zip(interval_names, source_names):
            if len(intervals[name]) != 2:
                raise ValueError('Expected interval pair')
            for actual, expected in zip(intervals[name], host[source]):
                same(actual, expected, name)
            if intervals[name][0] > intervals[name][1]:
                raise ValueError('Reversed interval')
        for sweep in SWEEPS:
            rows = profile[sweep]
            if set(rows) != set(LEVELS):
                raise ValueError('Expected exactly three levels per sweep')
            for index, level in enumerate(LEVELS):
                row = rows[level]
                for key, value in row.items():
                    if key != 'named_local_budget_pass':
                        number(value)
                host_index = index if sweep == SWEEPS[0] else 1
                f, duration, fraction = [values[0] if host_index == 0 else values[1] if host_index == 2 else sum(values) / 2 for values in (intervals[n] for n in interval_names)]
                p, t, m, q = [v[index] for v in parameters]
                visits, attempts = f * p, f * p * q
                active, envelope = f * duration, f * duration * fraction
                tools, main = visits * t, visits * m
                debit = tools + main
                expected = dict(zip(parameter_names, (p, t, m, q)))
                expected.update(host_episodes_per_30_days=f, host_active_minutes_per_episode=duration,
                    host_panel_fraction=fraction, host_active_minutes_per_30_days=active,
                    host_panel_envelope_minutes_per_30_days=envelope, expected_tools_entries_per_30_days=visits,
                    expected_T_attempts_per_30_days=attempts, expected_tools_attention_minutes_per_30_days=tools,
                    expected_main_entry_attention_minutes_per_30_days=main,
                    total_conditional_attention_debit_minutes_per_30_days=debit,
                    residual_after_named_conditional_debit_minutes_per_30_days=envelope-debit,
                    expected_conditional_debit_minutes_per_host_episode=p*(t+m),
                    host_panel_envelope_minutes_per_episode=duration*fraction)
                if set(row) != set(expected) | {'named_local_budget_pass'}:
                    raise ValueError('Unexpected or missing result field')
                for name, value in expected.items():
                    same(row[name], value, name)
                if not attempts <= visits <= f or fraction > 1 or debit > envelope + 1e-9 or t+m > duration*fraction + 1e-9:
                    raise ValueError('Conditional count or attention budget exceeded')
                if row['named_local_budget_pass'] is not True:
                    raise ValueError('Expected explicit local gate result')
                cases += 1
        minimum = intervals['active_minutes_per_episode'][0] * intervals['panel_fraction'][0]
        realized = parameters[1][2] + parameters[2][2]
        maximum = parameters[0][2] * realized
        if maximum > minimum + 1e-9 or realized > minimum + 1e-9:
            raise ValueError('Cross-endpoint attention budget exceeded')
        gate = profile['conservative_named_budget_gate_per_episode']
        for key, value in {'minimum_host_panel_envelope_minutes': minimum,
            'maximum_conditional_child_debit_minutes': maximum,
            'residual_after_named_child_at_minimum_minutes': minimum-maximum,
            'maximum_realized_entry_debit_minutes': realized}.items():
            same(gate[key], value, key)
        if gate['other_reservations_reconciled'] is not False or gate['passes_named_local_gate'] is not True or gate['passes_realized_entry_gate'] is not True:
            raise ValueError('Canonical reconciliation remains held; both local gates must pass')
    return {'cases': cases, 'profiles': 3, 'sweeps': 2, 'fingerprints': checked,
            'canonical_integration': 'held', 'complete_screen_score': None}
