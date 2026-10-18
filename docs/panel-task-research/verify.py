#!/usr/bin/env python3
"""Check corpus reconciliation, offline resources and score invariants (no rendering claim)."""
from pathlib import Path
from html.parser import HTMLParser
import hashlib,json,math,re
from collections import defaultdict
ROOT=Path(__file__).resolve().parent
DOC=ROOT.parent/'panel-task-research.html'
def read(n):return json.loads((ROOT/n).read_text())
class Resources(HTMLParser):
    def __init__(self):super().__init__();self.refs=[]
    def handle_starttag(self,tag,attrs):
        for k,v in attrs:
            if k in ('src','href','poster') and v and not v.startswith('#'):self.refs.append((tag,k,v))
r=Resources();r.feed(DOC.read_text())
for tag,key,ref in r.refs:
    assert not re.match(r'^[a-z]+:',ref) and not ref.startswith('//'),ref
    assert ref.startswith('panel-task-research/'),ref
    assert (ROOT.parent/ref).is_file(),ref
c=read('catalog.json');m=read('mapping.json');t=read('tasks.json');u=read('usage-model.json');sup=read('supplemental-model.json');scores=read('scores.json');audit=read('allocation-audit.json')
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
assert len({(s['interface_id'],s['screen_id']) for s in c['screens']})==2077
assert {t['id'] for t in t['tasks']}=={x['task_id'] for x in sup['canonical_task_models']}
manifest=read('image-manifest.json')
for ref,entry in manifest.items():
    b=(ROOT/ref).read_bytes();assert len(b)==entry['bytes'];assert hashlib.sha256(b).hexdigest()==entry['sha256']
    if ref.endswith('.svg'):
        text=b.decode();assert not re.search(r'<script\b',text,re.I),ref
        for x in re.findall(r'(?:href|src)=["\']([^"\']+)',text):assert x.startswith('#') or x.startswith('data:'),(ref,x)
assert len(u['scenarios'])==42
assert sum(len(s['timelines']) for s in u['scenarios'])==168
for s in scores:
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
print(json.dumps({'type':'result','status':'pass','screens':2077,'unique_images':len(manifest),'canonical_tasks':148,'scenarios':42,'timelines':168,'score_records':len(scores),'allocation_groups':len(audit),'rendering':'unverified: browser file protocol security gate rejected local document; no workaround attempted'}))
