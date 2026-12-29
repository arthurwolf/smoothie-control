from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
M='shared/machine-v1/';C=M+'common/';T=C+'temperature-alt.yaml';H=M+'outputs/with-extruder/heater-presets.yaml';D=M+'connection/discovery.yaml';F=M+'outputs/fan.yaml';I='shared/device-v1/responsive/interfaces.yaml';E='shared/device-v1/responsive/ethernet.yaml';G='shared/gestures-v1/settings.yaml';G2='shared/gestures-v1/favorite-settings.yaml';W=M+'jobs/workflow.yaml'
def ck(text,**k):return dict(kind='check',text=text,**k)
def go(to,label=None,param=None):return dict(kind='nav',path=to,label=label,param=param)
def f(temp='T:24 /0 B:22 /0',hot=False,bed=False,fan=False,mapped=True,axes='XYZ',probe=False):
 outputs=[]
 if mapped:
  if hot:outputs.append(dict(id='T',label='Hotend',kind='heater',unit='celsius',min=0,max=300,write=dict(on_code='M104',parameter='S')))
  if bed:outputs.append(dict(id='B',label='Bed',kind='heater',unit='celsius',min=0,max=120,write=dict(on_code='M140',parameter='S')))
 return dict(mode='idle',status='Idle',modal='G54',axes=list(axes),probe=probe,homing='',endstops='',extra='',temp=temp,config=('extruder.hotend.enable true\n' if hot else '')+('temperature_control.bed.enable true\n' if bed else '')+('switch.fan.enable true\n' if fan else ''),outputs=outputs)
def therm(label,key,current,target,which):
 return [ck(['Temperature controls',label],temp_observed={key:current},target_observed={key:target}),go(H,label,{'heater':which}),ck(['Hotend' if which=='hotend' else 'Heated bed','Measured','Reported target','Output control not permitted'],temp_observed={key:current},target_observed={key:target})]
cases=[
 ('printer-cold-hotend-reading','printer','panel-landscape','From print preparation inspect cold reported hotend and zero target without heating',f(hot=True,bed=True),[go('print-preflight.yaml','Prepare'),go(T,'Temperatures')]+therm('Hotend 24 → 0 °C','T',24,0,'hotend')),
 ('prusa-bed-target-reading','prusa','panel-portrait','Preheat screen reports current bed and existing target independently without applying any setting',f('T:24 /0 B:40 /60',hot=True,bed=True),[go(T,'Preheat')]+therm('Heated bed 40 → 60 °C','B',40,60,'bed')),
 ('marlin-hotend-no-target','marlin','esp-square','Temperature report lacks a target; current remains known without implying setpoint',f('T:24 B:22 /0',hot=True,bed=True),[go('main.yaml','Menu'),go(T,'Temperature')]+therm('Hotend 24 °C','T',24,None,'hotend')),
 ('glcd-custom-empty','smoothie-glcd','small-panel','Inspect intentionally empty custom menu without invoking commands',f(),[go('main.yaml','Menu'),go('custom.yaml','Custom · empty'),ck(['Custom menu','No commands defined in this panel package.'])]),
 ('prusa-no-mapped-hotend','prusa','wide','Configured extruder with unmapped observation cannot claim matching hotend value',f(hot=True,mapped=False),[go('control.yaml','Control'),go(T,'Temperature'),ck(['Temperature controls','Hotend · no data'],temp_observed={'T':24})]),
 ('prusa-fan-unmapped','prusa','small-panel','Inspect configured fan without a mapped output or command authorization',f(fan=True),[go('control.yaml','Control'),go(F,'Fan'),ck(['Fan','Output control not permitted'])]),
 ('glcd-bed-observation','smoothie-glcd','panel-portrait','From legacy prepare menu see only installed heated bed, no extruder',f(bed=True),[go('main.yaml','Menu'),go(C+'prepare.yaml','Prepare'),go(T,'Temperature')]+therm('Heated bed 22 → 0 °C','B',22,0,'bed')),
 ('prusa-sensor-diagnostics','prusa','esp-square','From familiar Info menu inspect diagnostic route with no physical sensor assumptions',f(),[go('info.yaml','Info'),go(M+'diagnostics/overview.yaml','Sensor info'),ck(['Machine diagnostics','Idle'])]),
 ('marlin-advanced-diagnostics','marlin','panel-landscape','Navigate Main Configuration Advanced settings Diagnostics without editing firmware configuration',f(),[go('main.yaml','Menu'),go('configuration.yaml','Configuration'),go('advanced.yaml','Advanced settings'),go(M+'diagnostics/overview.yaml','Diagnostics'),ck(['Machine diagnostics','Idle'])]),
 ('cnc-ethernet-sim-readonly','cnc','wide','Read simulated Ethernet availability and unverified active mode without changing network',f(),[go('settings.yaml','Settings'),go(E,'Ethernet'),ck(['Ethernet','Active mode not verified','Ethernet unavailable'])]),
 ('lathe-interface-catalog','lathe','panel-portrait','Inspect available interface packages and current active selection without replacing it',f(axes='XZ'),[go('settings.yaml','Settings'),go(I,'Interface'),ck(['Interfaces','Active'])]),
 ('plotter-favorites-editor','plotter','small-panel','Inspect editor for favorites without adding, reordering, or running macros',f(axes='XY'),[go('settings.yaml','Settings'),go(G,'Special presses'),go(G2,'Edit favorites'),ck(['Edit favorites','Favorite label','Add favorite'])]),
 ('cnc-workflow-library-idle','cnc','esp-square','Locate the job workflow in All tasks and inspect idle choices without choosing a program',f(),[go('settings.yaml','Settings'),go('workspace-guide.yaml','All tasks'),go(W,'Job workflow'),ck(['Job workflow','Choose file','Current job','Job recovery'],absent=['Review cancellation','Review job'])]),
 ('laser-workflow-library-recovery','laser','panel-landscape','Find job recovery via task catalog rather than running job',f(),[go('settings.yaml','Settings'),go('workspace-guide.yaml','All tasks'),go(W,'Job workflow'),go(M+'jobs/recovery.yaml','Job recovery'),ck(['Job recovery','Job state unconfirmed','Job path unavailable'])]),
 ('prusa-info-detected-profile','prusa','1080p','From legacy Info route verify configured extruder and bed detected without granting outputs',f(hot=True,bed=True),[go('info.yaml','Info'),go(D,'Machine profile'),ck(['Detected hardware','Configuration read','Extruder detected','Heated bed detected'],profile_flags={'extruder':True,'heated_bed':True})]),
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
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='read-only-thermal-and-legacy-menu-navigation',profile=fixture,route=[],actions=q,returns=ret))
 except Exception as e:print('SOURCE BLOCK',id,e)
print('planned',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r25-plan.json').write_text(json.dumps(out,indent=2))
