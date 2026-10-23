"""Validated conditional panel worlds and source-owned attention projection.

This overlay changes numerical hypotheses in memory. It leaves documentary source
registries, qualified partial allocations and the original screenless source
world untouched on disk and in the returned source_model object.
"""
from __future__ import annotations

from collections import defaultdict
from copy import deepcopy
import hashlib
import json
import math
from pathlib import Path

from hypothetical_brother import compile_brother_composite, SOURCE_MODEL_ID as BROTHER_ID
from hypothetical_panel_ledger import compile_owner
from hypothetical_scoring import scope_raw

SPEC_FILE = 'hypothetical-panel-attention.json'
WAZER_ID = 'wazer_v7_conditional_attention_v1'
BROTHER_WORLD_ID = 'brother_xe9989_conditional_attention_v1'
CONDITIONAL_CASE_IDS = ('optional-off', 'optional-on')


def _canonical_digest(row):
    return hashlib.sha256(json.dumps(row,sort_keys=True,separators=(',',':'),
                                     ensure_ascii=False).encode()).hexdigest()


def _index_spec(spec):
    if (spec.get('schema_version'),spec.get('model_id'),spec.get('basis')) != (
            1,'hypothetical_panel_attention_v1','analyst_assumption'):
        raise ValueError('Unsupported conditional attention specification')
    if spec.get('measured_behavior') is not False or spec.get('empirical_profile_prevalence') is not None:
        raise ValueError('Conditional attention cannot claim empirical use')
    worlds = {w['conditional_world_id']:w for w in spec['worlds']}
    states = {s['state_id']:s for s in spec['states']}
    if (set(worlds)!={WAZER_ID,BROTHER_WORLD_ID} or len(spec['worlds'])!=2
            or len(states)!=24 or len(spec['states'])!=24 or len(spec['bindings'])!=22):
        raise ValueError('Conditional world/state/binding inventory mismatch')
    if 'door_open_before_start' not in worlds[WAZER_ID]['world_conditions']:
        raise ValueError('WAZER world does not declare door-open start condition')
    if not {'built_in_pattern','exactly_one_category_choice'} <= set(worlds[BROTHER_WORLD_ID]['world_conditions']):
        raise ValueError('Brother conditional route is underspecified')
    if {w['source_model_id'] for w in worlds.values()} != {'wazer_v7_ownership_v1',BROTHER_ID}:
        raise ValueError('Wrong selected workload source')
    if {r['owner_id'] for r in spec['local_roots']} != {'source:wazer-output-check','source:wazer-runtime-review'}:
        raise ValueError('Missing or extra WAZER local root')
    bindings = {}
    actual_owners = defaultdict(set)
    for binding in spec['bindings']:
        world = binding['conditional_world_id']
        if world not in worlds:
            raise ValueError('Unknown binding world')
        owner = binding['owner_id']
        prefix = ('composite:' if world==BROTHER_WORLD_ID else None)
        if prefix and not owner.startswith(prefix):
            raise ValueError('Brother bindings must use composite owner namespace')
        if world==WAZER_ID and not owner.startswith(('canonical:','source:')):
            raise ValueError('WAZER bindings must use selected source/canonical owners')
        shares = 0
        for component in binding['components']:
            share = component['ui_share']
            if isinstance(share,bool) or not isinstance(share,(int,float)) or not math.isfinite(share) or not 0 < share <= 1:
                raise ValueError('Invalid component share')
            shares += share
            if component['participation']=='optional':
                cohort=component.get('optional_cohort_id')
                if cohort not in spec['optional_cohorts']:
                    raise ValueError('Unknown optional cohort')
            elif component['participation']!='required':
                raise ValueError('Unknown component participation')
            required_condition=component.get('required_world_condition')
            if required_condition and required_condition not in worlds[world]['world_conditions']:
                raise ValueError('Unmet required world condition')
            for member in component['members']:
                sid=member['state_id']
                if sid not in states or states[sid]['conditional_world_id']!=world:
                    raise ValueError('Foreign or unknown component member')
                actual_owners[sid].add(owner)
        if shares > 1+1e-9:
            raise ValueError('Overbooked owner-part UI')
        for phase in binding['phases']:
            if phase not in ('setup','day-to-day','debugging','maintenance'):
                raise ValueError('Unknown binding phase')
            key=(world,phase,owner,binding['part_id'])
            if key in bindings:
                raise ValueError('Duplicate owner/part/phase binding')
            bindings[key]=binding
    for sid,row in states.items():
        if set(row['owner_ids'])!=actual_owners[sid]:
            raise ValueError('State owner claims differ from bound owners: '+sid)
        canonical={owner.removeprefix('canonical:') for owner in actual_owners[sid]
                   if owner.startswith('canonical:')}
        source={owner for owner in actual_owners[sid] if not owner.startswith('canonical:')}
        if set(row['task_ids'])!=canonical or set(row['source_task_ids'])!=source:
            raise ValueError('State task namespace differs from binding: '+sid)
        if len(row['preimage_sha256'])!=64:
            raise ValueError('Missing exact target preimage: '+sid)
    rules=spec.get('phase_nonparticipation',[])
    if not isinstance(rules,list):
        raise ValueError('Phase nonparticipation must be a list')
    canonical_linked={sid for sid,row in states.items()
                      if row['conditional_world_id']==WAZER_ID and row['task_ids']}
    if len(canonical_linked)!=14:
        raise ValueError('Unexpected WAZER canonical-linked inventory')
    seen_rules=set()
    for rule in rules:
        if not isinstance(rule,dict):
            raise ValueError('Invalid phase nonparticipation rule')
        sid,phase=rule.get('state_id'),rule.get('phase')
        if sid not in canonical_linked or phase not in ('setup','day-to-day','debugging','maintenance'):
            raise ValueError('Phase nonparticipation outside WAZER canonical-linked states/phases')
        if rule.get('basis')!='analyst_assumption' or not isinstance(rule.get('reason'),str) or not rule['reason'].strip():
            raise ValueError('Phase nonparticipation needs an analyst assumption and reason')
        if (sid,phase) in seen_rules:
            raise ValueError('Duplicate phase nonparticipation rule')
        seen_rules.add((sid,phase))
        if any(sid in (m['state_id'] for c in binding['components'] for m in c['members'])
               for binding in spec['bindings'] if binding['conditional_world_id']==WAZER_ID
               and phase in binding['phases']):
            raise ValueError('Phase nonparticipation conflicts with a state binding')
    source_rules=spec.get('source_phase_nonparticipation',[])
    if not isinstance(source_rules,list):
        raise ValueError('Source phase nonparticipation must be a list')
    source_only={sid for sid,row in states.items()
                 if row['conditional_world_id']==WAZER_ID and not row['task_ids']
                 and row['source_task_ids']}
    if source_only!={'waterjet-wazer-v7:maintenance','waterjet-wazer-v7:output-check',
                     'waterjet-wazer-v7:total-cut-time'}:
        raise ValueError('Unexpected WAZER source-only state inventory')
    for sid in source_only:
        row=states[sid]
        if (not row['owner_ids'] or not all(owner.startswith('source:') for owner in row['owner_ids'])
                or set(row['owner_ids'])!=actual_owners[sid]):
            raise ValueError('Source-only state owners must match source bindings')
    seen_source_rules=set()
    for rule in source_rules:
        if not isinstance(rule,dict):
            raise ValueError('Invalid source phase nonparticipation rule')
        sid,phase=rule.get('state_id'),rule.get('phase')
        if sid not in source_only or phase not in ('setup','day-to-day','debugging','maintenance'):
            raise ValueError('Source phase nonparticipation outside WAZER source-only states/phases')
        if rule.get('basis')!='analyst_assumption' or not isinstance(rule.get('reason'),str) or not rule['reason'].strip():
            raise ValueError('Source phase nonparticipation needs an analyst assumption and reason')
        if (sid,phase) in seen_source_rules:
            raise ValueError('Duplicate source phase nonparticipation rule')
        seen_source_rules.add((sid,phase))
        if any(sid in (m['state_id'] for c in binding['components'] for m in c['members'])
               for binding in spec['bindings'] if binding['conditional_world_id']==WAZER_ID
               and phase in binding['phases']):
            raise ValueError('Source phase nonparticipation conflicts with a state binding')
    from brother_phase_extension import validate_extension
    validate_extension(spec)
    return worlds,states,bindings


