# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
raise SystemExit("Screen generation retired. Edit the YAML files directly. See CLAUDE.md.")
from pathlib import Path
from session_tasks import PRINT_STATE, session_tasks
from copy import deepcopy
import json, hashlib, shutil, re
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[3]/'examples'))
from yaml_scalars import can_fold, scalar_lines
from short_display import apply_short_display
from button_sizes import apply_button_sizes, controls
from parametric_nodes import arguments_condition, guard_node, merge_body, route_alias, select_value
ROOT=Path(__file__).resolve().parent.parent
CONTENT=json.loads((ROOT/'source/content.json').read_text())
CONTENT['absolute-move']={'title':'Absolute move','parent':'move.yaml'}
CONTENT.pop('about',None) # a prose-only page; screens are not documentation

def node(kind,**values):return {'kind':kind,**values}
def layout(**values):return values
def text(value,role='body',height=24,color='foreground',binding=None):
 n=node('text',text=value,layout=layout(height=height,shrink=0),style={'text_role':role,'foreground':color,'background':'transparent'})
 if binding:n['bindings']={'text':binding}
 return n
def box(children,direction='column',**values):return node('container',children=children,layout=layout(direction=direction,**values),style={'background':'transparent'})
ICON_ROOT=ROOT.parents[1]/'assets/icons/tabler'
PAGE_ICONS={'home':'cube-3d-sphere','files':'folder','file-details':'file-3d','print-confirm':'player-play','printing':'printer','paused':'player-pause','stop-confirm':'alert-triangle','complete':'check','prepare':'tools','preheat':'flame','temperature':'thermometer','move':'arrows-move','move-x':'axis-x','move-y':'axis-y','move-z':'arrows-vertical','homing':'focus-2','filament':'stack-2','load':'download','unload':'upload','tune':'adjustments-horizontal','fan':'windmill','speed-flow':'gauge','z-offset':'ruler-measure','settings':'settings','leveling':'border-all','level-point':'circle-dot','mesh':'grid-dots','motion':'route','extrusion':'droplet','about':'info-circle'}
PAGE_ICONS.update({'wifi':'wifi','wifi-networks':'scan','display-settings':'sun','live-iss':'satellite'})
PAGE_ICONS['absolute-move']='arrows-move'
PARAMETRIC_SCREENS={
 'demo-move-axis':('Move axis','axis',{'x':'move-x','y':'move-y','z':'move-z'}),
 'filament-guide':('Filament guide','operation',{'load':'load','unload':'unload'}),
}
PARAMETRIC_ROUTES={}
for name,(title,parameter,versions) in PARAMETRIC_SCREENS.items():
 first=next(iter(versions.values()))
 CONTENT[name]={'title':title,'parent':CONTENT[first]['parent']}
 for value,legacy in versions.items():PARAMETRIC_ROUTES[legacy]=(name,{parameter:value})
# The Stop button of the shared settings pages opens stop.yaml in every interface.
CONTENT['stop']={'title':'Stop print?','parent':CONTENT['stop-confirm']['parent']}
PARAMETRIC_ROUTES['stop']=('stop-confirm',{'job_screen':'history'})
# Screens that read and write the host-owned settings, network and live roots (docs/wifi-setup/DESIGN.md).
HOST_SCREENS={'wifi','wifi-networks','display-settings','live-iss'}
SETTINGS_DETOURS={'motion','extrusion','wifi','display-settings','live-iss','about'}
HISTORY_RETURN_SCREENS={'homing','file-details','move','demo-move-axis','absolute-move','leveling','level-point','mesh',
                        'filament','filament-guide','extrusion','preheat','temperature',
                        'tune','fan','speed-flow','z-offset'} | SETTINGS_DETOURS
HISTORY_DETOURS={
 'move':{'homing','filament'},'motion':{'move'},'printing':{'tune'},'tune':{'temperature','fan','speed-flow','z-offset'},
 'print-confirm':{'preheat'},'paused':{'filament'},'prepare':{'filament','preheat','temperature','move','homing'},'filament':{'load','unload','preheat','extrusion'},
 'extrusion':{'load','unload'},'preheat':set(),
 'live-iss':{'wifi'},'settings':SETTINGS_DETOURS,
}
# The embedded package must fit the firmware application slot, so the four host-root screens omit the three
# upscaled variants (priority 12, 15, 17): a 4K preview falls back to the wide layout. Flip a switch to restore them.
UPSCALED_FOR_EXISTING_SCREENS=True
UPSCALED_FOR_HOST_SCREENS=False
# Compact flow-style YAML roughly halves a screen; it decodes to the identical document (checked by comparing parsed JSON).
COMPACT_YAML_FOR_HOST_SCREENS=True
COMPACT_YAML_FOR_EXISTING_SCREENS=True
def has_upscaled_variants(name):
 if name=='absolute-move':return False
 return UPSCALED_FOR_HOST_SCREENS if name in HOST_SCREENS else UPSCALED_FOR_EXISTING_SCREENS
# Screens are an interface, not documentation (project CLAUDE.md): taglines, tips
# and explanations are dropped from the authored content before writing.
DEMO_REMOVED={
 'About this demo','Typical single-extruder FDM printer','Explore print, movement and setup.','Try simulated controls safely.',
 'All values and jobs are illustrative.','No machine requests or plugins.','Host Appearance changes the theme.',
 'Designed for the way printers work','Let the bed cool before removing parts.','No extrusion command is issued.',
 'No physical fan is controlled.','Typical single-extruder workflow.','Keep material flowing',
 'Illustrative metadata; no G-code is loaded.','Choose a print from your library','Clear the motion area on a real printer.',
 'This demo records local status only.','Establish a known position','On a real printer, clear the motion area.','Clear area first',
 'Use paper to judge nozzle clearance.','Adjust screw until light drag is felt.','Paper: light drag','Typical four-corner workflow.',
 'A consistent first layer starts here','Fixed examples, not measurements.','Local settings; no firmware changes',
 'Control how your printer moves','Check the model before resuming.','Ready when you are','Presets change local targets only.',
 'Choose a material preset','Set up the next print','No file is sent to a controller.','Your job, at a glance',
 'Adjust your printer','Local editors; no firmware changes.','Find the right balance','Local editors · Enter commits',
 'Fine-tune the current job','Negative moves closer to the bed.','Real adjustment requires care.',
}
DEMO_SHORTENED={'Offset (mm) · negative is closer to bed':'Offset (mm)',
 'Connect to Wi-Fi first, then this screen shows where the station is.':'Needs Wi-Fi.'}
def interface_text(value):
 if isinstance(value,list):
  for item in value:interface_text(item)
 elif isinstance(value,dict):
  if isinstance(value.get('text'),str):value['text']=DEMO_SHORTENED.get(value['text'],value['text'])
  if isinstance(value.get('children'),list):
   value['children']=[child for child in value['children']
    if not (child.get('kind')=='text' and not child.get('bindings') and child.get('text') in DEMO_REMOVED)
    and not any(action.get('target')=='about.yaml' for actions in child.get('events',{}).values() for action in actions)]
  for item in value.values():interface_text(item)
 return value
def action_icon(label,target=None):
 if label=='Back':return 'arrow-left'
 if label=='Home':return 'home'
 if label.startswith('Home '):return 'focus-2'
 if target in PAGE_ICONS:return PAGE_ICONS[target]
 for fragment,name in [('Pause','player-pause'),('Resume','player-play'),('Start','player-play'),('Stop','player-stop'),('Cancel','x'),('Finish','check'),('Advance','progress'),('PLA','flame'),('PETG','flame'),('Cool','thermometer'),('Disable','thermometer'),('Reset','refresh'),('Save','check'),('Apply','check'),('Load','download'),('Unload','upload'),('Fan','windmill'),('Home','home'),('Front','circle-dot'),('Rear','circle-dot'),('Center','circle-dot'),('+','arrow-right'),('−','arrow-left'),('-','arrow-left')]:
  if fragment in label:return name
 return 'adjustments-horizontal'
def icon(name,size=24,color='accent'):
 return node('icon',asset='icons/'+name+'.png',layout={'width':size,'height':size,'shrink':0},style={'foreground':color,'background':'transparent'},a11y={'label':name.replace('-',' ')})

def button(label,target=None,primary=False,height=52,role='button',mode='replace'):
 n=node('button',asset='icons/'+action_icon(label,target)+'.png',text=label,layout=layout(height=height,shrink=0),style={'background':'accent' if primary else 'raised','foreground':'on_accent' if primary else 'foreground','radius':10,'text_role':role},a11y={'label':label})
 if target:n['events']={'activate':[{'kind':'navigate','target':target+'.yaml','mode':mode}]}
 return n
def configure(original,compact=False,tiny=False):
 n=deepcopy(original);n.pop('id',None)
 if n['kind']=='text':
  n['style']={'background':'transparent','foreground':'muted','text_role':'caption' if compact else 'body'}
  n['layout']={'height':'auto','min_height':16 if compact else 26,'shrink':0}
  if 'bindings' in n:n['style'].update(foreground='foreground',text_role='compact_title' if compact else 'section');n['layout']['min_height']=24 if compact else 32
 elif n['kind']=='button':
  target=next((a['target'].removesuffix('.yaml') for a in n.get('events',{}).get('activate',[]) if a['kind']=='navigate'),None)
  n['asset']='icons/'+action_icon(n.get('text',''),target)+'.png'
  n['style']={'background':'raised','foreground':'foreground','text_role':'tiny_button' if tiny else 'label' if compact else 'button','radius':6 if compact else 10}
  n['layout']={'height':32 if tiny else 44 if compact else 60,'shrink':0}
 elif n['kind']=='number_input':
  n['style']={'background':'raised','foreground':'foreground','text_role':'compact_title' if compact else 'metric','border_color':'border','border_width':1,'radius':8}
  n['layout']={'height':36 if compact else 58,'shrink':0}
 elif n['kind']=='progress':
  n['a11y']={'label':'Print progress'};n['style']={'background':'raised','foreground':'accent','radius':4};n['layout']={'height':8 if compact else 12,'shrink':0}
 return n

def temperatures(compact=False):
 if compact:
  cards=[box([text('0 °C','compact_title',24,'foreground',f'unit(session.{key} ?? 0,"°C",0)'),
              text(label+' target','caption',14,'muted')],basis=0,grow=1,align='center')
         for label,key in [('Nozzle','nozzle'),('Bed','bed')]]
  return box(cards,'row',height=40,gap=12,shrink=0)
 cards=[]
 for label,key in [('Nozzle','nozzle'),('Bed','bed')]:
  c=box([text(label,'caption',18,'muted'),text('22 °C','metric',42),text('Target 0 °C','caption',18,'muted','unit(session.'+key+' ?? 0,"°C target",0)')],padding=16,gap=6,basis=0,grow=1,height=120,shrink=0)
  c['style']={'background':'raised','radius':12};cards.append(c)
 return box(cards,'row',height=120,shrink=0,gap=12)

def printer_visual():
 # An illustrative printer/build-volume diagram, not a measured toolpath.
 drawing=[{'kind':'line','points':[{'x':30,'y':140},{'x':30,'y':30},{'x':225,'y':30},{'x':225,'y':140}],'color':'diagram','width':2}, {'kind':'line','points':[{'x':20,'y':140},{'x':235,'y':140}],'color':'muted','width':2}, {'kind':'line','points':[{'x':30,'y':60},{'x':225,'y':60}],'color':'diagram','width':2}, {'kind':'rounded_rect','x':112,'y':48,'width':25,'height':28,'radius':5,'color':'accent'}, {'kind':'line','points':[{'x':124,'y':76},{'x':124,'y':90}],'color':'accent','width':2}, {'kind':'polyline','points':[{'x':91,'y':112},{'x':123,'y':95},{'x':158,'y':112},{'x':123,'y':130},{'x':91,'y':112}],'color':'accent','width':2}, {'kind':'polyline','points':[{'x':91,'y':112},{'x':91,'y':129},{'x':123,'y':147},{'x':158,'y':129},{'x':158,'y':112}],'color':'diagram','width':2}, {'kind':'line','points':[{'x':123,'y':130},{'x':123,'y':147}],'color':'diagram','width':2}]
 return node('canvas',layout={'width':260,'height':160,'shrink':0},draw=drawing,style={'background':'transparent'},a11y={'label':'Illustrative printer build volume'})

def home_body(compact=False,tiny=False,narrow=False):
 if compact:
  buttons=[button(label,target,height=28 if tiny else 44,role='tiny_button' if tiny else 'label',primary=target=='files') for label,target in [('Print','files'),('Prepare','prepare'),('Tune','tune'),('Settings','settings')]]
  if not narrow:
   for n in buttons:n['layout']['basis']={'percent':48}
  grid=box(buttons,'column' if narrow else 'row',wrap=not narrow,gap=4 if tiny else 6,height=194 if narrow else 60 if tiny else 94,shrink=0)
  return [grid] if tiny else [temperatures(True),text('No job','caption',20,'muted','session.status ?? "No job"'),grid]
 visual=box([text('Demo printer','caption',20,'muted'),printer_visual(),text('No job','section',32,'foreground','session.status ?? "No job"')],basis=0,grow=1,align='center',justify='center',padding=16,gap=10)
 visual['style']={'background':'surface','radius':14}
 actions=[]
 for label,target in [('Print','files'),('Prepare','prepare'),('Tune','tune'),('Settings','settings')]:
  n=button(label,target,primary=target=='files',height=54);n['layout']['basis']={'percent':48};actions.append(n)
 side=box([temperatures(),box(actions,'row',wrap=True,gap=10,height=118,shrink=0)],basis=0,grow=1.15,gap=16,justify='center')
 # Diagram column: label, canvas, status, two gaps and vertical padding.
 return [box([visual,side],'row',grow=1,gap=20,min_height=264)]

MENU={'prepare','settings','move','filament','tune','files','leveling'}
DESCRIPTIONS={'prepare':'Set up the next print','settings':'Adjust your printer','move':'Position each axis','filament':'Keep material flowing','tune':'Fine-tune the current job','files':'Choose a print from your library','leveling':'A consistent first layer starts here','print-confirm':'Review before starting','stop-confirm':'Cancel the current demonstration?','temperature':'Thermal controls','speed-flow':'Find the right balance','motion':'Control how your printer moves','extrusion':'Material delivery','z-offset':'First-layer adjustment','preheat':'Choose a material preset','homing':'Establish a known position','printing':'Your job, at a glance','paused':'Ready when you are','complete':'Your print is complete','about':'Designed for the way printers work'}


