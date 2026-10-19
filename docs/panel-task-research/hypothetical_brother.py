"""Select Brother embroidery composite actions as one alternative workload.

The existing scenario supplies analyst envelopes. This provider reconstructs
coherent scalar cases from primitive drivers and base effort before projection.
Its 23 actions replace, rather than add to, canonical owner alternatives.
"""
from __future__ import annotations

from copy import deepcopy
import math

from hypothetical_scoring import number

SOURCE_MODEL_ID = 'brother_composite_adoption_v1'
PHASES = ('setup', 'day-to-day', 'debugging', 'maintenance')
EXPECTED = {
    'setup': ('site','safety','connect','preferences','home','calibrate','hostjob','backup'),
    'day-to-day': ('material','surface','select','process','ready','monitor','finish'),
    'debugging': ('alarm','faultfix','verify'),
    'maintenance': ('service','calibrate','consumables','backup','serviceproof'),
}


def _scalar(pair, endpoint, label):
    if not isinstance(pair, list) or len(pair) != 2:
        raise ValueError('Expected source interval: ' + label)
    low, high = (number(x, label) for x in pair)
    if high < low:
        raise ValueError('Unordered source interval: ' + label)
    return (low, (low+high)/2, high)[endpoint]


def _close(actual, expected, label):
    if not math.isclose(actual, expected, rel_tol=1e-7, abs_tol=1e-7):
        raise ValueError(f'Source dependency differs for {label}: {actual} != {expected}')


def _profile_source(usage):
    profiles = {p['id']:p for p in usage['user_profiles']}
    scenarios = {s['user_profile_id']:s for s in usage['scenarios'] if s['machine_id']=='embroidery'}
    if set(profiles) != {'occasional','prototype','repeat-production'} or set(scenarios) != set(profiles):
        raise ValueError('Expected three Brother profile scenarios')
    for pid, scenario in scenarios.items():
        if scenario['id'] != 'embroidery--'+pid or scenario['horizon_days'] != 30:
            raise ValueError('Brother scenario/horizon mismatch')
        for phase in PHASES:
            actual = tuple(action['task_id'].removeprefix('embroidery.') for action in scenario['timelines'][phase])
            if actual != EXPECTED[phase]:
                raise ValueError('Brother 23-action inventory/order changed: ' + phase)
    return profiles, scenarios


def _drivers(profile, f):
    sessions = _scalar(profile['sessions'], f, 'sessions')
    jobs = sessions * _scalar(profile['jobs_per_session'], f, 'jobs per session')
    new_jobs = jobs * _scalar(profile['novel_job_fraction'], f, 'new-pattern share')
    affected = jobs * _scalar(profile['fault_probability_per_job'], f, 'fault share')
    return dict(sessions=sessions,jobs=jobs,new_pattern_jobs=new_jobs,
                affected_jobs=affected,monitoring_checks=jobs*(1,3.5,6)[f])


def _count(action, phase, drivers, f, service_count):
    task = action['task_id'].removeprefix('embroidery.')
    if phase == 'setup':
        return 1.0
    if phase == 'day-to-day':
        return (drivers['new_pattern_jobs'] if task=='process' else
                drivers['monitoring_checks'] if task=='monitor' else drivers['jobs'])
    if phase == 'debugging':
        return drivers['affected_jobs']
    if task == 'calibrate':
        return service_count * (0,.125,.25)[f]
    if task == 'serviceproof':
        return service_count * (0,.25,.5)[f]
    return _scalar(action['occurrences_per_30_days'],f,'maintenance action count')


def _duration(action, profile, d):
    multiplier = _scalar(profile['duration_multiplier'],d,'profile duration multiplier')
    low_multiplier = profile['duration_multiplier'][0]
    high_multiplier = profile['duration_multiplier'][1]
    if not low_multiplier or not high_multiplier:
        raise ValueError('Zero duration multiplier')
    endpoints = action['active_minutes_per_occurrence']
    base_low = endpoints[0]/low_multiplier
    base_high = endpoints[1]/high_multiplier
    if base_high < base_low:
        raise ValueError('Unordered de-multiplied effort: '+action['task_id'])
    return (base_low,(base_low+base_high)/2,base_high)[d] * multiplier


