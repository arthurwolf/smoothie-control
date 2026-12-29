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
    dims={'panel-landscape':(800,480,'rect'),'esp-round':(360,360,'round'),'panel-portrait':(480,800,'rect'),'long-bar-landscape':(640,172,'rect'),'144p':(256,144,'rect'),'long-bar-portrait':(172,640,'rect'),'esp-square':(360,360,'rect'),'1080p':(1920,1080,'rect'),'720p':(1280,720,'rect'),'wide':(1920,720,'rect'),'square-720':(720,720,'rect'),'small-panel':(600,450,'rect'),'pi-touch':(1024,600,'rect'),'portrait-hd':(720,1280,'rect'),'1440p':(2560,1440,'rect'),'4k':(3840,2160,'rect')}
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
V='shared/device-v1/responsive/'
cases=[
 ('cnc-job-time','cnc','144p','Find current job-time observations without starting a job',['job.yaml',M+'information/live-job-time.yaml','back','back']),
 ('cnc-power','cnc','1440p','Review diagnostic power readings from the large console',['settings.yaml',M+'diagnostics/overview.yaml',M+'information/live-power.yaml','back','back','back']),
 ('cnc-display','cnc','long-bar-portrait','Find display and sound preferences on an upright strip',['settings.yaml',V+'display-settings.yaml','back','back']),
 ('lathe-network','lathe','esp-square','Inspect current network observation from diagnostics',['settings.yaml',M+'diagnostics/overview.yaml',M+'information/live-network.yaml','back','back','back']),
 ('lathe-job-recovery','lathe','1080p','Inspect recovery entry while no active job exists',['job.yaml',M+'jobs/recovery.yaml','back','back']),
 ('lathe-input-configuration','lathe','144p','Inspect input capabilities from settings on a compact panel',['settings.yaml',V+'input-capabilities.yaml','back','back']),
 ('laser-alarms','laser','long-bar-portrait','Inspect alarm history without clearing alarms',['settings.yaml',M+'diagnostics/health.yaml',M+'diagnostics/alarms.yaml','back','back','back']),
 ('laser-job-time','laser','wide','Find the job-time view on a wide control console',['job.yaml',M+'information/live-job-time.yaml','back','back']),
 ('plotter-connection-review','plotter','small-panel','Inspect connection characteristics on AMOLED panel',['settings.yaml',M+'common/connection-alt.yaml',M+'connection/review.yaml','back','back','back']),
 ('plotter-interface-selection','plotter','portrait-hd','Review available machine interface choices without selecting one',['settings.yaml',V+'interfaces.yaml','back','back']),
 ('glcd-more-controls','smoothie-glcd','long-bar-portrait','Inspect the additional controls menu without invoking any control',['main.yaml',M+'extensions.yaml','back','back']),
 ('universal-small-observation','universal-small','144p','Inspect machine health and alarms on the universal compact interface',['settings.yaml','health-center.yaml',M+'diagnostics/alarms.yaml','back','back','back']),
 ('universal-large-axis-info','universal-large','4k','Inspect axis information on the large universal console',['axis-info.yaml','back']),
 ('universal-large-job-time','universal-large','720p','Read job telemetry on a universal console',['job.yaml','live-job-time.yaml','back','back']),
 ('marlin-advanced','marlin','long-bar-landscape','Inspect Marlin-style advanced configuration and diagnostics',['main.yaml','configuration.yaml','advanced.yaml',M+'diagnostics/overview.yaml','back','back','back','back']),
 ('prusa-info','prusa','esp-round','Inspect Prusa-style information and diagnostics on round panel',['info.yaml',M+'diagnostics/overview.yaml','back','back']),
 ('prusa-interface-settings','prusa','square-720','Inspect controller interface configuration without changing it',['settings.yaml',V+'interfaces.yaml','back','back']),
 ('marlin-preferences','marlin','pi-touch','Inspect firmware-style configuration preferences without changing them',['main.yaml','configuration.yaml',M+'preferences.yaml','back','back','back'])
]
out=[]
for id,fam,preset,title,steps in cases:
 try:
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
    print('VALID',id,len(planned),[(s['action'],s['node_ids']) for s in planned])
 except Exception as ex:print('SKIP',id,str(ex))
Path('iris-stories-r14-plan.json').write_text(json.dumps(out,indent=2)+'\n')