def load_attention_spec(folder):
    spec=json.loads((Path(folder)/SPEC_FILE).read_text())
    _index_spec(spec)
    return spec


def apply_conditional_overlay(folder, model):
    """Modify exactly the 24 target records and append two selected configs."""
    spec=load_attention_spec(folder)
    worlds,states,_=_index_spec(spec)
    result=deepcopy(model)
    canonical_records=[r for r in result['records'] if r['entity_status']!='alias']
    indexed={r['state_id']:r for r in canonical_records}
    if len(indexed)!=len(canonical_records):
        raise ValueError('Duplicate canonical state identity')
    config_index={c['configuration_id']:c for c in result['configurations']}
    for hold_id in spec['original_documentary_hold_configurations']:
        original=next((c for c in json.loads((Path(folder)/'hypothetical-configurations.json').read_text())['configurations']
                       if c['configuration_id']==hold_id),None)
        if original is None or config_index.get(hold_id)!=original or original['eligible_state_ids']:
            raise ValueError('Documentary hold configuration changed')
    for sid,entry in states.items():
        if sid not in indexed:
            raise ValueError('Missing target state: '+sid)
        row=indexed[sid]
        if (_canonical_digest(row)!=entry['preimage_sha256'] or row['entity_status']!='unresolved'
                or row['task_ids'] or row['compatible_configuration_ids']):
            raise ValueError('Target state preimage changed: '+sid)
        world=worlds[entry['conditional_world_id']]
        row.update(entity_status='assumed_state',task_ids=list(entry['task_ids']),
                   source_task_ids=list(entry['source_task_ids']),role=entry['role'],
                   attention_role_weight={'glance':1,'read':2,'edit':4}[entry['role']],
                   compatible_configuration_ids=[world['configuration_id']],
                   participation_basis=entry['participation_basis'],
                   conditional_world_id=world['conditional_world_id'],
                   conditional_source_pdf_pages=list(entry['source_pdf_pages']),
                   conditional_owner_ids=list(entry['owner_ids']),
                   conditional_model_basis='analyst_assumption')
    for world in spec['worlds']:
        if world['configuration_id'] in config_index:
            raise ValueError('Conditional configuration already exists')
        hold=config_index[world['interface_id']+':documentary-hold']
        cfg={key:deepcopy(value) for key,value in world.items()
             if key not in ('workload_kind','world_conditions')}
        cfg.update(eligible_state_ids=sorted(sid for sid,s in states.items()
                                             if s['conditional_world_id']==world['conditional_world_id']),
                   parameters={},source_machine_id=hold['source_machine_id'],
                   workload_kind=world['workload_kind'],
                   world_conditions=list(world['world_conditions']))
        if world['conditional_world_id']==BROTHER_WORLD_ID:
            from brother_phase_extension import validate_extension
            extension=validate_extension(spec)
            if extension:
                cfg['brother_phase_extension_enabled']=True
                cfg['selected_route']=deepcopy(extension['selected_route'])
                cfg['assumptions'] += [extension['selected_route']['non_daily_condition'],
                                       extension['selected_route']['recovery_boundary']]
        result['configurations'].append(cfg)
    validate_conditional_registry(folder,result,spec)
    return result


