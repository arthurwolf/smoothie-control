"""Pure additive analytical WAZER world; canonical documentary holds are untouched.

The strong recovery/reselection assumption is opt-in and is not a documented
universal route. Original inventory validation runs before the copied binding is
added; only the returned contexts are relabelled for separate normalization.
"""
from copy import deepcopy
import hashlib
import json
import math
from pathlib import Path

from hypothetical_model import (CASES, PHASES, INPUT_FILES, _frequency, _steady_context,
    _project, _normalize, resolve_hypothetical_states, resolve_hypothetical_owners,
    compile_waterjet_source)
from hypothetical_panel_attention import compile_conditional_context, conditional_timelines, load_attention_spec

BASE_CONFIG = 'waterjet-wazer-v7:v7-conditional-attention'
BASE_WORLD = 'wazer_v7_conditional_attention_v1'
NEW_CONFIG = 'waterjet-wazer-v7:v7-reselection-clearance-v1'
NEW_WORLD = 'wazer_v7_reselection_clearance_v1'
INTERFACE = 'waterjet-wazer-v7'
KEY = INTERFACE + '/lift-nozzle'
STATE = INTERFACE + ':lift-nozzle'
PROFILES = ('occasional', 'prototype', 'repeat-production')


def _number(value):
    if isinstance(value, bool) or not isinstance(value, (int, float)) or not math.isfinite(value) or value < 0:
        raise ValueError('Expected finite nonnegative number')
    return value


def _same(actual, expected, label):
    if not math.isclose(_number(actual), _number(expected), rel_tol=0, abs_tol=1e-9):
        raise ValueError('Mismatch: ' + label)


def _load(path):
    return json.loads(path.read_text())


def _audit_key(row):
    return row['profile_id'], row['phase'], row['case_id']


def _baseline(folder):
    return _load(folder / 'hypothetical-results.json')


def validate_proposal(folder, proposal):
    """Validate finite selected-world ownership and all inherited scalar pairs."""
    try:
        return _validate_proposal(Path(folder).resolve(), proposal)
    except (KeyError, TypeError, IndexError, OSError, StopIteration) as error:
        raise ValueError('Missing or malformed WAZER alternative: ' + str(error)) from error


