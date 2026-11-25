"""Author the portable demo package from its content and design definitions.
Run with Python 3 from any directory. No application/dependency execution.
YAML output uses a deterministic restricted subset; manifest digests follow bytes.
"""
from pathlib import Path
from copy import deepcopy
import json, hashlib, shutil, re
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[3]/'examples'))
from yaml_scalars import can_fold, scalar_lines
from parametric_nodes import arguments_condition, guard_node, merge_body, route_alias, select_value
ROOT=Path(__file__).resolve().parent.parent
CONTENT=json.loads((ROOT/'source/content.json').read_text())

def node(kind,**values):return {'kind':kind,**values}
def layout(**values):return values
def text(value,role='body',height=24,color='foreground',binding=None):
 n=node('text',text=value,layout=layout(height=height,shrink=0),style={'text_role':role,'foreground':color,'background':'transparent'})
 if binding:n['bindings']={'text':binding}
 return n
def box(children,direction='column',**values):return node('container',children=children,layout=layout(direction=direction,**values),style={'background':'transparent'})
ICON_ROOT=ROOT.parents[1]/'assets/icons/tabler'
PAGE_ICONS={'home':'cube-3d-sphere','files':'folder','file-details':'file-3d','print-confirm':'player-play','printing':'printer','paused':'player-pause','stop-confirm':'alert-triangle','complete':'check','prepare':'tools','preheat':'flame','temperature':'thermometer','move':'arrows-move','move-x':'axis-x','move-y':'axis-y','move-z':'arrows-vertical','homing':'home','filament':'stack-2','load':'download','unload':'upload','tune':'adjustments-horizontal','fan':'windmill','speed-flow':'gauge','z-offset':'ruler-measure','settings':'settings','leveling':'border-all','level-point':'circle-dot','mesh':'grid-dots','motion':'route','extrusion':'droplet','about':'info-circle'}
PAGE_ICONS.update({'wifi':'wifi','wifi-networks':'scan','display-settings':'sun','live-iss':'satellite'})
PARAMETRIC_SCREENS={
 'demo-move-axis':('Move axis','axis',{'x':'move-x','y':'move-y','z':'move-z'}),
 'filament-guide':('Filament guide','operation',{'load':'load','unload':'unload'}),
}
PARAMETRIC_ROUTES={}
for name,(title,parameter,versions) in PARAMETRIC_SCREENS.items():
 first=next(iter(versions.values()))
 CONTENT[name]={'title':title,'parent':CONTENT[first]['parent']}
 for value,legacy in versions.items():PARAMETRIC_ROUTES[legacy]=(name,{parameter:value})
# Screens that read and write the host-owned settings, network and live roots (docs/wifi-setup/DESIGN.md).
HOST_SCREENS={'wifi','wifi-networks','display-settings','live-iss'}
# The embedded package must fit the firmware application slot, so the four host-root screens omit the three
# upscaled variants (priority 12, 15, 17): a 4K preview falls back to the wide layout. Flip a switch to restore them.
UPSCALED_FOR_EXISTING_SCREENS=True
UPSCALED_FOR_HOST_SCREENS=False
# Compact flow-style YAML roughly halves a screen; it decodes to the identical document (checked by comparing parsed JSON).
COMPACT_YAML_FOR_HOST_SCREENS=True
COMPACT_YAML_FOR_EXISTING_SCREENS=True
def has_upscaled_variants(name):return UPSCALED_FOR_HOST_SCREENS if name in HOST_SCREENS else UPSCALED_FOR_EXISTING_SCREENS
def action_icon(label,target=None):
 if label=='Back':return 'arrow-left'
 if label=='Home':return 'home'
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
  cards=[box([text('22°','compact_title',24),text(label,'caption',14,'muted')],basis=0,grow=1,align='center') for label in ['Nozzle','Bed']]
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
  return [grid] if tiny else [temperatures(True),text('Ready to print','caption',20,'muted','session.status ?? "Ready to print"'),grid]
 visual=box([text('Demo printer','caption',20,'muted'),printer_visual(),text('Ready to print','section',32,'foreground','session.status ?? "Ready to print"')],basis=0,grow=1,align='center',justify='center',padding=16,gap=10)
 visual['style']={'background':'surface','radius':14}
 actions=[]
 for label,target in [('Print','files'),('Prepare','prepare'),('Tune','tune'),('Settings','settings')]:
  n=button(label,target,primary=target=='files',height=54);n['layout']['basis']={'percent':48};actions.append(n)
 side=box([temperatures(),box(actions,'row',wrap=True,gap=10,height=118,shrink=0)],basis=0,grow=1.15,gap=16,justify='center')
 return [box([visual,side],'row',grow=1,gap=20,min_height=280)]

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
def hx_switch(id,label,key,default,icon_name,compact,tiny):
 # A button, not a toggle node: a toggle keeps its first draft and cannot be flipped back (reported to the contract owner).
 z=host_sizes(compact,tiny)
 return node('button',id=id,asset='icons/'+icon_name+'.png',text=label,bindings={'text':'(settings.%s ?? %s) ? "%s: on" : "%s: off"'%(key,default,label,label)},layout={'height':z['button'],'shrink':0,'max_width':640} if not compact else {'height':z['button'],'shrink':0},style={'background':'raised','foreground':'foreground','radius':6 if compact else 10,'text_role':z['button_role']},a11y={'label':label},events={'activate':[{'kind':'set_setting','key':key,'value_expr':'!(settings.%s ?? %s)'%(key,default)}]})
