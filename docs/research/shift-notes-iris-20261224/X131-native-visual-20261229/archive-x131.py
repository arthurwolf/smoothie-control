import pathlib,json,hashlib,yaml
d=pathlib.Path('docs/research/shift-notes-iris-20261224');r=d/'X131-native-visual-20261229';v=json.loads((r/'x131-native-visual-receipt.json').read_text());u=json.loads((r/'x131-native-routes.json').read_text())
assert len(v['records'])==16 and not v['errors'] and v['before']==v['after'] and len(u['records'])==30 and u['stable'] and not u['errors']
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
a=pathlib.Path('examples/interface-sets/laser/override-presets.yaml');b=d/'X131-presets-fallback-candidate.yaml'
aa,bb=yaml.safe_load(a.read_text()),yaml.safe_load(b.read_text())
def walk(n):
 if isinstance(n,dict):
  yield n
  for x in n.values():yield from walk(x)
 elif isinstance(n,list):
  for x in n:yield from walk(x)
count=0
for n in walk(aa):
 if any(c.get('id')=='unavailable-reason'for c in n.get('children',[])if isinstance(c,dict)):
  count+=1;n['layout']['justify']='center'
  for c in n['children']:
   if c['kind']=='button':c['layout']['grow']=0;c['layout']['max_height']=c['layout']['min_height']
assert count==7 and aa==bb
pairs=[]
for e in v['records']:
 assert sha(r/e['file'])==e['sha256']
 if e['version']!='before':continue
 f=next(x for x in v['records']if (x['width'],x['height'],x['mode'],x['version'])==(e['width'],e['height'],e['mode'],'after'))
 assert e['sha256']!=f['sha256']
 nn=next(n for n in f['frame']['nodes']if n['id']=='unavailable-reason')
 c=[n for n in f['frame']['nodes']if n['kind']=='button']
 assert all(n['bounds']==n['clip']for n in [nn]+c)
 pairs.append({'size':f'{e["width"]}×{e["height"]} {e["shape"]}','mode':e['mode'],'before':e['file'],'after':f['file'],'reason':nn['text'],'controls':[n.get('text')for n in c]})
q=pathlib.Path('docs/research/visual-proposal-coverage-2026-12-24/astra-proposals.jsonl');orig=next(x for x in map(json.loads,q.read_text().splitlines())if x['id']=='astra-131-5')
j={'original':orig,'scope':'Exact original presets fallback centering clause; 7 affected roots only, original action gates/title/exits preserved. 8 actual pairs at 5 sizes and 30 native fallback route checks.','source_before':sha(a),'source_candidate':sha(b),'pairs':pairs,'routes':30,'patch_check':True,'historical_coverage_delta':1}
(r/'visual-summary.json').write_text(json.dumps(j,indent=2))
h='''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>X131 · Override presets fallback</title><style>body{background:#10151d;color:#e2e8f0;font:16px/1.5 system-ui;max-width:2200px;margin:32px auto;padding:0 20px}a{color:#8dd1ff}section{background:#18212d;padding:18px;margin:24px 0;border-radius:8px}.pair{display:flex;gap:12px;flex-wrap:wrap}figure{margin:0;max-width:100%}img{max-width:100%;height:auto}</style><body><h1 id="ref-X131">X131 · Unavailable override presets fallback</h1><p>The separate Flow presets page now centers its unavailable reason and one compact Tools or Controller action, rather than filling the screen with an oversized action. Parameter title, conditional routes and fixed exits are unchanged.</p><p><strong>Not integrated.</strong> Eight matched native pairs at five sizes. All reason/action/exit controls fully visible after; 30 native synthetic route checks. No override or machine action.</p>'''
for i,e in enumerate(pairs,1):h+=f'<section id="ref-V{i}"><h2>V{i} · {e["size"]} · {e["mode"]}</h2><div class="pair"><figure><figcaption>Current</figcaption><img src="{e["before"]}"></figure><figure><figcaption>Proposed</figcaption><img src="{e["after"]}"></figure></div></section>'
h+='''<details><summary>Exact original and proof</summary><p>astra-131-5: center the short fallback reason with the existing conditional Tools or Controller navigation action. Original source and actual current bytes independently hashed.</p><ul><li><a href="visual-summary.json">Source, original proposal and geometry</a></li><li><a href="x131-native-visual-receipt.json">Actual native comparator</a></li><li><a href="x131-native-routes.json">30 local route checks</a></li><li><a href="../X131-presets-fallback-proposed.patch">Exact owner-unapplied patch</a></li></ul></details></body></html>'''
(r/'index.html').write_text(h)
rec=d/'reconciliation-2026-12-29-visual-coverage.json';k=json.loads(rec.read_text());i=orig['id'];assert i not in k['original_ids_union'] and len(k['original_ids_union'])==k['matched_original_total']==117;assert sha(q)==k['original_inventory_sha256']
rel='shift-notes-iris-20261224/X131-native-visual-20261229/'
k['new_distinct_original_ids'][i]={'original_screen':orig['screen'],'original_proposal':orig['proposal'],'matched_scope':'Exact centered fallback reason of distinct Laser override-presets screen, one conditional Tools/Controller action, unchanged title/exits/gates; 8 actual changed pairs at 5 sizes and 30 synthetic local route checks. No dispatch or owner integration.','visual_review':rel+'index.html','receipt':rel+'x131-native-visual-receipt.json','receipt_sha256':sha(r/'x131-native-visual-receipt.json')}
k['original_ids_union'][i]=[rel+'x131-native-visual-receipt.json'];k['matched_original_total']=len(k['original_ids_union']);assert k['matched_original_total']==118;rec.write_text(json.dumps(k,indent=2)+'\n')
print(sha(r/'visual-summary.json'),sha(d/'X131-presets-fallback-proposed.patch'),sha(rec))
