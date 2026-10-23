#!/usr/bin/env python3
"""Validate generated hypothetical coverage without claiming observed behavior."""
import hashlib
import json
import math
from pathlib import Path



def _finite(value):
    assert isinstance(value, (int, float)) and not isinstance(value, bool)
    assert math.isfinite(value) and value >= 0, value
    return value


def _equal(actual, expected):
    assert math.isclose(_finite(actual), _finite(expected), rel_tol=1e-9, abs_tol=1e-7), (actual, expected)


def verify_source_model(model, folder):
    """Independently reconcile source components, budgets and exported timelines."""
    source = model['source_model']
    canonical_ids = {row['id'] for row in json.loads((Path(folder) / 'tasks.json').read_text())['tasks']}
    spec = json.loads((Path(folder) / 'hypothetical-waterjet.json').read_text())
    assert source['assumption_specification'] == spec
    assert source['source_model_id'] == spec['source_model_id'] == 'wazer_v7_ownership_v1'
    assert source['basis'] == 'analyst_assumption' and source['composite_totals_imported'] is False
    assert source['source'] == spec['source'] and source['assumptions'] == spec['assumptions']
    assert source['canonical_task_count'] == len(canonical_ids) and source['source_function_count'] == 8
    assert source['new_disjoint_root_count'] == 4
    assert all(source[key] is None for key in ('observed_frequency', 'observed_duration'))
    functions = {row['id']: row for row in spec['functions']}
    assert len(functions) == len(spec['functions']) == 8
    roots = {key for key, row in functions.items() if row['ownership'] == 'new_disjoint_root'}
    assert roots == {'waterjet-tank-clean', 'waterjet-water-seals', 'waterjet-abrasive-flow', 'waterjet-level-setup'}
    phases = ('setup', 'day-to-day', 'debugging', 'maintenance')
    from hypothetical_model import CASES
    cases = {row[0]: row for row in CASES}
    assert len(cases) == 13
    scenarios = source['scenarios']
    assert len(scenarios) == 3 and {row['profile_id'] for row in scenarios} == set(spec['profiles'])
    exported = [row for row in model['timelines'] if 'source_model_id' in row and not row.get('conditional_world_id')]
    assert len(exported) == 12
    expected_exported = []
    for scenario in scenarios:
        profile_id = scenario['profile_id']
        profile = spec['profiles'][profile_id]
        assert scenario['source_machine_id'] == 'waterjet' and scenario['baseline_machine_id'] == 'other-cnc'
        assert scenario['source_scenario_reference'] == profile['scenario_id']
        assert scenario['source_scenario_id'] == source['source_model_id'] + '::' + profile['scenario_id']
        assert scenario['screen_results'] is None and scenario['screen_status'] == 'unresolved_no_compatible_graph'
        assert scenario['observed_frequency'] is None and scenario['observed_duration'] is None
        decisions = scenario['canonical_decisions']
        decision_keys = {(row['task_id'], row['phase']) for row in decisions}
        assert len(decisions) == len(decision_keys) == len(canonical_ids) * 4
        assert decision_keys == {(task, phase) for task in canonical_ids for phase in phases}
        assert all(row['machine_id'] == 'waterjet' and row['profile_id'] == profile_id for row in decisions)
        expected_coverage = [dict(function_id=row['id'], owner_by_phase=row['owner_by_phase'],
                                  inapplicable_phases=[phase for phase in phases if phase not in row['counts']],
                                  observed_frequency=None, observed_duration=None) for row in spec['functions']]
        assert scenario['function_coverage'] == expected_coverage
        results = scenario['case_results']
        indexed = {(row['case_id'], row['phase']): row for row in results}
        expected_keys = {(case_id, phase) for case_id, case in cases.items() for phase in phases
                         if phase != 'setup' or case[5] is None}
        assert len(results) == len(indexed) and set(indexed) == expected_keys
        for (case_id, phase), result in indexed.items():
            _, frequency, duration, fraction, _, _ = cases[case_id]
            assert result['horizon_unit'] == ('commissioning_episode' if phase == 'setup' else 'day')
            assert result['horizon_length'] == (1 if phase == 'setup' else 30)
            jobs = profile['sessions'][frequency] * profile['jobs_per_session'][frequency]
            runtime = jobs * spec['runtime_hours_per_cut'][frequency]
            workload = dict(jobs=jobs, runtime_hours=runtime, service_opportunities=runtime / 4,
                            bed_inspections=2 * jobs, affected_jobs=jobs * profile['fault_probability'][frequency],
                            novel_jobs=jobs * profile['novel_fraction'][frequency],
                            tank_cycles=runtime / 4 + profile['extra_idle_cycles'][frequency], commissioning=1)
            assert set(result['derived_workload']) == set(workload)
            for key, value in workload.items():
                _equal(result['derived_workload'][key], value)
            owners = result['owners']
            assert len({row['owner_id'] for row in owners}) == len(owners)
            expected_tasks = {row['task_id'] for row in decisions if row['phase'] == phase and row['disposition'] in ('modeled', 'explicit-nonuse')}
            expected_tasks |= {row['id'] for row in functions.values() if row['id'] in roots and phase in row['counts']}
            assert {row['task_id'] for row in owners} == expected_tasks
            seen = set()
            for owner in owners:
                task = owner['task_id']
                assert owner['owner_id'] == ('source:' if task in roots else 'canonical:') + task
                assert all(owner[key] is None for key in ('observed_frequency', 'observed_duration', 'automated_elapsed_minutes'))
                for key in ('event_count', 'active_budget_minutes', 'ui_budget_minutes', 'physical_active_minutes',
                            'other_unclassified_active_minutes', 'baseline_active_minutes', 'removed_active_minutes',
                            'added_active_minutes', 'baseline_ui_minutes', 'removed_ui_minutes', 'added_ui_minutes'):
                    _finite(owner[key])
                reserve = spec['parent_reservations'].get(task, 0)
                _equal(owner['removed_active_minutes'], owner['baseline_active_minutes'] * reserve)
                _equal(owner['removed_ui_minutes'], owner['baseline_ui_minutes'] * reserve)
                _equal(owner['active_budget_minutes'], owner['baseline_active_minutes'] - owner['removed_active_minutes'] + owner['added_active_minutes'])
                _equal(owner['ui_budget_minutes'], owner['baseline_ui_minutes'] - owner['removed_ui_minutes'] + owner['added_ui_minutes'])
                _equal(owner['active_budget_minutes'], owner['ui_budget_minutes'] + owner['physical_active_minutes'] + owner['other_unclassified_active_minutes'])
                _equal(owner['event_count'] * owner['active_minutes_per_episode'], owner['active_budget_minutes'])
                _equal(owner['active_budget_minutes'] * owner['ui_attention_fraction'], owner['ui_budget_minutes'])
                for component in owner['components']:
                    function = functions[component['function_id']]
                    assert phase in function['counts'] and task in function['owner_by_phase'][phase]
                    key = (function['id'], task)
                    assert key not in seen
                    seen.add(key)
                    probability = function['owner_by_phase'][phase][task]
                    _equal(component['conditional_owner_probability'], probability)
                    count = workload[function['counts'][phase]['driver']] * function['counts'][phase]['rate'][frequency] * probability
                    _equal(component['group_event_count'], count)
                    _equal(component['occurrences'], count * function['multiplicity'])
                    active = count * function['multiplicity'] * function['active_minutes'][duration]
                    ui = active * function['panel_fraction'][fraction]
                    _equal(component['active_budget_minutes'], active)
                    _equal(component['ui_budget_minutes'], ui)
                    _equal(component['physical_active_minutes'], active - ui)
                    assert component['owner_id'] == owner['owner_id'] and component['phase'] == phase
                    assert component['ownership'] == function['ownership']
                    assert component['disposition'] == ('modeled' if count else 'explicit_zero')
                    assert all(component[name] is None for name in ('observed_frequency', 'observed_duration', 'automated_elapsed_minutes'))
                for aggregate, field in (('added_active_minutes', 'active_budget_minutes'), ('added_ui_minutes', 'ui_budget_minutes'), ('physical_active_minutes', 'physical_active_minutes')):
                    _equal(owner[aggregate], sum(component[field] for component in owner['components']))
            assert seen == {(row['id'], task) for row in functions.values() if phase in row['counts'] for task in row['owner_by_phase'][phase]}
            audit = result['audit']
            for key, value in audit.items():
                if key != 'case_id':
                    _finite(value)
            for key in ('active_budget_minutes', 'baseline_active_minutes', 'removed_active_minutes', 'added_active_minutes',
                        'baseline_ui_minutes', 'removed_ui_minutes', 'added_ui_minutes', 'physical_active_minutes', 'ui_budget_minutes'):
                _equal(audit[key], sum(owner[key] for owner in owners))
            _equal(audit['unclassified_remainder_active_minutes'], sum(owner['other_unclassified_active_minutes'] for owner in owners))
            _equal(audit['other_unclassified_active_minutes'], audit['physical_active_minutes'] + audit['unclassified_remainder_active_minutes'])
            _equal(audit['active_budget_minutes'], audit['ui_budget_minutes'] + audit['other_unclassified_active_minutes'])
            _equal(audit['allocated_attention_minutes'], 0)
            _equal(audit['unresolved_attention_minutes'], audit['ui_budget_minutes'])
            assert not result['demand'], 'Source model must not manufacture screen demand'
        assert len(scenario['steady_state']) == 13
        assert {row['case_id'] for row in scenario['steady_state']} == set(cases)
        for steady in scenario['steady_state']:
            assert steady['horizon_unit'] == 'day' and steady['horizon_length'] == 30
            for field, value in steady['audit'].items():
                _equal(value, sum(indexed[(steady['case_id'], phase)]['audit'][field] for phase in phases[1:]))
        assert len(scenario['timelines']) == 4 and {row['phase'] for row in scenario['timelines']} == set(phases)
        for timeline in scenario['timelines']:
            assert timeline['machine_id'] == 'waterjet' and timeline['normalized_machine_id'] == 'other-cnc'
            assert timeline['source_model_id'] == source['source_model_id']
            assert timeline['source_scenario_id'] == scenario['source_scenario_id'] and timeline['profile_id'] == profile_id
            reference = indexed[('reference', timeline['phase'])]
            assert timeline['horizon_unit'] == reference['horizon_unit'] and timeline['horizon_length'] == reference['horizon_length']
            assert len(timeline['actions']) == len(reference['owners'])
            for sequence, (action, owner) in enumerate(zip(timeline['actions'], reference['owners']), 1):
                assert action['sequence'] == sequence
                assert all(action[key] == value for key, value in owner.items())
                variants = [next(row for row in result['owners'] if row['owner_id'] == owner['owner_id'])
                            for result in results if result['phase'] == timeline['phase']]
                for field, scalar in (('frequency', 'event_count'), ('active_minutes', 'active_minutes_per_episode'), ('panel_fraction', 'ui_attention_fraction')):
                    assert action[field] == [min(row[scalar] for row in variants), owner[scalar], max(row[scalar] for row in variants)]
                assert 'never multiply marginal endpoints' in action['range_semantics']
        expected_exported.extend(scenario['timelines'])
    assert exported == expected_exported
    assert model['summary']['source_scenario_count'] == 3
    assert len(model['input_sha256']) == 22
    assert {'hypothetical-waterjet.json', 'hypothetical_waterjet.py',
            'hypothetical-panel-attention.json', 'hypothetical_panel_attention.py',
            'hypothetical_panel_ledger.py', 'hypothetical_brother.py',
            'brother_phase_extension.py', 'usage-model.json', 'task_evidence.py'} <= set(model['input_sha256'])
    return len(exported)