def _validate_proposal(folder, proposal):
    root = folder.parents[1]
    for key in ('empirical_profile_prevalence', 'complete_source_importance', 'empirical_importance'):
        if proposal[key] is not None:
            raise ValueError('No empirical or complete source claim permitted')
    if proposal['basis'] != 'analyst_assumption' or proposal['measured_behavior'] is not False:
        raise ValueError('Analytical world must remain hypothetical')
    for entry in proposal['original_inputs'].values():
        if isinstance(entry, dict) and 'sha256' in entry:
            path = (root / entry['path']).resolve()
            if not path.is_relative_to(root) or hashlib.sha256(path.read_bytes()).hexdigest() != entry['sha256']:
                raise ValueError('Original input fingerprint mismatch')
    world = proposal['alternative_world']
    expected = {'configuration_id': NEW_CONFIG, 'conditional_world_id': NEW_WORLD,
                'inherits_configuration_id': BASE_CONFIG, 'interface_id': INTERFACE,
                'machine_id': 'waterjet', 'source_model_id': 'wazer_v7_ownership_v1',
                'workload_kind': 'source_replacement', 'selection': 'opt_in',
                'inherited_wazer_binding_count': 17, 'additional_wazer_binding_count': 1,
                'expected_wazer_binding_count': 18}
    for name, value in expected.items():
        if world[name] != value:
            raise ValueError('Alternative identity/inventory mismatch: ' + name)
    _same(world['selected_sensitivity_q'], 1, 'selected q')
    for name, value in proposal['historical_preservation'].items():
        if name.startswith('preserve_') and value is not True:
            raise ValueError('Historical preservation must be explicit')
    debug = proposal['participation']['debugging']
    _same(debug['selected_q'], 1, 'required debugging q')
    binding = debug['new_binding']
    expected_binding = dict(conditional_world_id=NEW_WORLD, owner_id='canonical:home',
        part_id='baseline', phases=['debugging'], components=[dict(
            component_id='reselection_clearance_confirmation', ui_share=.2,
            participation='required', members=[dict(state_id=STATE, role='glance')])])
    if binding != expected_binding:
        raise ValueError('Only the selected required home baseline clearance binding is allowed')
    _number(binding['components'][0]['ui_share'])
    if debug['additional_canonical_roots'] or debug['additional_local_roots']:
        raise ValueError('No new independent events allowed')
    for name in ('source_owner_count_changes', 'other_owner_bindings_changed', 'other_screen_bindings_changed', 'source_equivalence_proven'):
        if debug[name] is not False:
            raise ValueError('Original ownership and source limits must remain unchanged')
    for phase in ('setup', 'maintenance'):
        row = proposal['participation'][phase]
        if row['decision'] != 'inherit_explicit_zero' or row['new_binding'] is not None or row['state_id'] != STATE:
            raise ValueError('Explicit nonparticipation must be inherited')
    day = proposal['participation']['day-to-day']
    if day['decision'] != 'inherit_existing_positive_binding' or day['owner_id'] != 'canonical:home' or day['part_id'] != 'baseline' or day['participation'] != 'required':
        raise ValueError('Day-to-day binding must remain inherited')
    _same(day['ui_share'], .2, 'inherited clearance share')
    steady = proposal['participation']['steady-state']
    if steady['includes'] != ['day-to-day', 'debugging', 'maintenance'] or steady['excludes'] != ['setup'] or steady['direct_owner_binding'] is not None or steady['combine_raw_demand_before_normalized_scoring'] is not True:
        raise ValueError('Steady state must combine only recurring raw demand')
    baseline = _baseline(folder)
    audits = [a for a in baseline['accounting_audit'] if a['configuration_id'] == BASE_CONFIG]
    debug_audits = [a for a in audits if a['phase'] == 'debugging']
    owner_sets = [{r['owner_id'] for r in a['owner_receipts']} for a in debug_audits]
    if len(debug_audits) != 45 or any(len(s) != 20 or s != owner_sets[0] for s in owner_sets):
        raise ValueError('Original finite debugging owner inventory changed')
    closure = proposal['debugging_owner_exhaustiveness']
    dispositions = closure['owner_dispositions']
    if len(dispositions) != 20 or {r['owner_id'] for r in dispositions} != owner_sets[0]:
        raise ValueError('Owner closure requires exactly the twenty current owners')
    included = [r for r in dispositions if r['lift_participation'] == 'included']
    excluded = [r for r in dispositions if r['lift_participation'] == 'excluded']
    if len(included) != 1 or included[0]['owner_id'] != 'canonical:home' or included[0]['part_id'] != 'baseline' or len(excluded) != 19:
        raise ValueError('Exactly home baseline participates; nineteen owners excluded')
    if (closure['closed_owner_count'], closure['selected_owner_count'], closure['excluded_owner_count']) != (20, 1, 19) or closure['exhaustive_for_selected_screen'] is not True or closure['exhaustive_for_real_device'] is not False or closure['unlisted_owner_policy'] != 'reject_alternative_world':
        raise ValueError('Owner closure must remain finite analytical scope')
    sensitivity = proposal['numerical_sensitivity']
    _same(sensitivity['selected_world_value'], 1, 'world q')
    _same(sensitivity['ui_share'], .2, 'world share')
    _same(sensitivity['episode_multiplicity'], 1, 'one prompt per home episode')
    if sensitivity['owner_id'] != 'canonical:home' or sensitivity['part_id'] != 'baseline':
        raise ValueError('Wrong sensitivity owner')
    values = sensitivity['case_values']
    if set(values) != set(PROFILES):
        raise ValueError('Expected exactly three profiles')
    cases = {a['case_id'] for a in debug_audits}
    for profile in PROFILES:
        if set(values[profile]) != cases or len(cases) != 15:
            raise ValueError('Expected fifteen named cases per profile')
    for audit in debug_audits:
        home = next(r for r in audit['owner_receipts'] if r['owner_id'] == 'canonical:home')
        part = next(p for p in home['parts'] if p['part_id'] == 'baseline')
        pair = values[audit['profile_id']][audit['case_id']]
        if len(pair) != 2:
            raise ValueError('Expected event/UI pair')
        _same(pair[0], part['event_count'], 'inherited home events')
        _same(pair[1], part['ui_budget_minutes'], 'inherited home UI')
    proposed_rows = proposal['proposed_v2_result_rows']
    if len(proposed_rows) != 6 or {(r['profile_id'], r['phase']) for r in proposed_rows} != {(p, phase) for p in PROFILES for phase in ('debugging', 'steady-state')}:
        raise ValueError('Expected six distinct target reference rows')
    for row in proposed_rows:
        profile = row['profile_id']
        n, ui = values[profile]['reference']
        if row['phase'] == 'steady-state':
            scopes = [s for s in baseline['scopes'] if s['scope']['configuration_id'] == BASE_CONFIG and s['scope']['user_profile_id'] == profile and s['scope']['phase'] in ('day-to-day', 'maintenance')]
            original = [next(c for c in s['case_results'] if c['case_id'] == 'reference')['demand'].get(KEY, {}) for s in scopes]
            n += math.fsum(r.get('state_use_episodes', 0) for r in original)
            ui = ui * .2 + math.fsum(r.get('attention_minutes', 0) for r in original)
        else:
            ui *= .2
        _same(row['expected_reference_episodes'], n, 'proposed target episodes')
        _same(row['expected_reference_attention_minutes'], ui, 'proposed target UI')
        if row['score'] is not None:
            raise ValueError('Proposal cannot precompute normalized score')
    return dict(closed_owners=20, excluded_owners=19, scalar_pairs=45)