def validate_conditional_registry(folder,model,spec=None):
    """Reject a forged source-only task exemption or incompatible world edit."""
    spec=spec or load_attention_spec(folder)
    worlds,states,_=_index_spec(spec)
    records={r['state_id']:r for r in model['records'] if r['entity_status']!='alias'}
    config={c['configuration_id']:c for c in model['configurations']}
    for sid,entry in states.items():
        row=records[sid]
        world=worlds[entry['conditional_world_id']]
        if (row['entity_status']!='assumed_state' or row['conditional_world_id']!=entry['conditional_world_id']
                or row['task_ids']!=entry['task_ids'] or row.get('source_task_ids')!=entry['source_task_ids']
                or row['compatible_configuration_ids']!=[world['configuration_id']]
                or row.get('conditional_owner_ids')!=entry['owner_ids']):
            raise ValueError('Conditional state/owner mismatch: '+sid)
    if any(r.get('source_task_ids') and r['state_id'] not in states for r in model['records']):
        raise ValueError('Unvalidated source-only task exemption')
    if any(c.get('conditional_world_id') and
           (c['conditional_world_id'] not in worlds or
            c['configuration_id']!=worlds[c['conditional_world_id']]['configuration_id'])
           for c in model['configurations']):
        raise ValueError('Unknown conditional configuration')
    for world in worlds.values():
        cfg=config[world['configuration_id']]
        expected={sid for sid,s in states.items() if s['conditional_world_id']==world['conditional_world_id']}
        if (cfg['conditional_world_id']!=world['conditional_world_id'] or
                set(cfg['eligible_state_ids'])!=expected or
                cfg['source_model_id']!=world['source_model_id'] or
                cfg['world_conditions']!=world['world_conditions']):
            raise ValueError('Conditional configuration incompatibility')


