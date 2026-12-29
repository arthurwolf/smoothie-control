from pathlib import Path
import yaml,json,hashlib,posixpath
from functools import lru_cache
def sh(p):return hashlib.sha256(p.read_bytes()).hexdigest()
root=Path('examples')
def file(family,route):
    return root/'shared-screens'/route.removeprefix('shared/') if route.startswith('shared/') else root/'interface-sets'/family/route
@lru_cache(None)
def get(family,route):
    p=file(family,route);return p,yaml.load(p.read_text(),Loader=yaml.CSafeLoader)
def resolved(family,route):
    p,y=get(family,route)
    a=y.get('extensions',{}).get('smoothie-control:route-alias')
    if a:
        return a['target']
    return route
def nav(family,route,target,preset):
    p,y=get(family,route)
    ids=set(); allby={}; kinds={}
    def visit(n):
        if not isinstance(n,dict):return
        a=n.get('events',{}).get('activate')
        if a:
            allby.setdefault(n.get('id'),[]).append(a); kinds.setdefault(n.get('id'),set()).add(n.get('kind'))
        for c in n.get('children',[]):visit(c)
    dims={'panel-landscape':(800,480,'rect'),'esp-round':(360,360,'round'),'panel-portrait':(480,800,'rect'),'long-bar-landscape':(640,172,'rect'),'144p':(256,144,'rect'),'long-bar-portrait':(172,640,'rect'),'esp-square':(360,360,'rect'),'1080p':(1920,1080,'rect'),'720p':(1280,720,'rect'),'wide':(1920,720,'rect'),'square-720':(720,720,'rect'),'small-panel':(600,450,'rect'),'pi-touch':(1024,600,'rect'),'portrait-hd':(720,1280,'rect'),'vga':(640,480,'rect'),'1440p':(2560,1440,'rect'),'4k':(3840,2160,'rect')}
    w,h,shape=dims[preset]
    vs=[v for v in y.get('variants',[]) if 'root' in v and (v.get('shape') is None or v['shape']==shape) and v.get('min_width',0)<=w<=v.get('max_width',10**9) and v.get('min_height',0)<=h<=v.get('max_height',10**9)]
    priority=max([v.get('priority',0) for v in vs if 'when' not in v],default=-10**9)
    eligible=[v['root'] for v in vs if v.get('priority',0)>=priority]
    if priority==-10**9:eligible.append(y['root'])
    for r in eligible:visit(r)
    def safe(a):
        if len(a)!=1:return False
        a=a[0]
        if target=='back':return a.get('kind')=='back'
        if target=='refresh_status':return a=={'kind':'machine_request','intent':{'kind':'refresh_status'}}
        if a.get('kind')!='navigate' or a.get('mode') not in ('push',None):return False
        v=a.get('target')
        if not isinstance(v,str):return False
        full=v if v.startswith('shared/') else posixpath.normpath(posixpath.join(posixpath.dirname(route),v))
        return full==target
    for id,a in allby.items():
        if id and all(safe(x) for x in a):
            if kinds[id]=={'menu_link'}:ids.add(id+'.destination')  # documented registry emits authored activate
            elif kinds[id]=={'button'}:ids.add(id)
            else:print('SKIP ambiguous component kind',id,kinds[id])
    if not ids:raise RuntimeError(f'No single pure navigation control for {family} {route}→{target}')
    return sorted(ids),str(p),sh(p)



