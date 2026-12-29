import json,pathlib,hashlib,yaml,sys,shutil
from PIL import Image,ImageChops
n=int(sys.argv[1]);num=109+n;ref='X'+str(num);slug=ref.lower();sysname=f'G59.{n}'
d=pathlib.Path('docs/research/shift-notes-iris-20261224');o=pathlib.Path(sys.argv[2]);out=d/f'{ref}-native-visual-20261229';out.mkdir(exist_ok=True)
for p in [*o.glob(f'{slug}-*.png'),*o.glob(f'{slug}-native-*.json'),o/f'capture-{slug}.ts']:shutil.copy2(p,out/p.name)
v=json.load(open(out/f'{slug}-native-visual-receipt.json'));r=json.load(open(out/f'{slug}-native-routes.json'))
assert len(v['records'])==20 and not v['errors'] and v['before']==v['after']
assert len(r['records'])==60 and not r['errors'] and all(x['external']==0 for x in r['records'])
a=yaml.safe_load(open(f'examples/interface-sets/cnc/zero-g59-{n}.yaml'));b=yaml.safe_load(open(d/f'{ref}-zero-g59-{n}-fallback-candidate.yaml'));count=0
def index(x,pred):
 if isinstance(x,dict):
  if pred(x):return x
  for y in x.values():
   q=index(y,pred)
   if q is not None:return q
 elif isinstance(x,list):
  for y in x:
   q=index(y,pred)
   if q is not None:return q
 return None
aa=[a['root']]+[x['root'] for x in a['variants']];bb=[b['root']]+[x['root'] for x in b['variants']]
p=index(bb[2],lambda x:x.get('id')=='origin_context'); q=index(aa[2],lambda x:x.get('id')=='origin_context')
p['kind']=q['kind'];p['layout']=q['layout'];p.update({k:q[k] for k in ['direction','gap','align']})
intro=f'Sets the chosen {sysname} axes to zero here.'
index(bb[2],lambda x:x.get('text')==intro)['layout']=index(aa[2],lambda x:x.get('text')==intro)['layout']
index(bb[4],lambda x:x.get('text')==intro).pop('visible_when')
def strip(x):
 global count
 if isinstance(x,dict):
  if 'children'in x:
   count+=sum(z.get('id')=='zero_no_axes' for z in x['children']);x['children']=[z for z in x['children'] if z.get('id')!='zero_no_axes']
  for q in x.values():strip(q)
 elif isinstance(x,list):
  for z in x:strip(z)
strip(b);assert a==b and count==7
rows=[]
for x in v['records']:
 if x['version']!='before':continue
 p=x['file'];q=p.replace('-before','-after');y=next(z for z in v['records'] if z['file']==q);n0=x['frame']['nodes'];m=y['frame']['nodes']
 for z in m:
  if z.get('text') in ['Positions','No eligible axes','Z axis unavailable'] or str(z.get('text')).startswith(f'Zero {sysname}'):assert z['bounds']==z['clip'],p
  if z.get('text') in ['No eligible axes','Z axis unavailable']:
   host=next(t for t in m if t['id']=='zero_no_axes');assert abs(z['bounds']['x']+z['bounds']['width']/2-host['bounds']['x']-host['bounds']['width']/2)<1,p
 assert sorted(z['text'] for z in n0 if z['kind']=='button')==sorted(z['text'] for z in m if z['kind']=='button'),p
 same=ImageChops.difference(Image.open(out/p).convert('RGB'),Image.open(out/q).convert('RGB')).getbbox() is None
 rows.append(dict(size=f"{x['width']}×{x['height']} {x['shape']}",mode=x['mode'],before=p,after=q,pixel_equal=same))
assert sum(not x['pixel_equal'] for x in rows)==10
inv=pathlib.Path('docs/research/visual-proposal-coverage-2026-12-24/astra-proposals.jsonl')
original=next(json.loads(l) for l in inv.open() if json.loads(l)['id']==f'astra-{num}-5')
receipt={'original':original,'scope':f'Seven fallback-only branches, exact union of {sysname} choices, centered within each actual body. Original screen-specific spacing and command index retained. Wide context row bounded and narrow empty-only intro hidden. All candidate reasons/choice/Positions full clips, no action/event changes. Owner-unapplied.','pairs':rows,'native_cases':60,'errors':[],'source_before':v['before'],'source_after':v['after'],'source_structure_equal_except_documented_changes':True,'coverage_counted':True}
(out/'visual-summary.json').write_text(json.dumps(receipt,indent=2))
s=f'<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>{ref} · {sysname} unavailable axes</title><style>body{{background:#10151d;color:#e2e8f0;font:16px/1.5 system-ui;max-width:1800px;margin:32px auto;padding:16px}}a{{color:#8dd1ff}}section{{background:#18212d;padding:16px;margin:16px 0;border-radius:8px}}.pair{{display:flex;gap:12px;flex-wrap:wrap}}figure{{margin:0;max-width:100%}}img{{max-width:100%;height:auto}}</style><body><h1 id="ref-{ref}">{ref} · {sysname} unavailable axes</h1><p>The chooser centers a small reason when no eligible choice exists. The wide context now stays within the screen and narrow views preserve Positions. The existing choices are unchanged.</p><p><strong>Not integrated.</strong> Ten actual native pairs, 60 synthetic passive map/recovery checks, all original actions and guards retained. No zero command was activated.</p>'
for j,x in enumerate(rows,1):s+=f'<section id="ref-V{j}"><h2>V{j} · {x["size"]} · {x["mode"]}</h2><div class="pair"><figure><figcaption>Current</figcaption><img src="{x["before"]}"></figure><figure><figcaption>Candidate</figcaption><img src="{x["after"]}"></figure></div></section>'
s+=f'<details><summary>Exact evidence</summary><a href="visual-summary.json">Qualification</a> · <a href="{slug}-native-routes.json">Native passive routes</a> · <a href="{slug}-native-visual-receipt.json">Native compositor</a></details></body></html>'; (out/'index.html').write_text(s)
f=d/'reconciliation-2026-12-29-visual-coverage.json';x=json.load(open(f));i=original['id'];assert i not in x['original_ids_union'] and len(x['original_ids_union'])==x['matched_original_total'] and hashlib.sha256(inv.read_bytes()).hexdigest()==x['original_inventory_sha256']
k=f'shift-notes-iris-20261224/{ref}-native-visual-20261229/'
x['new_distinct_original_ids'][i]={'original_screen':original['screen'],'original_proposal':original['proposal'],'matched_scope':'Exact centered empty-only reason and wide clipping correction, 10 changed actual distinct pairs with complete candidate choice/Positions geometry, 60 passive native map cases; no action. Owner integration open.','visual_review':k+'index.html','receipt':k+f'{slug}-native-visual-receipt.json','receipt_sha256':hashlib.sha256((out/f'{slug}-native-visual-receipt.json').read_bytes()).hexdigest()}
x['original_ids_union'][i]=[k+f'{slug}-native-visual-receipt.json'];x['matched_original_total']+=1;f.write_text(json.dumps(x,indent=2)+'\n')
print(ref,'receipt',hashlib.sha256((out/'visual-summary.json').read_bytes()).hexdigest(),'matched',x['matched_original_total'])
