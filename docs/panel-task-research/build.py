#!/usr/bin/env python3
"""Regenerate the offline research data and auditable scenario scores."""
import argparse, hashlib, json, math, re
from collections import defaultdict
from pathlib import Path
from task_evidence import validate_task_evidence

ROOT = Path(__file__).resolve().parent

def read(name):
    return json.loads((ROOT / name).read_text())

def effective_profile(model, machine_id, profile_id):
    profile = model['profiles'][profile_id]
    overrides = model.get('machine_profile_overrides', {}).get(machine_id, {})
    if isinstance(overrides, dict):
        profile = {**profile, **overrides.get(profile_id, {})}
    return profile

def validate_commissioning_counts(supplemental):
    # Validate even owners covered by composites, before verification or writes.
    for model in supplemental['canonical_task_models']:
        if model['phase'] != 'setup':
            continue
        for machine_id in model['machine_ids']:
            for profile_id in model['profiles']:
                profile = effective_profile(model, machine_id, profile_id)
                pair = profile.get('commissioning_episode_count')
                valid = (isinstance(pair, (list, tuple)) and len(pair) == 2
                         and all(isinstance(value, (int, float))
                                 and not isinstance(value, bool)
                                 and math.isfinite(value) for value in pair)
                         and 0 <= pair[0] <= pair[1])
                assert valid, ('Invalid or missing explicit commissioning count: '
                               + model['task_id'] + '/' + machine_id + '/' + profile_id)

def validate_owner_phases(tasks, supplemental):
    validate_task_evidence(tasks['tasks'], supplemental['canonical_task_models'])
    canonical = {task['id']: task for task in tasks['tasks']}
    for owner in supplemental['canonical_task_models']:
        task = canonical.get(owner['task_id'])
        assert task is not None and owner['phase'] in task['phases'], ('Supplemental owner phase contradicts canonical task: ' + owner['task_id'] + '/' + owner['phase'])


def apply_entity_kind_overrides(screens, mapping):
    """Overlay evidence-backed identity decisions without discarding source records."""
    identities = {(s['interface_id'], s['screen_id']) for s in screens}
    for screen in screens:
        screen['entity_kind'] = 'screen-state'
        screen['entity_kind_review_status'] = 'legacy-unverified'
    for field in ('entity_kind_overrides', 'attention_surface_overrides'):
        seen = set()
        for row in mapping.get(field, []):
            identity = (row['interface_id'], row['screen_id'])
            assert identity in identities and identity not in seen, 'Invalid or duplicate entity override'
            seen.add(identity)
            evidence = row.get('evidence') if field == 'entity_kind_overrides' else row.get('attention_surface', {}).get('evidence')
            assert evidence and all(e.get('source') and e.get('locator') for e in evidence), 'Uncited entity override'
            screen = next(s for s in screens if (s['interface_id'], s['screen_id']) == identity)
            if field == 'attention_surface_overrides':
                surface = row['attention_surface']
                assert surface.get('kind') == 'external' and surface.get('owner_interface_id'), 'Invalid external attention surface'
                screen['attention_surface'] = surface
                continue
            assert row['entity_kind'] == 'physical-reference' and row.get('review_status') and row.get('reason'), 'Invalid entity decision'
            screen.update(entity_kind=row['entity_kind'], entity_kind_review_status=row['review_status'],
                          entity_kind_reason=row['reason'], entity_kind_evidence=evidence)


def proxy_exclusion_reason(screen):
    if screen.get('entity_kind') == 'physical-reference':
        return 'Not applicable: physical reference, not a rendered screen state.'
    surface = screen.get('attention_surface', {})
    if surface.get('kind') == 'external' and surface.get('owner_interface_id') != screen['interface_id']:
        return 'Not applicable: attention belongs to an external phone/computer surface, not this interface.'
    return None


