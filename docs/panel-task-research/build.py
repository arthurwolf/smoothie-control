#!/usr/bin/env python3
"""Regenerate the offline research data and auditable scenario scores."""
import argparse, hashlib, json, math
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent

def read(name):
    return json.loads((ROOT / name).read_text())

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--verify-only', action='store_true', help='Validate inputs and owned images without regenerating outputs')
    args = parser.parse_args()
    catalog, tasks, usage, mapping = [read(n) for n in ('source-catalog.json','tasks.json','usage-model.json','mapping.json')]
    supplemental = read('supplemental-model.json')
    screens = catalog['screens']
    keys = {(s['interface_id'],s['screen_id']) for s in screens}
    assert len(keys) == len(screens) == catalog['coverage']['source_screens']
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
        available={s['type_id'] for s in members}
        for scenario in usage['scenarios']:
            if scenario['machine_id'] not in reconciliation[interface]:continue
            for phase in ('steady-state','setup'):
                values={t:{'visits':[0.,0.],'panel_minutes':[0.,0.],'task_ids':set()} for t in available}
                rows=[r for p,rr in scenario['timelines'].items() if (p=='setup')==(phase=='setup') for r in rr]
                covered={x for row in rows for m in mapping['timeline_tasks'] if m['usage_task_id']==row['task_id'] for x in m['canonical_task_ids']}
                supplemental_rows=[]
                for model in supplemental['canonical_task_models']:
                    if model['task_id'] in covered or scenario['machine_id'] not in model['machine_ids'] or ((model['phase']=='setup') != (phase=='setup')):continue
                    profile=model['profiles'][scenario['user_profile_id']]
                    overrides=model.get('machine_profile_overrides',{}).get(scenario['machine_id'],{})
                    if isinstance(overrides,dict): profile={**profile,**overrides.get(scenario['user_profile_id'],{})}
                    supplemental_rows.append({'task_id':'canonical:'+model['task_id'],'canonical_id':model['task_id'],'screen_type_tags':[],'occurrences_per_30_days':profile['frequency'],'occurrences_per_commissioning_episode':profile.get('commissioning_episode_count',[1,1]),'active_minutes_per_occurrence':profile['minutes'],'panel_fraction_range':profile['panel_fraction']})
                rows=rows+supplemental_rows
                unmapped=[];total_panel=[0.,0.];allocated_panel=[0.,0.]
                for row in rows:
                    tags=set(row['screen_type_tags'])
                    matched=[t for t in available if (row.get('canonical_id') in type_mapping[t].get('canonical_task_ids',[]) if row.get('canonical_id') else tags.intersection(type_mapping[t].get('usage_tags',[])))]
                    if row['panel_fraction_range'][1]==0:matched=[]
                    freq=row.get('occurrences_per_commissioning_episode',[1,1]) if phase=='setup' else row['occurrences_per_30_days']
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
                    t=screen['type_id'];v=values[t];mapped=bool(v['task_ids']);bounds=variants.get(t,[])
                    scores.append({'interface_id':interface,'screen_id':screen['screen_id'],'type_id':t,'machine_id':scenario['machine_id'],'profile_id':scenario['user_profile_id'],'phase':phase,'screen_score':None,'screen_score_status':'Unresolved: no canonical-state route or encounter allocation','functional_type_proxy_score':round(bounds[7],2) if mapped else None,'score_entity':'functional_type_proxy','score':round(bounds[7],2) if mapped else None,'score_low':round(min(bounds),2) if mapped else None,'score_high':round(max(bounds),2) if mapped else None,'rank_low':min(ranks[t]) if mapped else None,'rank_high':max(ranks[t]) if mapped else None,'visits':v['visits'] if mapped else None,'panel_minutes':v['panel_minutes'] if mapped else None,'unscored_reason':None if mapped else 'No applicable positive panel-demand mapping in this phase; support transitions and variant choice remain unknown.', 'task_ids':sorted(v['task_ids']),'critical':type_mapping[t].get('critical'),'basis':'Conditional functional-type proxy inherited by this variant; equal allocation across matched types, not measured per-screen use. Unmapped means unknown, not zero. Fixed high-envelope denominators within this interface/scenario/phase.','mappings':type_mapping[t]})
                assert all(allocated_panel[i]<=total_panel[i]+1e-7 for i in (0,1))
                audit.append({'interface_id':interface,'scenario_id':scenario['id'],'phase':phase,'total_model_panel_minutes':total_panel,'allocated_panel_minutes':allocated_panel,'unresolved_panel_minutes':[total_panel[i]-allocated_panel[i] for i in (0,1)],'allocation_entity':'functional_type; not individual screen variants','unmapped_usage_tasks':unmapped,'scored_types':len(variants),'available_types':len(available),'normalizers_log1p_high':denominators})
    summary={'screens':len(screens),'interfaces':len(interface_screens),'screen_types':len(types),'tasks':len(tasks['tasks']),'scenarios':len(usage['scenarios']),'timelines':sum(len(s['timelines']) for s in usage['scenarios']),'score_records':len(scores),'unscored_records':sum(s['score'] is None for s in scores),'classification_corrections':len(corrected),'prevalence':'unknown','score_scope':'Within-interface functional-type scenario proxy; not a population estimate or navigation prescription','visit_allocation':'One analytical panel interaction budget per task, equally shared over matched distinct types; actual visits per task are unknown.','bounds':'Sensitivity envelope over frequency/time endpoints and frequency weights0.3/0.65/0.9; not statistical confidence.','rank_scope':'Ranks compare functional types, not duplicated variant nodes.','setup':'Commissioning episode kept separate from30-day steady state.','asset_manifest':'image-manifest.json','task_model_integration':'Composite timeline rows plus supplemental canonical tasks not already represented in that phase; physical-only tasks contribute no panel attention.'}
    data={'catalog':catalog,'tasks':tasks,'usage':usage,'mapping':mapping,'scores':scores,'summary':summary,'allocation_audit':audit,'supplemental':supplemental}
    for name,value in [('scores.json',scores),('allocation-audit.json',audit),('summary.json',summary)]:
        (ROOT/name).write_text(json.dumps(value,ensure_ascii=False,separators=(',',':')))
    (ROOT/'data.js').write_text('window.PANEL_RESEARCH = '+json.dumps(data,ensure_ascii=False,separators=(',',':')).replace('<','\\u003c')+';\n')
    print(json.dumps({'type':'result',**summary}))

if __name__=='__main__':main()