def conditional_cases(base_cases):
    return tuple(base_cases)+tuple((name,1,1,1,False,None) for name in CONDITIONAL_CASE_IDS)


def _local_root_groups(spec,workload,phase,f,d,a):
    rows=[]
    for root in spec['local_roots']:
        if phase not in root['phases']:
            continue
        count_rule=root['phases'][phase]
        count=workload[count_rule['driver']]*count_rule['rate'][f]
        active=count*root['active_minutes_per_occurrence'][d]
        ui=active*root['ui_fraction'][a]
        rows.append(dict(owner_id=root['owner_id'],task_id=root['task_id'],
                         title=root['title'],semantic_boundary=root['boundary'],
                         event_count=count,active_budget_minutes=active,
                         ui_budget_minutes=ui,
                         parts=[dict(part_id='local',event_count=count,
                                     active_budget_minutes=active,ui_budget_minutes=ui)],
                         source_action_instance_id=None,local_root=True))
    return rows


def _wazer_groups(spec,source_model,owners,profile,phase,case_id,f,d,a,target):
    scenario=next(s for s in source_model['scenarios'] if s['profile_id']==profile)
    selected='reference' if case_id in CONDITIONAL_CASE_IDS else case_id
    source=next(r for r in scenario['case_results']
                if r['phase']==phase and r['case_id']==selected)
    canonical={(r['profile_id'],r['phase'],r['owner_id']):r
               for r in owners['episodes'] if r['machine_id']=='waterjet'}
    groups=[]
    for row in source['owners']:
        parts=[]
        generic_active=row['baseline_active_minutes']-row['removed_active_minutes']
        generic_ui=row['baseline_ui_minutes']-row['removed_ui_minutes']
        key=(profile,phase,row['owner_id'])
        if key in canonical:
            baseline=canonical[key]
            # The source compiler already selected this scalar case; its
            # parent count is recovered from the matching baseline case.
            if phase=='setup' or target is None:
                parent_count=baseline['frequency'][f]
            else:
                choices=set().union(*(v.keys() for v in baseline.get('phase_simplex_vertices',[])))
                parent_count=(baseline['root_frequency'][f] if phase==target else 0) if target in choices else baseline['frequency'][f]
            parts.append(dict(part_id='baseline',event_count=parent_count,
                              active_budget_minutes=generic_active,
                              ui_budget_minutes=generic_ui))
        for component in row['components']:
            parts.append(dict(part_id=component['function_id'],
                              event_count=component['group_event_count'],
                              component_occurrences=component['occurrences'],
                              active_budget_minutes=component['active_budget_minutes'],
                              ui_budget_minutes=component['ui_budget_minutes']))
        selected_count=max((part['event_count'] for part in parts),default=0)
        if not math.isclose(selected_count,row['event_count'],rel_tol=1e-9,abs_tol=1e-9):
            raise ValueError('WAZER source owner event union changed: '+row['owner_id'])
        if not math.isclose(math.fsum(p['active_budget_minutes'] for p in parts),
                            row['active_budget_minutes'],rel_tol=1e-9,abs_tol=1e-9):
            raise ValueError('WAZER source owner active work changed')
        if not math.isclose(math.fsum(p['ui_budget_minutes'] for p in parts),
                            row['ui_budget_minutes'],rel_tol=1e-9,abs_tol=1e-9):
            raise ValueError('WAZER source owner UI work changed')
        groups.append(dict(owner_id=row['owner_id'],task_id=row['task_id'],
                           title=row.get('title') or row['task_id'],
                           semantic_boundary=row['semantic_boundary'],
                           event_count=row['event_count'],
                           active_budget_minutes=row['active_budget_minutes'],
                           ui_budget_minutes=row['ui_budget_minutes'],parts=parts,
                           source_action_instance_id=None,local_root=False))
    groups.extend(_local_root_groups(spec,source['derived_workload'],phase,f,d,a))
    return groups


