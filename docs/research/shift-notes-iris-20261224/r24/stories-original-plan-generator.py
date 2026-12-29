from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
M='shared/machine-v1/';C=M+'common/';H=M+'diagnostics/health.yaml';D=M+'diagnostics/overview.yaml';P=M+'information/live-power.yaml';O=M+'connection/review.yaml';A=M+'diagnostics/alarms.yaml';K=C+'cancel-confirm.yaml'
def ck(text,**k):return dict(kind='check',text=text,**k)
def go(to,label=None,param=None):return dict(kind='nav',path=to,label=label,param=param)
def f(mode='idle',axes='XYZ',status=None):return dict(mode=mode,status=status or ('Run' if mode in ['running','no-estimate'] else 'Hold:0' if mode=='paused' else 'Idle'),modal='G54',axes=list(axes),probe=False,homing='',endstops='',extra='')
def cancel(paused=False):return [go('job.yaml','Job'),go(K,'Cancel job…'),ck(['Cancel job?','Job control not permitted',('Cancel needs the job file name · not reported' if paused else 'Cancel unavailable · file identity unverified'),'Keep job'],disable=['Cancel job now'])]
def health():return [go('settings.yaml','Settings'),go(H,'Health')]
def power():return health()+[go(D,'Diagnostics'),go(P,'Power'),ck(['Power observations','Power state','Voltage','Current','No reading'])]
def conn(state):return [go('settings.yaml','Settings'),go(C+'connection.yaml','Connection'),go(O,'Overview'),ck(['Connection overview','Connected · '+state,'Configuration read'])]
cases=[
 ('cnc-cancel-unverified-running','cnc','panel-landscape','Review unavailable cancel with unverified reported path, without requesting cancellation',f('running'),cancel()),
 ('lathe-paused-cancel-unverified','lathe','panel-portrait','Inspect cancel confirmation while externally paused; no command',f('paused','XZ'),cancel(True)),
 ('plotter-power-unreported','plotter','esp-square','Trace machine health to power and never infer voltage from connection',f(axes='XY'),power()),
 ('laser-connected-overview','laser','wide','Inspect actual connection and configuration observations without editing endpoint',f(),conn('Idle')),
 ('cnc-idle-health-alarms','cnc','small-panel','Open health and alarm pages while idle, distinguish no reported alarms from absent readings',f(),health()+[go(A,'Alarms'),ck(['Alarms','No alarms reported','Idle','Probe','Door'])]),
 ('cnc-connection-running','cnc','1080p','Read connected Running controller and configuration from connection overview',f('running'),conn('Run')),
 ('lathe-connection-hold','lathe','esp-square','Distinguish connected controller in Hold from disconnection',f('paused','XZ'),conn('Hold:0')),
 ('plotter-no-estimate-cancel','plotter','panel-portrait','Missing estimate must not imply confirmed file identity for cancellation review',f('no-estimate','XY'),cancel()),
 ('laser-running-cancel','laser','panel-landscape','Read the cancellation safeguards on a reported laser file; no activation',f('running'),cancel()),
 ('lathe-power-running','lathe','wide','Power observations remain unknown despite reported running controller',f('running','XZ'),power()),
 ('laser-power-hold','laser','small-panel','Controller Hold does not report physical power data',f('paused'),power()),
 ('laser-health-hold','laser','panel-portrait','Inspect health and alarm pages while held without altering state',f('paused'),health()+[go(A,'Alarms'),ck(['Alarms','No alarms reported','Hold:0','Probe','Door'])]),
 ('plotter-idle-connection','plotter','long-bar-landscape','Connect status and configuration readback on short panel',f(axes='XY'),conn('Idle')),
 ('cnc-running-alarm-inspection','cnc','esp-square','Check alarm observations while file reported running; no alarm clearance',f('running'),health()+[go(A,'Alarms'),ck(['Alarms','No alarms reported','Run','Probe','Door'])]),
 ('lathe-health-to-power-idle','lathe','long-bar-portrait','Power and unavailable readings on tall narrow panel',f(axes='XZ'),power()),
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
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='read-only-confirmation-and-health-navigation',profile=fixture,route=[],actions=q,returns=ret))
 except Exception as e:print('SOURCE BLOCK',id,e)
print('planned',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r24-plan.json').write_text(json.dumps(out,indent=2))
