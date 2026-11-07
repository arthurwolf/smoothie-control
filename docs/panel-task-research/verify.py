#!/usr/bin/env python3
"""Check corpus reconciliation, offline resources and score invariants (no rendering claim)."""
from pathlib import Path
from html.parser import HTMLParser
import hashlib,json,math,re
from collections import defaultdict
from task_evidence import validate_task_evidence
from offline_citations import (local_primary_citations, is_local_primary_citation,
    local_original_image_bindings, is_local_original_image)
from build import validate_screen_demand_holds
ROOT=Path(__file__).resolve().parent
DOC=ROOT.parent/'panel-task-research.html'
def read(n):return json.loads((ROOT/n).read_text())
class Resources(HTMLParser):
    def __init__(self):super().__init__();self.refs=[]
    def handle_starttag(self,tag,attrs):
        for k,v in attrs:
            if k in ('src','href','poster') and v and not v.startswith('#'):self.refs.append((tag,k,v))
r=Resources();r.feed(DOC.read_text())
source_urls={source['url'] for ledger in ['screen-allocation-pilot.json', 'canonical-allocation.json']
             for item in read(ledger)['models'] for source in item['source_documents']
             if (source.get('url') or '').startswith(('https://','http://'))}
source_urls.update(source['url'] for source in read('profile-prevalence-evidence.json')['sources']
                   if source['url'].startswith('https://'))
local_sources=local_primary_citations(read('source-catalog.json'),ROOT.parent,
    primary_evidence=[row for task in read('tasks.json')['tasks'] for row in task.get('evidence',[])])
original_images=local_original_image_bindings(read('source-catalog.json'),read('image-manifest.json'),
    ROOT.parent,references=[ref for tag,key,ref in r.refs])
for tag,key,ref in r.refs:
    if tag=='a' and key=='href' and ref in source_urls:
        continue # Optional primary citations do not make offline runtime assets remote.
    if is_local_primary_citation(tag,key,ref,local_sources,ROOT.parent):
        continue # Declared local primary citations are optional links, not runtime assets.
    if is_local_original_image(tag,key,ref,original_images,ROOT.parent):
        continue # Historical images must match their manifest-owned canonical copies.
    assert not re.match(r'^[a-z]+:',ref) and not ref.startswith('//'),ref
    assert ref.startswith('panel-task-research/'),ref
    # Query and fragment identify a resource version or location, not a disk filename.
    assert (ROOT.parent/ref.partition('#')[0].partition('?')[0]).is_file(),ref
c=read('catalog.json');m=read('mapping.json');t=read('tasks.json');u=read('usage-model.json');sup=read('supplemental-model.json');scores=read('scores.json');audit=read('allocation-audit.json')
reconciliation_ids=[row['graph_id'] for row in u['corpus_reconciliation']]
assert len(set(reconciliation_ids))==len(reconciliation_ids), 'Duplicate usage reconciliation graph'
assert set(reconciliation_ids)=={row['id'] for row in c['interfaces']}, 'Usage reconciliation/catalogue identity drift'
assert u['validation']['corpus_graphs_reconciled']==len(reconciliation_ids), 'Stale usage reconciliation summary'
for name, expected in read('input-manifest.json').items():
    assert hashlib.sha256((ROOT/name).read_bytes()).hexdigest()==expected, 'Input drift: '+name
payload=(ROOT/'data.js').read_text().strip()
assert payload.startswith('window.PANEL_RESEARCH = ') or payload.startswith('window.PANEL_RESEARCH=')
embedded=json.loads(payload.split('=',1)[1].rstrip(';'))
for key, value in [('catalog',c),('tasks',t),('usage',u),('mapping',m),('scores',scores),('supplemental',sup),('allocation_audit',audit)]:
    assert embedded[key]==value, 'Viewer/download drift: '+key
by_identity={(s['interface_id'],s['screen_id']):s for s in c['screens']}
for correction in m.get('corrections',[]):
    screen=by_identity[correction['interface_id'],correction['screen_id']]
    assert (screen['category_id'],screen['type_id'])==(correction['category_id'],correction['type_id'])
source_identities={(s['interface_id'],s['screen_id']) for s in read('source-catalog.json')['screens']}
assert set(by_identity)==source_identities and len(c['screens'])==len(source_identities)
validate_task_evidence(t['tasks'], sup['canonical_task_models'])
manifest=read('image-manifest.json')
for ref,entry in manifest.items():
    b=(ROOT/ref).read_bytes();assert len(b)==entry['bytes'];assert hashlib.sha256(b).hexdigest()==entry['sha256']
    if ref.endswith('.svg'):
        text=b.decode();assert not re.search(r'<script\b',text,re.I),ref
        for x in re.findall(r'(?:href|src)=["\']([^"\']+)',text):assert x.startswith('#') or x.startswith('data:'),(ref,x)
