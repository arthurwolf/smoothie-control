"""Conserved canonical-only hypothetical state-demand orchestration.

This authoring layer explicitly assumes component participation and a shared
uniform quantile for alternative views. It does not infer click paths, measured
visits, installed options or population prevalence from documentary evidence.
"""
from collections import defaultdict, Counter
from fractions import Fraction
import hashlib
import json
import math
from pathlib import Path

from hypothetical_owners import resolve_hypothetical_owners
from hypothetical_states import resolve_hypothetical_states, ROLE_WEIGHTS
from hypothetical_scoring import scope_raw, number
from hypothetical_waterjet import compile_waterjet_source
from hypothetical_panel_attention import (compile_conditional_context,
    conditional_timelines, load_attention_spec,
    load_brother_provider)

INPUT_FILES = ('catalog.json', 'tasks.json', 'supplemental-model.json',
               'hypothetical-owner-decisions.json', 'hypothetical-phase-policy.json',
               'hypothetical-state-assumptions.json', 'hypothetical-configurations.json',
               'hypothetical-method.md', 'hypothetical_model.py',
               'hypothetical_scoring.py', 'hypothetical_owners.py', 'task_evidence.py',
               'hypothetical_states.py', 'phase_partition.py',
               'hypothetical-waterjet.json', 'hypothetical_waterjet.py',
               'hypothetical-panel-attention.json', 'hypothetical_panel_attention.py',
               'hypothetical_panel_ledger.py', 'hypothetical_brother.py',
               'brother_phase_extension.py',
               'usage-model.json')
RECURRING = ('day-to-day', 'debugging', 'maintenance')
PHASES = ('setup',) + RECURRING
WEIGHTS = (.30, .65, .90)
CASES = (
    ('reference', 1, 1, 1, False, None),
    ('joint-low', 0, 0, 0, False, None), ('joint-high', 2, 2, 2, False, None),
    ('frequency-low', 0, 1, 1, False, None), ('frequency-high', 2, 1, 1, False, None),
    ('duration-low', 1, 0, 1, False, None), ('duration-high', 1, 2, 1, False, None),
    ('fraction-low', 1, 1, 0, False, None), ('fraction-high', 1, 1, 2, False, None),
    ('flat-role', 1, 1, 1, True, None),
) + tuple(('phase-vertex:' + phase, 1, 1, 1, False, phase) for phase in RECURRING)


def _key(record):
    return record['interface_id'] + '/' + record['screen_id']


def _finite_sum(values, label):
    try:
        value = math.fsum(values)
    except OverflowError as error:
        raise ValueError('Nonfinite ' + label) from error
    return number(value, label)


def _validate_triple(values, label, maximum=None):
    if not isinstance(values, (list, tuple)) or len(values) != 3:
        raise ValueError('Expected low/reference/high ' + label)
    for value in values:
        number(value, label, maximum)
    if values != sorted(values):
        raise ValueError('Unordered ' + label)


def _owner_index(owners):
    index = defaultdict(list)
    seen = set()
    for row in owners['episodes']:
        key = (row['machine_id'], row['profile_id'], row['phase'], row['owner_id'])
        if key in seen:
            raise ValueError('Duplicate canonical owner in phase context')
        seen.add(key)
        if row['phase'] not in PHASES:
            raise ValueError('Unknown owner phase')
        expected = ('commissioning_episode', 1) if row['phase']=='setup' else ('day', 30)
        if (row['horizon_unit'], row['horizon_length']) != expected:
            raise ValueError('Owner phase/horizon mismatch')
        for field in ('frequency', 'active_minutes', 'panel_fraction'):
            _validate_triple(row[field], field, 1 if field == 'panel_fraction' else None)
        index[key[:3]].append(row)
    roots = defaultdict(list)
    for rows in index.values():
        for row in rows:
            if row['phase'] != 'setup':
                roots[(row['machine_id'], row['profile_id'], row['owner_id'])].append(row)
    for rows in roots.values():
        root = rows[0]['root_frequency']
        _validate_triple(root, 'recurring root frequency')
        if any(row['root_frequency'] != root for row in rows):
            raise ValueError('Recurring phases disagree on root frequency')
        for endpoint in range(3):
            if not math.isclose(math.fsum(row['frequency'][endpoint] for row in rows), root[endpoint],
                                rel_tol=1e-10, abs_tol=1e-10):
                raise ValueError('Recurring owner phase slices do not conserve root frequency')
    return index