def verify_conditional_worlds(model):
    """Reconcile exported reference totals against conserved owner-part receipts."""
    configs={c['configuration_id']:c for c in model.get('configurations',[])
             if c.get('conditional_world_id')}
    if not configs:
        assert not any(t.get('conditional_world_id') for t in model['timelines'])
        return 0
    assert len(configs)==2
    timelines=[t for t in model['timelines'] if t.get('conditional_world_id')]
    assert len(timelines)==24
    audits={(a['configuration_id'],a['profile_id'],a['phase']):a
            for a in model['accounting_audit'] if a.get('conditional_world_id') and a['case_id']=='reference'}
    seen=set()
    for timeline in timelines:
        cfg=configs[timeline['configuration_id']]
        assert timeline['conditional_world_id']==cfg['conditional_world_id']
        assert timeline['source_model_id']==cfg['source_model_id']
        key=(timeline['configuration_id'],timeline['profile_id'],timeline['phase'])
        assert key not in seen
        seen.add(key)
        audit=audits[key]
        owners={r['owner_id']:r for r in audit['owner_receipts']}
        assert len(owners)==len(audit['owner_receipts'])
        assert {a['owner_id'] for a in timeline['actions']}==set(owners)
        assert len(timeline['actions'])==len(owners)
        for action in timeline['actions']:
            owner=owners[action['owner_id']]
            assert action['owner_part_receipts']==owner['parts']
            for field,source in (('occurrences','event_count'),('active_minutes','active_budget_minutes'),('ui_minutes','ui_budget_minutes')):
                _equal(action['reference_metrics'][field],owner[source])
            _equal(owner['event_count'],max((p['event_count'] for p in owner['parts']),default=0))
            for field in ('active_budget_minutes','ui_budget_minutes','allocated_attention_minutes','unresolved_attention_minutes'):
                _equal(owner[field],math.fsum(p[field] for p in owner['parts']))
            _equal(owner['allocated_attention_minutes']+owner['unresolved_attention_minutes'],owner['ui_budget_minutes'])
            _equal(owner['ui_budget_minutes']+owner['other_active_minutes'],owner['active_budget_minutes'])
        _equal(audit['ui_budget_minutes'],math.fsum(o['ui_budget_minutes'] for o in owners.values()))
    assert seen==set(audits)
    for output in model['scopes']:
        if not output['scope'].get('conditional_world_id'):continue
        scope=output['scope'];cfg=configs[scope['configuration_id']]
        assert scope['conditional_world_id']==cfg['conditional_world_id']
        assert cfg['conditional_world_id'] in scope['comparator_id']
        for row in output['results']:
            assert row['importance_scope']=='authored_task_contributions_only'
            assert row['complete_source_importance'] is None and row['empirical_importance'] is None
    return len(timelines)


