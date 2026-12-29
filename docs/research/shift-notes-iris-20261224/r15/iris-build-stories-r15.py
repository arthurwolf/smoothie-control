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
cases=[
 ('cnc-power-refresh','cnc','panel-portrait','Refresh power observations from CNC diagnostics',[ 'settings.yaml',M+'diagnostics/overview.yaml',M+'information/live-power.yaml','refresh_status','back','back','back']),
 ('cnc-input-refresh','cnc','esp-square','Refresh live inputs from CNC diagnostics',['settings.yaml',M+'diagnostics/overview.yaml',M+'information/live-inputs.yaml','refresh_status','back','back','back']),
 ('cnc-axis-refresh','cnc','pi-touch','Read axis observations from diagnostics and refresh',['settings.yaml',M+'diagnostics/overview.yaml',M+'information/observe-axis.yaml','refresh_status','back','back','back']),
 ('lathe-alarms-refresh','lathe','panel-landscape','Refresh alarms without clearing them from lathe health',['settings.yaml',M+'diagnostics/health.yaml',M+'diagnostics/alarms.yaml','refresh_status','back','back','back']),
 ('lathe-connection-refresh','lathe','long-bar-portrait','Refresh connection overview from upright turning panel',['settings.yaml',M+'common/connection-alt.yaml',M+'connection/review.yaml','refresh_status','back','back','back']),
 ('laser-diagnostics-refresh','laser','144p','Refresh diagnostics from laser tiny panel',['settings.yaml',M+'diagnostics/overview.yaml','refresh_status','back','back']),
 ('laser-alarms-refresh','laser','small-panel','Refresh alarm observations in laser preparation context',['settings.yaml',M+'diagnostics/health.yaml',M+'diagnostics/alarms.yaml','refresh_status','back','back','back']),
 ('plotter-input-refresh','plotter','vga','Refresh input observations from plotter diagnostics',['settings.yaml',M+'diagnostics/overview.yaml',M+'information/live-inputs.yaml','refresh_status','back','back','back']),
 ('plotter-connection-refresh','plotter','esp-round','Refresh connection telemetry on round plotter panel',['settings.yaml',M+'common/connection-alt.yaml','refresh_status','back','back']),
 ('universal-small-alarms-refresh','universal-small','144p','Refresh alarms on compact universal panel',['settings.yaml','health-center.yaml','alarms.yaml','refresh_status','back','back','back']),
 ('universal-large-diagnostics-refresh','universal-large','1080p','Refresh diagnostics from large universal console',['settings.yaml','diagnostics.yaml','refresh_status','back','back']),
 ('marlin-diagnostics-refresh','marlin','panel-portrait','Refresh advanced diagnostics on the portrait Marlin-like panel',['main.yaml','configuration.yaml','advanced.yaml',M+'diagnostics/overview.yaml','refresh_status','back','back','back','back']),
 ('prusa-sensor-refresh','prusa','esp-square','Refresh sensor information on square Prusa-like panel',['info.yaml',M+'diagnostics/overview.yaml','refresh_status','back','back']),
 ('glcd-connection-refresh','smoothie-glcd','long-bar-landscape','Refresh GLCD controller connection on a shallow panel',['settings.yaml',M+'common/connection-alt.yaml','refresh_status','back','back'])
]
out=[]
for id,fam,preset,title,steps in cases:
 try:
    stack=[resolved(fam,'home.yaml')];planned=[]
    for step in steps:
        src=stack[-1]
        ids,p,h=nav(fam,src,step,preset)
        if step=='back':stack.pop()
        elif step!='refresh_status':stack.append(resolved(fam,step))
        target=stack[-1]
        tp,_=get(fam,target)
        if fam=='marlin' and src=='main.yaml' and step=='back' and 'n14' in ids:ids=['n14']
        planned.append({'from':src,'to':target,'action':step,'node_ids':ids,'source':p,'source_sha256':h,'target_source':str(tp),'target_sha256':sh(tp)})
    assert stack==['home.yaml']
    out.append({'id':id,'family':fam,'preset':preset,'title':title,'steps':planned})
    print('VALID',id,len(planned),[(s['action'],s['node_ids']) for s in planned])
 except Exception as ex:print('SKIP',id,str(ex))
Path('iris-stories-r15-plan.json').write_text(json.dumps(out,indent=2)+'\n')