def _branches(candidates, flat):
    """Equal target-view selection, with explicit shared-uniform dependence.

    Components get their max role weight before any view probabilities. Union
    rational quantile breakpoints avoids the exponential Cartesian view product.
    A caller-dependent view includes a compatible named caller as a sequential
    bundle in the same episode. Each component's fixed budget is split among
    active bundle states by role weights (flat in the flat-role case). Missing
    or cyclic-only caller chains leave the reserved attention unresolved.
    """
    components = defaultdict(list)
    for row in candidates:
        components[row['component_id']].append(row)
    components = {key: sorted(rows, key=lambda r: r['state_id'])
                  for key, rows in sorted(components.items())}
    weights = {key: 1 if flat else max(ROLE_WEIGHTS[r['role']] for r in rows)
               for key, rows in components.items()}
    total = sum(weights.values())
    points = {Fraction(0), Fraction(1)}
    for rows in components.values():
        points.update(Fraction(i, len(rows)) for i in range(1, len(rows)))
    points = sorted(points)
    result = []
    for position, (low, high) in enumerate(zip(points, points[1:])):
        quantile = (low + high) / 2
        selected = [rows[min(int(quantile * len(rows)), len(rows)-1)] for rows in components.values()]
        candidates_by_id = {row['state_id']: row for row in candidates}

        def sequence(sid, trail):
            if sid in trail or sid not in candidates_by_id:
                return None
            row = candidates_by_id[sid]
            if row.get('relationship') != 'caller-dependent surface':
                return {sid: row}
            options = [sequence(caller, trail | {sid})
                       for caller in sorted(set(row.get('caller_state_ids', [])))]
            feasible = [option for option in options if option is not None]
            if not feasible:
                return None
            caller = feasible[min(int(quantile * len(feasible)), len(feasible)-1)]
            return {**caller, sid: row}

        # A dependent view is a sequential bundle with a compatible caller,
        # including when both belong to the same component. The task episode
        # remains unique; shared callers and aliases count once per branch.
        active = {}
        for row in selected:
            active.update(sequence(row['state_id'], set()) or {})
        active_weights = defaultdict(float)
        for row in active.values():
            active_weights[row['component_id']] += 1 if flat else ROLE_WEIGHTS[row['role']]
        allocations = [dict(record_key=_key(row),
                            share=(weights[row['component_id']] / total)
                            * ((1 if flat else ROLE_WEIGHTS[row['role']])
                               / active_weights[row['component_id']]))
                       for row in active.values()] if total else []
        result.append(dict(alternative_id='quantile:' + str(position), probability=float(high-low),
                           active_state_keys=[_key(row) for row in active.values()],
                           attention_allocations=allocations,
                           unresolved_ui_share=max(0., 1 - math.fsum(a['share'] for a in allocations))))
    return result or [dict(alternative_id='unresolved', probability=1,
                          active_state_keys=[], attention_allocations=[], unresolved_ui_share=1)]


def _frequency(row, index, target):
    if row['phase'] == 'setup' or target is None:
        return row['frequency'][index]
    choices = set().union(*(v.keys() for v in row.get('phase_simplex_vertices', [])))
    if target not in choices:
        return row['frequency'][index]
    return row['root_frequency'][index] if row['phase'] == target else 0


def _records_for_world(records, config):
    eligible = set(config['eligible_state_ids'])
    canonical = {r['state_id']: r for r in records if r['entity_status'] != 'alias'}
    modelled = {sid: row for sid, row in canonical.items()
                if sid in eligible and row['entity_status'] == 'assumed_state'}
    compiled = []
    for row in records:
        held = row['entity_status'] not in ('assumed_state', 'alias', 'physical_reference')
        documentary_conditional_hold = (row.get('conditional_world_id') and
                                        config['configuration_id'].endswith(':documentary-hold'))
        disposition = ('unresolved' if held or documentary_conditional_hold else
                       'modelled' if row['state_id'] in modelled else
                       'not_applicable' if row['entity_status']=='physical_reference' or row['state_id'] not in eligible
                       else 'unresolved')
        entry = dict(record_key=_key(row), disposition=disposition,
                     explicit_nonuse_reason=row.get('explicit_nonuse_reason') or 'Explicit hypothetical nonuse when no compatible, task-linked caller/owner participates in this configuration and phase.',
                     hold_reason='Physical/reference entity or state not eligible in this selected configuration.'
                     if disposition=='not_applicable' else row.get('hold_reason') or row.get('rationale') or 'Unresolved analytical entity/meaning.')
        if row['entity_status'] == 'alias':
            entry['alias_of'] = _key(canonical[row['state_id']])
        compiled.append(entry)
    return compiled, modelled


