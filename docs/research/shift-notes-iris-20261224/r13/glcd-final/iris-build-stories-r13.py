from pathlib import Path
import yaml,json,hashlib,posixpath
def sh(p):return hashlib.sha256(p.read_bytes()).hexdigest()
root=Path('examples')
def file(family,route):
    return root/'shared-screens'/route.removeprefix('shared/') if route.startswith('shared/') else root/'interface-sets'/family/route
def get(family,route):
    p=file(family,route);return p,yaml.safe_load(p.read_text())
def resolved(family,route):
    p,y=get(family,route)
    a=y.get('extensions',{}).get('smoothie-control:route-alias')
    if a:
        return a['target']
    return route
def nav(family,route,target,preset):
    p,y=get(family,route)
    ids=set(); allby={}
    def visit(n):
        if not isinstance(n,dict):return
        a=n.get('events',{}).get('activate')
        if a:
            allby.setdefault(n.get('id'),[]).append(a)
        for c in n.get('children',[]):visit(c)
    dims={'panel-landscape':(800,480,'rect'),'esp-round':(360,360,'round'),'panel-portrait':(480,800,'rect'),'long-bar-landscape':(640,172,'rect'),'tiny-tft':(256,144,'rect')}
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
        if a.get('kind')!='navigate' or a.get('mode') not in ('push',None):return False
        v=a.get('target')
        if not isinstance(v,str):return False
        full=v if v.startswith('shared/') else posixpath.normpath(posixpath.join(posixpath.dirname(route),v))
        return full==target
    for id,a in allby.items():
        if id and all(safe(x) for x in a):ids.add(id)
    if not ids:raise RuntimeError(f'No single pure navigation control for {family} {route}→{target}')
    return sorted(ids),str(p),sh(p)
M='shared/machine-v1/'
cases=[
 ('cnc-work-frame','cnc','panel-landscape','Review work origin settings without changing coordinates',['milling-preflight.yaml',M+'motion/work-offset.yaml','back','back']),
 ('cnc-input-observation','cnc','esp-round','Inspect live inputs and return to operating modes',['settings.yaml',M+'diagnostics/overview.yaml',M+'information/live-inputs.yaml','back','back','back']),
 ('lathe-tool-review','lathe','long-bar-landscape','Inspect turning setup and tool-selection screen without selecting a tool',['turning-preflight.yaml','turning.yaml',M+'motion/tools.yaml','back','back','back']),
 ('lathe-health','lathe','panel-portrait','Inspect machine health from settings',['settings.yaml',M+'diagnostics/health.yaml','back','back']),
 ('laser-preflight','laser','esp-round','Check enclosure and focus pages; never emit or move',['laser-preflight.yaml','laser-material.yaml','back','laser-focus.yaml','back','back']),
 ('plotter-media','plotter','panel-portrait','Inspect media alignment and the work-origin page',['drawing-preflight.yaml','media-load.yaml',M+'motion/work-offset.yaml','back','back','back']),
 ('glcd-empty-custom','smoothie-glcd','tiny-tft','Find the empty custom menu, recover to the Watch screen',['main.yaml','custom.yaml','back','back']),
 ('universal-connection','universal','long-bar-landscape','Inspect connection overview and return to Home',['settings.yaml',M+'common/connection-alt.yaml',M+'connection/review.yaml','back','back','back']),
 ('plotter-pen','plotter','esp-round','Review pen assignment and tool-number availability',['drawing-preflight.yaml','pen.yaml',M+'motion/tools.yaml','back','back','back']),
]
out=[]
for id,fam,preset,title,steps in cases:
    stack=[resolved(fam,'home.yaml')];planned=[]
    for step in steps:
        src=stack[-1]
        ids,p,h=nav(fam,src,step,preset)
        if step=='back':stack.pop()
        else:stack.append(resolved(fam,step))
        target=stack[-1]
        tp,_=get(fam,target)
        planned.append({'from':src,'to':target,'action':step,'node_ids':ids,'source':p,'source_sha256':h,'target_source':str(tp),'target_sha256':sh(tp)})
    assert stack==['home.yaml']
    out.append({'id':id,'family':fam,'preset':preset,'title':title,'steps':planned})
    print(id,len(planned),[(s['from'],s['action'],s['node_ids']) for s in planned])
Path('iris-stories-r13-plan.json').write_text(json.dumps(out,indent=2)+'\n')