assert len(u['scenarios'])==42
assert sum(len(s['timelines']) for s in u['scenarios'])==168
eligibility={(e['interface_id'],e['screen_id']):e for e in m.get('screen_eligibility',[])}
demand_holds=validate_screen_demand_holds(m,set(by_identity))
current_coverage=re.search(r'<p id="current-score-coverage">([^<]+)</p>',DOC.read_text())
assert current_coverage, 'Missing current score coverage outside publication history'
assert f"{len(scores)-sum(s['score'] is None for s in scores):,} of {len(scores):,} records currently have numeric proxies and {sum(s['score'] is None for s in scores):,} remain explicitly unscored" in current_coverage.group(1)
for s in scores:
    entity=by_identity[s['interface_id'],s['screen_id']]
    if entity.get('entity_kind')=='physical-reference':
        assert all(s.get(field) is None for field in ('score','screen_score','visits','panel_minutes','rank_low','rank_high')), 'Physical reference inherited numerical demand'
    rule=eligibility.get((s['interface_id'],s['screen_id']))
    hold=demand_holds.get((s['interface_id'],s['screen_id']))
    if hold:
        assert all(s.get(field) is None for field in ('score','screen_score','functional_type_proxy_score','score_low','score_high','visits','panel_minutes','rank_low','rank_high')), 'Unknown demand inherited numerical values'
        assert s['task_ids']==[] and s['demand_status']=='unknown'
        assert s['eligibility_status']=='held: unknown demand'
        assert hold['reason'] in s['unscored_reason']
    if rule and s['machine_id'] not in rule['machine_ids']:
        assert s['score'] is None and s['visits'] is None and s['panel_minutes'] is None
        assert s.get('machine_applicability_status',s['eligibility_status'])=='excluded by explicit module rule'
    assert s['screen_score'] is None and s['score_entity']=='functional_type_proxy'
    assert s['functional_type_proxy_score']==s['score']
    if s['score'] is not None:
        assert 0<=s['score_low']<=s['score']<=s['score_high']<=100.00001
        assert s['rank_low']<=s['rank_high']
        assert s['task_ids']
    else:assert s['visits'] is None and s['panel_minutes'] is None
for a in audit:
    assert all(math.isclose(a['allocated_panel_minutes'][i]+a['unresolved_panel_minutes'][i],a['total_model_panel_minutes'][i],rel_tol=1e-9,abs_tol=1e-6) for i in (0,1))
    assert all(a['allocated_panel_minutes'][i]<=a['total_model_panel_minutes'][i]+1e-6 for i in (0,1))
# Every recorded state receives all applicable machine/profile/phase records, including explicit unknowns.
recon={x['graph_id']:x['scenario_machine_ids'] for x in u['corpus_reconciliation']}
group=defaultdict(list)
for s in scores:group[(s['interface_id'],s['screen_id'])].append(s)
for s in c['screens']:
    assert len(group[s['interface_id'],s['screen_id']])==len(recon[s['interface_id']])*3*2
# Numerical zero is distinct from unknown; duplicated variants must inherit rather than multiply a type budget.
for a in audit:
    rows=[s for s in scores if s['interface_id']==a['interface_id'] and s['machine_id']+'--'+s['profile_id']==a['scenario_id'] and s['phase']==a['phase']]
    unique={s['type_id']:s for s in rows if s['score'] is not None}
    for i in (0,1):assert math.isclose(sum(s['panel_minutes'][i] for s in unique.values()),a['allocated_panel_minutes'][i],rel_tol=1e-9,abs_tol=1e-6)
current_images={screen['image']['src'].removeprefix('panel-task-research/') for screen in c['screens']}
assert current_images <= set(manifest), 'Current catalogue image missing from the retained asset manifest'
print(json.dumps({'type':'result','status':'pass','screens':len(c['screens']),'unique_images':len(current_images),'retained_image_assets':len(manifest),'canonical_tasks':len(t['tasks']),'scenarios':42,'timelines':168,'score_records':len(scores),'allocation_groups':len(audit),'rendering':'not exercised by this verifier; browser-acceptance.json records focused checks; full corpus acceptance remains unverified'}))
