from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
M='shared/machine-v1/';O=M+'motion/';C=M+'common/';P=O+'coordinate-systems.yaml';DETAIL=O+'coordinate-system.yaml';W=O+'work-offset.yaml';Z=C+'z-offset.yaml';TOOLS=O+'tools.yaml';T=O+'tool-detail.yaml';H=C+'homing.yaml';PROBE=C+'probe.yaml';A=O+'axis-info.yaml';OBS=M+'information/observe-axis.yaml'
def check(**kwargs):return dict(kind='check',**kwargs)
def go(path,param=None):return dict(kind='nav',path=path,param=param)
def back():return dict(kind='back')
def coord(system,modal):
 active=modal if modal else 'No reading'
 return check(text=[system,'Active system: '+active],absent=['Not the active system'] if system==modal else [],require=['Not the active system'] if modal and system!=modal else [],disable=['Select '+system],modal=modal)
def draft(v,b,cancel=False):return dict(kind='draft',id='z_offset',before=b,after=v,cancel=cancel)
def tool(i):return check(text=['Tool '+str(i),'No reading','Tool change not permitted'],disable=['Request tool '+str(i)])
def hcheck(axes):
 return check(text=['Reference axes','Referencing not permitted']+[f'{a} reference not reported' for a in axes],disable=['Reference '+a for a in axes],absent=['Reference '+a for a in 'XYZ' if a not in axes])
def f(modal='G54',axes='XYZ',probe=False,status='Idle'):
 return dict(modal=modal,axes=list(axes),probe=probe,status=status)
cases=[
('cnc-compare-frame','cnc','panel-landscape','Inspect active G54 then inactive G55 without selecting either',f(),['milling-preflight.yaml',W,P],[go(DETAIL,{'system':'G54'}),coord('G54','G54'),back(),go(DETAIL,{'system':'G55'}),coord('G55','G54')]),
('lathe-active-g55','lathe','panel-portrait','Inspect active G55 and the X/Z coordinate observations',f('G55','XZ'),['turning-preflight.yaml',W,P],[go(DETAIL,{'system':'G55'}),coord('G55','G55')]),
('plotter-ambiguous-frame','plotter','esp-square','Ambiguous modal report must remain unknown rather than invent active origin',f('G54 G55','XY'),['drawing-preflight.yaml',P],[go(DETAIL,{'system':'G54'}),coord('G54',None)]),
('laser-extended-modal','laser','wide','Inspect ordinary G56 while controller reports extended G59.2 frame',f('G59.2','XYZ'),[C+'motion.yaml',W,P],[go(DETAIL,{'system':'G56'}),coord('G56','G59.2')]),
('cnc-z-offset-draft','cnc','panel-landscape','Edit temporary home-Z draft, revisit, restore and never apply',f(),['motion.yaml',Z],[draft('2.5','0'),back(),go(Z),check(field='z_offset',value='2.5',disable=['Apply home Z offset']),draft('0','2.5')]),
('lathe-z-offset-cancel','lathe','esp-square','Cancel a typed home-Z draft and verify unchanged value',f('G54','XZ'),['motion.yaml',Z],[draft('-3.2','0',True),check(field='z_offset',value='0',disable=['Apply home Z offset'])]),
('cnc-unreferenced','cnc','small-panel','Reference readiness: unknown homing report and all three protected axis controls',f(),['milling-preflight.yaml',H],[hcheck('XYZ')]),
('plotter-reference-xy','plotter','long-bar-landscape','Only configured XY axes are shown in reference readiness',f('G54','XY'),[C+'motion.yaml',H],[hcheck('XY')]),
('cnc-probe-readonly','cnc','esp-square','Configured synthetic probe with no signal observation and no execution authorization',f('G55','XYZ',True),['motion.yaml',PROBE],[check(text=['Probe signal unavailable','G55'],absent=['Probe routines'])]),
('lathe-tool-two','lathe','small-panel','Inspect T2 details and demonstrate tool change is unavailable',f('G54','XZ'),['turning-preflight.yaml',TOOLS],[go(T,{'tool':'2'}),tool(2)]),
('laser-tool-zero','laser','panel-portrait','Inspect T0 details then work-coordinate catalogue, never request a tool',f('G54','XYZ'),['settings.yaml',M+'machine-settings.yaml',TOOLS],[go(T,{'tool':'0'}),tool(0),go(P),check(text=['G54'])]),
('universal-axis-detail','universal-large','1080p','Inspect X-axis observations with distinct reported machine and work values',f(),['axis-info.yaml'],[go('observe-axis.yaml',{'axis':'x'}),check(text=['X observations'],machine_axis='x')]),
]
def edge(fam,preset,a,b,ret=None,param=None):
 ids,p,sha=nav(fam,a,b,preset);target=ret or resolved(fam,b)
 if fam=='lathe' and b==DETAIL:target='coordinate-system.yaml'
 if param is not None:
  pp,y=get(fam,a);chosen=set()
  def visit(n):
   if not isinstance(n,dict):return
   if n.get('id') in ids:
    e=n.get('events',{}).get('activate',[])
    if len(e)==1 and e[0].get('kind')=='navigate' and e[0].get('arguments')==param:chosen.add(n['id'])
   for x in n.get('children',[]):visit(x)
  for r in [y['root']]+[v['root'] for v in y.get('variants',[]) if 'root'in v]:visit(r)
  assert chosen,(fam,a,b,param)
  ids=sorted(chosen)
 t,_=get(fam,target);return dict(**{'from':a,'to':target,'action':b,'node_ids':ids,'source':p,'source_sha256':sha,'target_source':str(t),'target_sha256':sh(t),'param':param})
out=[]
for id,fam,preset,title,fixture,route,acts in cases:
 try:
  stack=['home.yaml'];g=[]
  for target in route:
   x=edge(fam,preset,stack[-1],target);g.append(x);stack.append(x['to'])
  q=[]
  for a in acts:
   a=dict(a);cur=stack[-1]
   if a['kind']=='nav':
    x=edge(fam,preset,cur,a['path'],param=a['param']);stack.append(x['to']);a['edge']=x
   elif a['kind']=='back':
    x=edge(fam,preset,cur,'back',ret=stack[-2]);stack.pop();a['edge']=x
   elif a['kind']=='draft':
    p,y=get(fam,cur);found=[]
    def visit(n):
     if isinstance(n,dict):
      if n.get('id')=='z_offset':found.append(n)
      for v in n.get('children',[]):visit(v)
    for r in [y['root']]+[v['root'] for v in y.get('variants',[]) if 'root'in v]:visit(r)
    assert found and all(n['kind']=='number_input' and all(e.get('kind')=='set_state' and e.get('scope')=='session' and e.get('key')=='z_offset' for seq in n['events'].values() for e in seq) for n in found)
    a.update(path=cur,source=str(p),source_sha256=sh(p))
   else:
    p,_=get(fam,cur);a.update(path=cur,source=str(p),source_sha256=sh(p))
   q.append(a)
  ret=[edge(fam,preset,a,'back',ret=b) for a,b in zip(stack[:0:-1],stack[-2::-1])]
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='read-only-preparation',profile=fixture,route=g,actions=q,returns=ret))
 except Exception as e:print('SOURCE BLOCK',id,e)
print('planned',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r19-plan-main-full.json').write_text(json.dumps(out,indent=2))
