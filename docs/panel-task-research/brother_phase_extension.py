"""Opt-in partial Brother allocations; absence never establishes nonparticipation."""
import hashlib
import json
import math
from hypothetical_brother import EXPECTED, SOURCE_MODEL_ID

WORLD='brother_xe9989_conditional_attention_v1'
PREFIX='composite:embroidery.'
CODES=('PT','PC','PL','PE','ES','ER','FM')
STATES=dict(zip(CODES,('embroidery-brother-pr1000e:'+s for s in
    ('pattern-type','pattern-category','pattern-list','pattern-edit',
     'embroidery-settings','embroidering','finished-message'))))
NEW={('setup','calibrate'):('setup_stitched_test_running',.30),
     ('debugging','verify'):('recovery_final_resume_readback',.25),
     ('maintenance','calibrate'):('post_service_stitched_test_running',.30)}
DAILY={'select':'EEEEUUU','process':'UUUEEUU','ready':'UUUUEEU',
       'monitor':'UUUUUEU','finish':'UUUUUUE'}
RECOVERY={'faultfix_ends_before_final_resume':True,'final_resume_owner':'verify',
          'single_affected_job_episode':True}


def validate_extension(spec, provider=None):
    """Validate the finite reviewed matrix even when disabled; return enabled input."""
    e=spec.get('brother_phase_extension')
    if e is None:
        return None
    if (e.get('schema_version')!=1 or e.get('world_id')!=WORLD
            or e.get('source_model_id')!=SOURCE_MODEL_ID or e.get('part_id')!='composite'
            or e.get('owner_prefix')!=PREFIX or e.get('basis')!='analyst_assumption'
            or e.get('measured_behavior') is not False
            or e.get('empirical_profile_prevalence') is not None
            or type(e.get('enabled')) is not bool):
        raise ValueError('Invalid Brother extension identity or analyst basis')
    if any(e.get(k) not in (None,False) for k in ('complete_importance','observed_use','complete_owner_coverage')):
        raise ValueError('Brother partial analytical allocation cannot claim complete or observed use')
    if e.get('state_order')!=list(CODES) or e.get('state_ids')!=STATES:
        raise ValueError('Invalid Brother state inventory')
    if e.get('recovery_override')!=RECOVERY:
        raise ValueError('Brother recovery final resume boundary must be exclusive')
    route=e.get('selected_route',{})
    if any(not isinstance(route.get(k),str) or not route[k].strip() for k in
           ('non_daily_condition','hostjob_boundary','recovery_boundary','maintenance_boundary','episode_metric')):
        raise ValueError('Brother selected route needs explicit boundaries')
    world=next(w for w in spec['worlds'] if w['conditional_world_id']==WORLD)
    if set(route.get('daily_conditions_retained',[]))!=set(world['world_conditions']):
        raise ValueError('Brother required world conditions changed')
    matrix=e.get('owner_phase_matrix',{})
    if set(matrix)!=set(EXPECTED):
        raise ValueError('Brother matrix phase inventory changed')
    for phase,owners in EXPECTED.items():
        rows=matrix[phase]
        if [r.get('owner') for r in rows]!=list(owners):
            raise ValueError('Brother matrix owner inventory must match selected provider')
        for row in rows:
            owner=row['owner']
            expected=(DAILY.get(owner,'UUUUUUU') if phase=='day-to-day' else
                      'ZZZZUNU' if (phase,owner) in NEW else 'ZZZZUUU')
            if row.get('states')!=expected:
                raise ValueError('Brother reviewed state-owner completeness matrix changed')
    expected_zeros={(p,s) for p in EXPECTED if p!='day-to-day' for s in CODES[:4]}
    seen=set()
    for rule in e.get('phase_zero_rules',[]):
        key=(rule.get('phase'),rule.get('state'))
        if (key not in expected_zeros or key in seen or rule.get('basis')!='analyst_assumption'
                or not isinstance(rule.get('reason'),str) or not rule['reason'].strip()):
            raise ValueError('Invalid Brother selected-route zero rule')
        if any(r['states'][CODES.index(key[1])]!='Z' for r in matrix[key[0]]):
            raise ValueError('Brother zero rule has unresolved/positive owner')
        seen.add(key)
    if seen!=expected_zeros:
        raise ValueError('Brother requires exactly twelve selected-route zeros')
    seen=set()
    for b in e.get('new_non_daily_bindings',[]):
        key=(b.get('phase'),b.get('owner'))
        if key not in NEW or key in seen or len(b.get('components',[]))!=1:
            raise ValueError('Invalid Brother phase binding inventory')
        c=b['components'][0];cid,share=NEW[key]
        value=c.get('share')
        if (isinstance(value,bool) or not isinstance(value,(int,float)) or not math.isfinite(value)
                or value!=share or c.get('id')!=cid or c.get('state')!='ER'
                or c.get('role')!='read' or c.get('participation')!='required'):
            raise ValueError('Invalid Brother positive component reservation')
        seen.add(key)
    if seen!=set(NEW):
        raise ValueError('Brother requires exactly three partial running bindings')
    # Compare full existing daily components, including cohort identity; do not rewrite registry owners.
    actual=[b for b in spec['bindings'] if b['conditional_world_id']==WORLD]
    if hashlib.sha256(json.dumps(actual,sort_keys=True,separators=(',',':')).encode()).hexdigest()!='2f4c20602cd2153c1f8874c5eb8691479f9a8dd6bdc11f14a8b97230be72f420':
        raise ValueError('Brother original daily registry changed')
    authored=e.get('existing_daily_bindings_reused_exactly',[])
    if len(actual)!=5 or len(authored)!=5:
        raise ValueError('Brother original daily binding inventory changed')
    for b,a in zip(actual,authored,strict=True):
        want=[dict(component_id=c['id'],ui_share=c['share'],participation=c['participation'],
                   members=[dict(state_id=STATES[c['state']],role=c['role'])],
                   **({'optional_cohort_id':c['cohort']} if 'cohort' in c else {})) for c in a['components']]
        if b['owner_id']!=PREFIX+a['owner'] or b['phases']!=['day-to-day'] or b['components']!=want:
            raise ValueError('Brother original daily bindings must remain exact')
    if provider is not None:
        if set(provider['profiles'])!=set(e['profiles']):
            raise ValueError('Brother profile inventory changed')
        for profile,phases in provider['profiles'].items():
            if set(phases)!=set(EXPECTED):
                raise ValueError('Brother provider phase inventory changed')
            for phase,cases in phases.items():
                if set(cases)!=set(e['case_ids']):
                    raise ValueError('Brother scalar case inventory changed')
                for case in cases.values():
                    if [o['owner_id'] for o in case['owners']]!=[PREFIX+o for o in EXPECTED[phase]]:
                        raise ValueError('Brother provider owner inventory changed')
                    for o in case['owners']:
                        n,a,u=(o[k] for k in ('event_count','active_budget_minutes','ui_budget_minutes'))
                        if not all(math.isfinite(v) and v>=0 for v in (n,a,u)) or u>a+1e-9 or (n==0 and (a or u)):
                            raise ValueError('Brother provider budget/count mismatch')
                    counts={o['task_id'].removeprefix('embroidery.'):o['event_count'] for o in case['owners']}
                    if phase=='debugging' and (len(set(counts.values()))!=1 or
                            counts['verify']!=case['derived_workload']['affected_jobs']):
                        raise ValueError('Brother recovery portions must share affected-job count')
                    if phase=='maintenance' and (not math.isclose(counts['serviceproof'],2*counts['calibrate'],abs_tol=1e-9)
                            or counts['calibrate']>counts['service']*.25+1e-9):
                        raise ValueError('Brother calibration/proof child count relationship changed')
    return e if e['enabled'] else None


def phase_overlay(e,phase):
    """Return separate phase-qualified bindings, zeros, and coverage metadata."""
    bindings=[]
    for b in e['new_non_daily_bindings']:
        if b['phase']!=phase:
            continue
        bindings.append(dict(conditional_world_id=WORLD,owner_id=PREFIX+b['owner'],
            part_id='composite',phases=[phase],components=[dict(component_id=c['id'],
                ui_share=c['share'],participation=c['participation'],
                members=[dict(state_id=STATES[c['state']],role=c['role'])]) for c in b['components']]))
    zeros={STATES[r['state']]:r for r in e['phase_zero_rules'] if r['phase']==phase}
    coverage={STATES[s]:dict(owner_coverage_complete=all(r['states'][i]!='U' for r in e['owner_phase_matrix'][phase]),
                             unresolved_owner_ids=[PREFIX+r['owner'] for r in e['owner_phase_matrix'][phase]
                                                   if r['states'][i]=='U']) for i,s in enumerate(CODES)}
    return bindings,zeros,coverage