def validate_screen_demand_holds(mapping, identities):
    """Keep unmeasured screen demand separate from machine applicability."""
    rows = mapping.get('screen_demand_holds', [])
    assert isinstance(rows, list), 'Invalid screen demand hold list'
    holds = {}
    for row in rows:
        assert isinstance(row, dict), 'Invalid screen demand hold record'
        assert all(isinstance(row.get(key), str) and row[key].strip()
                   for key in ('interface_id', 'screen_id', 'reason')), 'Invalid screen demand hold identity/reason'
        identity = (row['interface_id'], row['screen_id'])
        assert identity in identities and identity not in holds, 'Missing or duplicate screen demand hold identity'
        assert row.get('status') == 'unknown', 'Invalid screen demand hold status'
        holds[identity] = row
    return holds


def proxy_members(screens, machine_id, eligibility, demand_holds=None):
    demand_holds = demand_holds or {}
    return [s for s in screens if not proxy_exclusion_reason(s)
            and (s['interface_id'], s['screen_id']) not in demand_holds
            and machine_id in eligibility.get((s['interface_id'], s['screen_id']),
                                             {'machine_ids': [machine_id]})['machine_ids']]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true', help='Validate inputs and owned images without regenerating outputs')
    parser.add_argument('--data-only', action='store_true', help='Regenerate derived data without reading or changing the historical HTML publication')
    args = parser.parse_args()
    catalog, tasks, usage, mapping = [read(n) for n in ('source-catalog.json','tasks.json','usage-model.json','mapping.json')]
    supplemental = read('supplemental-model.json')
    validate_commissioning_counts(supplemental)
    validate_owner_phases(tasks, supplemental)
    screens = catalog['screens']
    apply_entity_kind_overrides(screens, mapping)
    keys = {(s['interface_id'],s['screen_id']) for s in screens}
    assert len(keys) == len(screens) == catalog['coverage']['source_screens']
    demand_holds = validate_screen_demand_holds(mapping, keys)
    categories = {c['id']: {t['id'] for t in c['types']} for c in catalog['categories']}
    types = set().union(*categories.values())
    canonical_ids = {t['id'] for t in tasks['tasks']}
    assert len(canonical_ids) == len(tasks['tasks'])
    timeline_ids = {r['task_id'] for scenario in usage['scenarios'] for rows in scenario['timelines'].values() for r in rows}
    assert timeline_ids == {m['usage_task_id'] for m in mapping['timeline_tasks']}
    assert all(set(m['canonical_task_ids']) <= canonical_ids for m in mapping['timeline_tasks'])
    for scenario in usage['scenarios']:
        for rows in scenario['timelines'].values():
            for row in rows:
                for key in ('occurrences_per_30_days','active_minutes_per_occurrence','panel_fraction_range'):
                    pair=row[key]; assert len(pair)==2 and 0 <= pair[0] <= pair[1]
                assert row['panel_fraction_range'][1] <= 1
    if (ROOT/'input-manifest.json').exists():
        for name, expected in read('input-manifest.json').items():
            assert hashlib.sha256((ROOT/name).read_bytes()).hexdigest()==expected, 'Input drift: '+name
    type_mapping = {m['type_id']:m for m in mapping['screen_types']}
    eligibility={(e['interface_id'],e['screen_id']):e for e in mapping.get('screen_eligibility',[])}
    assert set(eligibility)<=keys
    assert types == set(type_mapping), (types-set(type_mapping),set(type_mapping)-types)
    for name, entry in read('image-manifest.json').items():
        content=(ROOT/name).read_bytes()
        assert hashlib.sha256(content).hexdigest()==entry['sha256']
    corrected = {(c['interface_id'],c['screen_id']):c for c in mapping.get('corrections',[])}
    for s in screens:
        c=corrected.get((s['interface_id'],s['screen_id']))
        if c:
            s['category_id'],s['type_id']=c['category_id'],c['type_id']
            s['rationale'] += ' Independent semantic correction: '+c['reason']
        assert s['type_id'] in categories[s['category_id']]
        assert (ROOT.parent/s['image']['src']).is_file()
    if args.verify_only:
        print(json.dumps({'type':'result','screens':len(screens),'images':len(read('image-manifest.json')),'types':len(types),'status':'valid'}));return
    (ROOT/'catalog.json').write_text(json.dumps(catalog,ensure_ascii=False,indent=2)+'\n')
    interface_screens=defaultdict(list)
    for s in screens:interface_screens[s['interface_id']].append(s)
    reconciliation={x['graph_id']:x['scenario_machine_ids'] for x in usage['corpus_reconciliation']}
    assert set(interface_screens)==set(reconciliation)
    scores=[];audit=[]
    for interface, members in interface_screens.items():
        available={s['type_id'] for s in members if not proxy_exclusion_reason(s) and (interface,s['screen_id']) not in demand_holds}
        for scenario in usage['scenarios']:
            if scenario['machine_id'] not in reconciliation[interface]:continue
            for phase in ('steady-state','setup'):
                eligible_members=proxy_members(members, scenario['machine_id'], eligibility, demand_holds)
                eligible_types={s['type_id'] for s in eligible_members}
                values={t:{'visits':[0.,0.],'panel_minutes':[0.,0.],'task_ids':set()} for t in available}
                rows=[r for p,rr in scenario['timelines'].items() if (p=='setup')==(phase=='setup') for r in rr]
                covered={x for row in rows for m in mapping['timeline_tasks'] if m['usage_task_id']==row['task_id'] for x in m['canonical_task_ids']}
                supplemental_rows=[]
                for model in supplemental['canonical_task_models']:
                    if model['task_id'] in covered or scenario['machine_id'] not in model['machine_ids'] or ((model['phase']=='setup') != (phase=='setup')):continue
                    profile=effective_profile(model,scenario['machine_id'],scenario['user_profile_id'])
                    if phase=='setup':
                        assert 'commissioning_episode_count' in profile, 'Missing explicit commissioning count: '+model['task_id']
                    supplemental_rows.append({'task_id':'canonical:'+model['task_id'],'canonical_id':model['task_id'],'screen_type_tags':[],'occurrences_per_30_days':profile['frequency'],'occurrences_per_commissioning_episode':profile.get('commissioning_episode_count'),'active_minutes_per_occurrence':profile['minutes'],'panel_fraction_range':profile['panel_fraction']})
                rows=rows+supplemental_rows
                unmapped=[];total_panel=[0.,0.];allocated_panel=[0.,0.]
                for row in rows:
                    tags=set(row['screen_type_tags'])
                    matched=[t for t in eligible_types if (row.get('canonical_id') in type_mapping[t].get('canonical_task_ids',[]) if row.get('canonical_id') else tags.intersection(type_mapping[t].get('usage_tags',[])))]
                    if row['panel_fraction_range'][1]==0:matched=[]
                    freq=row['occurrences_per_commissioning_episode'] if phase=='setup' else row['occurrences_per_30_days']
                    panel=row['panel_fraction_range'];duration=row['active_minutes_per_occurrence']
                    budget=[freq[i]*panel[i]*duration[i] for i in (0,1)]
                    for i in (0,1):total_panel[i]+=budget[i]
                    if not matched:
                        unmapped.append(row['task_id']);continue
                    # An explicit equal-share analytical allocation conserves task panel time.
                    # Repeated screen variants inherit a type proxy, never additional task time.
                    for t in matched:
                        v=values[t];v['task_ids'].add(row['task_id'])
                        for i in (0,1):
                            v['visits'][i]+=freq[i]/len(matched)
                            v['panel_minutes'][i]+=budget[i]/len(matched)
                    for i in (0,1):allocated_panel[i]+=budget[i]
                denominators={k:max((math.log1p(v[k][1]) for v in values.values()),default=0) for k in ('visits','panel_minutes')}
                variants={}
                for t,v in values.items():
                    if not v['task_ids']:continue
                    def score(endpoint,weight):
                        components=[]
                        for k in ('visits','panel_minutes'):
                            raw=v[k][endpoint] if endpoint in (0,1) else sum(v[k])/2
                            components.append(math.log1p(raw)/denominators[k] if denominators[k] else 0.)
                        return 100*(weight*components[0]+(1-weight)*components[1])
                    variants[t]=[score(e,w) for e in (0,1,2) for w in (.3,.65,.9)]
                ranks=defaultdict(list)
                for index in range(9):
                    ordering=sorted(variants,key=lambda t:(-variants[t][index],t))
                    for rank,t in enumerate(ordering,1):ranks[t].append(rank)
                for screen in members:
                    t=screen['type_id'];v=values.get(t,{'visits':[0.,0.],'panel_minutes':[0.,0.],'task_ids':set()});entity_reason=proxy_exclusion_reason(screen);eligible=not entity_reason and scenario['machine_id'] in eligibility.get((interface,screen['screen_id']),{'machine_ids':[scenario['machine_id']]})['machine_ids'];mapped=eligible and bool(v['task_ids']);bounds=variants.get(t,[]) if eligible else []
                    scores.append({'interface_id':interface,'screen_id':screen['screen_id'],'type_id':t,'machine_id':scenario['machine_id'],'profile_id':scenario['user_profile_id'],'phase':phase,'screen_score':None,'entity_kind':screen['entity_kind'],'entity_kind_review_status':screen['entity_kind_review_status'],'attention_surface':screen.get('attention_surface'),'screen_score_status':entity_reason or 'Unresolved: no canonical-state route or encounter allocation','functional_type_proxy_score':round(bounds[7],2) if mapped else None,'score_entity':'functional_type_proxy','score':round(bounds[7],2) if mapped else None,'score_low':round(min(bounds),2) if mapped else None,'score_high':round(max(bounds),2) if mapped else None,'rank_low':min(ranks[t]) if mapped else None,'rank_high':max(ranks[t]) if mapped else None,'visits':v['visits'] if mapped else None,'panel_minutes':v['panel_minutes'] if mapped else None,'eligibility_status':'excluded by entity/surface contract' if entity_reason else 'eligible under explicit module rule' if (interface,screen['screen_id']) in eligibility and eligible else 'excluded by explicit module rule' if not eligible else 'graph-level conditional applicability; node options/version unverified','unscored_reason':entity_reason or (None if mapped else 'Excluded: recorded printing-module screen does not belong to this machine scenario.' if not eligible else 'No applicable positive panel-demand mapping in this phase; support transitions and variant choice remain unknown.'), 'task_ids':sorted(v['task_ids']) if not entity_reason else [],'critical':type_mapping[t].get('critical'),'basis':'Conditional functional-type proxy inherited by this variant; equal allocation across matched types, not measured per-screen use. Unmapped means unknown, not zero. Fixed high-envelope denominators within this interface/scenario/phase.','mappings':type_mapping[t]})
                    hold = demand_holds.get((interface, screen['screen_id']))
                    if hold:
                        # A documentary hold cannot inherit another variant's type demand.
                        scores[-1].update({field: None for field in (
                            'screen_score', 'functional_type_proxy_score', 'score', 'score_low',
                            'score_high', 'rank_low', 'rank_high', 'visits', 'panel_minutes')})
                        reason = 'Unknown demand: ' + hold['reason']
                        scores[-1].update(task_ids=[], demand_status='unknown',
                            machine_applicability_status=scores[-1]['eligibility_status'],
                            eligibility_status='held: unknown demand',
                            screen_score_status=reason, unscored_reason=reason,
                            basis='Documentary state retained; task ownership, visits and attention demand remain unknown. No proxy allocation.')
                assert all(allocated_panel[i]<=total_panel[i]+1e-7 for i in (0,1))
                audit.append({'interface_id':interface,'scenario_id':scenario['id'],'phase':phase,'total_model_panel_minutes':total_panel,'allocated_panel_minutes':allocated_panel,'unresolved_panel_minutes':[total_panel[i]-allocated_panel[i] for i in (0,1)],'allocation_entity':'functional_type; not individual screen variants','unmapped_usage_tasks':unmapped,'scored_types':len(variants),'available_types':len(available),'normalizers_log1p_high':denominators})
    summary={'screens':len(screens),'entity_kind_counts':{kind:sum(s['entity_kind']==kind for s in screens) for kind in sorted({s['entity_kind'] for s in screens})},'entity_kind_unverified_records':sum(s['entity_kind_review_status']=='legacy-unverified' for s in screens),'external_attention_surface_records':sum(s.get('attention_surface',{}).get('kind')=='external' for s in screens),'interfaces':len(interface_screens),'screen_types':len(types),'tasks':len(tasks['tasks']),'scenarios':len(usage['scenarios']),'timelines':sum(len(s['timelines']) for s in usage['scenarios']),'score_records':len(scores),'unscored_records':sum(s['score'] is None for s in scores),'classification_corrections':len(corrected),'prevalence':'unknown','score_scope':'Within-interface functional-type scenario proxy; not a population estimate or navigation prescription','visit_allocation':'One analytical panel interaction budget per task, equally shared over matched distinct types; actual visits per task are unknown.','bounds':'Sensitivity envelope over frequency/time endpoints and frequency weights0.3/0.65/0.9; not statistical confidence.','rank_scope':'Ranks compare functional types, not duplicated variant nodes.','setup':'Commissioning episode kept separate from30-day steady state.','asset_manifest':'image-manifest.json','task_model_integration':'Composite timeline rows plus supplemental canonical tasks not already represented in that phase; physical-only tasks contribute no panel attention.'}
    data={'catalog':catalog,'tasks':tasks,'usage':usage,'mapping':mapping,'scores':scores,'summary':summary,'allocation_audit':audit,'supplemental':supplemental}
    # Display task-only assumptions without promoting unknown panel fractions into owners.
    if (ROOT/'cnc-fluid-analytical-scenarios.json').is_file():
        data['fluid_task_scenarios'] = read('cnc-fluid-analytical-scenarios.json')
    data['classification_review'] = read('classification-review-coverage.json')
    hypothetical_path = ROOT/'hypothetical-results.json'
    if hypothetical_path.exists():
        hypothetical = read('hypothetical-results.json')
        for name, digest in hypothetical['input_sha256'].items():
            assert hashlib.sha256((ROOT/name).read_bytes()).hexdigest() == digest, 'Stale hypothetical input: '+name
        # Separate configuration scripts work offline without file-protocol fetch.
        # Do not parse every controller's sensitivity ledger on initial page load.
        chunks = ROOT/'hypothetical-configurations'
        chunks.mkdir(exist_ok=True)
        grouped = defaultdict(list)
        for scope in hypothetical['scopes']:
            grouped[scope['scope']['configuration_id']].append(
                {key:value for key,value in scope.items() if key != 'case_results'})
        scope_files = {}
        for configuration_id, scopes in grouped.items():
            filename = hashlib.sha256(configuration_id.encode()).hexdigest()[:16]+'.js'
            scope_files[configuration_id] = 'panel-task-research/hypothetical-configurations/'+filename
            payload = json.dumps(scopes,ensure_ascii=False,separators=(',',':'),allow_nan=False).replace('<','\\u003c')
            key = json.dumps(configuration_id)
            (chunks/filename).write_text('window.PANEL_HYPOTHETICAL_SCOPES ??= {};\nwindow.PANEL_HYPOTHETICAL_SCOPES['+key+'] = '+payload+';\n')
        data['hypothetical'] = {key:value for key,value in hypothetical.items() if key not in ('scopes','accounting_audit')}
        data['hypothetical']['scopes'] = [{key:value for key,value in scope.items() if key not in ('results','case_results')} for scope in hypothetical['scopes']]
        data['hypothetical']['scope_files'] = scope_files
    for name,value in [('scores.json',scores),('allocation-audit.json',audit),('summary.json',summary)]:
        (ROOT/name).write_text(json.dumps(value,ensure_ascii=False,separators=(',',':')))
    (ROOT/'data.js').write_text('window.PANEL_RESEARCH = '+json.dumps(data,ensure_ascii=False,separators=(',',':')).replace('<','\\u003c')+';\n')
    if not args.data_only:
        document=ROOT.parent/'panel-task-research.html'
        text=document.read_text()
        count_text=f"{len(scores)-summary['unscored_records']:,} of {len(scores):,} records currently have numeric proxies and {summary['unscored_records']:,} remain explicitly unscored"
        # Historical chapters record their contemporary counts verbatim.
        introduction, chapter_marker, history=text.partition('<details class="chapter"')
        introduction, replacements=re.subn(r'[\d,]+ of [\d,]+ records currently have numeric proxies and [\d,]+ remain explicitly unscored', count_text, introduction)
        assert replacements==1, 'Missing unique score-coverage paragraph'
        document.write_text(introduction+chapter_marker+history)
    print(json.dumps({'type':'result',**summary}))

if __name__=='__main__':main()