def _brother_groups(provider,profile,phase,case_id):
    return deepcopy(provider['profiles'][profile][phase][case_id]['owners'])


def compile_conditional_context(config,profile,phase,records,owners,
                                source_model,brother_provider,spec,base_cases):
    """Build raw cases and owner receipts for one selected conditional world."""
    from hypothetical_model import _key  # Local import avoids a model/adapter cycle.
    world=config['conditional_world_id']
    from brother_phase_extension import validate_extension, phase_overlay
    extension=validate_extension(spec,brother_provider) if world==BROTHER_WORLD_ID else None
    extra_bindings,brother_zeros,coverage=phase_overlay(extension,phase) if extension else ([],{}, {})
    world_bindings={(b['conditional_world_id'],p,b['owner_id'],b['part_id']):b
                    for b in spec['bindings']+extra_bindings for p in b['phases']}
    phase_bindings={(owner,part):b for (wid,p,owner,part),b in world_bindings.items()
                    if wid==world and p==phase}
    eligible={r['state_id']:r for r in records if r['state_id'] in config['eligible_state_ids']
              and r['entity_status']=='assumed_state'}
    active_ids={m['state_id'] for b in phase_bindings.values() for c in b['components']
                for m in c['members']}
    phase_rules={r['state_id']:r for r in (spec.get('phase_nonparticipation',[])
                                        +spec.get('source_phase_nonparticipation',[]))
                 if world==WAZER_ID and r['phase']==phase}
    phase_rules.update({sid:{**r,'reason':r['reason']} for sid,r in brother_zeros.items()})
    if not active_ids<=set(eligible):
        raise ValueError('Conditional phase binding names ineligible state')
    compiled=[]
    canonical={r['state_id']:r for r in records if r['entity_status']!='alias'}
    for row in records:
        disposition=('modelled' if row['state_id'] in active_ids or row['state_id'] in phase_rules else
                     'not_applicable' if row['entity_status']=='physical_reference' else
                     'unresolved' if row['state_id'] in eligible or row['entity_status'] not in ('assumed_state','alias') else
                     'not_applicable')
        entry=dict(record_key=_key(row),disposition=disposition,
                   explicit_nonuse_reason=(phase_rules[row['state_id']]['reason'] if row['state_id'] in phase_rules else
                       'Explicit zero within this authored phase/case when a bound owner has no selected events or UI.'),
                   hold_reason=('No task/owner participation was authored for this state in this phase; demand is unknown.'
                                if row['state_id'] in eligible and row['state_id'] not in active_ids else
                                row.get('hold_reason') or row.get('rationale') or 'Not eligible in this world.'))
        if row['state_id'] in coverage:
            entry.update(coverage[row['state_id']])
        if row['entity_status']=='alias':
            entry['alias_of']=_key(canonical[row['state_id']])
        compiled.append(entry)
    record_keys={sid:_key(row) for sid,row in eligible.items() if sid in active_ids}
    all_cases=conditional_cases(base_cases)
    raw_cases,audits=[],[]
    for case_id,f,d,a,flat,target in all_cases:
        if phase=='setup' and target is not None:
            continue
        selected_case_id='reference' if case_id in CONDITIONAL_CASE_IDS else case_id
        if world==WAZER_ID:
            groups=_wazer_groups(spec,source_model,owners,profile,phase,selected_case_id,f,d,a,target)
        elif world==BROTHER_WORLD_ID:
            groups=_brother_groups(brother_provider,profile,phase,case_id)
            if extension and phase=='debugging':
                for group in groups:
                    group['conditional_boundary_override']=(
                        'Physical repair and reverse-position correction; ends before final resume.'
                        if group['task_id']=='embroidery.faultfix' else
                        'Owns the single final resume and immediate running-screen readback.'
                        if group['task_id']=='embroidery.verify' else
                        'Fault context only; no additional affected-job event.')
        else:
            raise ValueError('Unknown conditional world')
        group_index={g['owner_id']:g for g in groups}
        if len(group_index)!=len(groups):
            raise ValueError('Duplicate selected conditional owner')
        if phase_rules and world==WAZER_ID:
            states={s['state_id']:s for s in spec['states']}
            for sid in phase_rules:
                for owner in states[sid]['owner_ids']:
                    if owner in group_index and group_index[owner]['event_count']>0:
                        raise ValueError('Phase nonparticipation conflicts with positive owner events: '+sid)
        if set(owner for owner,_part in phase_bindings)-set(group_index):
            raise ValueError('Binding owner absent from selected workload')
        probabilities=dict(spec['optional_cohorts'])
        if case_id=='optional-off':
            probabilities={k:0 for k in probabilities}
        elif case_id=='optional-on':
            probabilities={k:1 for k in probabilities}
        episodes,receipts=[],[]
        for group in groups:
            selected={part:b for (owner,part),b in phase_bindings.items()
                      if owner==group['owner_id']}
            episode,receipt=compile_owner(group['owner_id'],group['parts'],selected,
                                          record_keys,probabilities,case_id,flat)
            if not math.isclose(receipt['event_count'],group['event_count'],rel_tol=1e-9,abs_tol=1e-9):
                raise ValueError('Selected workload owner count changed')
            episodes.append(episode)
            receipts.append({**receipt,'task_id':group['task_id'],
                             'source_action_instance_id':group.get('source_action_instance_id'),
                             'local_root':group.get('local_root',False),
                             **({'conditional_boundary_override':group['conditional_boundary_override']}
                                if 'conditional_boundary_override' in group else {})})
        horizon_unit='commissioning_episode' if phase=='setup' else 'day'
        ledger=dict(scope=dict(horizon_unit=horizon_unit,horizon_length=1 if phase=='setup' else 30),
                    policy=dict(frequency_metric='state_use_episodes',episode_phase_policy='one_phase_per_episode',selected_case_id=case_id),
                    records=compiled,episodes=episodes,parameter_priors={},
                    cases=[dict(case_id=case_id,parameter_overrides={})])
        evaluated=scope_raw(ledger)['cases'][0]
        expected_ui=math.fsum(r['ui_budget_minutes'] for r in receipts)
        expected_active=math.fsum(r['active_budget_minutes'] for r in receipts)
        if not math.isclose(evaluated['audit']['ui_budget_minutes'],expected_ui,rel_tol=1e-9,abs_tol=1e-9):
            raise ValueError('Selected workload UI budget changed')
        if not math.isclose(evaluated['audit']['ui_budget_minutes']+
                            evaluated['audit']['other_unclassified_active_minutes'],
                            expected_active,rel_tol=1e-9,abs_tol=1e-9):
            raise ValueError('Selected workload active budget changed')
        raw_cases.append(dict(case_id=case_id,demand=evaluated['demand']))
        audits.append(dict(configuration_id=config['configuration_id'],
                           conditional_world_id=world,interface_id=config['interface_id'],
                           machine_id=config['machine_id'],profile_id=profile,phase=phase,
                           horizon_unit=horizon_unit,horizon_length=1 if phase=='setup' else 30,
                           **evaluated['audit'],owner_receipts=receipts,
                           attention_minutes_by_owner={r['owner_id']:r['allocated_attention_minutes']
                                                       for r in receipts}))
    return dict(configuration=config,profile=profile,phase=phase,
                records=records,compiled=compiled,cases=raw_cases),audits