def compile_brother_composite(usage, cases):
    """Return all phases/cases with scalar owner parts and source-only timelines."""
    profiles, scenarios = _profile_source(usage)
    case_ids = [case[0] for case in cases]
    if len(case_ids) != len(set(case_ids)) or 'reference' not in case_ids:
        raise ValueError('Brother cases lack unique reference')
    result = dict(source_model_id=SOURCE_MODEL_ID, basis='analyst_assumption',
                  measured_behavior=False, observed_frequency=None,
                  observed_duration=None, profiles={}, timelines=[])
    for pid in sorted(profiles):
        profile, scenario = profiles[pid], scenarios[pid]
        by_phase = {phase:{} for phase in PHASES}
        for case_id, f, d, a, _flat, _target in cases:
            drivers = _drivers(profile,f)
            # These children use the selected service count, never separate
            # midpoints of already multiplied marginal envelopes.
            service_action = next(row for row in scenario['timelines']['maintenance']
                                  if row['task_id']=='embroidery.service')
            service_count = _scalar(service_action['occurrences_per_30_days'],f,'service count')
            for phase in PHASES:
                owners = []
                for source_action in scenario['timelines'][phase]:
                    task_id = source_action['task_id']
                    count = _count(source_action,phase,drivers,f,service_count)
                    if phase == 'day-to-day':
                        expected = source_action['occurrences_per_30_days']
                        _close(_count(source_action,phase,_drivers(profile,0),0,0),expected[0],task_id+' low')
                        _close(_count(source_action,phase,_drivers(profile,2),2,0),expected[1],task_id+' high')
                    if phase == 'debugging':
                        expected = source_action['occurrences_per_30_days']
                        _close(_drivers(profile,0)['affected_jobs'],expected[0],task_id+' low')
                        _close(_drivers(profile,2)['affected_jobs'],expected[1],task_id+' high')
                    duration = _duration(source_action,profile,d)
                    fraction = _scalar(source_action['panel_fraction_range'],a,'UI fraction')
                    active, ui = count*duration,count*duration*fraction
                    part = dict(part_id='composite',event_count=count,
                                active_budget_minutes=active,ui_budget_minutes=ui)
                    owners.append(dict(owner_id='composite:'+task_id,task_id=task_id,
                                       source_action_instance_id=source_action['action_instance_id'],
                                       title=source_action['task_label'],
                                       event_count=count,active_budget_minutes=active,
                                       ui_budget_minutes=ui,parts=[part],
                                       evidence_basis=source_action['evidence_basis'],
                                       claim_evidence=deepcopy(source_action['claim_evidence'])))
                by_phase[phase][case_id]=dict(phase=phase,case_id=case_id,
                                               owners=owners,derived_workload=drivers,
                                               horizon_unit='commissioning_episode' if phase=='setup' else 'day',
                                               horizon_length=1 if phase=='setup' else 30)
        result['profiles'][pid]=by_phase
        for phase in PHASES:
            reference=by_phase[phase]['reference']
            actions=[]
            for sequence, owner in enumerate(reference['owners'],1):
                action=dict(sequence=sequence,owner_id=owner['owner_id'],task_id=owner['task_id'],
                            task_label=owner['title'],source_action_instance_id=owner['source_action_instance_id'],
                            source_basis=owner['evidence_basis'],claim_evidence=deepcopy(owner['claim_evidence']),
                            owner_part_id='composite',
                            reference_metrics=dict(occurrences=owner['event_count'],
                                                   active_minutes=owner['active_budget_minutes'],
                                                   ui_minutes=owner['ui_budget_minutes']))
                variants=[by_phase[phase][case_id]['owners'][sequence-1]
                          for case_id in case_ids]
                action['frequency']=[min(x['event_count'] for x in variants),owner['event_count'],
                                     max(x['event_count'] for x in variants)]
                action['active_minutes']=[min(x['active_budget_minutes']/x['event_count'] if x['event_count'] else 0 for x in variants),
                                          owner['active_budget_minutes']/owner['event_count'] if owner['event_count'] else 0,
                                          max(x['active_budget_minutes']/x['event_count'] if x['event_count'] else 0 for x in variants)]
                action['panel_fraction']=[min(x['ui_budget_minutes']/x['active_budget_minutes'] if x['active_budget_minutes'] else 0 for x in variants),
                                          owner['ui_budget_minutes']/owner['active_budget_minutes'] if owner['active_budget_minutes'] else 0,
                                          max(x['ui_budget_minutes']/x['active_budget_minutes'] if x['active_budget_minutes'] else 0 for x in variants)]
                action['range_semantics']='Marginal named-case envelopes; use scalar reference_metrics or joint case receipts, never multiply three marginal endpoints.'
                actions.append(action)
            result['timelines'].append(dict(machine_id='embroidery',profile_id=pid,phase=phase,
                                            source_model_id=SOURCE_MODEL_ID,
                                            horizon_unit=reference['horizon_unit'],
                                            horizon_length=reference['horizon_length'],
                                            ordering_basis='Adopted composite action inventory order; analytical task list, not validated machine procedure.',
                                            actions=actions))
    return result