def hx_button(id,label,target,compact,tiny):
 z=host_sizes(compact,tiny);b=button(label,target,height=z['button'],role=z['button_role']);b['id']=id
 if not compact:b['layout']['max_width']=640
 return b

def hx_scan_button(compact,tiny):
 # network.scan is the host's command key: the host starts a scan, answers with the unchanged settings root and
 # publishes network.scanning and network.networks. The list screen only displays them.
 b=hx_button('wifi_scan','Scan','wifi-networks',compact,tiny)
 b['events']['activate'].insert(0,{'kind':'set_setting','key':'network.scan','value':True})
 return b

def hx_pair(id,first,second,compact,tiny):
 # Two controls side by side so every control of a settings screen stays inside a 320x240 panel (focus never scrolls: a control that is fully clipped cannot be reached with next/previous).
 z=host_sizes(compact,tiny);r=hx_row(id,[first,second],compact,tiny)
 r['layout']['align']='start'
 for child in (first,second):child['layout'].update(grow=1,basis=0);child['layout'].pop('max_width',None)
 return r

NETWORK_STATE_COLOR="(network.state ?? 'off') == 'connected' ? 'success' : (network.state ?? 'off') == 'connecting' ? 'warning' : (network.state ?? 'off') == 'failed' ? 'error' : (network.state ?? 'off') == 'no_credentials' ? 'warning' : 'disabled'"
NETWORK_STATE_TEXT='(network.state ?? "off") == "connected" ? "Connected" : (network.state ?? "off") == "connecting" ? "Connecting..." : (network.state ?? "off") == "failed" ? "Connection failed" : (network.state ?? "off") == "disconnected" ? "Disconnected" : (network.state ?? "off") == "no_credentials" ? "No network chosen" : "Radio off"'
INTERNET_COLOR="(network.internet ?? 'unknown') == 'online' ? 'success' : (network.internet ?? 'unknown') == 'checking' ? 'warning' : (network.internet ?? 'unknown') == 'offline' ? 'error' : 'disabled'"
INTERNET_TEXT='(network.internet ?? "unknown") == "online" ? "Internet: online" : (network.internet ?? "unknown") == "checking" ? "Internet: checking..." : (network.internet ?? "unknown") == "offline" ? "Internet: offline" : "Internet: unknown"'
INTERNET_NOT_ONLINE='(network.internet ?? "unknown") != "online"'
LIVE_OK='(live.status ?? "idle") == "ok"'