def _raw_context(config, profile, phase, records, index):
    compiled, modelled = _records_for_world(records, config)
    episode_rows = index.get((config['machine_id'], profile, phase), [])
    raw_cases, audits = [], []
    for case_id, f, d, a, flat, target in CASES:
        # Setup has no recurring phase weights; avoid pretending these are
        # additional independent commissioning sensitivity cases.
        if phase == 'setup' and target:
            continue
        episodes = []
        owner_details = []
        for row in episode_rows:
            frequency = _frequency(row, f, target)
            duration, fraction = row['active_minutes'][d], row['panel_fraction'][a]
            candidates = [r for r in modelled.values() if row['task_id'] in r['task_ids']]
            branches = _branches(candidates, flat)
            if duration * fraction == 0:
                # A positive episode with no UI attention does not actively use
                # a screen; this is explicit scenario nonuse, never an epsilon.
                branches = _branches([], flat)
            episodes.append(dict(episode_id=row['owner_id'], owner_id=row['owner_id'],
                                 event_count=frequency, active_minutes_per_episode=duration,
                                 ui_attention_fraction=fraction, alternatives=branches))
            owner_details.append(dict(owner_id=row['owner_id'], task_id=row['task_id'],
                                      event_count=frequency, active_minutes=duration, ui_fraction=fraction,
                                      matched_state_count=len(candidates)))
        ledger = dict(scope=dict(horizon_unit='commissioning_episode' if phase=='setup' else 'day',
                                 horizon_length=1 if phase=='setup' else 30),
                      policy=dict(frequency_metric='state_use_episodes', episode_phase_policy='one_phase_per_episode',
                                  selected_case_id=case_id),
                      records=compiled, episodes=episodes, parameter_priors={},
                      cases=[dict(case_id=case_id, parameter_overrides={})])
        evaluated = scope_raw(ledger)['cases'][0]
        raw_cases.append(dict(case_id=case_id, demand=evaluated['demand']))
        audit = dict(configuration_id=config['configuration_id'], interface_id=config['interface_id'],
                     machine_id=config['machine_id'], profile_id=profile, phase=phase,
                     horizon_unit='commissioning_episode' if phase=='setup' else 'day',
                     horizon_length=1 if phase=='setup' else 30,
                     **evaluated['audit'], owners=owner_details)
        by_owner = defaultdict(float)
        record_map = {_key(row): row for row in records}
        for key, demand in evaluated['demand'].items():
            by_owner[record_map[key]['attention_owner_id']] += demand['attention_minutes']
        audit['attention_minutes_by_owner'] = dict(sorted(by_owner.items()))
        audits.append(audit)
    return dict(configuration=config, profile=profile, phase=phase, records=records,
                compiled=compiled, cases=raw_cases), audits


def _steady_context(contexts):
    first = contexts[0]
    conditional = bool(first['configuration'].get('conditional_world_id'))
    case_ids = [case['case_id'] for case in first['cases']] if conditional else [case[0] for case in CASES]
    compiled = first['compiled']
    partial_coverage=any('owner_coverage_complete' in row for row in compiled)
    complete_keys = None
    if conditional:
        complete_keys = set.intersection(*(
            {row['record_key'] for row in context['compiled'] if row['disposition']=='modelled' and row.get('owner_coverage_complete',True)}
            for context in contexts))
        compiled = [({**row, **({'owner_coverage_complete':False} if partial_coverage else {}), 'disposition':'unresolved',
                     'hold_reason':'No authored participation in every recurring phase; complete steady-state importance is unknown.'}
                    if row['disposition']=='modelled' and row['record_key'] not in complete_keys else row)
                    for row in first['compiled']]
    if partial_coverage:
        for row in compiled:
            key=row['record_key']
            gaps=sorted({context['phase']+'|'+owner for context in contexts
                         for entry in context['compiled'] if entry['record_key']==key
                         for owner in entry.get('unresolved_owner_ids',[])})
            if 'owner_coverage_complete' in row:
                row['unresolved_owner_phase_keys']=gaps
                row['unresolved_owner_ids']=sorted({gap.split('|',1)[1] for gap in gaps})
    cases = []
    for case_id in case_ids:
        demands = [next(c for c in context['cases'] if c['case_id']==case_id)['demand'] for context in contexts]
        keys = set().union(*(d.keys() for d in demands))
        if conditional and not partial_coverage:
            keys &= complete_keys
        cases.append(dict(case_id=case_id, demand={key: {
            field: _finite_sum((d.get(key, {}).get(field, 0) for d in demands), 'steady raw demand')
            for field in ('state_use_episodes', 'attention_minutes')} for key in sorted(keys)}))
    return {**first, 'phase': 'steady-state', 'compiled':compiled, 'cases': cases}