def verify(folder):
    folder = Path(folder)
    model = json.loads((folder / 'hypothetical-results.json').read_text())
    catalog = json.loads((folder / 'catalog.json').read_text())
    expected = {(row['interface_id'], row['screen_id']) for row in catalog['screens']}
    records = {(row['interface_id'], row['screen_id']): row for row in model['records']}
    assert len(records) == len(model['records']) and set(records) == expected
    for name, digest in model['input_sha256'].items():
        assert hashlib.sha256((folder / name).read_bytes()).hexdigest() == digest, name
    scopes, coverage, numeric = set(), set(), 0
    for output in model['scopes']:
        scope = output['scope']
        assert scope['scope_id'] not in scopes
        scopes.add(scope['scope_id'])
        assert scope['horizon_unit'] == ('commissioning_episode' if scope['phase'] == 'setup' else 'day')
        assert scope['horizon_length'] == (1 if scope['phase'] == 'setup' else 30)
        keys = set()
        for row in output['results']:
            key = (row['interface_id'], row['screen_id'])
            assert key in records and key not in keys
            keys.add(key); coverage.add(key)
            if row.get('owner_coverage_complete') is False:
                assert row['status']=='unresolved'
                assert all(row[field] is None for field in ('score','state_use_episodes','attention_minutes'))
                allocated=next(case['demand'] for case in output['case_results']
                               if case['case_id']=='reference').get(row['record_key'])
                for field in ('state_use_episodes','attention_minutes'):
                    value=row['allocated_'+field]
                    if allocated is None:
                        assert value is None
                    else:
                        _equal(value,allocated[field])
                assert not any(field in row for field in ('tested_score_range','tested_rank_range'))
            if row['score'] is None:
                assert row['status'] not in ('estimated', 'explicit_zero')
                continue
            numeric += 1
            assert row['status'] in ('estimated', 'explicit_zero')
            for name in ('score', 'state_use_episodes', 'attention_minutes'):
                value = row[name]
                assert isinstance(value, (int, float)) and not isinstance(value, bool)
                assert math.isfinite(value) and value >= 0, (key, name)
            low, high = row['tested_score_range']
            assert 0 <= low <= row['score'] + 1e-8 <= high + 1e-8 <= 100 + 1e-8
            if row['status'] == 'explicit_zero':
                assert row['score'] == 0
    assert coverage == expected, ('Unrepresented identities', expected-coverage)
    audit_keys = set()
    for audit in model['accounting_audit']:
        key = tuple(audit[name] for name in ('configuration_id','profile_id','phase','case_id'))
        assert key not in audit_keys, ('Duplicate combined-surface budget', key)
        audit_keys.add(key)
        assert audit['phase'] != 'steady-state', 'Do not duplicate recurring budgets'
        for name in ('ui_budget_minutes','allocated_attention_minutes','unresolved_attention_minutes','other_unclassified_active_minutes'):
            assert math.isfinite(audit[name]) and audit[name] >= 0, (key, name)
        assert math.isclose(audit['allocated_attention_minutes']+audit['unresolved_attention_minutes'],audit['ui_budget_minutes'],rel_tol=1e-9,abs_tol=1e-7), key
        assert math.isclose(sum(audit['attention_minutes_by_owner'].values()),audit['allocated_attention_minutes'],rel_tol=1e-9,abs_tol=1e-7), key
    source_timelines = verify_source_model(model, folder)
    conditional_timelines = verify_conditional_worlds(model)
    timelines=[row for row in model['timelines'] if 'source_model_id' not in row]
    timeline_keys={(row['machine_id'],row['profile_id'],row['phase']) for row in timelines}
    assert len(timeline_keys)==len(timelines)==168
    bundle_text=(folder/'data.js').read_text()
    bundle=json.loads(bundle_text.removeprefix('window.PANEL_RESEARCH = ').removesuffix(';\n'))
    embedded=bundle['hypothetical']
    assert 'accounting_audit' not in embedded
    assert all('results' not in scope and 'case_results' not in scope for scope in embedded['scopes'])
    expected_metadata=[{key:value for key,value in scope.items() if key not in ('results','case_results')} for scope in model['scopes']]
    assert embedded['scopes']==expected_metadata, 'Embedded comparator metadata is stale'
    for name,value in model.items():
        if name not in ('scopes','accounting_audit'):
            assert embedded[name]==value, 'Embedded hypothetical field is stale: '+name
    grouped={}
    for scope in model['scopes']:
        grouped.setdefault(scope['scope']['configuration_id'],[]).append({key:value for key,value in scope.items() if key!='case_results'})
    assert set(grouped)==set(embedded['scope_files'])
    for configuration_id,scopes_for_configuration in grouped.items():
        relative=embedded['scope_files'][configuration_id]
        target=(folder.parent/relative).resolve()
        assert target.is_relative_to((folder/'hypothetical-configurations').resolve())
        script=target.read_text()
        prefix='window.PANEL_HYPOTHETICAL_SCOPES ??= {};\nwindow.PANEL_HYPOTHETICAL_SCOPES['+json.dumps(configuration_id)+'] = '
        assert script.startswith(prefix) and script.endswith(';\n')
        assert json.loads(script[len(prefix):-2])==scopes_for_configuration, configuration_id
    return {'type': 'result', 'check': 'hypothetical retained identities and finite scope results',
            'records': len(records), 'scopes': len(scopes), 'numeric_results': numeric,
            'unique_combined_surface_audits': len(audit_keys), 'canonical_timelines': len(timelines), 'source_timelines': source_timelines, 'conditional_timelines':conditional_timelines,
            'rendered_acceptance': 'unverified', 'empirical_usage': 'unverified'}


if __name__ == '__main__':
    print(json.dumps(verify(Path(__file__).resolve().parent)))
