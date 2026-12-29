from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
M='shared/machine-v1/';C=M+'common/';H=C+'homing.yaml';P=C+'probe.yaml';I=M+'information/live-inputs.yaml';D=M+'diagnostics/overview.yaml';A=M+'motion/axis-info.yaml';O=M+'information/observe-axis.yaml'
def ck(text,**k):return dict(kind='check',text=text,**k)
def go(to,label=None,param=None):return dict(kind='nav',path=to,label=label,param=param)
def f(axes='XYZ',hom='X:1 Y:0 Z:1',ends='X_min:0 X_max:1 Y_min:0 Y_max:0 Z_min:1',probe=False):
 return dict(mode='idle',status='Idle',modal='G54',axes=list(axes),probe=probe,homing=hom,endstops=ends)
def refs(state):
 t={'known_homed':'referenced','known_unhomed':'unreferenced','unknown':'reference not reported'}
 return ck(['Reference axes','Referencing not permitted']+[a.upper()+' '+t[v] for a,v in state.items()],disable=['Reference '+a.upper() for a in state],homed=state)
def obs(state,ends,axis,txt):
 return ck([axis.upper()+' observations','Reference','Endstops']+txt,homed=state,endstops=ends)
def dd():return [go('settings.yaml','Settings'),go(D,'Diagnostics'),go(I,'Inputs')]
def probecheck(v):
 return ck(['Probe '+('signal unavailable' if v is None else v)],probe_observation=v,absent=['Probe routines'])
