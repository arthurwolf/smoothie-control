import pathlib,json,hashlib,yaml,sys
num,family,clause=sys.argv[1:]
key='X'+num;low='x'+num;origid='astra-'+num+'-'+clause
d=pathlib.Path('docs/research/shift-notes-iris-20261224');r=d/(key+'-native-visual-20261229');v=json.loads((r/(low+'-native-visual-receipt.json')).read_text());u=json.loads((r/(low+'-native-routes.json')).read_text())
assert len(v['records'])==48 and not v['errors'] and v['before']==v['after'] and len(u['records'])==48 and u['stable'] and not u['errors']
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
a=pathlib.Path('examples/interface-sets')/family/'switches.yaml';b=d/(key+'-switches-empty-candidate.yaml')
aa,bb=yaml.safe_load(a.read_text()),yaml.safe_load(b.read_text())
def walk(n):
 if isinstance(n,dict):
  yield n
  for x in n.values():yield from walk(x)
 elif isinstance(n,list):
  for x in n:yield from walk(x)
def events(s):return [n['events']for n in walk(s)if 'events'in n]
root=aa['root'];body=next(n for n in walk(root)if n.get('id')=='n5');sr=next(c for c in body['children']if c.get('id')=='switch_rows');em=next(c for c in sr['children']if c.get('id')=='device_list_status');sr['children'].remove(em);body['children'].append(em)
compact=bb['variants'].pop();assert aa==bb and compact['when']=='!(((len(machine.devices.switch) ?? 0) > 0))'
assert not any(n.get('repeat')for n in walk(compact['root']))
assert not any(e.get('kind')=='machine_request'for block in events(compact['root'])for x in block.values()for e in x)
pairs=[]
for e in v['records']:
 assert sha(r/e['file'])==e['sha256']
 if e['version']!='before':continue
 f=next(x for x in v['records']if (x['width'],x['height'],x['mode'],x['version'])==(e['width'],e['height'],e['mode'],'after'))
 n=next((n for n in f['frame']['nodes']if n['id']=='device_list_status.title'),None);w=next((n for n in f['frame']['nodes']if n['id']=='unmapped_outputs.text'),None)
 assert not n or n['bounds']==n['clip'];assert not w or w['bounds']==w['clip']
 if e['mode']=='mixed' or e['shape']=='round':assert e['sha256']==f['sha256']
 pairs.append({'size':f'{e["width"]}×{e["height"]} {e["shape"]}','mode':e['mode'],'before':e['file'],'after':f['file'],'reason':n.get('text')if n else None,'unmapped':w.get('text')if w else None,'pixel_equal':e['sha256']==f['sha256']})
assert sum(not x['pixel_equal']for x in pairs)==15
q=pathlib.Path('docs/research/visual-proposal-coverage-2026-12-24/astra-proposals.jsonl');orig=next(x for x in map(json.loads,q.read_text().splitlines())if x['id']==origid)
j={'original':orig,'scope':f'Exact distinct {family} switch empty branch now fills body after title/warning/exits. Base existing empty state moved outside repeated row host; compact empty-only variant omits inaccessible repeats to respect native node budget. Mixed/populated and round actual exact; existing normalized machine.devices.switch predicate and unmapped count preserved.','source_before':sha(a),'source_candidate':sha(b),'pairs':pairs,'routes':48,'passive_transitions':48,'patch_check':True,'historical_coverage_delta':1,'open':['Unverified locale translations','Owner integration','No actual output actuation']}
(r/'visual-summary.json').write_text(json.dumps(j,indent=2))
h=f'''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>{key} · Empty {family} switch list</title><style>body{{background:#10151d;color:#e2e8f0;font:16px/1.5 system-ui;max-width:2200px;margin:32px auto;padding:0 20px}}a{{color:#8dd1ff}}section{{background:#18212d;padding:16px;margin:16px 0;border-radius:8px}}.pair{{display:flex;gap:12px;flex-wrap:wrap}}figure{{margin:0;max-width:100%}}img{{max-width:100%;height:auto}}</style><body><h1 id="ref-{key}">{key} · Empty {family.capitalize()} switch list</h1><p>Switches now fills the unused body with the existing empty-state message. The compact empty-only variant keeps the separate unmapped count and permission warning visible, even at 256 × 144. Existing mapped-list and round screens stay exactly as they were.</p><p><strong>Not integrated.</strong> 24 actual matched pairs: 15 changed and 9 pixel-identical. 48 native before/after status cases and 48 passive mapped/unmapped transitions passed. No switch or machine output activated.</p>'''
for i,e in enumerate(pairs,1):h+=f'<section id="ref-V{i}"><h2>V{i} · {e["size"]} · {e["mode"]}</h2><div class="pair"><figure><figcaption>Current</figcaption><img src="{e["before"]}"></figure><figure><figcaption>Proposed</figcaption><img src="{e["after"]}"></figure></div><p>{"Pixel-identical." if e["pixel_equal"] else "Actual empty-state placement changed."}</p></section>'
h+=f'''<details><summary>Exact original and evidence</summary><p>{origid}: {orig["proposal"]} Long mapped label exercised; other locale translations unavailable. Existing normalized list determines visible mapped rows; candidate has no output actions in empty-only variant.</p><ul><li><a href="visual-summary.json">Source and exact original mapping</a></li><li><a href="{low}-native-visual-receipt.json">Actual native matches</a></li><li><a href="{low}-native-routes.json">48 statuses and passive transitions</a></li><li><a href="../{key}-switches-empty-proposed.patch">Exact owner-unapplied patch</a></li></ul></details></body></html>'''
(r/'index.html').write_text(h)
rec=d/'reconciliation-2026-12-29-visual-coverage.json';k=json.loads(rec.read_text());i=orig['id'];assert i not in k['original_ids_union'] and len(k['original_ids_union'])==k['matched_original_total'];assert sha(q)==k['original_inventory_sha256']
rel=f'shift-notes-iris-20261224/{key}-native-visual-20261229/'
k['new_distinct_original_ids'][i]={'original_screen':orig['screen'],'original_proposal':orig['proposal'],'matched_scope':f'Exact distinct {family} switch empty state after warnings, 15 actual changed pairs +9 exact populated/round; 48 native status cases and passive mapping transitions, no output activation. Other locales and owner integration unverified.','visual_review':rel+'index.html','receipt':rel+low+'-native-visual-receipt.json','receipt_sha256':sha(r/(low+'-native-visual-receipt.json'))}
old=k['matched_original_total'];k['original_ids_union'][i]=[rel+low+'-native-visual-receipt.json'];k['matched_original_total']=len(k['original_ids_union']);assert k['matched_original_total']==old+1;rec.write_text(json.dumps(k,indent=2)+'\n')
print(k['matched_original_total'],sha(r/'visual-summary.json'),sha(d/(key+'-switches-empty-proposed.patch')),sha(rec))