def _log(value):
    return math.log1p(number(value, 'raw state demand'))


def _project(context):
    config, profile, phase = context['configuration'], context['profile'], context['phase']
    compiled = {r['record_key']:r for r in context['compiled']}
    owners = sorted({r['attention_owner_id'] for r in context['records']})
    scopes = []
    for owner in owners:
        records = [r for r in context['records'] if r['attention_owner_id']==owner]
        keys = {_key(r) for r in records}
        comparator = '|'.join((config['interface_id'], config['machine_id'], owner, phase))
        if config.get('conditional_world_id'):
            comparator += '|' + config['conditional_world_id']
        scope = dict(scope_id='|'.join((config['configuration_id'], profile, owner, phase)),
                     interface_id=config['interface_id'], configuration_id=config['configuration_id'],
                     machine_id=config['machine_id'], user_profile_id=profile, phase=phase,
                     attention_owner_id=owner, comparator_id=comparator,
                     horizon_unit='commissioning_episode' if phase=='setup' else 'day',
                     horizon_length=1 if phase=='setup' else 30)
        if config.get('conditional_world_id'):
            scope['conditional_world_id'] = config['conditional_world_id']
            scope['source_model_id'] = config['source_model_id']
        scopes.append(dict(scope=scope, records=records, compiled=compiled,
                           case_results=[dict(case_id=c['case_id'], demand={k:v for k,v in c['demand'].items() if k in keys})
                                         for c in context['cases']]))
    return scopes


def _normalize(scopes):
    groups = defaultdict(list)
    for scope in scopes:
        groups[scope['scope']['comparator_id']].append(scope)
    outputs = []
    for comparator in sorted(groups):
        group = groups[comparator]
        values = [v for scope in group for case in scope['case_results'] for k,v in case['demand'].items()
                  if scope['compiled'][k].get('owner_coverage_complete',True)]
        lu = max((_log(v['state_use_episodes']) for v in values), default=0)
        lt = max((_log(v['attention_minutes']) for v in values), default=0)
        for item in group:
            scores, ranks, quartile = defaultdict(list), defaultdict(list), Counter()
            selected = {}
            for case in item['case_results']:
                for weight in WEIGHTS:
                    scored = {key: 100 * (weight * (_log(value['state_use_episodes'])/lu if lu else 0)
                                         + (1-weight) * (_log(value['attention_minutes'])/lt if lt else 0))
                              for key, value in case['demand'].items()
                              if item['compiled'][key].get('owner_coverage_complete',True)}
                    order = sorted(scored, key=lambda key: (-scored[key], key))
                    previous, rank = None, 0
                    for position, key in enumerate(order):
                        if previous is None or not math.isclose(scored[key], previous, rel_tol=0, abs_tol=1e-9):
                            rank = position+1
                        previous = scored[key]
                        scores[key].append(number(scored[key], 'normalized score', 100))
                        ranks[key].append(rank)
                        quartile[key] += rank <= max(1, math.ceil(len(order)/4))
                    if case['case_id']=='reference' and weight==.65:
                        selected = scored
            reference = next(c['demand'] for c in item['case_results'] if c['case_id']=='reference')
            results = []
            for record in item['records']:
                key = _key(record)
                row = dict(record_key=key, interface_id=record['interface_id'], screen_id=record['screen_id'],
                           state_id=record['state_id'], attention_owner_id=record['attention_owner_id'],
                           score=None, state_use_episodes=None, attention_minutes=None)
                authored = item['compiled'][key]
                if item['scope'].get('conditional_world_id'):
                    row.update(conditional_world_id=item['scope']['conditional_world_id'],
                               importance_scope='authored_task_contributions_only',
                               complete_source_importance=None, empirical_importance=None)
                if 'owner_coverage_complete' in authored:
                    row.update(owner_coverage_complete=authored['owner_coverage_complete'],
                               unresolved_owner_ids=authored.get('unresolved_owner_ids',[]),
                               **({'unresolved_owner_phase_keys':authored['unresolved_owner_phase_keys']}
                                  if 'unresolved_owner_phase_keys' in authored else {}))
                if 'alias_of' in authored:
                    row.update(status='alias', alias_of=authored['alias_of'])
                elif not authored.get('owner_coverage_complete',True):
                    allocated=reference.get(key)
                    row.update(status='unresolved',reason='Owner participation is incomplete; only allocated task contributions are known.',
                               allocated_state_use_episodes=allocated['state_use_episodes'] if allocated else None,
                               allocated_attention_minutes=allocated['attention_minutes'] if allocated else None)
                elif key not in reference:
                    row.update(status=authored['disposition'], reason=authored['hold_reason'])
                else:
                    row.update(reference[key], score=selected[key],
                               status='estimated' if max(scores[key]) > 0 else 'explicit_zero',
                               explicit_nonuse_reason=authored['explicit_nonuse_reason'] if reference[key]['state_use_episodes']==0 else None,
                               tested_score_range=[min(scores[key]), max(scores[key])],
                               tested_rank_range=[min(ranks[key]), max(ranks[key])],
                               top_quartile_named_cases=quartile[key],
                               weighted_case_count=len(item['case_results'])*len(WEIGHTS))
                results.append(row)
            outputs.append(dict(scope=item['scope'], results=results, case_results=item['case_results'],
                                frequency_log_denominator=lu, attention_log_denominator=lt,
                                case_count=len(item['case_results']),
                                weighted_evaluation_count=len(item['case_results'])*len(WEIGHTS)))
    return sorted(outputs, key=lambda s:s['scope']['scope_id'])