# ---- Host-root screens: Wi-Fi, networks, display and live data -------------------------------------------------
# Every geometry value of a drawing is an '=' expression of the node size (w, h), so the generic upscale() pass,
# which only multiplies plain numbers, keeps these canvases correct. Controls write through set_setting; there is
# no Save button: the host validates, persists to config.yaml and answers with the authoritative settings root.
def E(expression):return '='+expression
def host_sizes(compact,tiny):
 return {'field':28 if tiny else 36 if compact else 52,'button':28 if tiny else 40 if compact else 52,'label':14 if tiny else 16 if compact else 26,'gap':4 if tiny else 6 if compact else 12,'pad':6 if tiny else 8 if compact else 16,'dot':10 if tiny else 12 if compact else 16,'bars':(24,18) if tiny else (30,22) if compact else (40,30),'map':70 if tiny else 110 if compact else 190,'label_role':'micro' if tiny else 'caption' if compact else 'body','value_role':'label' if tiny else 'compact_title' if compact else 'section','input_role':'tiny_button' if tiny else 'label' if compact else 'section','button_role':'tiny_button' if tiny else 'label' if compact else 'button'}
def hx_text(id,value,compact,tiny,binding=None,primary=False,visible=None):
 z=host_sizes(compact,tiny)
 n=node('text',id=id,text=value,layout={'height':'auto','min_height':z['label'] if not primary else z['label']+(2 if tiny else 6 if compact else 8),'shrink':0},style={'background':'transparent','foreground':'foreground' if primary else 'muted','text_role':z['value_role'] if primary else z['label_role']})
 if binding:n['bindings']={'text':binding}
 if visible:n['visible_when']=visible
 return n
def hx_card(id,children,compact,tiny,visible=None):
 z=host_sizes(compact,tiny);c=box(children,gap=z['gap'],padding=z['pad'],shrink=0);c['id']=id;c['style']={'background':'raised','radius':6 if compact else 12}
 if visible:c['visible_when']=visible
 return c
def hx_row(id,children,compact,tiny,**values):
 z=host_sizes(compact,tiny);r=box(children,'row',align='center',gap=z['gap'],shrink=0,**values);r['id']=id;return r
def hx_canvas(id,label,width,height,draw,visible=None):
 n=node('canvas',id=id,layout={'width':width,'height':height,'shrink':0},draw=draw,style={'background':'transparent'},a11y={'label':label})
 if visible:n['visible_when']=visible
 # Decorative: keeps the canvas out of the focus order (documented workaround, components-gaps-disposition.md item 5).
 n['enabled_when']='false'
 return n
def hx_dot(id,label,color_expression,compact,tiny):
 size=host_sizes(compact,tiny)['dot']
 return hx_canvas(id,label,size,size,[{'kind':'circle','x':E('w / 2'),'y':E('h / 2'),'radius':E('min(w, h) / 2'),'fill':E(color_expression)}])
def hx_bars(compact,tiny):
 width,height=host_sizes(compact,tiny)['bars'];draw=[]
 for i,threshold in enumerate([-90,-75,-65,-55]):
  bar_height=0.25*(i+1)
  draw.append({'kind':'rounded_rect','x':E('w * %s'%(0.04+0.25*i)),'y':E('h * %s'%(1-bar_height)),'width':E('w * 0.19'),'height':E('h * %s'%bar_height),'radius':E('1'),'fill':E("(network.rssi ?? -127) >= %d ? 'accent' : 'disabled'"%threshold)})
 return hx_canvas('wifi_signal_bars','Signal strength bars',width,height,draw)
def hx_field(id,label,control,compact,tiny):
 z=host_sizes(compact,tiny);g=box([hx_text(id+'_label',label,compact,tiny),control],gap=2 if compact else 8,shrink=0);g['id']=id
 if not compact:g['layout']['max_width']=640
 return g
def hx_text_input(id,label,key,compact,tiny,max_length,charset,secret=False,placeholder='Tap to edit'):
 z=host_sizes(compact,tiny)
 n=node('text_input',id=id,bindings={'value':'settings.%s ?? ""'%key},placeholder='Tap to edit',max_length=max_length,charset=charset,layout={'height':z['field'],'shrink':0},style={'background':'raised','foreground':'foreground','border_color':'border','border_width':1,'radius':8,'text_role':z['input_role']},a11y={'label':label},events={'change':[{'kind':'set_setting','key':key,'value_expr':'screen.draft_'+id}]})
 n['placeholder']=placeholder
 if secret:n['secret']=True
 return n
def hx_number_input(id,label,key,default,minimum,maximum,step,compact,tiny):
 z=host_sizes(compact,tiny)
 return node('number_input',id=id,bindings={'value':'settings.%s ?? %s'%(key,default)},min=minimum,max=maximum,step=step,layout={'height':z['field'],'shrink':0},style={'background':'raised','foreground':'foreground','border_color':'border','border_width':1,'radius':8,'text_role':z['input_role']},a11y={'label':label},events={'change':[{'kind':'set_setting','key':key,'value_expr':'screen.draft_'+id}]})
def hx_switch(id,label,key,default,compact,tiny):
 z=host_sizes(compact,tiny)
 current='settings.%s ?? %s'%(key,default)
 return node('switch',id=id,label=label,bindings={'value':current},layout={'min_height':z['button'],'shrink':0},
             events={'change':[{'kind':'set_setting','key':key,'value':{'expr':'!(%s)'%current}}]})
def hx_button(id,label,target,compact,tiny):
 z=host_sizes(compact,tiny);b=button(label,target,height=z['button'],role=z['button_role']);b['id']=id
 if not compact:b['layout']['max_width']=640
 return b

def hx_scan_button(compact,tiny):
 # network.scan is the host's command key: the host starts a scan, answers with the unchanged settings root and
 # publishes network.scanning and network.networks. The list screen only displays them.
 b=hx_button('wifi_scan','Scan','wifi-networks',compact,tiny)
 b['events']['activate'].insert(0,{'kind':'set_setting','key':'network.scan','value':True})
 b['events']['activate'][1]['mode']='push'
 return b

def hx_pair(id,first,second,compact,tiny):
 # Two controls side by side so every control of a settings screen stays inside a 320x240 panel (focus never scrolls: a control that is fully clipped cannot be reached with next/previous).
 z=host_sizes(compact,tiny);r=hx_row(id,[first,second],compact,tiny)
 r['layout']['align']='start'
 for child in (first,second):child['layout'].update(grow=1,basis=0);child['layout'].pop('max_width',None)
 return r

NETWORK_STATE_COLOR="(network.state ?? 'off') == 'connected' ? 'success' : (network.state ?? 'off') == 'connecting' ? 'warning' : (network.state ?? 'off') == 'failed' ? 'error' : (network.state ?? 'off') == 'no_credentials' ? 'warning' : 'disabled'"
NETWORK_STATE_TEXT='(network.state ?? "") == "connected" ? "Connected" : (network.state ?? "") == "connecting" ? "Connecting..." : (network.state ?? "") == "failed" ? "Connection failed" : (network.state ?? "") == "disconnected" ? "Disconnected" : (network.state ?? "") == "no_credentials" ? ((settings.wifi.ssid ?? "") == "" ? "No network chosen" : "Password required") : (network.state ?? "") == "off" ? "Radio off" : "Status unknown"'
INTERNET_COLOR="(network.internet ?? 'unknown') == 'online' ? 'success' : (network.internet ?? 'unknown') == 'checking' ? 'warning' : (network.internet ?? 'unknown') == 'offline' ? 'error' : 'disabled'"
INTERNET_TEXT='(network.internet ?? "unknown") == "online" ? "Internet · online" : (network.internet ?? "unknown") == "checking" ? "Internet · checking…" : (network.internet ?? "unknown") == "offline" ? "Internet · offline" : "Internet · not checked"'
ISS_ONLINE='(network.internet ?? "unknown") == "online"'
ISS_ENABLED='(settings.live.enabled ?? true)'
ISS_OK=f'{ISS_ENABLED} && {ISS_ONLINE} && (live.status ?? "idle") == "ok"'
ISS_HAS_POSITION=f'{ISS_OK} && (live.iss_lat ?? "missing") != "missing" && (live.iss_lon ?? "missing") != "missing"'

def wifi_body(compact,tiny):
 status=hx_text('wifi_state_text','Status unknown',compact,tiny,NETWORK_STATE_TEXT,primary=True)
 status['layout'].update(grow=1,basis=0)
 if compact and not tiny:status['style']['text_role']='label'
 state=hx_row('wifi_state_row',[hx_dot('wifi_state_dot','Connection state indicator',NETWORK_STATE_COLOR,compact,tiny),status],compact,tiny)
 internet=hx_row('wifi_internet_row',[hx_dot('wifi_internet_dot','Internet state indicator',INTERNET_COLOR,compact,tiny),hx_text('wifi_internet_text','Internet · not checked',compact,tiny,INTERNET_TEXT)],compact,tiny)
 internet['children'][1]['layout'].update(grow=1,basis=0)
 # Details come after the controls: on a small panel only what fits is reachable with next/previous, and the controls matter most.
 card=hx_card('wifi_status_card',[
  hx_text('wifi_ssid_text','No active network',compact,tiny,
          'network.state == "connected" ? concat("Connected to ", network.ssid ?? "unknown") : "No active network"'),
  hx_text('wifi_ip_text','No IP address',compact,tiny,'(network.ip ?? "") != "" ? concat("IP address: ", network.ip) : "No IP address"'),
  hx_row('wifi_signal_row',[hx_bars(compact,tiny),
   hx_text('wifi_signal_text','Signal: -',compact,tiny,'(network.rssi ?? 0) == 0 ? "Signal: -" : concat("Signal: ", fmt(network.rssi, 0), " dBm")'),
  ],compact,tiny),
  internet,
  hx_text('wifi_test_result','',compact,tiny,'(live.ip_test ?? "idle") == "checking" ? "Testing internet..." : (live.ip_test ?? "idle") == "success" ? concat("Public IP: ", live.public_ip ?? "") : (live.ip_test ?? "idle") == "failure" ? concat("Test failed: ", live.ip_test_error ?? "Unknown error") : ""',visible='(live.ip_test ?? "idle") != "idle"'),
 ],compact,tiny)
 connection_error=hx_text('wifi_error_text','',compact,tiny,'network.error ?? ""',visible='(network.error ?? "") != ""')
 save_error=hx_text('wifi_persistence_error','',compact,tiny,'settings.wifi_persistence_error ?? ""',visible='(settings.wifi_persistence_error ?? "") != ""')
 ssid=hx_text_input('wifi_ssid','Network name','wifi.ssid',compact,tiny,32,'ssid',placeholder='Wi-Fi name' if compact else 'Network name')
 password=hx_text_input('wifi_password','Password','wifi.password',compact,tiny,63,'password',secret=True,placeholder='Password')
 def command(id,label,key):
  b=hx_button(id,label,'wifi',compact,tiny)
  b['asset']='icons/%s.png'%{'wifi_disconnect':'plug-x','wifi_test':'activity','wifi_forget':'trash'}.get(id,'wifi')
  b['events']={'activate':[{'kind':'set_setting','key':key,'value':True}]}
  if id=='wifi_disconnect':b['enabled_when']='network.state == "connected" || network.state == "connecting"'
  if id=='wifi_connect':
   b['enabled_when']='(settings.wifi.enabled ?? true) && (settings.wifi.ssid ?? "") != "" && network.state != "connecting"'
   b['bindings']={'text':'network.state == "connected" && network.ssid == settings.wifi.ssid ? "Reconnect" : "Connect"'}
   b['style'].update(background='accent',foreground='on_accent')
   b['a11y']['disabled_reason']='Turn Wi-Fi on and choose a network first.'
  if id=='wifi_test':
   b['bindings']={'text':'(live.ip_test ?? "") == "checking" ? "Testing…" : "Test Wi-Fi"'}
   b['enabled_when']='(live.ip_test ?? "") != "checking"'
  if id in ('wifi_disconnect','wifi_forget'):
   b['style'].update(background='transparent',foreground='foreground')
  if id=='wifi_forget':b['enabled_when']='(settings.wifi.ssid ?? "") != ""'
  return b
 forget=command('wifi_forget','Forget','network.forget')
 forget['events']['activate']=[{'kind':'set_setting','key':'wifi.password','value':''},{'kind':'set_setting','key':'wifi.ssid','value':''}]
 radio=hx_switch('wifi_enabled','Wi-Fi','wifi.enabled','true',compact,tiny)
 selected=hx_text('wifi_selected','No network chosen',compact,tiny,
                  'concat("Selected · ", settings.wifi.ssid ?? "")',
                  visible='(settings.wifi.ssid ?? "") != "" && (network.state != "connected" || network.ssid != settings.wifi.ssid)')
 selected['wrap']='word'
 return [state,selected,
  hx_pair('wifi_action_row',radio,hx_scan_button(compact,tiny),compact,tiny),
  connection_error,save_error,hx_pair('wifi_entry_row',ssid,password,compact,tiny),
  hx_pair('wifi_connection_row',command('wifi_connect','Connect','network.connect'),command('wifi_disconnect','Disconnect','network.disconnect'),compact,tiny),
  hx_pair('wifi_test_row',command('wifi_test','Test Wi-Fi','network.test'),forget,compact,tiny),card]