def wifi_body(compact,tiny):
 state=hx_row('wifi_state_row',[hx_bars(compact,tiny),hx_dot('wifi_state_dot','Connection state indicator',NETWORK_STATE_COLOR,compact,tiny),hx_text('wifi_state_text','Wi-Fi is off',compact,tiny,NETWORK_STATE_TEXT,primary=True)],compact,tiny)
 state['children'][2]['layout'].update(grow=1,basis=0)
 internet=hx_row('wifi_internet_row',[hx_dot('wifi_internet_dot','Internet state indicator',INTERNET_COLOR,compact,tiny),hx_text('wifi_internet_text','Internet: unknown',compact,tiny,INTERNET_TEXT)],compact,tiny)
 internet['children'][1]['layout'].update(grow=1,basis=0)
 # Details come after the controls: on a small panel only what fits is reachable with next/previous, and the controls matter most.
 card=hx_card('wifi_status_card',[
  hx_text('wifi_ssid_text','Network: -',compact,tiny,'concat("Network: ", network.ssid ?? "-")'),
  hx_text('wifi_ip_text','IP address: -',compact,tiny,'concat("IP address: ", network.ip ?? "-")'),
  hx_text('wifi_signal_text','Signal: -',compact,tiny,'(network.rssi ?? 0) == 0 ? "Signal: -" : concat("Signal: ", fmt(network.rssi, 0), " dBm")'),
  internet,
  hx_text('wifi_test_result','',compact,tiny,'(live.ip_test ?? "idle") == "checking" ? "Testing internet..." : (live.ip_test ?? "idle") == "success" ? concat("Public IP: ", live.public_ip ?? "") : (live.ip_test ?? "idle") == "failure" ? concat("Test failed: ", live.ip_test_error ?? "Unknown error") : ""',visible='(live.ip_test ?? "idle") != "idle"'),
  hx_text('wifi_persistence_error','',compact,tiny,'settings.wifi_persistence_error ?? ""',visible='(settings.wifi_persistence_error ?? "") != ""'),
  hx_text('wifi_error_text','',compact,tiny,'network.error ?? ""',visible='(network.error ?? "") != ""')],compact,tiny)
 ssid=hx_text_input('wifi_ssid','Network name','wifi.ssid',compact,tiny,32,'ssid',placeholder='Network name')
 password=hx_text_input('wifi_password','Password','wifi.password',compact,tiny,63,'password',secret=True,placeholder='Password')
 def command(id,label,key):
  b=hx_button(id,label,'wifi',compact,tiny);b['events']={'activate':[{'kind':'set_setting','key':key,'value':True}]};return b
 forget=command('wifi_forget','Forget','network.forget')
 forget['events']['activate']=[{'kind':'set_setting','key':'wifi.password','value':''},{'kind':'set_setting','key':'wifi.ssid','value':''}]
 return [state,hx_pair('wifi_entry_row',ssid,password,compact,tiny),
  hx_pair('wifi_action_row',hx_switch('wifi_enabled','Wi-Fi','wifi.enabled','true','wifi',compact,tiny),hx_scan_button(compact,tiny),compact,tiny),
  hx_pair('wifi_connection_row',command('wifi_connect','Connect','network.connect'),command('wifi_disconnect','Disconnect','network.disconnect'),compact,tiny),
  hx_pair('wifi_test_row',command('wifi_test','Test Wi-Fi','network.test'),forget,compact,tiny),card]

def networks_body(compact,tiny):
 # All supported scan entries belong to the same scrolling region.
 z=host_sizes(compact,tiny);height=28 if tiny else 32 if compact else 44
 empty=' && '.join('(network.networks.%d.ssid ?? "") == ""'%i for i in range(16))
 rescan=button('Rescan','wifi-networks',height=height,role=z['button_role']);rescan['id']='networks_rescan'
 rescan['events']={'activate':[{'kind':'set_setting','key':'network.scan','value':True}]}
 nodes=[hx_text('networks_header','Scanning for networks...',compact,tiny,visible='network.scanning ?? false'),
  hx_text('networks_security_legend','* = secured network',compact,tiny),
  hx_text('networks_error','',compact,tiny,'concat("Scan failed: ", network.scan_error ?? "")',visible='(network.scan_error ?? "") != ""'),
  hx_text('networks_empty','No networks found',compact,tiny,visible='(network.scanning ?? false) == false && (network.scan_error ?? "") == "" && '+empty),rescan]
 for i in range(16):
  ssid='(network.networks.%d.ssid ?? "")'%i;rssi='(network.networks.%d.rssi ?? 0)'%i;secure='(network.networks.%d.secure ?? false)'%i
  # A network name may occupy 32 bytes; leave room for the wrapped name,
  # signal and security marker alongside the icon on narrow panels.
  slot=button('Network','wifi',height=112 if compact else 76,role=z['button_role']);slot['id']='network_slot_%d'%i;slot['wrap']='char'
  slot['bindings']={'text':'concat(%s, "  ", fmt(%s, 0), " dBm", %s ? " *" : "")'%(ssid,rssi,secure)}
  slot['visible_when']='%s != ""'%ssid;slot['a11y']={'label':'Use this network'}
  slot['events']={'activate':[{'kind':'set_setting','key':'wifi.password','value':'','if':'%s != (settings.wifi.ssid ?? "") || %s == false'%(ssid,secure)},{'kind':'set_setting','key':'wifi.ssid','value_expr':ssid},{'kind':'navigate','target':'wifi.yaml','mode':'replace'}]}
  if not compact:slot['layout']['max_width']=640
  nodes.append(slot)
 return nodes