def generate_hypothetical_model(folder):
    """Return serializable results; do not write files or alter input registries."""
    folder = Path(folder)
    fingerprints = {name: hashlib.sha256((folder/name).read_bytes()).hexdigest() for name in INPUT_FILES}
    states, owners = resolve_hypothetical_states(folder), resolve_hypothetical_owners(folder)
    index = _owner_index(owners)
    source_model = compile_waterjet_source(
        owners, json.loads((folder / 'hypothetical-waterjet.json').read_text()),
        CASES, _frequency)
    conditional_configs = [c for c in states['configurations'] if c.get('conditional_world_id')]
    conditional_spec = load_attention_spec(folder) if conditional_configs else None
    brother_provider = load_brother_provider(folder, CASES) if conditional_configs else None
    profiles = sorted({r['profile_id'] for r in owners['episodes']})
    machines = {r['machine_id'] for r in owners['decisions']} | {r['machine_id'] for r in owners['episodes']}
    if not profiles or any(c['machine_id'] not in machines for c in states['configurations']):
        raise ValueError('Configuration machine lacks a normalized canonical owner context')
    by_interface = defaultdict(list)
    for row in states['records']:
        by_interface[row['interface_id']].append(row)
    projected, audits, conditional_timeline_rows = [], [], []
    for config in sorted(states['configurations'], key=lambda c:c['configuration_id']):
        records = sorted(by_interface[config['interface_id']], key=_key)
        for profile in profiles:
            recurring = []
            for phase in PHASES:
                if config.get('conditional_world_id'):
                    context, accounting = compile_conditional_context(
                        config, profile, phase, records, owners, source_model,
                        brother_provider, conditional_spec, CASES)
                else:
                    context, accounting = _raw_context(config, profile, phase, records, index)
                audits.extend(accounting)
                projected.extend(_project(context))
                if phase != 'setup':
                    recurring.append(context)
            steady = _steady_context(recurring)
            projected.extend(_project(steady))
            if config.get('conditional_world_id'):
                conditional_timeline_rows.extend(conditional_timelines(
                    config, profile, [a for a in audits if a.get('configuration_id')==config['configuration_id']
                                      and a.get('profile_id')==profile],
                    source_model, brother_provider))
    scopes = _normalize(projected)
    counts = Counter(row['status'] for scope in scopes for row in scope['results'])
    timelines = defaultdict(list)
    for row in owners['episodes']:
        timelines[(row['machine_id'], row['profile_id'], row['phase'])].append(row)
    # Decisions include inapplicable contexts: retain empty phase timelines too.
    for row in owners.get('decisions', []):
        timelines[(row['machine_id'], row['profile_id'], row['phase'])]
    timeline_rows = [dict(machine_id=machine, profile_id=profile, phase=phase,
                          horizon_unit='commissioning_episode' if phase=='setup' else 'day',
                          horizon_length=1 if phase=='setup' else 30,
                          ordering_basis='Canonical task inventory order; analytical task list, not validated operating procedure.',
                          actions=[dict(sequence=i+1, **row) for i, row in enumerate(actions)])
                     for (machine, profile, phase), actions in sorted(timelines.items())]
    timeline_rows.extend(timeline for scenario in source_model['scenarios'] for timeline in scenario['timelines'])
    timeline_rows.extend(conditional_timeline_rows)
    after = {name: hashlib.sha256((folder/name).read_bytes()).hexdigest() for name in INPUT_FILES}
    if after != fingerprints:
        raise ValueError('Authored inputs changed during hypothetical generation')
    return dict(schema_version=1, model_id='hypothetical_task_state_v1',
                summary=dict(retained_records=len(states['records']), configurations=len(states['configurations']),
                             scopes=len(scopes), result_rows=sum(len(s['results']) for s in scopes),
                             status_counts=dict(sorted(counts.items())), measured_behavior=False,
                             composite_totals_imported=False, independent_complete_score_claim=False,
                             source_scenario_count=len(source_model['scenarios'])),
                input_sha256=fingerprints, records=states['records'], configurations=states['configurations'],
                timelines=timeline_rows,
                source_model=source_model,
                case_definitions=[dict(case_id=key, frequency_endpoint=('low','reference','high')[f],
                                       duration_endpoint=('low','reference','high')[d],
                                       fraction_endpoint=('low','reference','high')[a],
                                       flat_component_weights=flat, recurring_phase_target=target)
                                  for key, f, d, a, flat, target in CASES],
                score_policy=dict(reference_case='reference', selected_frequency_weight=.65,
                                  tested_frequency_weights=list(WEIGHTS), frequency_reference=1,
                                  attention_reference_minutes=1, denominator_scope='fixed comparator across all included profiles, configurations and named cases'),
                conditional_case_definitions=([dict(case_id='optional-off', optional_participation=0),
                                               dict(case_id='optional-on', optional_participation=1)]
                                              if conditional_configs else []),
                scopes=scopes, accounting_audit=audits,
                assumptions=[
                    'Each selected configuration uses one exclusive owner ledger; never add canonical, source replacement, composite or retained partial-route totals.',
                    'Reference uses existing owner interval midpoints, inherited exclusive durations and UI fractions.',
                    'Required task-linked component participation; component weight is maximum role weight 1/2/4 before view allocation.',
                    'Target views within a component are equal-probability selections, deduplicated by canonical state ID; a caller may also participate as a selected target view prerequisite.',
                    'Shared-uniform quantile couples component view choices; this dependence is analytical, not measured joint frequency.',
                    'A selected caller-dependent view includes a compatible named caller as a sequential bundle in the same task episode; named caller alternatives use the shared quantile. Components retain fixed budgets, split among active bundle states by role weights (flat in the flat-role case). Missing/cyclic caller chains remain unresolved.',
                    'Unmatched task budgets remain unresolved; unmatched compatible states receive explicit scoped hypothetical nonuse, never observed nonuse.',
                    'Native and external states divide one combined task UI budget; source native-panel fractions are explicitly reinterpreted as a fixed all-surface UI budget without increasing it.',
                    'Joint low/reference/high and isolated factor endpoints, flat component-role weights and recurring phase-vertex cases are finite alternatives, never additive.',
                    'A phase-vertex concentrates each eligible recurring root in the selected phase; roots lacking that phase retain their reference allocation.',
                    'Steady-state raw episodes and attention are added across disjoint recurring phases before normalization; commissioning is never included.',
                    'Comparator spans one interface/machine/attention owner/phase across declared profiles and configurations; scales are one episode and one minute.',
                    'Selected frequency weight is .65; tested .30/.65/.90 cases are sensitivity cases, not statistical confidence or prevalence.',
                    'Source conditions, installation assumptions and state entity decisions remain registry-authored; no documented click-path requirement is imposed on hypothetical use.',
                    'Profile mixtures and conditional hazard-response worlds are not generated by this API; no population aggregate or safety priority is claimed.'])