def networks_body(compact,tiny):
 # All supported scan entries belong to the same scrolling region.
 z=host_sizes(compact,tiny);height=28 if tiny else 32 if compact else 44
 empty=' && '.join('(network.networks.%d.ssid ?? "") == ""'%i for i in range(16))
 rescan=button('Rescan','wifi-networks',height=height,role=z['button_role']);rescan['id']='networks_rescan'
 rescan['events']={'activate':[{'kind':'set_setting','key':'network.scan','value':True}]}
 scanning='(network.scanning ?? false)'
 scan_failed='(network.scan_error ?? "") != ""'
 results_ready=f'!{scanning} && !({scan_failed})'
 rescan['enabled_when']=f'!{scanning}'
 nodes=[rescan,
  hx_text('networks_header','Scanning for networks…',compact,tiny,visible=scanning),
  hx_text('networks_error','',compact,tiny,'concat("Scan failed: ", network.scan_error ?? "", ".")',visible=f'!{scanning} && ({scan_failed})'),
  node('empty_state',id='networks_empty',title='No networks found',size='small',
       description='Move closer and rescan.' if not tiny else 'Try Rescan.',
       visible_when=f'{results_ready} && ({empty})',layout=layout(shrink=0)),
 ]
 nodes[2]['wrap']='word'
 nodes[2]['style']['foreground']='error'
 for i in range(16):
  ssid='(network.networks.%d.ssid ?? "")'%i;rssi='(network.networks.%d.rssi ?? 0)'%i;secure='(network.networks.%d.secure ?? false)'%i
  # A network name may occupy 32 bytes; leave room for the wrapped name,
  # signal and security marker alongside the icon on narrow panels.
  slot=button('Network','wifi',height=48 if tiny else 112 if compact else 76,role=z['button_role']);slot['id']='network_slot_%d'%i;slot['wrap']='word';slot['max_lines']=3  # word wrap still splits a name with no spaces
  slot['bindings']={'text':'concat(%s, "  ", fmt(%s, 0), " dBm", %s ? " · secured" : " · open")'%(ssid,rssi,secure)}
  slot['visible_when']=f'{results_ready} && {ssid} != ""';slot['a11y']={'label':'Use this network'}
  slot['events']={'activate':[{'kind':'set_setting','key':'wifi.password','value':'','if':'%s != (settings.wifi.ssid ?? "") || %s == false'%(ssid,secure)},{'kind':'set_setting','key':'wifi.ssid','value_expr':ssid},
   # A secured network needs its password next; an open one only needs Connect.
   {'kind':'set_state','scope':'session','key':'return_focus','value':{'expr':f'{secure} ? "wifi_password" : "wifi_connect"'}},{'kind':'back'}]}
  nodes.append(slot)
 return nodes

def display_body(compact,tiny):
 timeout=hx_number_input('screen_timeout','Screen timeout seconds, zero means never','display.timeout_s',0,0,3600,15,compact,tiny)
 if tiny:timeout['a11y']={'label':'Timeout s;0=off','description':'Screen timeout seconds, zero means never'}
 pair=hx_pair('display_row',hx_field('brightness_field','Brightness · 5–100%',hx_number_input('brightness','Brightness percent','display.brightness',80,5,100,5,compact,tiny),compact,tiny),
  hx_field('timeout_field','Timeout (s), 0 = never' if compact else 'Screen timeout (seconds, 0 = never)',timeout,compact,tiny),compact,tiny)
 if tiny:pair['children'][1]['children'][0]['text']='Timeout s · 0=never'
 if not tiny:
  pair['layout'].update(direction='column',align='stretch')
  for field in pair['children']:
   field['layout'].pop('grow',None)
   field['layout'].pop('basis',None)
 seconds='(settings.display.timeout_s ?? 0)'
 effective=hx_text('timeout_summary','Screen stays on',compact,tiny,
                   f'{seconds} == 0 ? "Screen stays on" : {seconds} < 60 ? concat("Off after ", text({seconds}), " s") : '
                   f'concat("Off after ", text(floor({seconds} / 60)), " min ", text(mod({seconds}, 60)), " s")')
 return [hx_text('display_card_note','Settings storage unavailable. Changes last until restart.',compact,tiny,
                 visible='(settings.available ?? true) == false'),
         pair,effective,hx_switch('reduce_display_motion','Reduced motion','display.reduced_motion','false',compact,tiny),
         hx_switch('sound_enabled','Sound','sound.enabled','true',compact,tiny)]

def world_map(compact,tiny):
 def lon(degrees):return '((%s + 180) / 360 * w)'%degrees
 def lat(degrees):return '((90 - %s) / 180 * h)'%degrees
 draw=[{'kind':'rect','x':E('0'),'y':E('0'),'width':E('w'),'height':E('h'),'fill':E("'background'")}]
 # Simplified continents: filled ellipses in degrees, labelled as such in the caption below the map.
 for name,x,y,rx,ry in [('north america',-100,45,32,17),('south america',-60,-15,13,26),('europe',15,50,18,9),('africa',20,5,21,30),('asia',90,45,55,19),('australia',135,-25,17,9)]:
  draw.append({'kind':'ellipse','x':E(lon(x)),'y':E(lat(y)),'rx':E('w * %s'%(rx/360)),'ry':E('h * %s'%(ry/180)),'fill':E("'muted'"),'opacity':E('0.3')})
 for k in range(1,6):draw.append({'kind':'rect','x':E('w * %s'%(k/6)),'y':E('0'),'width':E('1'),'height':E('h'),'fill':E("'border'")})
 for k in [0.25,0.5,0.75]:draw.append({'kind':'rect','x':E('0'),'y':E('h * %s'%k),'width':E('w'),'height':E('1'),'fill':E("'border'")})
 position='((live.iss_lon ?? 0) + 180) / 360 * w'
 height_expr='(90 - (live.iss_lat ?? 0)) / 180 * h'
 for factor,opacity in [(2.2,'0.3'),(1,'1')]:
  draw.append({'kind':'circle','x':E(position),'y':E(height_expr),'radius':E('max(3, min(w, h) * 0.045) * %s'%factor),'fill':E("'accent'"),'opacity':E(opacity)})
 return hx_canvas('iss_map','Simplified world map with the position of the International Space Station',{'percent':100},host_sizes(compact,tiny)['map'],draw,visible=ISS_HAS_POSITION)

def live_body(compact,tiny):
 z=host_sizes(compact,tiny)
 empty_icon=icon('wifi',16 if tiny else 24 if compact else 36,'muted');empty_icon['id']='iss_empty_icon'
 empty=hx_card('iss_needs_internet',[hx_row('iss_empty_row',[empty_icon,dict(hx_text('iss_empty_title','Needs internet',compact,tiny,primary=True),wrap='word')],compact,tiny),
  *([] if compact else [hx_text('iss_empty_hint','Connect to Wi-Fi first, then this screen shows where the station is.',compact,tiny)]),hx_button('iss_open_wifi','Wi-Fi settings','wifi',compact,tiny)],compact,tiny,visible=f'{ISS_ENABLED} && !({ISS_ONLINE})')
 status=f'!{ISS_ENABLED} ? "Live data is off" : {ISS_OK} ? "International Space Station" : (live.status ?? "idle") == "error" ? "Could not load ISS data" : "Loading ISS data..."'
 age=hx_canvas('iss_age','Seconds since the last update',{'percent':100},z['label']+2,[{'kind':'text','x':E('0'),'y':E('h / 2'),'baseline':'middle','text_role':z['label_role'],'fill':E("'muted'"),'text':E('concat("Updated ", fmt(floor(((time.ms ?? 0) - (live.updated_ms ?? 0)) / 1000), 0), " s ago")'),'if':E('(live.updated_ms ?? 0) > 0 && (time.ms ?? 0) >= (live.updated_ms ?? 0)')}],visible=ISS_OK)
 age['animate']={'fps':1}
 online=hx_card('iss_data_card',[hx_text('iss_status_text','Loading ISS data...',compact,tiny,status,primary=True),
  hx_text('iss_latitude','Latitude: —',compact,tiny,'concat("Latitude: ", (live.iss_lat ?? "missing") == "missing" ? "—" : concat(fmt(live.iss_lat, 2), "°"))',visible=ISS_OK),
  hx_text('iss_longitude','Longitude: —',compact,tiny,'concat("Longitude: ", (live.iss_lon ?? "missing") == "missing" ? "—" : concat(fmt(live.iss_lon, 2), "°"))',visible=ISS_OK),
  hx_text('iss_people','People in space: —',compact,tiny,'concat("People in space: ", (live.people_in_space ?? "missing") == "missing" ? "—" : fmt(live.people_in_space, 0))',visible=ISS_OK),
  hx_text('iss_time','Position time: —',compact,tiny,'(live.iss_time ?? "missing") == "missing" ? "Position time: —" : concat("Position time: ", fmt(mod(floor(live.iss_time / 3600), 24), 0), ":", mod(floor(live.iss_time / 60), 60) < 10 ? "0" : "", fmt(mod(floor(live.iss_time / 60), 60), 0), " UTC")',visible=ISS_OK),age],compact,tiny,visible=f'!{ISS_ENABLED} || {ISS_ONLINE}')
 caption='(live.source ?? "") == "preview-mock" ? "PREVIEW MOCK data. Simplified map, not to scale." : "Simplified map, not to scale. Data: open-notify.org"'
 check_wifi=hx_button('iss_error_wifi','Check Wi-Fi','wifi',compact,tiny)
 check_wifi['visible_when']=f'{ISS_ENABLED} && {ISS_ONLINE} && (live.status ?? "idle") == "error"'
 return [hx_switch('live_enabled','Live data','live.enabled','true',compact,tiny),empty,online,check_wifi,world_map(compact,tiny),hx_text('iss_map_caption','Simplified map, not to scale. Data: open-notify.org',compact,tiny,caption,visible=ISS_HAS_POSITION)]

def host_body(name,compact,tiny):
 return {'wifi':wifi_body,'wifi-networks':networks_body,'display-settings':display_body,'live-iss':live_body}[name](compact,tiny)

def demo_state_button(label,key,value,compact,tiny,scope='session'):
 control=button(label,height=26 if tiny else 40 if compact else 52,role='tiny_button' if compact else 'button')
 control.pop('asset')
 control['events']={'activate':[{'kind':'set_state','scope':scope,'key':key,'value':value}]}
 return control

def demo_jog_controls(axis,compact,tiny):
 position=f'(session.{axis} ?? 0)'
 heading=text(f'{axis.upper()} position', 'caption' if compact else 'section', 18 if compact else 28,
              binding=f'concat("{axis.upper()} ", fmt({position}, 2), " mm")')
 limit=250 if axis=='z' else 220
 rows=[]
 for distance in (0.1,1,10):
  controls=[]
  for sign,glyph in ((-1,'−'),(1,'+')):
   value={'expr':f'min({limit}, max(0, {position} + ({sign*distance:g})))'}
   control=demo_state_button(f'{glyph}{distance:g} mm',axis,value,compact,tiny)
   control['text']=f'{distance:g} mm'
   control['asset']='icons/square-rounded-'+('plus' if sign>0 else 'minus')+'.png'
   control.setdefault('extensions',{})['smoothie:step-sign']=glyph
   control['layout'].update(grow=1,basis=0)
   controls.append(control)
  rows.append(box(controls,'row',gap=6,shrink=0))
 return heading,rows

def demo_jog_body(name,compact,tiny):
 axis=name[-1]
 position=f'(session.{axis} ?? 0)'
 editor_open='(screen.precise_move ?? (parameters.entry == "exact")) == true'
 position_label,rows=demo_jog_controls(axis,compact,tiny)
 for row in rows:
  row['visible_when']='(screen.precise_move ?? (parameters.entry == "exact")) == false'
 exact=configure(next(n for n in CONTENT[name]['nodes'] if n['kind']=='number_input'),compact,tiny)
 exact_id=f'demo_exact_{axis}'
 if tiny:
  position_label['visible_when']='(screen.precise_move ?? (parameters.entry == "exact")) == false'
  exact['layout']['height']=28
 exact.update(id=exact_id,bindings={'value':position},events={'change':[
  {'kind':'set_state','scope':'session','key':axis,'value':{'expr':f'screen.draft_{exact_id}'}}
 ]})
 precision=box(([exact] if tiny else [text('Go to position (mm)','caption',18),exact]),gap=4,shrink=0)
 precision['visible_when']=editor_open
 home=configure(next(n for n in CONTENT[name]['nodes'] if n.get('text')==f'Simulate home {axis.upper()}'),compact,tiny)
 home['asset']='icons/focus-2.png'
 home['events']['activate'].append(dict(kind='set_state',scope='session',key='last_reference',
                                        value='Last simulated reference · '+axis.upper()))
 home['visible_when']='(screen.precise_move ?? (parameters.entry == "exact")) == false'
 return [position_label,*rows,precision,home]

def demo_xy_wheel():
 # Use the axis pad's three-ring geometry and axis orientation with demo-only state.
 distance='sqrt(pow(pointer.u * 100 - 50, 2) + pow(pointer.v * 100 - 50, 2))'
 sector='mod(floor((atan2(pointer.v * 100 - 50, pointer.u * 100 - 50) + 45) / 90), 4)'
 draw=[]
 actions=[]
 for ring,step in enumerate((0.1,1,10)):
  inner=18+10*ring
  outer=inner+10
  midpoint=(inner+outer)/2
  thickness=8.5
  for index,(axis,sign) in enumerate((('x',1),('y',-1),('x',-1),('y',1))):
   angle=90*index
   draw.append(dict(kind='ring',x=50,y=50,radius=midpoint+thickness/2,thickness=thickness,
                    start_angle=angle-43.5,end_angle=angle+43.5,color='accent',opacity=0.4+ring*0.1))
   x,y=((50+midpoint,50),(50,50+midpoint),(50-midpoint,50),(50,50-midpoint))[index]
   draw.append(dict(kind='text',x=x,y=y,text=f'{sign*step:+g}',text_role='micro',
                    anchor='middle',baseline='middle',color='foreground'))
   actions.append({'kind':'set_state','scope':'session','key':axis,
                   'if':f'{distance} >= {inner} && {distance} < {outer} && {sector} == {index}',
                   'value':{'expr':f'clamp((session.{axis} ?? 0) + ({sign*step:g}), 0, 220)'}})
 position=text('XY position','caption',24,
               binding='concat("X ", fmt(session.x ?? 0, 2), "  Y ", fmt(session.y ?? 0, 2), " mm")')
 wheel=node('canvas',id='demo_xy_wheel',view_box=[0,0,100,100],fit='meet',
            extensions={'smoothie-control:hint-placement':'bottom-right'},
            a11y={'label':'Simulated XY jog wheel'},layout=layout(width=208,height=208,shrink=0),
            draw=draw,events={'press':actions})
 return box([position,wheel],gap=4,shrink=0)

