from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
M='shared/machine-v1/';D=M+'connection/discovery.yaml';C=M+'common/';W=M+'motion/work-offset.yaml'
def ck(text,**k):return dict(kind='check',text=text,**k)
def go(to,label=None):return dict(kind='nav',path=to,label=label)
def f(axes='XYZ',modal='G54',probe=False,spindle=None):
 return dict(mode='idle',status='Idle',modal=modal,axes=list(axes),probe=probe,spindle=spindle)
cases=[
('cnc-profile-spindle-probe','cnc','panel-landscape','Inspect detected mill, configured spindle and probe without enabling their controls',f(probe=True),[go('settings.yaml','Settings'),go(D,'Detect machine'),ck(['Detected hardware','Configuration read','CNC detected','Spindle detected','Probe detected'],profile_flags={'cnc':True,'spindle':True,'probe':True})]),
('lathe-profile-no-probe','lathe','panel-portrait','Inspect detected lathe and spindle, no configured probe',f('XZ'),[go('settings.yaml','Settings'),go(D,'Detect machine'),ck(['Detected hardware','Configuration read','Lathe detected','Spindle detected'],absent=['Probe detected'],profile_flags={'lathe':True,'spindle':True,'probe':False})]),
('plotter-profile-no-spindle','plotter','esp-square','Inspect detected plotter and lack of spindle or probe',f('XY'),[go('settings.yaml','Settings'),go(D,'Detect machine'),ck(['Detected hardware','Configuration read','Plotter detected'],absent=['Spindle detected','Probe detected'],profile_flags={'plotter':True,'spindle':False,'probe':False})]),
('laser-profile-identity','laser','wide','Inspect detected laser profile without implying a verified power mapping',f(),[go('settings.yaml','Settings'),go(D,'Detect machine'),ck(['Detected hardware','Configuration read','Laser detected'],profile_flags={'laser':True,'spindle':False})]),
('plotter-align-known-origin','plotter','panel-landscape','Inspect alignment limitations and known drawing-coordinate frame',f('XY','G55'),[go('drawing-preflight.yaml','Prepare'),go('media-load.yaml','Media'),ck(['Manual alignment','Registration not configured','G55'],modal='G55'),go(W,'Work origin'),ck(['Active system: G55'],modal='G55')]),
('plotter-pen-unknown-origin','plotter','panel-portrait','Inspect pen assignment, lift and ambiguous origin without actuating',f('XY','G54 G55'),[go('drawing-preflight.yaml','Prepare'),go('pen.yaml','Pen'),ck(['Pen assignments not reported','Pen lift not configured','Drawing coordinates unavailable'],modal=None)]),
('laser-enclosure-unknown','laser','esp-square','Inspect door observation unavailable, without any test fire',f(),[go('laser-preflight.yaml','Prepare'),go('laser-material.yaml','Enclosure status'),ck(['Door observation','No reading','Test fire unavailable'])]),
('laser-focus-unavailable','laser','panel-portrait','Inspect focus setup limits without changing the machine state',f(),[go('laser-preflight.yaml','Prepare'),go('laser-focus.yaml','Focus'),ck(['Autofocus and framing unavailable'])]),
('lathe-turning-spindle','lathe','panel-landscape','From turning setup inspect spindle with no authorized mapping or output',f('XZ'),[go('turning-preflight.yaml','Prepare'),go('turning.yaml','Turning setup'),ck(['Turning setup','X · Radial','Z · Longitudinal']),go(C+'spindle.yaml','Spindle'),ck(['Spindle','Output mapping','No reading','Output control not permitted'])]),
('cnc-preparation-library','cnc','esp-square','Navigate global task library into milling preparation, with already detected profile',f(probe=True),[go('settings.yaml','Settings'),go('workspace-guide.yaml','All tasks'),go('milling-preflight.yaml','Preparation library'),ck(['Milling preparation','Reference','Select work system'],profile_flags={'cnc':True,'probe':True})]),
('plotter-origin-ambiguous-media','plotter','long-bar-landscape','Alignment warns on ambiguous drawing frame in very short display',f('XY','G54 G55'),[go('drawing-preflight.yaml','Prepare'),go('media-load.yaml','Media'),ck(['Manual alignment','Drawing coordinates unavailable','Registration not configured'],modal=None)]),
('lathe-preparation-library','lathe','small-panel','From task library reach turning preparation and verify its radial/longitudinal task choices',f('XZ'),[go('settings.yaml','Settings'),go('workspace-guide.yaml','All tasks'),go('turning-preflight.yaml','Preparation library'),go('turning.yaml','Turning setup'),ck(['Turning setup','X · Radial','Z · Longitudinal','Workpiece origin'])]),
]
out=[]
def edge(f,p,a,b,ret=None,label=None):
 ids,src,sha=nav(f,a,b,p);target=ret or resolved(f,b);t,_=get(f,target)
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
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='read-only-setup-capability-discovery',profile=fixture,route=[],actions=q,returns=ret))
 except Exception as e:print('SOURCE BLOCK',id,e)
print('planned',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r21-plan.json').write_text(json.dumps(out,indent=2))