def display_body(compact,tiny):
 pair=hx_pair('display_row',hx_field('brightness_field','Brightness (%)' if compact else 'Brightness (%)',hx_number_input('brightness','Brightness percent','display.brightness',80,5,100,5,compact,tiny),compact,tiny),
  hx_field('timeout_field','Timeout (s, 0 = never)' if compact else 'Screen timeout (seconds, 0 = never)',hx_number_input('screen_timeout','Screen timeout seconds','display.timeout_s',0,0,3600,15,compact,tiny),compact,tiny),compact,tiny)
 return [pair,hx_switch('sound_enabled','Sound','sound.enabled','true','volume',compact,tiny),
  hx_text('display_card_note','No SD card: changes last until restart.',compact,tiny,visible='(settings.available ?? true) == false')]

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
  draw.append({'kind':'circle','x':E(position),'y':E(height_expr),'radius':E('max(3, min(w, h) * 0.045) * %s'%factor),'fill':E("'accent'"),'opacity':E(opacity),'if':E("(live.status ?? 'idle') == 'ok'")})
 return hx_canvas('iss_map','Simplified world map with the position of the International Space Station',{'percent':100},host_sizes(compact,tiny)['map'],draw,visible=LIVE_OK)

def live_body(compact,tiny):
 z=host_sizes(compact,tiny)
 empty_icon=icon('wifi',16 if tiny else 24 if compact else 36,'muted');empty_icon['id']='iss_empty_icon'
 empty=hx_card('iss_needs_internet',[hx_row('iss_empty_row',[empty_icon,hx_text('iss_empty_title','Needs internet',compact,tiny,primary=True)],compact,tiny),
  *([] if compact else [hx_text('iss_empty_hint','Connect to Wi-Fi first, then this screen shows where the station is.',compact,tiny)]),hx_button('iss_open_wifi','Wi-Fi settings','wifi',compact,tiny)],compact,tiny,visible=INTERNET_NOT_ONLINE)
 status='%s ? "International Space Station" : (live.status ?? "idle") == "error" ? "Could not load ISS data" : (settings.live.enabled ?? true) == false ? "Live data is off" : "Loading ISS data..."'%LIVE_OK
 age=hx_canvas('iss_age','Seconds since the last update',{'percent':100},z['label']+2,[{'kind':'text','x':E('0'),'y':E('h / 2'),'baseline':'middle','text_role':z['label_role'],'fill':E("'muted'"),'text':E('concat("Updated ", fmt(floor(((time.ms ?? 0) - (live.updated_ms ?? 0)) / 1000), 0), " s ago")'),'if':E('(live.updated_ms ?? 0) > 0 && (time.ms ?? 0) >= (live.updated_ms ?? 0)')}],visible=LIVE_OK)
 age['animate']={'fps':1}
 online=hx_card('iss_data_card',[hx_text('iss_status_text','Loading ISS data...',compact,tiny,status,primary=True),
  hx_text('iss_latitude','Latitude: -',compact,tiny,'concat("Latitude: ", fmt(live.iss_lat ?? 0, 2), "°")',visible=LIVE_OK),
  hx_text('iss_longitude','Longitude: -',compact,tiny,'concat("Longitude: ", fmt(live.iss_lon ?? 0, 2), "°")',visible=LIVE_OK),
  hx_text('iss_people','People in space: -',compact,tiny,'concat("People in space: ", fmt(live.people_in_space ?? 0, 0))',visible=LIVE_OK),
  hx_text('iss_time','Position time: -',compact,tiny,'concat("Position time: ", fmt(mod(floor((live.iss_time ?? 0) / 3600), 24), 0), ":", mod(floor((live.iss_time ?? 0) / 60), 60) < 10 ? "0" : "", fmt(mod(floor((live.iss_time ?? 0) / 60), 60), 0), " UTC")',visible=LIVE_OK),age],compact,tiny,visible='(network.internet ?? "unknown") == "online"')
 caption='(live.source ?? "") == "preview-mock" ? "PREVIEW MOCK data. Simplified map, not to scale." : "Simplified map, not to scale. Data: open-notify.org"'
 return [hx_switch('live_enabled','Live data','live.enabled','true','satellite',compact,tiny),empty,online,world_map(compact,tiny),hx_text('iss_map_caption','Simplified map, not to scale. Data: open-notify.org',compact,tiny,caption,visible=LIVE_OK)]