M='shared/machine-v1/'
B=M+'jobs/'
cases=[
 ('cnc-review-file-metadata','cnc','panel-landscape','Review a CNC program name and byte count without selecting it',[B+'file-browser.yaml'],'normal',[{'kind':'root'},{'kind':'review','path':'/sd/zeta.nc'},{'kind':'dismiss'}]),
 ('lathe-nested-folders','lathe','panel-portrait','Browse two nested controller folders and return via parent rows',[B+'controller-files.yaml'],'normal',[{'kind':'root'},{'kind':'folder','path':'/sd/Projects'},{'kind':'folder','path':'/sd/Projects/Sub'},{'kind':'review','path':'/sd/Projects/Sub/finish.nc'},{'kind':'dismiss'},{'kind':'folder','path':'/sd/Projects/'},{'kind':'folder','path':'/sd/'}]),
 ('laser-prefix-search','laser','esp-square','Find two matching laser program names and clear the filter',[B+'file-browser.yaml'],'normal',[{'kind':'root'},{'kind':'prefix','value':'part '},{'kind':'root'}]),
 ('plotter-empty-folder','plotter','long-bar-portrait','Open an empty media-program folder, then return',[B+'controller-files.yaml'],'normal',[{'kind':'root'},{'kind':'folder','path':'/sd/Empty'},{'kind':'folder','path':'/sd/'}]),
 ('plotter-no-match','plotter','144p','Search for a nonexistent prefix and return to unfiltered listing',[B+'controller-files.yaml'],'normal',[{'kind':'root'},{'kind':'prefix','value':'missing'},{'kind':'root'}]),
 ('marlin-sort-cycle','marlin','small-panel','Cycle Name, Size, Recent and Card order with an empty recent history',['main.yaml',B+'controller-files.yaml'],'normal',[{'kind':'root'},{'kind':'sort','mode':'Name'},{'kind':'sort','mode':'Size'},{'kind':'sort','mode':'Recent'},{'kind':'sort','mode':'Card'}]),
 ('prusa-long-file-scroll','prusa','panel-portrait','Scroll a longer list and inspect the exact full long filename',[B+'controller-files.yaml'],'long',[{'kind':'root'},{'kind':'review','path':'/sd/Part-17-outer-contour-finish-revision-09.nc'},{'kind':'dismiss'}]),
 ('glcd-recent-history','smoothie-glcd','long-bar-landscape','Review two file candidates then confirm recent history order',['main.yaml',B+'controller-files.yaml'],'normal',[{'kind':'root'},{'kind':'review','path':'/sd/zeta.nc'},{'kind':'dismiss'},{'kind':'review','path':'/sd/alpha.nc'},{'kind':'dismiss'},{'kind':'sort','mode':'Name'},{'kind':'sort','mode':'Size'},{'kind':'sort','mode':'Recent'}]),
 ('universal-small-case-filter','universal-small','esp-round','Case-sensitive prefix finds the intended program only',['jobs.yaml'],'case',[{'kind':'root'},{'kind':'prefix','value':'Case'},{'kind':'root'}]),
 ('universal-large-search-window','universal-large','1080p','Find a specific file beyond the initial 36-row display window',['jobs.yaml'],'large',[{'kind':'root'},{'kind':'prefix','value':'item-59'},{'kind':'review','path':'/sd/item-59.nc'},{'kind':'dismiss'}]),
 ('cnc-choose-readonly','cnc','144p','Choose file from inactive Job, inspect candidate, verify selection unavailable',['job.yaml',B+'file-browser.yaml'],'normal',[{'kind':'root'},{'kind':'review','path':'/sd/alpha.nc'},{'kind':'dismiss'}]),
 ('laser-nested-prefix','laser','wide','Browse a project folder and search nested program names',[B+'file-browser.yaml'],'normal',[{'kind':'root'},{'kind':'folder','path':'/sd/Projects'},{'kind':'prefix','value':'ring'},{'kind':'root','path':'/sd/Projects'},{'kind':'folder','path':'/sd/'}]),
 ('universal-small-no-listing','universal-small','long-bar-landscape','No listing capability: discover the unavailable Files screen and recover',['jobs.yaml'],'unavailable',[{'kind':'unavailable'}]),
 ('prusa-partial-response','prusa','esp-square','Read an incomplete root listing with one malformed entry without inventing a file',[B+'controller-files.yaml'],'partial',[{'kind':'root'},{'kind':'review','path':'/sd/alpha.nc'},{'kind':'dismiss'}])
]
out=[]
def controls(fam,route,preset):
 p,y=get(fam,route)
 dims={'144p':(256,144,'rect'),'long-bar-portrait':(172,640,'rect'),'long-bar-landscape':(640,172,'rect'),'panel-portrait':(480,800,'rect'),'panel-landscape':(800,480,'rect'),'esp-square':(360,360,'rect'),'esp-round':(360,360,'round'),'wide':(1920,720,'rect'),'small-panel':(600,450,'rect'),'1080p':(1920,1080,'rect')}
 w,h,shape=dims[preset]
 vs=[v for v in y.get('variants',[]) if 'root' in v and (v.get('shape') is None or v['shape']==shape) and v.get('min_width',0)<=w<=v.get('max_width',10**9) and v.get('min_height',0)<=h<=v.get('max_height',10**9)]
 priority=max([v.get('priority',0) for v in vs if 'when' not in v],default=-10**9)
 roots=[v['root'] for v in vs if v.get('priority',0)>=priority]
 if priority==-10**9:roots.append(y['root'])
 collected={}
 def visit(n):
  if not isinstance(n,dict):return
  id=n.get('id');k=n.get('kind')
  if id:collected.setdefault(id,[]).append(n)
  for c in n.get('children',[]):visit(c)
 for r in roots:visit(r)
 def safe(n,ev):
  a=n.get('events',{}).get(ev,[])
  return all(x.get('kind')=='set_state' and x.get('scope')=='screen' or x.get('kind')=='machine_request' and x.get('intent',{}).get('kind')=='job_list' for x in a)
 def check(id,ev):
  assert id in collected and all(safe(x,ev) for x in collected[id]),(id,ev)
 for id in ['file_find','file_sort','file_search','file_dismiss']:check(id,'activate')
 for ev in ['change','submit']:check('controller_files',ev)
 assert all(n['kind']=='search_input' for n in collected['file_prefix'])
 refresh=[id for id,ns in collected.items() if any(n.get('text') in ('Refresh','Reload') and n.get('kind')=='button' and any(x.get('intent',{}).get('kind')=='job_list' for x in n.get('events',{}).get('activate',[])) for n in ns) and all(safe(n,'activate') and n.get('kind')=='button' for n in ns)]
 assert refresh,[(id,[(n.get("kind"),n.get("text"),n.get("events",{}).get("activate")) for n in ns]) for id,ns in collected.items() if any(any(x.get("intent",{}).get("kind")=="job_list" for x in n.get("events",{}).get("activate",[])) for n in ns)]
 return sorted(refresh),str(p),sh(p)
