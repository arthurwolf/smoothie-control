import pathlib,json,hashlib,yaml
d=pathlib.Path('docs/research/shift-notes-iris-20261224');r=d/'X162-native-visual-20261229';v=json.loads((r/'x162-native-visual-receipt.json').read_text());u=json.loads((r/'x162-native-routes.json').read_text())
assert len(v['records'])==16 and not v['errors'] and v['before']==v['after'] and len(u['records'])==48 and u['stable'] and not u['errors']
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
a=pathlib.Path('examples/interface-sets/lathe/observe-axis.yaml');b=d/'X162-observe-axis-fallback-candidate.yaml'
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
 if e['mode']=='present':assert e['sha256']==f['sha256']; reason=None
 else:
  assert e['sha256']!=f['sha256']
  nn=next(n for n in f['frame']['nodes']if n['id']=='unavailable-reason');c=[n for n in f['frame']['nodes']if n['kind']=='button']
  assert all(n['bounds']==n['clip']for n in [nn]+c)
  reason=nn['text']
 pairs.append({'size':f'{e["width"]}×{e["height"]} {e["shape"]}','mode':e['mode'],'before':e['file'],'after':f['file'],'reason':reason,'pixel_equal':e['sha256']==f['sha256']})
q=pathlib.Path('docs/research/visual-proposal-coverage-2026-12-24/astra-proposals.jsonl');orig=next(x for x in map(json.loads,q.read_text().splitlines())if x['id']=='astra-162-5')
j={'original':orig,'scope':'Exact original unavailable observation fallback center, 7 roots only; existing waiting/absent reason, Machine status and return, requested axis preserved. One resolved axis current/candidate identical. 8 pairs and 48 offline synthetic route/readout checks.','source_before':sha(a),'source_candidate':sha(b),'pairs':pairs,'routes':48,'patch_check':True,'historical_coverage_delta':1}
(r/'visual-summary.json').write_text(json.dumps(j,indent=2))
h='''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>X162 · Axis observation unavailable</title><style>body{background:#10151d;color:#e2e8f0;font:16px/1.5 system-ui;max-width:2200px;margin:32px auto;padding:0 20px}a{color:#8dd1ff}section{background:#18212d;padding:18px;margin:24px 0;border-radius:8px}.pair{display:flex;gap:12px;flex-wrap:wrap}figure{margin:0;max-width:100%}img{max-width:100%;height:auto}</style><body><h1 id="ref-X162">X162 · Unavailable axis observation</h1><p>The unavailable Z observation now centers the existing waiting or absent-axis message and one compact Machine status link. A resolved axis still uses the real observation screen even if a particular frame lacks a reading.</p><p><strong>Not integrated.</strong> Eight actual native pairs at six sizes, one resolved-axis pair pixel-identical; 48 native synthetic route and return/readout separation checks. Only local status navigation was exercised, no jog or real controller.</p>'''
for i,e in enumerate(pairs,1):h+=f'<section id="ref-V{i}"><h2>V{i} · {e["size"]} · {e["mode"]}</h2><div class="pair"><figure><figcaption>Current</figcaption><img src="{e["before"]}"></figure><figure><figcaption>Proposed</figcaption><img src="{e["after"]}"></figure></div></section>'
h+='''<details><summary>Original proposal and exact evidence</summary><p>astra-162-5: center waiting or unavailable explanation and existing Machine status push when the axis cannot be resolved, preserve the named task and exits. No substitutions for individual missing frame readings.</p><ul><li><a href="visual-summary.json">Source and exact original mapping</a></li><li><a href="x162-native-visual-receipt.json">Native actual comparator</a></li><li><a href="x162-native-routes.json">48 route/return and resolved-missing-reading cases</a></li><li><a href="../X162-observe-axis-fallback-proposed.patch">Exact owner-unapplied patch</a></li></ul></details></body></html>'''
(r/'index.html').write_text(h)
rec=d/'reconciliation-2026-12-29-visual-coverage.json';k=json.loads(rec.read_text());i=orig['id'];assert i not in k['original_ids_union'] and len(k['original_ids_union'])==k['matched_original_total']==118;assert sha(q)==k['original_inventory_sha256']
rel='shift-notes-iris-20261224/X162-native-visual-20261229/'
k['new_distinct_original_ids'][i]={'original_screen':orig['screen'],'original_proposal':orig['proposal'],'matched_scope':'Exact centered unavailable/waiting axis reason and Machine status action of Lathe observe-axis; 7 fallback-only actual changed pairs, resolved axis unchanged, 48 native local status return and individual missing-readout separation checks. No transport or owner integration.','visual_review':rel+'index.html','receipt':rel+'x162-native-visual-receipt.json','receipt_sha256':sha(r/'x162-native-visual-receipt.json')}
k['original_ids_union'][i]=[rel+'x162-native-visual-receipt.json'];k['matched_original_total']=len(k['original_ids_union']);assert k['matched_original_total']==119;rec.write_text(json.dumps(k,indent=2)+'\n')
print(sha(r/'visual-summary.json'),sha(d/'X162-observe-axis-fallback-proposed.patch'),sha(rec))