def host_body(name,compact,tiny):
 return {'wifi':wifi_body,'wifi-networks':networks_body,'display-settings':display_body,'live-iss':live_body}[name](compact,tiny)

def body(name,compact=False,tiny=False,narrow=False):
 if name=='home':return home_body(compact,tiny,narrow)
 if name in HOST_SCREENS:return host_body(name,compact,tiny)
 nodes=[configure(n,compact,tiny) for n in CONTENT[name]['nodes']]
 if name=='settings':nodes.insert(0,configure(button('Choose interface','shared/device-v1/responsive/interfaces',mode='push'),compact,tiny))
 if name=='settings':nodes.insert(1,configure(button('Special presses','shared/gestures-v1/settings',mode='push'),compact,tiny))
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
 if compact:return pi_links+nodes
 if name in MENU:
  intro=[n for n in nodes if n['kind']=='text'];buttons=[n for n in nodes if n['kind']=='button']
  for n in buttons:n['layout']['basis']={'percent':48};n['layout']['height']=72
  return intro+pi_links+[box(buttons,'row',wrap=True,gap=12,height=((len(buttons)+1)//2)*84-12,shrink=0)]
 # Group editable fields with their labels, giving forms rhythm and ample targets.
 grouped=[];index=0
 while index<len(nodes):
  current=nodes[index]
  if current['kind']=='text' and index+1<len(nodes) and nodes[index+1]['kind']=='number_input':
   field=box([current,nodes[index+1]],gap=8,shrink=0);grouped.append(field);index+=2;continue
  grouped.append(current);index+=1
 buttons=[n for n in grouped if n['kind']=='button'];content=[n for n in grouped if n['kind']!='button']
 if buttons:
  for n in buttons:n['layout']['basis']={'percent':48}
  first=buttons[0]
  if name in {'print-confirm','complete','paused','load','unload'}:first['style'].update(background='accent',foreground='on_accent')
  if name=='stop-confirm':first['style'].update(background='danger_surface',foreground='error')
  content.append(box(buttons,'row',wrap=True,gap=12,height=((len(buttons)+1)//2)*72-12,shrink=0))
 return content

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
 title_node=text(title,'tiny_title' if tiny else 'compact_title' if compact else 'title',20 if tiny else 26 if compact else 38,binding=title_binding);title_node['id']='n2'
 warning=text('DEMO · No machine commands','micro' if tiny else 'caption',10 if tiny else 16 if compact else 18,'muted');warning['id']='n3'
 title_node['layout'].update(grow=1,basis=0)
 title_row=box([*icons,title_node],'row',align='center',gap=4 if tiny else 8,height=20 if tiny else 26 if compact else 38,shrink=0)
 heading=box([title_row,warning],gap=0 if compact else 3,shrink=0)
 content=box(body_nodes,grow=1,gap=4 if tiny else 6 if compact else 16,overflow='scroll');content['id']='n4'
 if name=='home' and compact:content['layout']['justify']='center'
 if not compact:
  content['layout'].update(padding=20);content['style']={'background':'surface','radius':14}
 back=button('Back',CONTENT[name]['parent'].removesuffix('.yaml'),height=28 if tiny else 44,role='tiny_button' if tiny else 'label');home=button('Home','home',height=28 if tiny else 44,role='tiny_button' if tiny else 'label')
 for n in [back,home]:n['layout']['grow']=1;n['layout']['basis']=0
 footer=box([back,home],'row',height=28 if tiny else 44,gap=8,shrink=0)
 if compact and not tiny and name!='home':footer=box([text('Swipe / scroll for more','micro',12,'muted'),footer],height=58,gap=2,shrink=0,align='stretch')
 if not compact:
  footer['children'].insert(0,text(DESCRIPTIONS.get(name,'Printer controls'),'caption',36,'muted'))
  footer['children'][0]['layout'].update(grow=3,basis=0);back['layout']['max_width']=140;home['layout']['max_width']=140
 if name=='home':footer=box([text('Local demo' if compact else 'Simulation · interactive preview','micro' if tiny else 'caption',10 if tiny else 18,'muted')],height=10 if tiny else 18,shrink=0,align='center' if compact else 'start')
 main=box([heading,content,footer],grow=1,gap=gap,padding=padding);main['style']={'background':'background'}
 if wide:
  nav=[]
  for label,target in [('Status','home'),('Print','files'),('Prepare','prepare'),('Tune','tune'),('Settings','settings')]:
   n=button(label,target,height=48,role='label');section=name
   while section!='home' and section not in {'files','prepare','tune','settings'}:section=CONTENT[section]['parent'].removesuffix('.yaml')
   n['style']['background']='raised' if target==section else 'transparent';nav.append(n)
  rail=box([text('Demo printer','section',32),text('Single extruder','caption',26,'muted'),*nav,text('Illustrative values','caption',24,'muted')],width=190,padding=20,gap=10,shrink=0);rail['style']={'background':'surface'}
  result=box([rail,main],'row',width={'percent':100},height={'percent':100})
 else:result=main;result['layout'].update(width={'percent':100},height={'percent':100})
 result['id']='n1';result['style']={'background':'background'}
 counter=[10]
 def identify(n):
  if 'id' not in n:
   if n.get('bindings'):n['id']='binding-'+hashlib.sha256(json.dumps([n['kind'],n['bindings']],sort_keys=True).encode()).hexdigest()[:16]
   elif n['kind'] in {'number_input','text_input','toggle'}:n['id']='input-'+hashlib.sha256(n.get('a11y',{}).get('label','').encode()).hexdigest()[:16]
   else:counter[0]+=1;n['id']=('compact-' if compact else 'wide-' if wide else 'standard-')+str(counter[0])
  for actions in n.get('events',{}).values():
   for action in actions:
    legacy=action.get('target','').removesuffix('.yaml')
    if action.get('kind')=='navigate' and legacy in PARAMETRIC_ROUTES:
     destination,arguments=PARAMETRIC_ROUTES[legacy]
     action.update(target=destination+'.yaml',arguments=arguments)
  for child in n.get('children',[]):identify(child)
 identify(result);return result

def upscale(tree,factor,prefix):
 tree=deepcopy(tree)
 def visit(n):
  for key,value in list(n.get('layout',{}).items()):
   if isinstance(value,(int,float)) and not isinstance(value,bool) and key not in {'grow','shrink','focus_order'}:n['layout'][key]=round(value*factor,2)
  style=n.get('style',{})
  if 'text_role' in style:style['text_role']=prefix+'_'+style['text_role']
  for key in ['radius','border_width']:
   if key in style:style[key]=round(style[key]*factor,2)
  for primitive in n.get('draw',[]):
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
  document=route_alias(name,screen['title'],destination,arguments)
 else:
  variants=[{'priority':10,'min_width':1100,'min_height':420,'root':root(name,wide=True)}]
  if has_upscaled_variants(name):variants+=[{'priority':12,'min_width':1800,'min_height':420,'root':upscale(root(name,wide=True),1.4,'medium')},{'priority':15,'min_width':1800,'min_height':900,'root':upscale(root(name,wide=True),1.8,'large')},{'priority':17,'min_width':3000,'min_height':1200,'root':upscale(root(name,wide=True),2.5,'huge')}]
  variants+=[{'priority':20,'max_width':799,'root':root(name,compact=True)},{'priority':30,'shape':'round','root':root(name,compact=True)},{'priority':40,'max_height':200,'root':root(name,compact=True,tiny=True)}]
  if name=='wifi':fit_narrow_wifi_controls(variants[-3]['root'])
  if name=='home':variants.append({'priority':35,'max_width':200,'min_height':201,'root':root(name,compact=True,narrow=True)})
  document={'schema_version':'0.1','id':name,'title':screen['title'],'root':root(name),'variants':variants}
  if name in PARAMETRIC_SCREENS:
   _,parameter,versions=PARAMETRIC_SCREENS[name]
   document['parameters']={parameter:{'values':list(versions),'default':next(iter(versions))}}
 data=('\n'.join(yaml(document,compact=name in HOST_SCREENS and COMPACT_YAML_FOR_HOST_SCREENS or name not in HOST_SCREENS and COMPACT_YAML_FOR_EXISTING_SCREENS))+'\n').encode();path=name+'.yaml';(ROOT/path).write_bytes(data);written.append(path)
# Package-contained raster assets keep offline/SD loading independent of the
# authoring repository. The folder itself is the inventory (no manifest list).
(ROOT/'icons').mkdir(exist_ok=True)
for source in sorted((ICON_ROOT/'png').glob('*.png')):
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