def demo_absolute_body(compact,tiny):
 duration=900
 progress=f'clamp(((time.ms ?? 0) - (screen.move_started ?? {-duration})) / {duration}, 0, 1)'
 moving=f'{progress} < 1'
 def put(key,expr,scope='screen'):
  return {'kind':'set_state','scope':scope,'key':key,'value':{'expr':expr}}
 def head(axis):
  return f'((screen.from_{axis} ?? session.{axis} ?? 0) * (1 - {progress}) + (session.{axis} ?? 0) * {progress})'
 def travel():
  return [*(put('from_'+a,head(a)) for a in 'xy'),
          *(put(a,f'screen.target_{a} ?? session.{a} ?? 0','session') for a in 'xy'),
          put('move_started','time.ms ?? 0')]
 def xy(x,y):return {'x':E(x),'y':E(y)}
 def line(start,end,color,width=1,visible=None):
  item={'kind':'line','points':[xy(*start),xy(*end)],'color':color,'width':width}
  if visible:item['if']=E(visible)
  return item
 def map_x(value):return f'w * (0.04 + 0.92 * ({value}) / 220)'
 def map_y(value):return f'h * (0.96 - 0.92 * ({value}) / 220)'
 x,y=map_x(head('x')),map_y(head('y'))
 tx=map_x('screen.target_x ?? session.x ?? 0')
 ty=map_y('screen.target_y ?? session.y ?? 0')
 end_x,end_y=map_x('session.x ?? 0'),map_y('session.y ?? 0')
 draw=[{'kind':'rect','x':'=w * 0.04','y':'=h * 0.04','width':'=w * 0.92','height':'=h * 0.92','fill':'raised'}]
 for tick in ('0.04','0.27','0.50','0.73','0.96'):
  draw.extend([line((f'w * {tick}','h * 0.04'),(f'w * {tick}','h * 0.96'),'border',0.5),
               line(('w * 0.04',f'h * {tick}'),('w * 0.96',f'h * {tick}'),'border',0.5)])
 draw.extend([line((x,y),(end_x,end_y),'accent',1,moving),
              line((f'({tx}) - 5',ty),(f'({tx}) + 5',ty),'muted'),
              line((tx,f'({ty}) - 5'),(tx,f'({ty}) + 5'),'muted'),
              line((f'({x}) - 6',y),(f'({x}) + 6',y),'foreground',1.4),
              line((x,f'({y}) - 6'),(x,f'({y}) + 6'),'foreground',1.4)])
 canvas=node('canvas',id='absolute_work_area',
             layout={'width':{'percent':100},'grow':1,'basis':0},
             a11y={'label':'Simulated work area'},
             draw=draw,animate={'fps':15},enabled_when=f'!({moving})',
             events={'press':[put('target_x','round(clamp((pointer.x / w - 0.04) / 0.92, 0, 1) * 2200) / 10'),
                              put('target_y','round(clamp((0.96 - pointer.y / h) / 0.92, 0, 1) * 2200) / 10')],
                     'activate':travel()})
 fields=[]
 for axis in 'xy':
  field_id=f'absolute_target_{axis}'
  field=node('number_input',id=field_id,min=0,max=220,step=0.1,
             layout={'height':28 if tiny else 40,'grow':1,'basis':0,'shrink':0},
             a11y={'label':f'Target {axis.upper()} (mm)'},
             bindings={'value':f'screen.target_{axis} ?? session.{axis} ?? 0'},
             events={'change':[put('target_'+axis,'screen.draft_'+field_id)]})
  caption=text(axis.upper(),'caption',16)
  caption['id']=f'absolute_target_{axis}_label'
  caption['layout']['width']=12
  fields.extend([caption,field])
 go=button('Move',height=28 if tiny else 40,role='tiny_button' if compact else 'button')
 go.pop('asset')
 go['layout']['width']=56 if compact else 72
 go.update(events={'activate':travel()},enabled_when=f'!({moving})',a11y={'label':'Move to target'})
 readout=text('Simulated work coordinates (mm)','caption',16 if compact else 24,
              binding=f'concat("Work · X ", fmt({head("x")}, 1), "  Y ", fmt({head("y")}, 1), " mm")')
 target=box([*fields,go],'row',align='center',gap=6,shrink=0)
 target['visible_when']='screen.show_target == true'
 return [readout,canvas,target]

def mesh_inspector(variant):
 # Short rails keep the compact three-line presentation.
 if variant.get('max_height',999)<300:return
 from button_sizes import controls as walk_nodes
 body=next(group for group in walk_nodes(variant['root']) if group.get('id')=='n4')
 rows=body['children']
 cells=[]
 for edge,row in zip(('Rear','Mid','Front'),rows[1:4]):
  values=row['text'].removeprefix(edge).split()
  if len(values)!=3:raise ValueError('Expected three example heights per row')
  cells.extend([edge,*values])
 small=variant.get('shape')=='round' or 'max_width' in variant
 table=node('table',id='demo_bed_mesh',rows=['rear','middle','front'],cells=cells,
            columns=[{'text':'mm'},*({'text':caption,'align':'end'} for caption in ('Left','Mid','Right'))],
            size='small' if small else 'medium',striped=True,variant='filled',
            layout=layout(shrink=0),a11y={'label':'Example bed heights in millimetres, rear row first'})
 if variant.get('max_width',999)<320:
  # Tall strips have room for nine point names but cannot fit four columns.
  points=[(cells[i]+' '+side,cells[i+j]) for i in (0,4,8)
          for j,side in enumerate(('left','mid','right'),1)]
  table=node('definition_list',id='demo_bed_mesh',orientation='side',size='small',
             items=[{'text':name,'value':value} for name,value in points],
             layout=layout(shrink=0),a11y={'label':'Example heights in millimetres'})
  rows[0]['text']='Height (mm)'
  rows[1:4]=[table]
  return
 rows[:4]=[table]
 body['layout'].update(gap=6,padding=4)
 if variant.get('shape')=='round':
  accept,level=rows[1:]
  for button_node in (accept,level):
   button_node.pop('asset',None)
   button_node['layout'].update(grow=1,basis=0,min_width=0)
  level['text']='Level bed'
  accept['bindings']['text']=(accept['bindings']['text'].replace(' of 4 corners checked','/4 checked')
                              .replace('Accept demo mesh','Accept mesh').replace('Mesh accepted','Accepted'))
  rows[1:]=[dict(box([accept,level],'row',gap=6,shrink=0),id='mesh_actions')]

def demo_file_rows(root):
 """Keep the original sample metadata and review actions on one target per file."""
 for group in controls(root):
  children=group.get('children',[])
  rows=[child for child in children if any(a.get('key')=='chosen_filename' for a in child.get('events',{}).get('activate',[]))]
  if not rows:continue
  if group['layout'].get('direction')=='row':
   group['layout']=layout(direction='column',height='auto',gap=4,shrink=0)
  for item in children:
   if item['kind']!='button':continue
   item['layout']=layout(height=max(44,item['layout']['height']),shrink=0,padding=4)
   item.update(text_align='start',wrap='word',max_lines=2)
   item['style']['radius']=5
  group['children']=rows+[child for child in children if child not in rows]

def file_properties(root):
 # Keep the primary action reachable before the optional print settings.
 from button_sizes import controls as walk_nodes
 for group in walk_nodes(root):
  fields=group.get('children',[])
  if [f.get('text') for f in fields[:2]]!=['File','Time'] or len(fields)!=4:continue
  if fields[3]['kind']!='container':continue
  for field in fields[:2]:
   field.update(kind='key_value',label=field.pop('text'),bindings={'value':field['bindings']['text']})
   field.pop('style')
   field.pop('wrap',None)
   field['layout'].update(min_height=24)
  fields[2:]=[fields[3],node('definition_list',id='print_settings',size='small',
   a11y={'label':'Print settings'},layout=layout(shrink=0),
   items=[{'text':'Material','value':'PLA'},{'text':'Layer height','value':'0.20 mm'},{'text':'Nozzle','value':'0.4 mm'}])]
  group['layout'].update(gap=4,padding=6)
  return