cases=[
('cnc-mixed-reference','cnc','panel-landscape','Inspect explicitly referenced X/Z and unreferenced Y independently',f(),[go('milling-preflight.yaml','Setup'),go(H,'Reference'),refs(dict(x='known_homed',y='known_unhomed',z='known_homed'))]),
('lathe-x-unref-z-ref','lathe','panel-portrait','Lathe radial unreferenced and longitudinal referenced, no Y control',f('XZ','X:0 Z:1','X_min:0 Z_min:1'),[go('motion.yaml','Move'),go('homing.yaml','Reference'),refs(dict(x='known_unhomed',z='known_homed'))]),
('plotter-partial-reference','plotter','esp-square','Known Y, missing X homing flag stays unknown',f('XY','Y:1','X_min:0 Y_min:0'),[go(C+'motion.yaml','Move'),go(H,'Reference'),refs(dict(x='unknown',y='known_homed'))]),
('cnc-extra-axis-reference','cnc','wide','Four-axis readback includes explicit unreferenced A flag',f('XYZA','X:1 Y:1 Z:1 A:0','X_min:0 A_min:1'),[go('milling-preflight.yaml','Setup'),go(H,'Reference'),refs(dict(x='known_homed',y='known_homed',z='known_homed',a='known_unhomed'))]),
('plotter-unreferenced-both','plotter','long-bar-landscape','Both XY explicitly unreferenced on the short display',f('XY','X:0 Y:0','X_min:1 Y_min:1'),[go(C+'motion.yaml','Move'),go(H,'Reference'),refs(dict(x='known_unhomed',y='known_unhomed'))]),
('laser-reference-partial','laser','panel-portrait','Distinguish known XY flags and unreported Z in laser preparation',f('XYZ','X:1 Y:0','X_min:0 Y_min:0'),[go(C+'motion.yaml','Move'),go(H,'Reference'),refs(dict(x='known_homed',y='known_unhomed',z='unknown'))]),
('cnc-probe-open','cnc','esp-square','Configured probe input open; no probe routine authorized',f(ends='X_min:0 (Probe)PB10!^:0',probe=True),[go('motion.yaml','Jog'),go(P,'Probe'),probecheck('open')]),
('cnc-probe-triggered','cnc','panel-portrait','Configured probe triggered; read-only probe inspection',f(ends='X_min:1 (Probe)PB10!^:1',probe=True),[go('motion.yaml','Jog'),go(P,'Probe'),probecheck('triggered')]),
('cnc-probe-ambiguous','cnc','small-panel','Contradictory probe markers must not produce a known signal',f(ends='X_min:0 (Probe)PB10!^:0 (Probe)PB10!^:1',probe=True),[go('motion.yaml','Jog'),go(P,'Probe'),probecheck(None)]),
('cnc-probe-no-marker','cnc','long-bar-landscape','Known endstop input must not imply known probe signal',f(ends='X_min:1',probe=True),[go('motion.yaml','Jog'),go(P,'Probe'),probecheck(None)]),
('cnc-live-input-trigger','cnc','panel-landscape','Read triggered probe in live inputs without inventing door, light or coolant values',f(ends='X_min:0 (Probe)PB10!^:1',probe=True),dd()+[ck(['Live inputs','Probe','triggered','Door','No reading','Coolant','Light'],probe_observation='triggered')]),
('plotter-live-input-unknown','plotter','esp-square','Known axis endstop, no dedicated probe reading, no invented peripheral state',f('XY','X:1 Y:0','X_min:1 Y_min:0'),dd()+[ck(['Live inputs','Probe','No reading','Door'],probe_observation=None,endstops={'X_min':'triggered','Y_min':'open'})]),
('universal-x-mixed-endstops','universal-large','1080p','Read separate X machine/work values and asymmetric limit switches',f(),[go('axis-info.yaml','Coordinates'),go('observe-axis.yaml','X',{'axis':'x'}),obs({'x':'known_homed'},{'X_min':'open','X_max':'triggered'},'x',['110 mm','10 mm','open','triggered'])]),
('universal-y-both-open','universal-large','wide','Read Y limit switches both open and explicit unreferenced flag',f(),[go('axis-info.yaml','Coordinates'),go('observe-axis.yaml','Y',{'axis':'y'}),obs({'y':'known_unhomed'},{'Y_min':'open','Y_max':'open'},'y',['120 mm','20 mm','Both open'])]),
('lathe-z-one-switch','lathe','small-panel','Z-axis observation with one known limit and missing counterpart',f('XZ','X:1 Z:0','X_min:0 Z_min:1'),[go('settings.yaml','Settings'),go('workspace-guide.yaml','All tasks'),go('coordinate-center.yaml','Motion and coordinates'),go('axis-info.yaml','Axis positions'),go('observe-axis.yaml','Z',{'axis':'z'}),obs({'z':'known_unhomed'},{'Z_min':'triggered'},'z',['triggered'])]),
('universal-a-extra-axis','universal-large','1440p','Inspect a fourth configured axis with unreferenced flag, direct A switch observation',f('XYZA','X:1 Y:0 Z:1 A:0','X_min:0 A:1'),[go('axis-info.yaml','Coordinates'),go('observe-axis.yaml','A',{'axis':'a'}),obs({'a':'known_unhomed'},{'A':'triggered'},'a',['triggered'])])
]
out=[]
def edge(f,p,a,b,ret=None,label=None,param=None):
 ids,src,sha=nav(f,a,b,p);target=ret or resolved(f,b)
 if param is not None:
  pp,y=get(f,a);chosen=set()
  def visit(n):
   if not isinstance(n,dict):return
   if n.get('id') in ids:
    e=n.get('events',{}).get('activate',[])
    if len(e)==1 and e[0].get('kind')=='navigate' and e[0].get('arguments')==param:chosen.add(n['id'])
   for x in n.get('children',[]):visit(x)
  for r in [y['root']]+[v['root'] for v in y.get('variants',[]) if 'root'in v]:visit(r)
  assert chosen,(f,a,b,param);ids=sorted(chosen)
 t,_=get(f,target)
 return dict(**{'from':a,'to':target,'action':b,'node_ids':ids,'source':src,'source_sha256':sha,'target_source':str(t),'target_sha256':sh(t),'param':param,'label':label})
for id,fam,preset,title,fixture,actions in cases:
 try:
  stack=['home.yaml'];q=[]
  for action in actions:
   a=dict(action);cur=stack[-1]
   if a['kind']=='nav':
    x=edge(fam,preset,cur,a['path'],label=a['label'],param=a['param']);stack.append(x['to']);a['edge']=x
   else:
    p,_=get(fam,cur);a.update(path=cur,source=str(p),source_sha256=sh(p))
   q.append(a)
  ret=[edge(fam,preset,a,'back',ret=b,label='Back') for a,b in zip(stack[:0:-1],stack[-2::-1])]
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='read-only-explicit-input-reference-observations',profile=fixture,route=[],actions=q,returns=ret))
 except Exception as e:print('SOURCE BLOCK',id,e)
print('planned',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r22-plan.json').write_text(json.dumps(out,indent=2))
