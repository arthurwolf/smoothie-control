from pathlib import Path
import json
exec(Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-build-stories-r16.py').read_text().split("M='shared/machine-v1/'")[0])
V='shared/device-v1/responsive/'
DISPLAY=V+'display-settings.yaml';INPUT=V+'input-capabilities.yaml';GEST='shared/gestures-v1/settings.yaml'
def toggle(id,key,start,end):return dict(kind='toggle',id=id,key=key,before=start,after=end)
def choose(id,key,start,end):return dict(kind='choice',id=id,key=key,before=start,after=end)
def number(id,key,start,end):return dict(kind='number',id=id,key=key,before=start,after=end)
def range_(id,key,start,end):return dict(kind='range',id=id,key=key,before=start,after=end)
def trip(method):return [choose('input_'+method+'_available','inputs.'+method,'auto','available'),choose('input_'+method+'_unavailable','inputs.'+method,'available','unavailable'),choose('input_'+method,'inputs.'+method,'unavailable','auto')]
cases=[
('cnc-reduced-motion','cnc','panel-landscape','Enable reduced motion, revisit Settings and restore the original value',['settings.yaml',DISPLAY],[toggle('reduce_display_motion','display.reduced_motion',False,True),{'kind':'revisit'},toggle('reduce_display_motion','display.reduced_motion',True,False)]),
('lathe-sound-mute','lathe','panel-portrait','Mute sound, leave and return, then restore it',['settings.yaml',DISPLAY],[toggle('sound_enabled','sound.enabled',True,False),{'kind':'revisit'},toggle('sound_enabled','sound.enabled',False,True)]),
('laser-encoder-mode','laser','small-panel','Cycle simulated encoder detection through On, Off, Auto',['settings.yaml',INPUT],trip('encoder')),
('plotter-timeout','plotter','esp-square','Set a display timeout, revisit, then restore never',['settings.yaml',DISPLAY],[number('screen_timeout','display.timeout_s',0,120),{'kind':'revisit'},number('screen_timeout','display.timeout_s',120,0)]),
('cnc-brightness-slider','cnc','1080p','Adjust screen brightness at a wide console and restore',['settings.yaml',DISPLAY],[range_('brightness','display.brightness',80,55),{'kind':'revisit'},range_('brightness','display.brightness',55,80)]),
('universal-small-joystick','universal-small','esp-round','Round panel: override simulated joystick availability and return to Auto',['settings.yaml',INPUT],trip('joystick')),
('laser-gamepad','laser','long-bar-portrait','Tall bar: override simulated gamepad availability and return to Auto',['settings.yaml',INPUT],trip('gamepad')),
('universal-large-screen-limit','universal-large','wide','Wide console: display timeout maximum and zero',['settings.yaml',DISPLAY],[number('screen_timeout','display.timeout_s',0,3600),number('screen_timeout','display.timeout_s',3600,0)]),
('plotter-independent-prefs','plotter','long-bar-landscape','Check reduced motion and sound preferences stay independent',['settings.yaml',DISPLAY],[toggle('reduce_display_motion','display.reduced_motion',False,True),toggle('sound_enabled','sound.enabled',True,False),toggle('reduce_display_motion','display.reduced_motion',True,False),toggle('sound_enabled','sound.enabled',False,True)]),
('cnc-gesture-motion','cnc','esp-square','Change reduced motion in Special presses and verify it in Display and sound',['settings.yaml',GEST],[toggle('gesture_settings_reduced_motion','display.reduced_motion',False,True),{'kind':'cross','target':DISPLAY},toggle('reduce_display_motion','display.reduced_motion',True,False)]),
('universal-small-switches','universal-small','144p','Tiny panel: toggle both local accessibility and sound settings and restore',['settings.yaml',DISPLAY],[toggle('sound_enabled','sound.enabled',True,False),toggle('reduce_display_motion','display.reduced_motion',False,True),toggle('sound_enabled','sound.enabled',False,True),toggle('reduce_display_motion','display.reduced_motion',True,False)]),
('lathe-persist-reload','lathe','small-panel','Preserve reduced motion across browser reload, reopen and restore',['settings.yaml',DISPLAY],[toggle('reduce_display_motion','display.reduced_motion',False,True),{'kind':'reload'},toggle('reduce_display_motion','display.reduced_motion',True,False)]),
]
def action_proof(fam,route,a):
 p,y=get(fam,route);found=[]
 def w(n):
  if isinstance(n,dict):
   if n.get('id')==a['id']:found.append(n)
   for c in n.get('children',[]):w(c)
 for r in [y['root']]+[v['root'] for v in y.get('variants',[]) if 'root'in v]:w(r)
 assert found,(route,a)
 for n in found:
  events=[e for seq in n.get('events',{}).values() for e in seq]
  assert events and all(e['kind']=='set_setting' and e['key']==a['key'] or e['kind']=='set_state' and e['scope']=='screen' for e in events),(route,a,events)
 return dict(source=str(p),source_sha256=sh(p),authored_nodes=len(found),event_kinds=sorted({e['kind'] for n in found for seq in n.get('events',{}).values() for e in seq}))
def step(fam,preset,a,b):
 ids,p,sha=nav(fam,a,b,preset);target=resolved(fam,b) if b!='back' else None
 return dict(from_=a,to=target,action=b,node_ids=ids,source=p,source_sha256=sha)
def edge(fam,preset,a,b,return_to=None):
 x=step(fam,preset,a,b);x['from']=x.pop('from_');x['to']=return_to or x['to'];p,_=get(fam,x['to']);x.update(target_source=str(p),target_sha256=sh(p));return x
out=[]
for id,fam,preset,title,route,acts in cases:
 try:
  stack=['home.yaml']+route
  go=[edge(fam,preset,a,b) for a,b in zip(stack,stack[1:])]
  current=route[-1];steps=[]
  for a in acts:
   a=dict(a)
   if a['kind'] in ['revisit','cross']:
    x=a.get('target',current);a['back']=edge(fam,preset,current,'back',route[-2]);a['forward']=edge(fam,preset,route[-2],x);current=x
   elif a['kind']=='reload':a['navigation']=go
   else:a.update(action_proof(fam,current,a));a['path']=current
   steps.append(a)
  ret=[edge(fam,preset,current,'back',route[-2]),edge(fam,preset,route[-2],'back','home.yaml')]
  out.append(dict(id=id,family=fam,preset=preset,title=title,fixture='no-controller',route=go,actions=steps,returns=ret,file_path=current))
 except Exception as exc:print('BLOCKED SOURCE PRECHECK',id,exc)
print('planned',len(out));Path('/media/arthur/tmp/iris-shift-notes-audit-20261224/iris-stories-r17-plan.json').write_text(json.dumps(out,indent=2))