def body(name,compact=False,tiny=False,narrow=False):
 if name=='home':return home_body(compact,tiny,narrow)
 if name=='absolute-move':return demo_absolute_body(compact,tiny)
 if name in HOST_SCREENS:return host_body(name,compact,tiny)
 if name in {'move-x','move-y','move-z'}:return demo_jog_body(name,compact,tiny)
 nodes=[configure(n,compact,tiny) for n in CONTENT[name]['nodes']]
 if name=='homing':
  nodes[1]['bindings']={'text':'session.last_reference ?? "No simulated reference yet"'}
  for control in nodes:
   axes=[event['key'].upper() for event in control.get('events',{}).get('activate',[])
         if event.get('key') in ('x','y','z')]
   if axes:
    control['a11y']['label']='Simulate reference '+' '.join(axes)
    control['events']['activate'].append(dict(kind='set_state',scope='session',key='last_reference',
        value='Last simulated reference · '+' '.join(axes)))
 if name=='filament':
  nodes[0].update(text='Nozzle target',bindings={'text':(
      'concat((session.demo_print ?? "idle") == "paused" ? '
      'concat(session.filename ?? "Print", " paused · ", unit(session.progress ?? 0,"%",0), " · ") : "", '
      '"Nozzle target · ", unit(session.nozzle ?? 0,"°C",0))')})
  nodes[2]['enabled_when']='(session.filament ?? "Unknown") != "Unloaded"'
  nodes[2]['a11y']['disabled_reason']='The simulated extruder is empty.'
 if name=='print-confirm':
  nodes.append(configure(button('Preheat presets','preheat',mode='push'),compact,tiny))
 if name=='preheat' and tiny:
  nodes[1]['style']['text_role']='caption'
  nodes[1]['layout']['min_height']=16
 if name in {'load','unload'}:
  action_label=f'Simulate {name} complete'
  confirmation=f'Demo filament {name}ed'
  action=next(n for n in nodes if n.get('text')==action_label)
  action.update(id=f'filament_{name}_confirmation',
                bindings={'text':f'screen.confirmed ? "{confirmation}" : "{action_label}"'})
  action['a11y'].pop('label')
  action['enabled_when']='!(screen.confirmed ?? false)'
  if name=='unload':
   action['enabled_when']+=' && (session.filament ?? "Unknown") == "Loaded"'
   action['a11y']['disabled_reason']='Load simulated filament first.'
  activate=action['events']['activate']
  status=next(event for event in activate if event.get('key')=='status')
  status['value']={'expr':f'(session.demo_print ?? "idle") == "paused" ? session.status : "{status["value"]}"'}
  activate.append({'kind':'set_state','scope':'screen','key':'confirmed','value':True})
  return_action=next(n for n in nodes if n.get('text')=='Return to filament')
  # The footer already returns to the menu or the actual history caller.
  nodes.remove(return_action)
 adjustment_keys={
  'fan':('fan',),
  'speed-flow':('speed','flow'),
  'temperature':('nozzle','bed'),
 }.get(name,())
 fields=(n for n in nodes if n['kind']=='number_input')
 for field,key in zip(fields,adjustment_keys):
  field_id=f'demo_adjust_{key}'
  field.update(id=field_id,bindings={'value':f'session.{key} ?? {field["value"]}'},
               events={'change':[{'kind':'set_state','scope':'session','key':key,
                                  'value':{'expr':f'screen.draft_{field_id}'}}]})
 if name=='tune':
  return_to_print=next(n for n in nodes if n.get('text')=='Return to print')
  return_to_print.update(visible_when='parameters.return_path == "history"',
                         events={'activate':[{'kind':'back'}]})
 if name=='z-offset':
  field=next(n for n in nodes if n['kind']=='number_input')
  field.update(id='local_z_offset_input',bindings={'value':'screen.local_z_offset'},
               events={'change':[{'kind':'set_state','scope':'screen','key':'local_z_offset',
                                  'value':{'expr':'screen.draft_local_z_offset_input'}}]})
 if name in {'level-point','mesh'}:
  action_label,confirmation={
   'level-point':('Mark corner checked','Corner checked'),
   'mesh':('Simulate mesh accepted','Demo mesh accepted'),
  }[name]
  action=next(n for n in nodes if n.get('text')==action_label)
  action.update(id='leveling_confirmation',
                bindings={'text':f'screen.confirmed ? "{confirmation}" : "{action_label}"'})
  action['a11y'].pop('label')
  action['events']['activate'].append({'kind':'set_state','scope':'screen','key':'confirmed','value':True})
 if name=='move' and compact:
  for axis,caption in zip(nodes[1:4],('X','Y','Z')):
   axis['layout'].update(grow=1,basis=0)
   axis['text']=caption
   if narrow or tiny:axis.pop('asset')
  filament=configure(button('Filament setup','filament',mode='push'),compact,tiny)
  filament.update(id='filament-setup',asset='icons/stack-2.png')
  return [box(nodes[1:4],'row',gap=4,shrink=0),nodes[4],filament]
 if name=='settings':nodes.insert(0,configure(button('Choose interface','shared/device-v1/responsive/interfaces',mode='push'),compact,tiny))
 if name=='settings':nodes.insert(1,configure(button('Special presses','shared/gestures-v1/settings',mode='push'),compact,tiny))
 if name=='settings':nodes.insert(2,configure(button('Input capabilities','shared/device-v1/responsive/input-capabilities',mode='push'),compact,tiny))
 pi_links=[]
 if name=='files':
  entry=configure(button('Programs on this Pi','shared/device-v1/responsive/local-programs',mode='push'),compact,tiny)
  entry.update(id='local-programs-link',visible_when='capabilities.target_pi ?? false')
  nodes.insert(0,entry)
 if name=='settings':
  for title,screen,icon_name in [
   ('Ethernet','ethernet','plug-connected'),
   ('Raspberry Pi Login','raspberry-login','settings'),
  ]:
   entry=configure(button(title,'shared/device-v1/responsive/'+screen,mode='push'),compact,tiny)
   entry.update(id=screen+'-settings',asset='icons/'+icon_name+'.png',visible_when='capabilities.target_pi ?? false')
   if not compact:entry['layout']['height']=72
   pi_links.append(entry)
 if name=='printing':
  progress_label=next(n for n in nodes if n.get('bindings',{}).get('text')=='session.progress ?? 0')
  progress_label['bindings']['text']='unit(session.progress ?? 0,"% complete",0)'
 # Confirmation hierarchy survives compact variants, rather than becoming a
 # row of equally weighted actions on the physical panel.
 actions=[n for n in nodes if n['kind']=='button']
 if actions and name in {'file-details','print-confirm','complete','paused','load','unload'}:actions[0]['style'].update(background='accent',foreground='on_accent')
 if actions and name=='stop-confirm':actions[0]['style'].update(background='danger_surface',foreground='error')
 if compact and name=='file-details':
  # Back already returns to the file library; keep the small review focused.
  nodes=[n for n in nodes if n.get('text') not in {'Illustrative metadata; no G-code is loaded.','Choose another file'}]
 if compact and name=='temperature':
  next(n for n in actions if n.get('text')=='Disable simulated heaters')['text']='Sim. heaters off'
 if name=='leveling' and compact and not tiny:
  corners={n['text']:n for n in actions if n['text']!='View mesh'}
  for corner in corners.values():corner['layout'].update(grow=1,basis=0)
  front=box([corners['Front left'],corners['Front right']],'row',gap=6,shrink=0)
  rear=box([corners['Rear left'],corners['Rear right']],'row',gap=6,shrink=0)
  mesh=next(n for n in actions if n['text']=='View mesh')
  mesh['layout']['basis']={'percent':46}
  return [nodes[0],rear,front,box([mesh],'row',justify='end',shrink=0)]
 if compact:return pi_links+nodes
 if name in MENU:
  intro=[n for n in nodes if n['kind']=='text'];buttons=[n for n in nodes if n['kind']=='button']
  for n in buttons:
   n['layout'].update(basis={'percent':48},height=72,grow=1)
  menu=box(buttons,'row',wrap=True,gap=12,height=((len(buttons)+1)//2)*84-12,shrink=0)
  if name=='move':
   z_position,z_rows=demo_jog_controls('z',compact,tiny)
   z_panel=box([z_position,*z_rows],gap=6,grow=1,basis=0)
   for control in buttons:
    control['layout'].update(height=52,grow=1,basis=0)
   shortcuts=box([box(buttons[:2],'row',gap=6,shrink=0),
                  box(buttons[2:],'row',gap=6,shrink=0)],gap=6,grow=1,basis=0)
   return [box([demo_xy_wheel(),z_panel,shortcuts],'row',gap=16,shrink=0)]
  return intro+pi_links+[menu]
 # Group editable fields with their labels, giving forms rhythm and ample targets.
 grouped=[];index=0
 while index<len(nodes):
  current=nodes[index]
  if current['kind']=='text' and index+1<len(nodes) and nodes[index+1]['kind']=='number_input':
   field=box([current,nodes[index+1]],gap=8,shrink=0);grouped.append(field);index+=2;continue
  grouped.append(current);index+=1
 buttons=[n for n in grouped if n['kind']=='button'];content=[n for n in grouped if n['kind']!='button']
 if buttons:
  for n in buttons:
   n['layout']['basis']={'percent':48}
   if name in {'complete','preheat','level-point'}:
    n['layout']['grow']=1
  first=buttons[0]
  if name in {'print-confirm','complete','paused','load','unload'}:first['style'].update(background='accent',foreground='on_accent')
  if name=='stop-confirm':first['style'].update(background='danger_surface',foreground='error')
  content.append(box(buttons,'row',wrap=True,gap=12,height=((len(buttons)+1)//2)*72-12,shrink=0))
 return content

def fit_job_summary(name, content, tiny):
 children=content['children']
 if name=='print-confirm':
  summary=children[0]
  summary['bindings']={'text':'concat(session.filename ?? "Calibration cube", " · PLA · Nozzle ", unit(session.nozzle ?? 0,"°C",0), " · Bed ", unit(session.bed ?? 0,"°C",0))'}
 elif name in {'paused','stop-confirm','complete'}:
  summary=children[0]
  progress='100' if name=='complete' else 'session.progress ?? 0'
  summary['bindings']={'text':f'concat(session.filename ?? "Calibration cube", " · ", unit({progress}, "%", 0))'}
  if name=='stop-confirm':children[1]['text']='Stops only the simulated print.'
 if not tiny:return
 if name in {'file-details','print-confirm','printing','paused','stop-confirm','complete'}:
  summary=children[0]
  summary['style']['text_role']='caption'
  summary['layout']['min_height']=16
 if name=='print-confirm':
  summary.update(wrap='word')
  actions=[item for item in children if item['kind']=='button']
  for action in actions:
   action.pop('asset',None)
   action['layout'].update(grow=1,basis=0,min_width=64)
   if action.get('text')=='Start simulated print':
    action['text']='Start demo'
  notes=[item for item in children[1:] if item['kind']!='button']
  action_row=box(actions,'row',wrap=True,gap=4,shrink=0)
  action_row['id']='demo-print-confirm-actions'
  children[:]=[summary,action_row,*notes]
  return
 if name=='file-details':
  summary['bindings']={'text':'concat(session.filename ?? "Calibration cube", " · ", session.duration ?? "20 min")'}
  children.pop(1)
  children.append(children.pop(1))
 elif name=='printing':
  summary['bindings']={'text':'concat(session.filename ?? "Calibration cube", " · ", unit(session.progress ?? 0,"% complete",0))'}
  children.pop(1)
  pause=next(child for child in children if child.get('text')=='Pause')
  children.remove(pause)
  children.insert(1,pause)
 elif name in {'print-confirm','paused','stop-confirm','complete'}:
  children.append(children.pop(1))

def fit_demo_primary_actions(name,content):
 children=content['children']
 if name in {'printing','paused','stop-confirm'}:
  labels={
   'printing':('Pause','Stop…'),
   'paused':('Resume','Stop print…'),
   'stop-confirm':('Stop simulated job','Return to job'),
  }[name]
  actions=[next(child for child in children if child.get('text')==label) for label in labels]
  for action in actions:
   action.pop('asset',None)
   action['layout'].update(grow=1,basis=0,min_width=64)
  if name=='paused':actions[1]['text']='Stop…'
  if name=='stop-confirm':actions[0]['text']='Stop demo'
  for action in actions:children.remove(action)
  row=box(actions,'row',wrap=True,gap=4,shrink=0)
  row['id']='demo_'+name.replace('-','_')+'_primary_actions'
  children.insert(1,row)

def fit_demo_setup(name, content, tiny):
 children=content['children']
 if name=='fan':
  # The editor and both presets read and write the same demo setting.
  children[:]=[child for child in children if child.get('text')!='Preset (%)']
 if not tiny:return
 if name=='files':
  # Keep the first file visible; the SD explanation remains in the scroll region.
  intro=next(item for item in children if item.get('text')=='Demo files · no SD card required')
  children.remove(intro);children.append(intro)
 if name in {'motion','temperature'}:
  # The field label and complete editor share the first view.
  children.append(children.pop(0))
 elif name=='homing':
  children[0]['text']='On a real printer, clear the motion area.'
  children.append(children.pop(1))
 elif name=='level-point':
  corner=children[0]
  corner['bindings']['text']='concat(session.corner ?? "Front left", " · Paper should drag lightly")'
  corner['style']['text_role']='caption'
  corner['layout']['min_height']=16
  instructions=children[1:3]
  del children[1:3]
  children.extend(instructions)
 elif name=='z-offset':
  children[0]['text']='Offset (mm) · negative is closer to bed'
 elif name=='mesh':
  rows=children[1:4]
  for row in rows:row['layout'].update(height=14,min_height=14)
  grid=box(rows,gap=0,shrink=0)
  grid['id']='demo_mesh_grid'
  children[:4]=[grid]
 elif name=='filament-guide':
  # Both parameter branches keep their action IDs and their full instructions.
  guide=children[:3]
  del children[:3]
  summary=text('Filament','caption',16,'muted',
               'parameters.operation == "load" ? "Filament" : "Heat first."')
  summary['id']='filament_guide_summary'
  children.insert(0,summary)
  children.extend(guide)

def root(name,compact=False,tiny=False,wide=False,narrow=False):
 title=CONTENT[name]['title'];gap=4 if tiny else 6 if compact else 18;padding=4 if tiny else 6 if compact else 24
 template=PARAMETRIC_SCREENS.get(name)
 icon_size=12 if tiny else 18 if compact else 26
 title_binding=None
 if template:
  _,parameter,versions=template
  alternatives=[(arguments_condition({parameter:value}),legacy) for value,legacy in versions.items()]
  title_binding=select_value([(condition,json.dumps(CONTENT[legacy]['title'])) for condition,legacy in alternatives])
  icons=[guard_node(icon(PAGE_ICONS[legacy],icon_size),condition) for condition,legacy in alternatives]
  body_nodes=merge_body([(condition,body(legacy,compact,tiny,narrow)) for condition,legacy in alternatives])
 else:
  icons=[icon(PAGE_ICONS[name],icon_size)]
  body_nodes=body(name,compact,tiny,narrow)
 if name=='mesh' and tiny:title='Example mesh (mm)'
 title_node=text(title,'tiny_title' if tiny else 'compact_title' if compact else 'title',20 if tiny else 26 if compact else 38,binding=title_binding);title_node['id']='n2'
 warning_text=('Live data' if name=='live-iss' else 'Device settings') if name in HOST_SCREENS else ('Demo + device settings' if name=='settings' else ('Demo: no commands' if compact and not tiny else 'DEMO · No machine commands'))
 warning=text(warning_text,'micro' if tiny else 'caption',14 if tiny else 16 if compact else 18,'muted');warning['id']='n3'
 if name=='wifi-networks' and tiny:warning['text']='Wi-Fi networks'
 title_node['layout'].update(grow=1,basis=0)
 title_row=box([*icons,title_node],'row',align='center',gap=4 if tiny else 8,height=20 if tiny else 26 if compact else 38,shrink=0)
 heading=box([title_row,warning],gap=0 if compact else 3,shrink=0)
 content=box(body_nodes,grow=1,gap=4 if tiny else 6 if compact else 16,overflow='scroll');content['id']='n4'
 if name=='home' and compact:content['layout']['justify']='center'
 if not compact:
  content['layout'].update(padding=20);content['style']={'background':'surface','radius':14}
 if name=='move' and not compact:
  content['layout']['padding']=0
  gap=8
 back=button('Back',CONTENT[name]['parent'].removesuffix('.yaml'),height=28 if tiny else 44,role='tiny_button' if tiny else 'label');home=button('Home','home',height=28 if tiny else 44,role='tiny_button' if tiny else 'label')
 if name in HISTORY_RETURN_SCREENS:
  back['events']['activate'][0]['if']='parameters.return_path == "menu"'
  # Back changes the active parameters immediately, so check the menu fallback first.
  back['events']['activate'].append({'kind':'back','if':'parameters.return_path != "menu"' if name in {'temperature','preheat','mesh'} else 'parameters.return_path == "history"'})
 for n in [back,home]:n['layout']['grow']=1;n['layout']['basis']=0
 if name=='wifi-networks':back['events']={'activate':[{'kind':'back'}]}
 footer=box([back,home],'row',height=28 if tiny else 44,gap=8,shrink=0)
 if not compact:
  footer['children'].insert(0,text(DESCRIPTIONS.get(name,'Printer controls'),'caption',36,'muted'))
  footer['children'][0]['layout'].update(grow=3,basis=0);back['layout']['max_width']=140;home['layout']['max_width']=140
 if name=='move':
  if not compact:
   exact=button('Exact','demo-move-axis',height=44,role='label',mode='push')
   exact['a11y']['label']='Exact move'
   exact['layout'].update(grow=1,basis=0)
   exact['events']['activate'][0]['arguments']={'axis':'x','entry':'exact','return_path':'history'}
   footer['children'].insert(-2,exact)
   filament=button('Filament setup','filament',height=44,role='label',mode='push')
   filament['id']='filament-setup';filament['asset']='icons/stack-2.png'
   filament['layout'].update(grow=3,basis=0)
   footer['children'][0]=filament
  absolute=button('Map' if compact else 'Absolute move','absolute-move',
                  height=28 if tiny else 44,role='tiny_button' if tiny else 'label')
  absolute['asset']='icons/arrows-move.png'
  absolute['a11y']['label']='Absolute move'
  absolute['layout'].update(grow=1 if compact else 1.6,basis=0)  # the full caption needs about 1.6 shares of the 800 px footer
  footer['children'].insert(-2,absolute)
  if compact:
   for action in (absolute,back,home):
    action.pop('asset',None)
    action['style']['text_role']='tiny_button'
 if name=='demo-move-axis':
  choices=[]
  for axis in ('x','y','z'):
   choice=button(axis.upper(),'demo-move-axis',height=28 if tiny else 40,role='tiny_button' if compact else 'label',mode='replace')
   choice['a11y']['label']='Exact '+axis.upper()
   choice['layout'].update(grow=1,basis=0)
   choice['visible_when']='parameters.entry == "exact" && (screen.precise_move ?? true)'
   choice['enabled_when']='parameters.axis != "'+axis+'"'
   choice['events']['activate'][0]['arguments']={'axis':axis,'entry':'exact','return_path':'history'}
   choices.append(choice)
  selector=box(choices,'row',gap=6,shrink=0)
  if compact:content['children'].append(selector)
  else:content['children'].insert(0,selector)
  precise=demo_state_button('Exact' if compact else 'Precise move','precise_move',
                            {'expr':'!(screen.precise_move ?? (parameters.entry == "exact"))'},compact,tiny,'screen')
  precise['a11y']['label']='Precise move'
  precise['visible_when']='(screen.precise_move ?? (parameters.entry == "exact")) == false'
  jog=demo_state_button('Jog' if compact else 'Back to jog','precise_move',False,compact,tiny,'screen')
  jog['a11y']['label']='Back to jog'
  jog['visible_when']='(screen.precise_move ?? (parameters.entry == "exact")) == true'
  absolute=button('Map' if compact else 'Absolute move','absolute-move',
                  height=28 if tiny else 44,role='tiny_button' if tiny else 'label')
  absolute['a11y']['label']='Absolute move'
  for control in [precise,jog,absolute]:
   control['layout'].update(height=28 if tiny else 44,grow=1,basis=0)
  if compact:
   for control in [back,absolute]:control.pop('asset')
   content['children'].append(home)
   footer['children']=[back,precise,jog,absolute]
  else:
   footer['children']=[back,precise,jog,absolute,home]
 if name=='home':
  local_status=('(session.status ?? "") == "Simulated print cancelled" || '
                '(session.status ?? "") == "Simulated print complete" ? session.status : "Local demo"') if tiny else None
  footer=box([text('Local demo' if compact else 'Simulation · interactive preview',
                   'micro' if tiny else 'caption',14 if tiny else 18,'muted',local_status)],
             height=14 if tiny else 18,shrink=0,align='center' if compact else 'start')
 if name=='absolute-move':
  content['layout'].update(padding=0,gap=4,overflow='clip')
  target=button('XY',height=28 if tiny else 44,role='tiny_button' if compact else 'label')
  target['a11y']['label']='Edit target coordinates'
  if compact:back.pop('asset')
  target.pop('asset')
  target['layout'].update(grow=1,basis=0)
  target['events']={'activate':[{'kind':'set_state','scope':'screen','key':'show_target','value':{'expr':'screen.show_target != true'}}]}
  footer['children']=[back,target]
  gap=4 if compact else 8
  padding=4 if compact else 12
 main=box([heading,content,footer],grow=1,gap=gap,padding=padding);main['style']={'background':'background'}
 if wide:
  nav=[]
  for label,target in [('Status','home'),('Print','files'),('Prepare','prepare'),('Tune','tune'),('Settings','settings')]:
   section=name
   while section!='home' and section not in {'files','prepare','tune','settings'}:section=CONTENT[section]['parent'].removesuffix('.yaml')
   link=button(label,target)
   nav.append(node('menu_link',text=label,icon=link['asset'],variant='current' if target==section else 'normal',events=link['events']))
  rail=box([text('Demo printer','section',32),text('Single extruder','caption',26,'muted'),*nav,text('Illustrative values','caption',24,'muted')],width=200,padding=10,gap=6,shrink=0);rail['style']={'background':'surface'}
  divider=node('divider',orientation='vertical',size='medium',layout=layout(shrink=0))
  result=box([rail,divider,main],'row',width={'percent':100},height={'percent':100})
 else:result=main;result['layout'].update(width={'percent':100},height={'percent':100})
 result['id']='n1';result['style']={'background':'background'}
 counter=[10]
 def identify(n):
  # The replaced wide footer caption consumed an auto-ID in shipped screens.
  if n.get('id')=='filament-setup' and not compact:counter[0]+=1
  if 'id' not in n:
   if n.get('bindings'):n['id']='binding-'+hashlib.sha256(json.dumps([n['kind'],n['bindings']],sort_keys=True).encode()).hexdigest()[:16]
   elif n['kind'] in {'number_input','text_input','toggle'}:n['id']='input-'+hashlib.sha256(n.get('a11y',{}).get('label','').encode()).hexdigest()[:16]
   else:counter[0]+=1;n['id']=('compact-' if compact else 'wide-' if wide else 'standard-')+str(counter[0])
  if name=='mesh' and n.get('text')=='Manual leveling':n['visible_when']='parameters.return_path != "corner"'
  for actions in n.get('events',{}).values():
   for action in list(actions):
    legacy=action.get('target','').removesuffix('.yaml')
    if action.get('kind')=='navigate' and name=='files' and legacy=='file-details':
     action.update(mode='push',arguments={'return_path':'history'})
    if action.get('kind')=='navigate' and (name=='move' and legacy in {'move-x','move-y','move-z','absolute-move'}
                                            or name=='demo-move-axis' and legacy=='absolute-move'):
     action.update(mode='push',arguments={'return_path':'history'})
    if action.get('kind')=='navigate' and legacy=='leveling' and name in {'prepare','settings','z-offset'}:
     action.update(mode='push',arguments={'return_path':'history'})
    if action.get('kind')=='navigate' and name=='leveling' and legacy in {'level-point','mesh'}:
     action.update(mode='push',arguments={'return_path':'history'})
    if action.get('kind')=='navigate' and name=='level-point' and legacy=='mesh':
     action.update(mode='push',arguments={'return_path':'corner'})
    if action.get('kind')=='navigate' and name in {'level-point','mesh'} and legacy=='leveling' and 'if' not in action:
     action['if']='parameters.return_path == "menu"'
     actions.insert(actions.index(action)+1,{'kind':'back','if':'parameters.return_path == "history"'})
    if action.get('kind')=='navigate' and legacy in HISTORY_DETOURS.get(name,()):
     action.update(mode='push',arguments={'return_path':'history'})
    if action.get('kind')=='navigate' and 'if' not in action and (
        (name=='filament-guide' and legacy=='filament')):
     action['if']='parameters.return_path == "menu"'
     actions.insert(actions.index(action)+1,{'kind':'back','if':'parameters.return_path == "history"'})
    if action.get('kind')=='navigate' and name=='preheat' and legacy=='temperature':
     action.update(mode='push',arguments={'return_path':'presets'},**{'if':'parameters.return_path != "custom"'})
     actions.insert(actions.index(action)+1,{'kind':'back','if':'parameters.return_path == "custom"'})
    if action.get('kind')=='navigate' and name=='temperature' and legacy=='preheat':
     action.update(mode='push',arguments={'return_path':'custom'},**{'if':'parameters.return_path != "presets"'})
     actions.insert(actions.index(action)+1,{'kind':'back','if':'parameters.return_path == "presets"'})
    if action.get('kind')=='navigate' and name=='file-details' and legacy=='print-confirm':
     action.update(mode='push',arguments={'review_origin':'details'})
    if action.get('kind')=='navigate' and name=='file-details' and legacy=='files' and 'if' not in action:
     action['if']='parameters.return_path == "menu"'
     actions.insert(actions.index(action)+1,{'kind':'back','if':'parameters.return_path == "history"'})
    if action.get('kind')=='navigate' and name=='complete' and legacy=='print-confirm':
     action['arguments']={'review_origin':'completion'}
    if action.get('kind')=='navigate' and name=='print-confirm' and legacy in {'files','file-details'}:
     actions.insert(actions.index(action),{**action,'target':'complete.yaml','if':'parameters.review_origin == "completion"'})
     action['if']='parameters.review_origin == "library"'
     if n.get('text') in {'Back','Cancel'}:
      actions.insert(actions.index(action)+1,{'kind':'back','if':'parameters.review_origin == "details"'})
    if action.get('kind')=='navigate' and legacy=='stop-confirm' and name in {'printing','paused'}:
     action['arguments']={'job_screen':name}
    if action.get('kind')=='navigate' and name=='stop-confirm' and legacy=='printing':
     if n.get('text')=='Return to job':
      n['bindings']={'text':f'{PRINT_STATE} == "paused" ? "Stay paused" : {PRINT_STATE} == "running" ? "Keep printing" : "Return"'}
      n.pop('a11y',None)  # Use the resolved caption as the accessible name.
     # A saved route describes where review began, not the current print state.
     review_return='parameters.job_screen != "history"'
     actions.insert(actions.index(action),{**action,'target':'paused.yaml','if':f'{review_return} && {PRINT_STATE} == "paused"'})
     actions.insert(actions.index(action),{**action,'target':'home.yaml','if':f'{review_return} && {PRINT_STATE} == "idle"'})
     action['if']=f'{review_return} && {PRINT_STATE} == "running"'
     actions.insert(actions.index(action)+1,{'kind':'back','if':'parameters.job_screen == "history"'})
    if action.get('kind')=='navigate' and legacy in PARAMETRIC_ROUTES:
     destination,arguments=PARAMETRIC_ROUTES[legacy]
     action.update(target=destination+'.yaml',arguments={**arguments,**action.get('arguments',{})})
  for child in n.get('children',[]):identify(child)
 identify(result)
 if name=='leveling' and not compact:
  # Preserve the shipped spatial order and IDs of the rear corner controls.
  def order_corners(n):
   children=n.get('children',[])
   labels=[child.get('text') for child in children]
   if 'Rear left' in labels and 'Rear right' in labels:
    left,right=labels.index('Rear left'),labels.index('Rear right')
    if left>right:children[left],children[right]=children[right],children[left]
   for child in children:order_corners(child)
  order_corners(result)
 if name=='preheat':
  # Keep the existing action IDs when moving the explanatory note below the presets.
  content['children'].append(content['children'].pop(0))
 fit_job_summary(name,content,tiny)
 if compact:fit_demo_primary_actions(name,content)
 fit_demo_setup(name,content,tiny)
 if name=='printing':
  # Reorder after IDs are assigned so existing focus and return references remain stable.
  def prioritize_controls(n):
   children=n.get('children',[])
   order=('Pause','Tune','Stop…','Advance to 50%','Finish demo print')
   positions=[i for i,child in enumerate(children) if child.get('text') in order]
   if len(positions)==len(order):
    controls={children[i]['text']:children[i] for i in positions}
    for i,label in zip(positions,order):children[i]=controls[label]
   for child in children:prioritize_controls(child)
  prioritize_controls(result)
  if not compact:
   # Fit both rows of actions at 800 × 480 without shrinking Pause or Stop.
   filename,_,bar,buttons=content['children']
   filename['layout'].update(grow=1,basis=0,min_width=0)
   ring=node('progress_circular',id=bar['id'],size='large',bindings=bar['bindings'],
             a11y=bar['a11y'],layout={'width':72,'height':72,'shrink':0})
   summary=box([filename,ring],'row',gap=12,align='center',shrink=0)
   summary['id']='demo_print_reading'
   for action in buttons['children']:
    action['layout'].update(basis={'percent':30},grow=1,min_width=0)
   buttons['layout']['height']=132
   content['children']=[summary,buttons]
 return result

def upscale(tree,factor,prefix):
 tree=deepcopy(tree)
 def visit(n):
  for key,value in list(n.get('layout',{}).items()):
   if isinstance(value,(int,float)) and not isinstance(value,bool) and key not in {'grow','shrink','focus_order'}:n['layout'][key]=round(value*factor,2)
  style=n.get('style',{})
  if 'text_role' in style:style['text_role']=prefix+'_'+style['text_role']
  for key in ['radius','border_width']:
   if key in style:style[key]=round(style[key]*factor,2)
  # A canvas with a view box scales its artwork into the layout rectangle at render time.
  for primitive in n.get('draw',[]) if 'view_box' not in n else ():
   for key,value in list(primitive.items()):
    if isinstance(value,(int,float)):primitive[key]=round(value*factor,2)
   for point in primitive.get('points',[]):
    for key in point:point[key]=round(point[key]*factor,2)
  for child in n.get('children',[]):visit(child)
 visit(tree);return tree

KEY_PATTERN=re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')
FLOW_LIMIT=420
def flow(value):
 """Flow-style (inline) form of a value, or None when a key is not a plain identifier."""
 if isinstance(value,dict):
  parts=[]
  for key,item in value.items():
   inner=flow(item)
   if inner is None or not KEY_PATTERN.match(key):return None
   parts.append(key+': '+inner)
  return '{'+', '.join(parts)+'}'
 if isinstance(value,list):
  parts=[flow(item) for item in value]
  return None if None in parts else '['+', '.join(parts)+']'
 if can_fold(value):return None
 return json.dumps(value,ensure_ascii=False)
def yaml(value,indent=0,compact=False):
 """Restricted-YAML block style. compact=True writes every small subtree as a flow map or sequence, which removes the
 deep indentation (about half of the bytes of a screen) without changing the decoded document."""
 pad=' '*indent;out=[]
 def inline(prefix,item):
  if not compact:return None
  text=flow(item)
  return pad+prefix+text if text is not None and len(pad)+len(prefix)+len(text)<=FLOW_LIMIT else None
 if isinstance(value,dict):
  for key,item in value.items():
   if isinstance(item,(dict,list)) and item:
    line=inline(key+': ',item)
    if line is not None:out.append(line);continue
    out.append(pad+key+':');out.extend(yaml(item,indent+2,compact))
   else:out.extend(scalar_lines(pad+key+': ',item,indent+2))
 else:
  for item in value:
   if isinstance(item,(dict,list)):
    line=inline('- ',item) if item else None
    if line is not None:out.append(line);continue
    out.append(pad+'-');out.extend(yaml(item,indent+2,compact))
   else:out.extend(scalar_lines(pad+'- ',item,indent+2))
 return out

def fit_narrow_wifi_controls(node):
 if node.get('id') in {'wifi_entry_row','wifi_action_row','wifi_connection_row','wifi_test_row'}:
  node['layout']['wrap']=True
  for child in node['children']:child['layout']['min_width']=120
 for child in node.get('children',[]):fit_narrow_wifi_controls(child)

written=[]
for name,screen in CONTENT.items():
 if name in PARAMETRIC_ROUTES:
  destination,arguments=PARAMETRIC_ROUTES[name]
  # Saved aliases open as detours. The ordinary menus link directly to the destination.
  document=route_alias(name,screen['title'],destination,arguments if name=='stop' else {**arguments,'return_path':'history'})
 else:
  variants=[{'priority':10,'min_width':1100,'min_height':420,'root':root(name,wide=True)}]
  if has_upscaled_variants(name):variants+=[{'priority':12,'min_width':1800,'min_height':420,'root':upscale(root(name,wide=True),1.4,'medium')},{'priority':15,'min_width':1800,'min_height':900,'root':upscale(root(name,wide=True),1.8,'large')},{'priority':17,'min_width':3000,'min_height':1200,'root':upscale(root(name,wide=True),2.5,'huge')}]
  variants+=[{'priority':20,'max_width':799,'root':root(name,compact=True)},{'priority':30,'shape':'round','root':root(name,compact=True)},{'priority':40,'max_height':200,'root':root(name,compact=True,tiny=True)}]
  if name=='settings':
   # Leave room for the physical-key hint on the 172 px bar. Keep the full accessible names.
   captions={'Choose interface':'Interface','Special presses':'Gestures','Input capabilities':'Inputs',
             'Motion settings':'Motion','Extrusion settings':'Extrusion','Reset demo session':'Reset demo'}
   for control in controls(variants[-3]['root']):
    if control['kind']=='button' and control.get('text') in captions:
     control['text']=captions[control['text']]
  if name=='printing':
   # Keep both operational actions visible on roomy round panels at full target height.
   round_print=deepcopy(variants[-2]['root'])
   content=round_print['children'][1]
   row=next(item for item in content['children'] if item.get('id')=='demo_printing_primary_actions')
   row['layout'].update(height=44,gap=6)
   variants.append({'priority':31,'shape':'round','min_width':360,'min_height':360,'root':round_print})
  if name=='home':
   status=variants[-1]['root']['children'][-1]['children'][0]
   status['text']='No job'
   status['bindings']={'text':'session.status ?? "No job"'}
  if name=='move':
   # Larger scaling needs more vertical room than the standard motion controls.
   for variant in variants:
    if variant['priority']==12:variant['min_height']=600
   variants.append({'priority':25,'max_height':419,'root':root(name,compact=True)})
  if name=='wifi':fit_narrow_wifi_controls(variants[-3]['root'])
  if name=='display-settings':
   display_row=next(child for child in variants[-3]['root']['children'][1]['children'] if child.get('id')=='display_row')
   display_row['layout']['wrap']=False
   for field in display_row['children']:field['layout']['min_width']=120
  if name in {'prepare','temperature','files','file-details','print-confirm','printing','paused','stop-confirm','complete','filament','filament-guide','preheat','extrusion','settings','motion','move','absolute-move','demo-move-axis','homing','leveling','level-point','mesh','tune','fan','speed-flow','z-offset','about','wifi','wifi-networks','display-settings','live-iss'}:
   compact_round=root(name,compact=True,tiny=True)
   compact_round['layout'].update(gap=0,padding={'top':14,'right':3,'bottom':12,'left':3})
   heading=compact_round['children'][0]
   title_row,warning=heading['children']
   title=title_row['children'][-1]
   title['text']={'temperature':'Demo heat','files':'Demo files','prepare':'Demo prep','file-details':'File details','print-confirm':'Start demo?','printing':'Demo printing','paused':'Demo paused','stop-confirm':'Stop demo?','complete':'Demo complete','filament':'Demo filament','filament-guide':'Filament guide','preheat':'Demo targets','extrusion':'Demo extrusion','settings':'Demo settings','motion':'Demo motion','move':'Demo move','absolute-move':'Demo XY map','demo-move-axis':'Demo axis','homing':'Home axes','leveling':'Bed leveling','level-point':'Adjust corner','mesh':'Example mesh','tune':'Demo tuning','fan':'Demo fan','speed-flow':'Speed and flow','z-offset':'Z offset · mm','about':'About demo','wifi':'Wi-Fi','wifi-networks':'Networks','display-settings':'Display','live-iss':'ISS position'}[name]
   title['style']['text_role']='caption'
   title['a11y']={'label':{'temperature':'Demo temperature. No machine commands.','files':'Demo files. No machine commands.','prepare':'Prepare demo printer. No machine commands.','file-details':'Demo file details. No machine commands.','print-confirm':'Start demo print. No machine commands.','printing':'Demo printing. No machine commands.','paused':'Demo paused. No machine commands.','stop-confirm':'Stop demo print. No machine commands.','complete':'Demo print complete. No machine commands.','filament':'Demo filament. No machine commands.','filament-guide':'Demo filament guide. No machine commands.','preheat':'Demo preheat targets. No machine commands.','extrusion':'Demo extrusion settings. No machine commands.','settings':'Demo printer and device settings. No machine commands.','motion':'Demo motion settings. No machine commands.','move':'Demo axis movement. No machine commands.','absolute-move':'Demo absolute move. No machine commands.','demo-move-axis':'Demo axis position. No machine commands.','homing':'Demo home axes. No machine commands.','leveling':'Demo bed leveling. No machine commands.','level-point':'Demo corner adjustment. No machine commands.','mesh':'Example bed mesh in millimetres. No machine commands.','tune':'Demo tuning. No machine commands.','fan':'Demo cooling fan. No machine commands.','speed-flow':'Demo speed and flow. No machine commands.','z-offset':'Demo Z offset in millimetres. No machine commands.','about':'About demo printer. No machine commands.','wifi':'Wi-Fi device settings.','wifi-networks':'Wi-Fi network selection.','display-settings':'Display device settings.','live-iss':'Space station live position.'}[name]}
   title.update(wrap='none',max_lines=1)
   title['layout']['height']=16
   title['layout'].pop('basis')
   title['layout'].pop('grow')
   title_row['layout'].update(justify='center',height=16)
   title_row['children']=[title]
   warning['text']='Demo + device' if name=='settings' else 'Demo only' if name in {'printing','paused'} else 'No commands'
   if name in {'printing','paused'}:
    label='Printing · ' if name=='printing' else 'Paused · '
    title['bindings']={'text':f'concat("{label}", unit(session.progress ?? 0,"%",0))'}
   heading['children']=[title_row,warning] if name in {'prepare','temperature','files','file-details','print-confirm','printing','paused','stop-confirm','complete','filament','filament-guide','preheat','extrusion','settings','motion','move','absolute-move','demo-move-axis','homing','leveling','level-point','mesh','tune','fan','speed-flow','z-offset','about','wifi','wifi-networks','display-settings','live-iss'} else [title_row]
   if name=='files':
    for item in compact_round['children'][1]['children']:
     if item['kind']=='button':
      item.pop('asset',None);item['wrap']='word';item['layout']['height']=44
   if name=='file-details':
    for item in compact_round['children'][1]['children']:
     if item['kind']=='text':
      item['wrap']='word';item['layout'].update(height='auto',min_height=16);item['style']['text_role']='caption'
     if item['kind']=='button':
      item.pop('asset',None);item['wrap']='word';item['layout']['height']=32
    content=compact_round['children'][1]
    readings=[item for item in content['children'] if item['kind']=='text']
    controls=[item for item in content['children'] if item['kind']!='text']
    region=box(readings,height=32,shrink=0,overflow='scroll')
    region['id']='demo_file_metadata';region['a11y']={'label':'Demo file information','role':'region'}
    content['children']=[*controls,region]
   if name in {'print-confirm','printing','paused','stop-confirm','complete','filament'}:
    for item in compact_round['children'][1]['children']:
     if item['kind']=='text':
      item['wrap']='word';item['layout'].update(height='auto',min_height=16);item['style']['text_role']='caption'
     if item['kind']=='button':
      item.pop('asset',None);item['wrap']='word';item['layout']['height']=32
      if item.get('text')=='Start simulated print':item['text']='Start demo'
      if item.get('text')=='Advance to 50%':item['text']='Set 50%'
      if item.get('text')=='Finish demo print':item['text']='Finish demo'
      if item.get('text')=='Stop simulated job':item['text']='Stop demo'
   if name=='printing':
    content=compact_round['children'][1]
    readings=[item for item in content['children'] if item['kind'] in {'text','progress'}]
    controls=[item for item in content['children'] if item['kind'] not in {'text','progress'}]
    region=box(readings,height=32,shrink=0,overflow='scroll')
    region['id']='demo_print_information';region['a11y']={'label':'Demo print information','role':'region'}
    content['children']=[*controls,region]
   if name=='live-iss':
    warning['text']='Live data'
    content=compact_round['children'][1]
    for item in content['children']:
     if item['kind']=='button':item.pop('asset',None)
     if item.get('id')=='iss_needs_internet':
      row=item['children'][0];row['children']=[child for child in row['children'] if child.get('kind')!='icon']
      for child in item['children']:
       if child['kind']=='button':child.pop('asset',None)
   if name=='display-settings':
    warning['text']='Device settings'
    content=compact_round['children'][1]
    row=next(item for item in content['children'] if item.get('id')=='display_row')
    index=content['children'].index(row)
    for item in row['children']:
     item['layout'].pop('grow',None);item['layout'].pop('basis',None)
     item['layout'].update(direction='row',align='center',height=32,gap=4)
     label,field=item['children']
     label['text']='Bright %' if item['id']=='brightness_field' else 'Timeout s\n0=never'
     label['layout'].update(width=60,height=32)
     field['layout'].update(width=60,grow=0,basis='auto')
    content['children'][index:index+1]=row['children']
    for item in content['children']:
     if item['kind']=='button':item.pop('asset',None)
   if name=='wifi-networks':
    warning['text']='Wi-Fi networks'
    for item in compact_round['children'][1]['children']:
     if item['kind']=='button':item.pop('asset',None)
     if item.get('id','').startswith('network_slot_'):
      item['layout']['height']=56;item['wrap']='word';item['style']['text_role']='micro'
   if name=='wifi':
    warning['text']='Device settings'
    content=compact_round['children'][1]
    items=[]
    for row in content['children']:
     if row.get('id') in {'wifi_action_row','wifi_entry_row','wifi_connection_row','wifi_test_row'}:
      for item in row['children']:
       item['layout'].pop('grow',None);item['layout'].pop('basis',None)
       item['layout']['width']={'percent':100}
       if item['kind']=='button':item.pop('asset',None)
       items.append(item)
     else:items.append(row)
    content['children']=items
   if name=='about':warning['text']='Demo only'
   if name=='z-offset':
    warning['text']='Demo only'
    content=compact_round['children'][1]
    content['children'][0]['text']='Negative: closer'
    content['children'][1]['layout']['height']=28
    for item in content['children']:
     if item['kind']=='button':item.pop('asset',None)
   if name=='speed-flow':
    warning['text']='Demo only'
    content=compact_round['children'][1]
    speed,speed_field,flow_label,flow_field,note=content['children']
    rows=[]
    for key,label,field in [('speed',speed,speed_field),('flow',flow_label,flow_field)]:
     label['text']=key.title()+' %';label['layout'].update(width=50,height=28)
     field['layout'].update(width=70,grow=0,basis='auto',height=28)
     row=box([label,field],'row',height=28,shrink=0,gap=4,align='center');row['id']='demo_'+key+'_row';rows.append(row)
    content['children']=[*rows,note]
   if name=='fan':
    warning['text']='Demo target · %'
    content=compact_round['children'][1]
    content['children'].pop(0)
    for item in content['children']:
     if item['kind']=='number_input':item['layout']['height']=28
     if item['kind']=='button':item.pop('asset',None)
   if name=='tune':
    warning['text']='Demo only'
    for item in compact_round['children'][1]['children']:
     if item['kind']=='button':
      item.pop('asset',None)
      if item.get('text')=='Part cooling fan':item['text']='Cooling fan'
   if name=='mesh':
    warning['text']='Example · mm'
    for item in compact_round['children'][1]['children']:
     if item['kind']=='button':item.pop('asset',None)
     if item.get('id')=='leveling_confirmation':
      item['text']='Accept example';item['bindings']['text']='screen.confirmed ? "Example accepted" : "Accept example"'
   if name=='level-point':
    title['bindings']={'text':'session.corner ?? "Front left"'}
    warning['text']='Demo only'
    content=compact_round['children'][1]
    instruction=content['children'][0]
    instruction.pop('bindings',None);instruction['text']='Paper: light drag'
    for item in content['children']:
     if item['kind']=='button':item.pop('asset',None)
     if item.get('id')=='leveling_confirmation':
      item['text']='Check corner';item['bindings']['text']='screen.confirmed ? "Corner checked" : "Check corner"'
   if name=='leveling':
    warning['text']='Demo only'
    content=compact_round['children'][1]
    for item in content['children']:
     if item['kind']=='text':item['text']='Choose a corner'
     if item['kind']=='button':item.pop('asset',None)
   if name=='homing':
    warning['text']='Demo only'
    compact_round['children'][1]['children'][0]['text']='Clear area first'
    for item in compact_round['children'][1]['children']:
     if item['kind']=='button':item.pop('asset',None)
   if name=='demo-move-axis':
    warning['text']='Demo only'
    title['bindings']={'text':'parameters.axis == "x" ? concat("X ", fmt(session.x ?? 0, 2), " mm") : parameters.axis == "y" ? concat("Y ", fmt(session.y ?? 0, 2), " mm") : concat("Z ", fmt(session.z ?? 0, 2), " mm")'}
    content=compact_round['children'][1]
    content['children'].pop(0)  # The pinned heading already reports the position.
    for item in content['children']:
     if item.get('text')=='Home':item['visible_when']='(screen.precise_move ?? (parameters.entry == "exact")) == false'
    precision=next(item for item in content['children'] if item.get('visible_when')=='(screen.precise_move ?? (parameters.entry == "exact")) == true')
    precision['layout'].update(direction='row',align='center',gap=4)
    for field in precision['children']:
     field['layout'].update(width=70,grow=0,basis='auto',height=28)
    label=text('Target','caption',28)
    label.update(wrap='none',id='demo_axis_target_label')
    label['layout']['width']=50
    precision['children'].insert(0,label)
   if name=='absolute-move':
    content=compact_round['children'][1]
    content['layout']['overflow']='scroll'
    readout,canvas,target=content['children']
    canvas['visible_when']='screen.show_target != true'
    x_label,x_field,y_label,y_field,go=target['children']
    rows=[]
    for axis,label,field in [('x',x_label,x_field),('y',y_label,y_field)]:
     label['text']=axis.upper()+' mm';label['layout'].update(width=50,height=28)
     field['layout'].update(width=70,grow=0,basis='auto')
     row=box([label,field],'row',height=28,shrink=0,gap=4,align='center');row['id']='demo_target_'+axis+'_row';rows.append(row)
    go['layout'].update(width=120,height=28)
    target['children']=[*rows,go];target['layout'].update(direction='column',align='center',gap=4)
   if name=='move':
    for item in compact_round['children'][1]['children']:
     if item['kind']=='button':item.pop('asset',None);item.update(wrap='word');item['layout']['height']=32
   if name=='settings':
    for item in compact_round['children'][1]['children']:
     if item['kind']=='text':
      item.update(wrap='word');item['layout'].update(height='auto',min_height=16);item['style']['text_role']='caption'
     if item['kind']=='button':
      item.pop('asset',None);item.update(wrap='word');item['layout']['height']=44
   if name in {'extrusion','motion'}:
    content=compact_round['children'][1]
    for item in content['children']:
     if item['kind']=='text':
      item.update(wrap='word');item['layout'].update(height='auto',min_height=16);item['style']['text_role']='caption'
     if item['kind']=='button':
      item.pop('asset',None);item.update(wrap='word');item['layout']['height']=32
    labels=([('Local extrusion length (mm)','Len mm'),('Local feedrate (mm/s)','Feed mm/s')] if name=='extrusion' else [('Maximum feedrate (mm/s)','Max mm/s'),('Acceleration (mm/s²)','Accel mm/s²')])
    for label_text,short in labels:
     label=next(item for item in content['children'] if item.get('text')==label_text)
     index=content['children'].index(label);field=content['children'][index+1]
     assert field['kind']=='number_input'
     field_name={'Len mm':'Extrude len mm','Feed mm/s':'Extrude mm/s','Max mm/s':'Max feed mm/s','Accel mm/s²':'Accel mm/s²'}[short]
     field['a11y']={'label':field_name,'description':field['a11y']['label']}
     label.update(text=short,wrap='word');label['layout'].update(width=38,height=36)
     field['layout'].update(width=94,height=36)
     row=box([label,field],'row',height=36,shrink=0,gap=0,align='center');row['id']='demo_'+('length' if short=='Len mm' else short.split()[0].lower())+'_row'
     content['children'][index:index+2]=[row]
    readings=[item for item in content['children'] if item['kind']=='text']
    controls=[item for item in content['children'] if item['kind']!='text']
    region=box(readings,height=32,shrink=0,overflow='scroll')
    region['id']='demo_'+name+'_information';region['a11y']={'label':'Demo '+name+' information','role':'region'}
    content['children']=[*controls,region]
   if name=='preheat':
    warning['bindings']={'text':'concat("Nozzle ", unit(session.nozzle ?? 0,"°C",0))'}
    warning['a11y']={'label':'Simulated nozzle target'}
    bed=text('Bed 0 °C','micro',14,'muted','concat("Bed ", unit(session.bed ?? 0,"°C",0))')
    bed['id']='demo_bed_target';bed['a11y']={'label':'Simulated bed target'}
    heading['children'].append(bed)
    content=compact_round['children'][1]
    readings=[item for item in content['children'] if item['kind']=='text']
    controls=[item for item in content['children'] if item['kind']!='text']
    for reading in readings:
     reading.update(wrap='word');reading['layout'].update(height='auto',min_height=16);reading['style']['text_role']='caption'
    for action in controls:
     if action['kind']=='button':action.pop('asset',None);action.update(wrap='word');action['layout']['height']=32
    region=box(readings,height=32,shrink=0,overflow='scroll')
    region['id']='demo_preheat_information';region['a11y']={'label':'Demo preheat information','role':'region'}
    content['children']=[*controls,region]
   if name=='filament-guide':
    content=compact_round['children'][1]
    summary=content['children'][0]
    summary.update(wrap='word');summary['layout'].update(height='auto',min_height=16)
    readings=[item for item in content['children'][1:] if item['kind']=='text']
    controls=[item for item in content['children'][1:] if item['kind']!='text']
    for reading in readings:
     reading.update(wrap='word');reading['layout'].update(height='auto',min_height=16);reading['style']['text_role']='caption'
    for action in controls:
     if action['kind']=='button':
      action.pop('asset',None);action.update(wrap='word');action['layout']['height']=32
      if action.get('id')=='filament_load_confirmation':
       action['bindings']['text']='screen.confirmed ? "Loaded (demo)" : "Simulate load"'
      if action.get('id')=='filament_unload_confirmation':
       action['bindings']['text']='screen.confirmed ? "Unloaded (demo)" : "Simulate unload"'
    region=box(readings,height=32,shrink=0,overflow='scroll')
    region['id']='demo_filament_guide_information';region['a11y']={'label':'Filament guide details','role':'region'}
    content['children']=[summary,*controls,region]
   if name=='filament':
    content=compact_round['children'][1]
    readings=[item for item in content['children'] if item['kind']=='text']
    controls=[item for item in content['children'] if item['kind']!='text']
    region=box(readings,height=32,shrink=0,overflow='scroll')
    region['id']='demo_filament_information';region['a11y']={'label':'Demo filament information','role':'region'}
    content['children']=[region,*controls]
   if name=='complete':
    content=compact_round['children'][1]
    readings=[item for item in content['children'] if item['kind']=='text']
    controls=[item for item in content['children'] if item['kind']!='text']
    region=box(readings,height=32,shrink=0,overflow='scroll')
    region['id']='demo_completion_information';region['a11y']={'label':'Demo completion information','role':'region'}
    content['children']=[*controls,region]
   footer=compact_round['children'][-1]
   footer['layout'].update(justify='center',gap=4,height=24)
   for action in footer['children']:
    action.pop('asset',None)
    action.update(wrap='none',max_lines=1)
    action['layout'].update(max_width=40 if name in {'move','demo-move-axis'} else 47,height=24)
   variants.append({'priority':45,'shape':'round','max_height':359 if name in HOST_SCREENS else 299 if name in {'prepare','temperature','files','file-details','print-confirm','printing','paused','stop-confirm','complete','filament','filament-guide','preheat','extrusion','settings','motion','move','absolute-move','demo-move-axis','homing','leveling','level-point','mesh','tune','fan','speed-flow','z-offset','about','wifi','wifi-networks','display-settings','live-iss'} else 200,'root':compact_round})
  if name=='home':
   round_home=root(name,compact=True,tiny=True)
   round_home['layout'].update(gap=0,padding={'top':14,'right':3,'bottom':12,'left':3})
   heading,content,footer=round_home['children']
   title_row,warning=heading['children'];title=title_row['children'][-1]
   title.update(text='Demo printer',wrap='none',max_lines=1,a11y={'label':'Demo printer. No machine commands.'})
   title['style']['text_role']='caption';title['layout']={'height':16,'shrink':0}
   title_row['children']=[title];title_row['layout'].update(justify='center',height=16)
   warning['text']='No commands'
   grid=content['children'][0];grid['layout'].update(direction='column',wrap=False,height='auto',gap=4,width=80)
   for action in grid['children']:
    action.pop('asset',None);action['layout'].pop('basis',None);action['layout']['height']=28
   content['layout'].update(justify='start',align='center')
   status=text('No job','caption',18,'muted','session.status ?? "No job"');status['id']='demo_status'
   content['children'].append(status)
   for reading_id,label in [('demo_nozzle_reading','Nozzle: 22 °C'),('demo_bed_reading','Bed: 22 °C')]:
    key='nozzle' if reading_id=='demo_nozzle_reading' else 'bed'
    reading=text(label,'caption',18,'muted',f'concat("{key.title()} target ", unit(session.{key} ?? 0,"°C",0))')
    reading['id']=reading_id
    content['children'].append(reading)
   content['children'].extend(footer['children'])
   round_home['children']=[heading,content]
   variants.append({'priority':45,'shape':'round','max_height':299,'root':round_home})
   short_home=deepcopy(round_home)
   short_content=short_home['children'][1]
   readings=short_content['children'][1:4]
   for reading in readings:
    reading['style']['text_role']='micro';reading['layout'].update(height='auto',min_height=16);reading['wrap']='word'
   region=box(readings,height=32,shrink=0,overflow='scroll',width=80)
   region['id']='demo_readings';region['a11y']={'label':'Demo printer status and temperatures','role':'region'}
   short_content['children'][1:4]=[region]
   variants.append({'priority':46,'shape':'round','max_height':289,'root':short_home})
  if name=='home':variants.append({'priority':35,'max_width':200,'min_height':201,'root':root(name,compact=True,narrow=True)})
  document={'schema_version':'0.1','id':name,'title':screen['title']}
  if name=='absolute-move': document['state_defaults']={'show_target':False}
  if name=='z-offset': document['state_defaults']={'local_z_offset':0}
  if name in {'level-point','mesh','filament-guide'}: document['state_defaults']={'confirmed':False}
  document.update(root=root(name),variants=variants)
  if name in PARAMETRIC_SCREENS:
   _,parameter,versions=PARAMETRIC_SCREENS[name]
   document['parameters']={parameter:{'values':list(versions),'default':next(iter(versions))}}
  if name=='demo-move-axis': document['parameters']['entry']={'values':['steps','exact'],'default':'steps'}
  if name=='print-confirm': document['parameters']={'review_origin':{'values':['library','completion','details'],'default':'library'}}
  if name=='stop-confirm': document['parameters']={'job_screen':{'values':['printing','paused','history'],'default':'printing'}}
  if name in HISTORY_RETURN_SCREENS:
   document.setdefault('parameters',{})['return_path']={'values':['menu','history','presets'] if name=='temperature' else ['menu','history','custom'] if name=='preheat' else ['menu','history','corner'] if name=='mesh' else ['menu','history'],'default':'menu'}
 interface_text(document)
 apply_short_display(document, machine_status=False)
 if 'smoothie-control:short-display-rail' in document['extensions']:
  document['extensions']['smoothie-control:simulated-print'] = True
 for variant_layout in [document,*document.get("variants",[])]:
  session_tasks(name,variant_layout["root"])
  if name=="files":demo_file_rows(variant_layout["root"])
  if name=="file-details":file_properties(variant_layout["root"])
 apply_button_sizes(document)
 def narrow_buttons(layout_root,drop_symbols):
  # A 172 px bar: label-size captions on up to two lines, inline symbols, and no button narrower than 120 px.
  pending=[layout_root]
  while pending:
   sized=pending.pop();pending.extend(sized.get('children',[]))
   if sized.get('kind')!='button':continue
   if sized.get('style',{}).get('text_role')=='compact_title':
    sized['style']['text_role']='label'
   sized.pop('icon_stack',None)
   if drop_symbols and len(str(sized.get('text','')))>=14:
    sized.pop('asset',None)
   basis=sized.get('layout',{}).get('basis')
   if isinstance(basis,dict) and basis.get('percent',100)<60:
    sized['layout'].setdefault('min_width',120)
   sized.setdefault('wrap','word');sized.setdefault('max_lines',2);sized.setdefault('overflow','ellipsis')
 def encoded(doc):
  return ('\n'.join(yaml(doc,compact=name in HOST_SCREENS and COMPACT_YAML_FOR_HOST_SCREENS or name not in HOST_SCREENS and COMPACT_YAML_FOR_EXISTING_SCREENS))+'\n').encode()
 for variant_layout in list(document.get('variants',[])):
  # Sizes were measured on a 480 px panel; a layout that also serves a 172 px bar leaves them to the engine's per-display fit.
  if variant_layout.get('shape')!='round' and 'max_width' in variant_layout and variant_layout.get('min_width',0)<320 and variant_layout.get('max_height',9999)>=640:
   pending=[variant_layout['root']]
   while pending:
    sized=pending.pop();pending.extend(sized.get('children',[]))
    if sized.get('kind')=='button':
     for key in ('smoothie:font-size','smoothie:icon-size'):
      sized.get('extensions',{}).pop(key,None)
     if sized.get('extensions')=={}:
      del sized['extensions']
   # Displays up to 319 px wide get their own copy so wider displays keep their symbols and sizes.
   narrow={k:v for k,v in variant_layout.items() if k!='root'}
   narrow.update(priority=variant_layout.get('priority',0)+5,max_width=319,root=deepcopy(variant_layout['root']))
   narrow_buttons(narrow['root'],True)
   variants=document['variants'];variants.insert(variants.index(variant_layout)+1,narrow)
   # Host pages also feed the shared device library, whose copies carry more and must stay under the 262,144-byte limit.
   # Pages shipped with a reduced set of layouts (no 1800 px one) stay reduced.
   reduced=not any(v.get('min_width')==1800 for v in variants)
   if name in HOST_SCREENS or reduced or len(encoded(document))>240000:
    variants.remove(narrow);narrow_buttons(variant_layout['root'],False)
 if name=='mesh':
  for variant_layout in [document,*document['variants']]:mesh_inspector(variant_layout)
 data=('\n'.join(yaml(document,compact=name in HOST_SCREENS and COMPACT_YAML_FOR_HOST_SCREENS or name not in HOST_SCREENS and COMPACT_YAML_FOR_EXISTING_SCREENS))+'\n').encode();path=name+'.yaml'
 previous=(ROOT/path).read_bytes() if (ROOT/path).exists() else b''
 if previous.startswith(b'# --- screen notes ---'):
  data=previous.partition(b'# --- end screen notes ---\n')[0]+b'# --- end screen notes ---\n'+data
 (ROOT/path).write_bytes(data);written.append(path)
# Package-contained raster assets keep offline/SD loading independent of the
# authoring repository. The folder itself is the inventory (no manifest list).
(ROOT/'icons').mkdir(exist_ok=True)
used_icons=set()
for screen_file in written:
 used_icons.update(re.findall(r'icons/([a-z0-9-]+[.]png)',(ROOT/screen_file).read_text()))
for icon_name in sorted(used_icons):
 source=ICON_ROOT/'png'/icon_name
 destination=ROOT/'icons'/source.name;shutil.copyfile(source,destination)
 written.append('icons/'+source.name)
license_bytes=(ICON_ROOT/'LICENSE').read_bytes();(ROOT/'icons/LICENSE.txt').write_bytes(license_bytes);written.append('icons/LICENSE.txt')
# Standard installation metadata. Shared screens are referenced as shared/... and live once in examples/shared-screens.
metadata={'schema_version':'0.1','id':'demo','title':'3D printer demonstration','description':'Illustrative printer workflows and device settings.'}
metadata_bytes=('\n'.join(yaml(metadata))+'\n').encode();(ROOT/'interface.yaml').write_bytes(metadata_bytes)
written.append('interface.yaml')
# package.yaml is metadata only (plan U9): no files list, no hashes; files are read by path.
manifest={'schema_version':'0.1','package_id':'smoothie-control.demo.fdm','package_version':'2.1.0','entry_screen':'home.yaml'}
(ROOT/'package.yaml').write_text('\n'.join(yaml(manifest))+'\n')
print(json.dumps({'type':'result','screens':len(CONTENT),'files':len(written)+1,'variants_per_screen':7,'home_variants':8,'host_root_screens':sorted(HOST_SCREENS),'host_root_variants_per_screen':7 if UPSCALED_FOR_HOST_SCREENS else 5}))