def _fingerprints(folder, proposal):
    root = folder.parents[1]
    paths = {folder / name for name in INPUT_FILES}
    paths.update(folder / name for name in ('hypothetical-results.json', 'nozzle-route-sensitivity.json'))
    paths.update(root / value['path'] for value in proposal['original_inputs'].values() if isinstance(value, dict) and 'sha256' in value)
    paths.add(root / proposal['original_inputs']['source_graph'])
    return {str(path.relative_to(root)): hashlib.sha256(path.read_bytes()).hexdigest() for path in sorted(paths)}


def _check_budgets(original, alternative):
    before = {r['owner_id']: r for r in original['owner_receipts']}
    after = {r['owner_id']: r for r in alternative['owner_receipts']}
    if set(before) != set(after):
        raise ValueError('Alternative changed owner inventory')
    for owner, old in before.items():
        new = after[owner]
        for field in ('event_count', 'active_budget_minutes', 'ui_budget_minutes', 'other_active_minutes'):
            _same(new[field], old[field], 'owner ' + field)
        old_parts = {p['part_id']: p for p in old['parts']}
        new_parts = {p['part_id']: p for p in new['parts']}
        if set(old_parts) != set(new_parts):
            raise ValueError('Alternative changed owner part inventory')
        for part, old_part in old_parts.items():
            new_part = new_parts[part]
            for field in ('event_count', 'active_budget_minutes', 'ui_budget_minutes'):
                _same(new_part[field], old_part[field], 'part ' + field)
        changed = alternative['phase'] == 'debugging' and owner == 'canonical:home'
        delta = .2 * old_parts['baseline']['ui_budget_minutes'] if changed else 0
        _same(new['allocated_attention_minutes'], old['allocated_attention_minutes'] + delta, 'allocated home partition')
        _same(new['unresolved_attention_minutes'], old['unresolved_attention_minutes'] - delta, 'retained unresolved UI')
        _same(new['allocated_attention_minutes'] + new['unresolved_attention_minutes'], new['ui_budget_minutes'], 'owner conservation')
    for field in ('ui_budget_minutes', 'other_unclassified_active_minutes'):
        _same(alternative[field], original[field], 'phase budget ' + field)