def conditional_timelines(config,profile,contexts_audits,source_model,brother_provider):
    """Annotate selected source actions with coherent reference receipts."""
    world=config['conditional_world_id']
    if world==WAZER_ID:
        scenario=next(s for s in source_model['scenarios'] if s['profile_id']==profile)
        originals=scenario['timelines']
    elif world==BROTHER_WORLD_ID:
        originals=[t for t in brother_provider['timelines'] if t['profile_id']==profile]
    else:
        raise ValueError('Unknown conditional world')
    output=[]
    for original in originals:
        timeline=deepcopy(original)
        phase=timeline['phase']
        audit=next(a for a in contexts_audits
                   if a['phase']==phase and a['case_id']=='reference')
        receipt_index={r['owner_id']:r for r in audit['owner_receipts']}
        for action in timeline['actions']:
            receipt=receipt_index[action['owner_id']]
            action['reference_metrics']=dict(occurrences=receipt['event_count'],
                                             active_minutes=receipt['active_budget_minutes'],
                                             ui_minutes=receipt['ui_budget_minutes'])
            action['owner_part_receipts']=deepcopy(receipt['parts'])
            if 'conditional_boundary_override' in receipt:
                action['conditional_boundary_override']=receipt['conditional_boundary_override']
            action['source_model_id']=timeline['source_model_id']
        if world==WAZER_ID:
            for receipt in audit['owner_receipts']:
                if not receipt['local_root']:
                    continue
                variants=[next(r for r in a['owner_receipts'] if r['owner_id']==receipt['owner_id'])
                          for a in contexts_audits if a['phase']==phase]
                def effort(row):
                    return row['active_budget_minutes']/row['event_count'] if row['event_count'] else 0
                def fraction(row):
                    return row['ui_budget_minutes']/row['active_budget_minutes'] if row['active_budget_minutes'] else 0
                action=dict(sequence=len(timeline['actions'])+1,
                            owner_id=receipt['owner_id'],task_id=receipt['task_id'],
                            task_label=receipt['task_id'].replace('-',' ').title(),
                            source_model_id=timeline['source_model_id'],
                            owner_part_id='local',
                            reference_metrics=dict(occurrences=receipt['event_count'],
                                                   active_minutes=receipt['active_budget_minutes'],
                                                   ui_minutes=receipt['ui_budget_minutes']),
                            frequency=[min(r['event_count'] for r in variants),receipt['event_count'],
                                       max(r['event_count'] for r in variants)],
                            active_minutes=[min(effort(r) for r in variants),effort(receipt),
                                            max(effort(r) for r in variants)],
                            panel_fraction=[min(fraction(r) for r in variants),fraction(receipt),
                                            max(fraction(r) for r in variants)],
                            owner_part_receipts=deepcopy(receipt['parts']),
                            range_semantics='Marginal named-case envelopes; use scalar reference_metrics or joint case receipts, never multiply three marginal endpoints.')
                timeline['actions'].append(action)
        timeline['configuration_id']=config['configuration_id']
        timeline['conditional_world_id']=world
        timeline['source_model_id']=config['source_model_id']
        timeline['assumption_basis']='analyst_assumption; not observed use'
        output.append(timeline)
    return output


def load_brother_provider(folder,base_cases):
    usage=json.loads((Path(folder)/'usage-model.json').read_text())
    return compile_brother_composite(usage,conditional_cases(base_cases))