for id,fam,preset,title,forward,fixture,actions in cases:
 try:
  stack=['home.yaml'];steps=[]
  for step in forward:
   src=stack[-1];ids,p,h=nav(fam,src,step,preset)
   if fam=='universal-large' and 'n15.destination' in ids:ids=['n15.destination']
   stack.append(resolved(fam,step));target=stack[-1];tp,_=get(fam,target)
   steps.append({'from':src,'to':target,'action':step,'node_ids':ids,'source':p,'source_sha256':h,'target_source':str(tp),'target_sha256':sh(tp)})
  final=stack[-1];r,p,h=controls(fam,final,preset)
  for action in actions:action.update({'source':p,'source_sha256':h})
  returns=[]
  while len(stack)>1:
   src=stack[-1];ids,p,h=nav(fam,src,'back',preset);stack.pop();target=stack[-1];tp,_=get(fam,target)
   # Explicit footer Back for known actual firmware Main menu ambiguity, never guess.
   if fam=='marlin' and src=='main.yaml' and 'n14' in ids:ids=['n14']
   if fam=='smoothie-glcd' and src=='main.yaml' and 'n16' in ids:ids=['n16']
   returns.append({'from':src,'to':target,'action':'back','node_ids':ids,'source':p,'source_sha256':h,'target_source':str(tp),'target_sha256':sh(tp)})
  c={'id':id,'family':fam,'preset':preset,'title':title,'fixture':fixture,'route':steps,'file_path':final,'refresh_ids':r,'actions':actions,'returns':returns};out.append(c)
  print('VALID',id,'route',[(s['action'],s['node_ids']) for s in steps],'file',final,'refresh',r,'return',[(s['from'],s['node_ids']) for s in returns])
 except Exception as ex:print('SKIP',id,str(ex))
Path('iris-stories-r16-plan.json').write_text(json.dumps(out,indent=2)+'\n')