def generate_alternative(folder, proposal):
    """Return (results_sidecar, configurations_sidecar); never write inputs."""
    folder = Path(folder).resolve()
    proposal_validation = validate_proposal(folder, proposal)
    fingerprints = _fingerprints(folder, proposal)
    baseline = _baseline(folder)
    states = resolve_hypothetical_states(folder)
    owners = resolve_hypothetical_owners(folder)
    source = compile_waterjet_source(owners, _load(folder / 'hypothetical-waterjet.json'), CASES, _frequency)
    # Validate the unchanged authored registry first. This deliberately avoids
    # admitting a new world through the canonical inventory gate.
    spec = deepcopy(load_attention_spec(folder))
    config = deepcopy(next(c for c in states['configurations'] if c['configuration_id'] == BASE_CONFIG))
    records = sorted((r for r in states['records'] if r['interface_id'] == INTERFACE), key=lambda r: r['screen_id'])
    if len(records) != 17 or len(config['eligible_state_ids']) != 17:
        raise ValueError('Expected all seventeen retained WAZER states')
    if len([b for b in spec['bindings'] if b['conditional_world_id'] == BASE_WORLD]) != 17:
        raise ValueError('Inherited binding inventory changed')
    added = deepcopy(proposal['participation']['debugging']['new_binding'])
    added['conditional_world_id'] = BASE_WORLD
    spec['bindings'].append(added)
    new_config = deepcopy(config)
    new_config.update(configuration_id=NEW_CONFIG, conditional_world_id=NEW_WORLD,
        label=proposal['alternative_world']['label'], assumptions=deepcopy(proposal['alternative_world']['assumptions']),
        world_conditions=deepcopy(proposal['alternative_world']['world_conditions']),
        inherits_configuration_id=BASE_CONFIG, selection='opt_in', analytical_recovery_route=True)
    original_audits = {_audit_key(a): a for a in baseline['accounting_audit'] if a['configuration_id'] == BASE_CONFIG}
    projected, audits, timelines = [], [], []
    for profile in PROFILES:
        recurring, profile_audits = [], []
        for phase in PHASES:
            context, accounting = compile_conditional_context(config, profile, phase, records, owners, source, None, spec, CASES)
            for audit in accounting:
                _check_budgets(original_audits[_audit_key(audit)], audit)
                audit.update(configuration_id=NEW_CONFIG, conditional_world_id=NEW_WORLD,
                    assumption_basis='analyst_assumption; not documented universal recovery')
            # Relabel before projection so every comparator, scope and normalized
            # denominator belongs exclusively to this additive world.
            context['configuration'] = new_config
            projected.extend(_project(context))
            profile_audits.extend(accounting)
            if phase != 'setup':
                recurring.append(context)
        projected.extend(_project(_steady_context(recurring)))
        # The inherited timeline adapter recognizes the original internal world.
        # Give it copied receipts under that identity, then relabel its output.
        timeline_audits = deepcopy(profile_audits)
        for audit in timeline_audits:
            audit.update(configuration_id=BASE_CONFIG, conditional_world_id=BASE_WORLD)
        for timeline in conditional_timelines(config, profile, timeline_audits, source, None):
            timeline.update(configuration_id=NEW_CONFIG, conditional_world_id=NEW_WORLD,
                assumption_basis='analyst_assumption; hypothetical recovery through cut-file reselection')
            if timeline['phase'] == 'debugging':
                for action in timeline['actions']:
                    if action['owner_id'] == 'canonical:home':
                        action['conditional_boundary_override'] = (
                            'Analyst assumption in this separate world: each inherited home episode '
                            'includes cut-file reselection and one clearance prompt; .2 of baseline '
                            'home UI is partitioned to that prompt. No source recovery equivalence claimed.')
            timelines.append(timeline)
        audits.extend(profile_audits)
    scopes = _normalize(projected)
    if len(scopes) != 15 or any(len(s['results']) != 17 for s in scopes):
        raise ValueError('Incomplete alternative comparator')
    original_scopes = {(s['scope']['user_profile_id'], s['scope']['phase']): s for s in baseline['scopes'] if s['scope']['configuration_id'] == BASE_CONFIG}
    for scope in scopes:
        profile, phase = scope['scope']['user_profile_id'], scope['scope']['phase']
        original = original_scopes[(profile, phase)]
        old_cases = {c['case_id']: c['demand'] for c in original['case_results']}
        for case in scope['case_results']:
            old_demand = old_cases[case['case_id']]
            new_demand = case['demand']
            if phase in ('debugging', 'steady-state'):
                n, ui = proposal['numerical_sensitivity']['case_values'][profile][case['case_id']]
                ui *= .2
                if phase == 'steady-state':
                    for recurring_phase in ('day-to-day', 'maintenance'):
                        recurring_scope = original_scopes[(profile, recurring_phase)]
                        prior = next(c for c in recurring_scope['case_results'] if c['case_id'] == case['case_id'])['demand'].get(KEY, {})
                        n += prior.get('state_use_episodes', 0)
                        ui += prior.get('attention_minutes', 0)
                _same(new_demand[KEY]['state_use_episodes'], n, 'every target case episode count')
                _same(new_demand[KEY]['attention_minutes'], ui, 'every target case attention')
            for key in set(old_demand) | set(new_demand):
                if key == KEY and phase in ('debugging', 'steady-state'):
                    continue
                if key not in old_demand or key not in new_demand:
                    raise ValueError('Unrelated state demand inventory changed')
                for field in ('state_use_episodes', 'attention_minutes'):
                    _same(new_demand[key][field], old_demand[key][field], 'unrelated state demand')
        if phase in ('debugging', 'steady-state'):
            expected = next(r for r in proposal['proposed_v2_result_rows'] if r['profile_id'] == profile and r['phase'] == phase)
            target = next(r for r in scope['results'] if r['record_key'] == KEY)
            if target['status'] != 'estimated':
                raise ValueError('Target alternative remained unresolved')
            _same(target['state_use_episodes'], expected['expected_reference_episodes'], 'compiled target episodes')
            _same(target['attention_minutes'], expected['expected_reference_attention_minutes'], 'compiled target attention')
    if _fingerprints(folder, proposal) != fingerprints:
        raise ValueError('Original inputs changed during additive generation')
    metadata = dict(schema_version=1, model_id='wazer_reselection_clearance_alternative_v1',
        basis='analyst_assumption', measured_behavior=False, empirical_profile_prevalence=None,
        complete_source_importance=None, empirical_importance=None, original_results_changed=False,
        original_unresolved_rows_removed=0, original_documentary_hold_rows_removed=0,
        input_sha256=fingerprints, proposal_sha256=hashlib.sha256(json.dumps(proposal, sort_keys=True, separators=(',', ':')).encode()).hexdigest())
    validation = dict(**proposal_validation, preserved_baseline_audits=len(audits),
        scopes=15, retained_states=17, result_rows=255, profiles=3,
        named_case_count=15, setup_case_count=12, timelines=len(timelines),
        normalized_score_scope='separate authored analytical world only')
    sidecar_records = deepcopy(records)
    for record in sidecar_records:
        record['conditional_world_id'] = NEW_WORLD
        record['compatible_configuration_ids'] = [NEW_CONFIG]
        record['inherited_configuration_id'] = BASE_CONFIG
        record['conditional_model_basis'] = 'analyst_assumption; separate hypothetical recovery world'
        if record['conditional_world_id'] == BASE_WORLD or BASE_CONFIG in record['compatible_configuration_ids']:
            raise ValueError('Original record identity leaked into additive world')
    results = dict(**metadata, configurations=[new_config], records=sidecar_records,
        scopes=scopes, accounting_audit=audits, timelines=timelines,
        source_model=source, case_definitions=deepcopy(baseline['case_definitions']),
        conditional_case_definitions=deepcopy(baseline['conditional_case_definitions']),
        score_policy=deepcopy(baseline['score_policy']), validation=validation,
        assumptions=deepcopy(proposal['alternative_world']['assumptions']))
    configurations = dict(**metadata, configurations=[new_config], validation=validation)
    return results, configurations
