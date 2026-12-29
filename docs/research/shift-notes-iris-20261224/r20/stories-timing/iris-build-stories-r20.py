from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
M='shared/machine-v1/';R=M+'jobs/recovery.yaml';T=M+'information/live-job-time.yaml';A=M+'diagnostics/alarms.yaml'
def ck(state,text,**kw):return dict(kind='check',job_state=state,text=text,**kw)
def go(to,label):return dict(kind='nav',path=to,label=label)
def f(mode,axes='XYZ',status=None):
 return dict(mode=mode,status=status or ('Run' if mode in ('running','no-estimate','machine-only') else 'Hold:0' if mode=='paused' else 'Idle'),modal='G54',axes=list(axes),probe=False)
cases=[
('cnc-running-time','cnc','panel-landscape','Inspect reported job duration and estimated remaining time',f('running'),[go('job.yaml','Job'),ck('running',['Job control not permitted'],disable=['Pause']),go(T,'Detailed timing'),ck('running',['Job timing','2m 05s','4m 10s'],observed_time=True)]),
('lathe-paused-recovery','lathe','panel-portrait','Inspect externally paused job and its unavailable verified path',f('paused','XZ'),[go('job.yaml','Job'),go(R,'Job recovery'),ck('paused',['Controller reports paused','Job path unavailable'])]),
('laser-running-recovery','laser','wide','Inspect named active job but no confirmed selected path',f('running'),[go('job.yaml','Job'),go(R,'Job recovery'),ck('running',['Controller reports running','Job path unavailable'])]),
('plotter-job-unknown','plotter','esp-square','Recover from unconfirmed idle status and inspect alarms',f('idle','XY'),[go('job.yaml','Job'),go(R,'Job recovery'),ck('unknown',['Job state unconfirmed','Job path unavailable']),go(A,'Alarms'),ck('unknown',['Alarms'])]),
('cnc-no-estimate','cnc','small-panel','A timed job with no remaining estimate must stay No reading',f('no-estimate'),[go('job.yaml','Job'),go(T,'Detailed timing'),ck('running',['Job timing','2m 05s','No reading'],observed_time=True)]),
('lathe-running-monitor','lathe','panel-landscape','Inspect turning monitor without exercising machine controls',f('running','XZ'),[go('job.yaml','Job'),go('run-lathe.yaml','Turning monitor'),ck('running',['Turning running'])]),
('plotter-running-monitor','plotter','panel-portrait','Inspect drawing monitor without operating it',f('running','XY'),[go('job.yaml','Job'),go('run-plotter.yaml','Drawing monitor'),ck('running',['Drawing running'])]),
('laser-machine-only','laser','esp-square','Differentiate machine Run from an unconfirmed file job',f('machine-only'),[go('job.yaml','Job'),ck('unknown',['Machine running · file not confirmed']),go(R,'Job recovery'),ck('unknown',['Job state unconfirmed','Job path unavailable'])]),
('cnc-alarm-recovery','cnc','long-bar-landscape','Inspect alarm-state job recovery via read-only links',f('idle',status='Alarm'),[go('job.yaml','Job'),go(R,'Job recovery'),ck('unknown',['Job state unconfirmed']),go(A,'Alarms'),ck('unknown',['Alarms'],machine_state='Alarm')]),
('lathe-running-time','lathe','esp-square','Inspect elapsed and remaining values on square display',f('running','XZ'),[go('job.yaml','Job'),go(T,'Detailed timing'),ck('running',['2m 05s','4m 10s'],observed_time=True)]),
('laser-paused-recovery','laser','panel-landscape','Distinguish paused file job from missing controller path',f('paused'),[go('job.yaml','Job'),go(R,'Job recovery'),ck('paused',['Controller reports paused','Job path unavailable'])]),
('plotter-no-estimate','plotter','long-bar-landscape','Inspect reported elapsed but unavailable estimate on narrow panel',f('no-estimate','XY'),[go('job.yaml','Job'),go(T,'Detailed timing'),ck('running',['2m 05s','No reading'],observed_time=True)])
]
out=[]
def edge(f,p,a,b,ret=None,label=None):
 ids,src,sha=nav(f,a,b,p);target=ret or resolved(f,b)
 t,_=get(f,target)
 return dict(**{'from':a,'to':target,'action':b,'node_ids':ids,'source':src,'source_sha256':sha,'target_source':str(t),'target_sha256':sh(t),'param':None,'label':label})
for id,fam,preset,title,fixture,actions in cases:
 try:
  stack=['home.yaml'];q=[]
  for action in actions:
   a=dict(action);cur=stack[-1]
   if a['kind']=='nav':
    x=edge(fam,preset,cur,a['path'],label=a['label']);stack.append(x['to']);a['edge']=x
   else:
    p,_=get(fam,cur);a.update(path=cur,source=str(p),source_sha256=sh(p))
   q.append(a)
  ret=[edge(fam,preset,a,'back',ret=b,label='Back') for a,b in zip(stack[:0:-1],stack[-2::-1])]
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='read-only-job-observations',profile=fixture,route=[],actions=q,returns=ret))
 except Exception as e:print('SOURCE BLOCK',id,e)
print('planned',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r20-plan.json').write_text(json.dumps(out,indent=2))
