#!/usr/bin/env python3
"""Author self-contained interface YAML packages; writes sources only, never runs checks.

The generator is deliberately dependency-free. JSON scalar spellings inside block YAML
avoid quoting ambiguity while retaining hand-readable, individually editable screens.
Regeneration replaces only the generated files named by this authoring source.
"""
from pathlib import Path
import json, hashlib, shutil, importlib.util
from design_system import enhance_family, decorate_root, home_versions, adaptive_compact_home, axis_observation_template
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from yaml_scalars import scalar_lines
from parametric_nodes import route_alias
from parametric_pages import AXES, add_parametric_pages

ROOT = Path(__file__).resolve().parent
PROJECT = ROOT.parent.parent
shared_spec = importlib.util.spec_from_file_location('shared_device_screens', PROJECT/'examples/shared-screens/author.py')
shared_author = importlib.util.module_from_spec(shared_spec)
shared_spec.loader.exec_module(shared_author)
SHARED_FILES = shared_author.build_library(PROJECT)
for shared_path, shared_bytes in SHARED_FILES.items():
 shared_target = PROJECT/'examples/shared-screens'/shared_path.removeprefix('shared/')
 shared_target.parent.mkdir(parents=True,exist_ok=True)
 shared_target.write_bytes(shared_bytes)
FAMILIES = [
 ('universal','Universal','tiles','material-dark'),
 ('printer','3D printer','tiles','material-dark'),
 ('cnc','CNC mill / router','modes','blueprint-dark'),
 ('plotter','Plotter','workflow','light'),
 ('laser','Laser','workflow','cyberpunk-dark'),
 ('lathe','Lathe','modes','blueprint-dark'),
 ('marlin','Marlin-inspired','tree','material-dark'),
 ('smoothie-glcd','Smoothieware GLCD-inspired','tree','blueprint-dark'),
 ('prusa','Prusa-inspired','tiles','material-dark'),
 ('universal-small','Universal / small panel','compact','material-dark'),
 ('universal-large','Universal / large workspace','workspace','blueprint-dark'),
]
# These records supply navigation structure, not copied firmware behavior or pixels.
SOURCES = {
 'universal':['fdm-klipper-lcd-menu-cfg','fdm-klipperscreen-touch','cnc-tormach-pathpilot-touch','multi-snapmaker-2-touch-laser-flow'],
 'printer':['fdm-bambu-x1c-touch','fdm-qidi-q2-touch','fdm-ultimaker2-oled-knob'],
 'cnc':['cnc-tormach-pathpilot-touch','cnc-fanuc-0i-mc','cnc-centroid-acorn-pendant'],
 'plotter':['plotter-hp-7570a-draftpro-pushbutton-led-panel-1986','cutter-roland-camm1-gx24-lcd-2005','plotter-hp-designjet-650c-lcd-quickref-1993'],
 'laser':['laser-ruida-rdc6445g-panel','laser-epilog-legend-36ext-2010','multi-snapmaker-2-touch-laser-flow'],
 'lathe':['lathe-siemens-802dsl-manual-machine-plus-2009','cnc-fanuc-30i-lathe-2004','lathe-siemens-shopturn-840dsl-828d-2012'],
 'marlin':['fdm-marlin-reprapdiscount-fgsc-menu'],
 'smoothie-glcd':['fdm-smoothieware-glcd-panel'],
 'prusa':['fdm-prusa-mk4-lcd','fdm-prusa-mk3s-lcd-fw3-x','resin-prusa-sl1-touch'],
 'universal-small':['fdm-klipper-lcd-menu-cfg','fdm-smoothieware-glcd-panel','fdm-marlin-reprapdiscount-fgsc-menu'],
 'universal-large':['desktop-linuxcnc-axis','desktop-mach3','pnp-openpnp-desktop','cnc-tormach-pathpilot-touch'],
}

def yaml(value, indent=0):
 """Serialize authored mappings as block YAML with unambiguous quoted scalars; long text becomes a folded `>-` block."""
 pad=' '*indent
 if isinstance(value,dict):
  lines=[]
  for key,item in value.items():
   if isinstance(item,(dict,list)) and item: lines.append(pad+str(key)+':\n'+yaml(item,indent+2))
   else: lines.extend(scalar_lines(pad+str(key)+': ',item,indent+2))
  return '\n'.join(lines)
 if isinstance(value,list):
  lines=[]
  for item in value:
   if isinstance(item,(dict,list)) and item: lines.append(pad+'-\n'+yaml(item,indent+2))
   else: lines.extend(scalar_lines(pad+'- ',item,indent+2))
  return '\n'.join(lines)
 return pad+json.dumps(value,ensure_ascii=False)

def node(kind,**props): return dict(kind=kind,**props)
def text(label,bind=None):
 n=node('text',text=label,wrap='word',layout={'height':'auto','shrink':0},style={'text_role':'body','foreground':'foreground'})
 if bind:n['bindings']={'text':bind}
 return n
def nav(label,target,visible=None):
 n=button(label,[{'kind':'back'}] if target=='home' else [{'kind':'navigate','target':target+'.yaml','mode':'push'}])
 n['style'].update(background='transparent',foreground='accent')
 if target in ['stop','cancel-confirm']:n['style'].update(background='danger_surface',foreground='error')
 if visible:n['visible_when']='machine.interface_profile.'+visible+' == true'
 return n
def button(label,actions,enabled=None):
 n=node('button',text=label,layout={'height':48,'shrink':0},style={'text_role':'button','background':'raised','foreground':'foreground','radius':8},a11y={'label':label},events={'activate':actions})
 for action in actions:
  if action.get('kind')!='machine_request':continue
  intent=action['intent'];kind=intent['kind']
  if kind in ['stop','job_cancel']:
   n['style'].update(background='danger_surface',foreground='error')
  elif kind in ['job_start','job_select','job_resume','set_z_offset'] or (kind=='set_output' and isinstance(intent.get('value'),dict)) or (kind=='set_override' and isinstance(intent.get('percent'),dict)):
   # Filled emphasis belongs to the reviewed/committed request, not every
   # preset, jog direction or secondary observation refresh on the page.
   n['style'].update(background='accent',foreground='on_accent')
 job_kind=next((item.get('intent',{}).get('kind') for item in actions if item.get('kind')=='machine_request'), '')
 capability={'job_list':'job.list','job_select':'job.select','job_start':'job.start','job_pause':'job.pause',
             'job_resume':'job.resume','job_cancel':'job.cancel','stop':'stop'}.get(job_kind)
 if capability:
  gate='at(machine.capabilities, '+json.dumps(capability)+') == true'
  enabled='('+enabled+') && '+gate if enabled else gate
 job_gate={'job_pause':'machine.job.state == "running"',
           'job_resume':'machine.job.state == "paused" && (machine.job.path ?? "") != ""',
           'job_cancel':'(machine.job.state == "running" || machine.job.state == "paused" || machine.job.state == "suspended" || machine.job.state == "pause_requested")'}.get(job_kind)
 if job_gate:enabled=enabled+' && '+job_gate
 if enabled:
  n['enabled_when']=enabled
  n['a11y']['disabled_reason']='This action is unavailable; read the explanation on this screen.' if enabled=='false' else 'Requires the appropriate observed state, connection, capability and host authorization.'
 return n
def req(label,kind,**fields):
 return button(label,[{'kind':'machine_request','intent':{'kind':kind,**fields}}],None if kind=='connect' else 'machine.connection_state == "connected"')
def note(label):return text(label)
def unavailable(label,reason):
 return [button(label,[],'false'),note(reason)]
def input_field(key,label,initial='',numeric=False,min_value=0,max_value=100):
 n=node('number_input' if numeric else 'text_input',id=key,value=initial,layout={'height':44,'shrink':0},a11y={'label':label},bindings={'value':'session.'+key+' ?? '+json.dumps(initial)},events={'change':[{'kind':'set_state','scope':'session','key':key,'value':{'expr':'screen.draft_'+key}}]})
 if key=='job_path':n['events']['change'][0]['value']={'expr':'screen.draft_job_path == "" ? "" : substr(screen.draft_job_path, 0, 4) == "/sd/" ? screen.draft_job_path : concat("/sd/", screen.draft_job_path)'}
 if numeric:n.update(min=min_value,max=max_value,step=1)
 else:n.update(max_length=128,placeholder=label)
 return n
def meter(label,expression):
 caption=text(label);caption['style'].update(text_role='caption',foreground='muted')
 binding='text('+expression+' ?? "—")'
 if expression in ('machine.job.elapsed_s.value','machine.job.remaining_s.value'):
  binding=expression.removesuffix('.value')+'.validity == "known" ? '+binding+' : "—"'
 value=text('—',binding);value['style'].update(text_role='section',foreground='foreground')
 return node('container',children=[caption,value],layout={'direction':'column','gap':3,'padding':10,'shrink':0},style={'background':'surface','radius':10})

def page_availability(key):
 """One condition governs a specialized root and every authored link to it."""
 groups={
  'extruder':['hotend','filament','flow','adjust-flow','presets-flow','setpoint-hotend','material-path'],
  'heated_bed':['bed','setpoint-bed'],
  'spindle':['spindle','setpoint-spindle','setpoint-spindle-normalized','spindle-review'],
  'fan':['fan','setpoint-fan','fan-review'],
  'probe':['probe','probe-review'],
  'printer':['print-preflight','build-surface','first-layer','print-finish','print-reference','leveling','babystep','run-printer'],
  'cnc':['stock','milling-preflight','workholding-review','cutting-review','machining-finish','mill-reference','run-cnc'],
  'laser':['laser-power','laser-focus','laser-material','laser-setup','speed','adjust-speed','presets-speed','laser-preflight','laser-material-review','enclosure-review','laser-focus-review','artwork-review','laser-finish','laser-reference','run-laser'],
  'plotter':['media','media-load','pen','drawing-preflight','media-alignment','pen-inspection','drawing-review','drawing-finish','plot-reference','run-plotter'],
  'lathe':['turning','cycles','turning-preflight','chuck-review','turning-datum','insert-review','turning-finish','turn-reference','run-lathe'],
 }
 if key in ['temperature','thermal-review']:
  return '(machine.interface_profile.extruder == true || machine.interface_profile.heated_bed == true)'
 for feature,keys in groups.items():
  if key in keys:return 'machine.interface_profile.'+feature+' == true'
 for axis in ['x','y','z','a']:
  if key in ['jog-'+axis,'move-'+axis+'-fine','move-'+axis+'-coarse','observe-'+axis]:
   condition='machine.axes.'+axis+' != null'
   if axis in ['y','a']:
    condition+=' && (machine.interface_profile.lathe != true || machine.interface_profile.printer == true || machine.interface_profile.cnc == true || machine.interface_profile.laser == true || machine.interface_profile.plotter == true)'
   return condition
 return None
def family_page_availability(family,key):
 """A named process family narrows navigation; universal keeps detected lanes."""
 condition=page_availability(key)
 if family.startswith('universal'):return condition
 process='printer' if family in ['marlin','smoothie-glcd','prusa'] else family
 for lane in ['printer','cnc','laser','plotter','lathe']:
  if condition=='machine.interface_profile.'+lane+' == true':return None if process==lane else 'false'
 if key in ['leveling','babystep'] and process!='printer':return 'false'
 if key in ['z-offset','z-offset-review'] and process in ['laser','plotter']:return 'false'
 if condition and 'machine.axes.' in condition:
  if process=='lathe' and any('machine.axes.'+axis in condition for axis in ['y','a']):return 'false'
  return condition
 # Peripheral controls remain contingent on detected installed modules even
 # inside a process-specific family. A named family grants no output mapping.
 return condition
def row(children):return node('container',children=children,layout={'direction':'row','wrap':True,'gap':6,'shrink':0})
def state_button(label,key,value):return button(label,[{'kind':'set_state','scope':'session','key':key,'value':value}])

def author_family(family,title,structure,theme_name):
 """Write one complete package with explicit navigation and shared machine contracts."""
 pages={}; parents={}; titles={}; icons={'home.png','arrow-left.png','printer.png','tools.png','folder.png','settings.png'}
 adaptive=family.startswith('universal')
 printer=family in ('printer','marlin','smoothie-glcd','prusa')
 def page(key,label,children,parent='home'):
  pages[key]=children;titles[key]=label;parents[key]=parent
 def conditional(label,target,feature):return nav(label,target,feature if adaptive else None)
 def menu(key,label,items,parent='home'):
  page(key,label,[nav(a,b,c if adaptive else None) for a,b,c in items],parent)
 status=[meter('State','machine.machine_state'),meter('Connection','machine.connection_state'),meter('Job','machine.job.path'),meter('Progress','machine.job.percent.value'),meter('X','machine.axes.x.value'),meter('Y','machine.axes.y.value'),meter('Z','machine.axes.z.value')]
 for axis,card in zip(['x','y','z'],status[4:]):
  if adaptive:card['visible_when']=page_availability('jog-'+axis)
  elif family=='lathe' and axis=='y':card['visible_when']='false'
 page('status','Live machine status',status+[note('Observations may be stale after a lost connection. Refresh and check connection state before acting.'),req('Refresh status','refresh_status'),nav('Job controls','job'),nav('Alarms','alarms')])
 page('discovery','Machine and peripherals',[note('Read the connected Smoothie configuration. Detection describes modules enabled in the SD configuration; command authority still belongs to the host profile.'),req('Read machine configuration','query',query_kind='machine_config'),meter('Configuration status','machine.interface_profile.status'),meter('Configuration source','machine.interface_profile.source')]+[meter(x.replace('_',' ').title(),'machine.interface_profile.'+x) for x in ['printer','cnc','laser','plotter','lathe','extruder','heated_bed','spindle','probe','fan']]+[note('Multiple machine kinds can be present together. Unknown configuration keeps machine-specific shortcuts hidden.'),nav('Connection','connection')])
 page('connection','Connection',[meter('Transport state','machine.connection_state'),note('Connection selection and Connect / Disconnect belong to the host connection controls.'),req('Refresh status','refresh_status'),nav('Read machine configuration','discovery'),note('Select direct serial or Ethernet HTTP in the host connection settings. This content never invents addresses or credentials.')],'settings')
 page('jobs','Machine SD jobs',[note('Machine SD is separate from the panel content SD. Enter a machine-side path; selecting does not start the job.'),req('Request file listing','job_list'),input_field('job_path','Machine SD path (for example /sd/job.gcode)'),button('Select entered path',[{'kind':'machine_request','intent':{'kind':'job_select','path':{'expr':'session.job_path'}}}],'machine.connection_state == "connected" && (session.job_path ?? "") != ""'),meter('Selected machine job','machine.job.path'),nav('Review selected job','job-review'),note('Manual full-path selection is also available for entries outside the returned listing.')])
 selected='screen.draft_controller_files'
 files=node('list',id='controller_files',window_size=4096,layout={'height':0,'shrink':0},
            a11y={'label':'Files on the controller'},visible_when='(len(machine.job_listing.items) ?? 0) > 0',
            bindings={'items':'machine.job_listing.items','height':'(len(machine.job_listing.items) ?? 0) * 24'})
 select_file=button('Select highlighted file',[
  {'kind':'set_state','scope':'session','key':'job_path','value':{'expr':selected}},
  {'kind':'machine_request','intent':{'kind':'job_select','path':{'expr':selected}}}],
  'machine.connection_state == "connected" && ('+selected+' ?? "") != "" && at(machine.job_listing.selectable, '+selected+') == true')
 select_file['a11y']['disabled_reason']='Requires a selectable file and an authorized controller connection.'
 listing=[select_file,files]
 pages['jobs'][1]=req('Refresh machine SD listing','job_list')
 empty_listing=note('No files returned. Refresh the machine SD listing or enter a full path below.')
 empty_listing['visible_when']='machine.job_listing.complete == true && (len(machine.job_listing.entries) ?? 0) == 0'
 missing_listing=note('Listing not loaded or incomplete. Refresh when connected; a request may still be pending or have failed.')
 missing_listing['visible_when']='machine.job_listing.complete != true && (len(machine.job_listing.entries) ?? 0) == 0'
 partial_listing=note('Partial listing: additional files may exist. Enter a full machine-side path if your file is missing.')
 partial_listing['visible_when']='machine.job_listing.complete != true && (len(machine.job_listing.entries) ?? 0) > 0'
 pages['jobs'][2:2]=[empty_listing,missing_listing,partial_listing]+listing
 page('job-review','Review before start',[meter('Selected file','machine.job.path'),meter('Machine state','machine.machine_state'),note('Check workholding / build surface, tool, travel and material. Start acts on the machine-selected file, not merely the text input.'),button('Start selected job',[{'kind':'machine_request','intent':{'kind':'job_start'}}],'machine.connection_state == "connected" && machine.job.state == "selected" && (machine.job.path ?? "") != "" && machine.job.path == session.job_path'),nav('Active job','job'),nav('Choose another file','jobs')],'jobs')
 page('job','Active job',[meter('Job','machine.job.path'),meter('State','machine.job.state'),meter('Progress %','machine.job.percent.value'),meter('Elapsed seconds','machine.job.elapsed_s.value'),meter('Remaining seconds','machine.job.remaining_s.value'),req('Pause','job_pause'),req('Resume','job_resume'),nav('Cancel job…','cancel-confirm'),nav('Tune running job','tune')])
 page('cancel-confirm','Cancel selected job',[note('Cancelling ends this job. It does not establish that every output or axis is safe.'),req('Cancel job now','job_cancel'),button('Keep job / return',[{'kind':'back'}])],'job')
 page('stop','Stop request',[note('Software stop is a machine-service request, not a safety-rated emergency stop. Use the physical emergency stop when required.'),req('Send stop now','stop'),nav('Inspect alarms','alarms')])
 page('alarms','Alarms and sensors',[meter('Machine state','machine.machine_state'),meter('First alarm','machine.alarms.0.message'),meter('Probe','machine.probe'),meter('Door','machine.door'),req('Refresh observations','refresh_status')]+unavailable('Clear halt / reset alarm','No automatic M999 is supplied. Diagnose the cause and use a machine-authorized recovery procedure.'),'diagnostics')
 menu('motion','Manual movement',[('Jog X','jog-x',None),('Jog Y','jog-y',None),('Jog Z','jog-z',None),('Rotary A','jog-a',None),('Home axes','homing',None),('Work coordinates','work-offset',None),('Z offset','z-offset',None),('Probe','probe','probe')])
 for axis in ['x','y','z','a']:
  children=[meter(axis.upper()+' position','machine.axes.'+axis+'.value'),note('Select a step. Each press sends one bounded jog; no continuous-motion latch.'),row([state_button(str(step)+(' axis units' if axis=='a' else ' mm'),'jog_step',step) for step in [0.01,0.1,1,10]]),meter('Step axis units' if axis=='a' else 'Step mm','session.jog_step'),req(axis.upper()+' −','jog',axis=axis,delta={'expr':'0 - (session.jog_step ?? 0.1)'},feed_rate=60 if axis=='z' else 300),req(axis.upper()+' +','jog',axis=axis,delta={'expr':'session.jog_step ?? 0.1'},feed_rate=60 if axis=='z' else 300),nav('Home '+axis.upper(),'homing')]
  page('jog-'+axis,'Jog '+axis.upper(),children,'motion')
 page('console','Manual command console',[note('Only send commands you understand. The host must explicitly authorize console access. This screen provides no automatic command recipes.'),input_field('console_text','Controller command'),button('Send committed command',[{'kind':'machine_request','intent':{'kind':'console_command','text':{'expr':'session.console_text'}}}],'machine.connection_state == "connected" && machine.capabilities.console == true && (session.console_text ?? "") != ""'),note('Commit the input field before sending. Responses and delivery errors are presented by the host diagnostics; sending is not confirmation of machine completion.')],'settings')
 page('z-offset','Z offset',[note('This sends M206 Z home offset: it takes effect after the next homing and is not persisted by this interface. Commit the field and verify sign and units before applying.'),input_field('z_offset','Z offset in mm',0,True,-100,100),button('Apply committed Z offset',[{'kind':'machine_request','intent':{'kind':'set_z_offset','value':{'expr':'session.z_offset'}}}],'machine.connection_state == "connected" && session.z_offset != null')],'motion')
 page('homing','Reference / home',[note('Homing moves axes toward configured endstops. Confirm the travel is clear. The service rejects unavailable axes.'),req('Home X','home',axes=['x']),req('Home Y','home',axes=['y']),req('Home Z','home',axes=['z'])],'motion')
 page('work-offset','Work coordinate system',[meter('Active offset index','machine.work_offset.value'),note('Select an existing work coordinate system. Zeroing is a separate confirmed action.')]+[req('Select G'+str(53+i),'set_work_offset',index=i) for i in range(1,7)]+[nav('Zero work axes…','zero-confirm')],'motion')
 page('zero-confirm','Set current work origin',[note('Sets the chosen axes of G54 to zero at the current location. This changes machining coordinates.'),req('Zero G54 X and Y','set_work_offset',index=1,zero_axes=['x','y']),req('Zero G54 Z','set_work_offset',index=1,zero_axes=['z']),req('Lathe: zero G54 X and Z','set_work_offset',index=1,zero_axes=['x','z'])],'work-offset')
 page('probe','Probe and reference',[meter('Probe input','machine.probe'),meter('Z position','machine.axes.z.value'),req('Refresh probe state','refresh_status')]+unavailable('Run probing cycle','The typed machine interface has no calibrated probing-cycle intent. Configure a reviewed machine-specific routine before adding one.'),'motion')
 menu('tune','Running adjustments',[('Feed override','feed',None),('Laser power scale','speed','laser'),('Extrusion flow','flow','extruder'),('Temperatures','temperature','extruder'),('Fan','fan','fan'),('Live Z adjustment','babystep','printer')],'job')
 for target in ['feed','speed','flow']:
  page(target,('Laser power scale' if target=='speed' else target.title()+' override'),[meter('Reported %','machine.overrides.'+target+'.value')]+[req(str(value)+' %','set_override',target=target,percent=value) for value in [50,75,100,110,125]]+[note('Speed uses Smoothie M221 laser power scaling, not spindle RPM.' if target=='speed' else 'Values are requests. The configured machine profile may reject unsupported or excessive overrides.')],'tune')
 page('babystep','Live Z adjustment',[note('Small relative adjustments only. Verify sign and clearance on the actual machine.'),req('Z −0.01 mm','set_babystep',axis='z',delta=-0.01),req('Z +0.01 mm','set_babystep',axis='z',delta=0.01)],'tune')
 menu('temperature','Temperature controls',[('Hotend','hotend','extruder'),('Heated bed','bed','heated_bed')],'prepare')
 for key,label,feature,outkey,presets,unit in [('hotend','Hotend','extruder','hotend_output',[0,170,190,200,210,220],'celsius'),('bed','Heated bed','heated_bed','bed_output',[0,40,50,60,80,100],'celsius'),('fan','Cooling fan','fan','fan_output',[0,25,50,75,100],'percent'),('spindle','Spindle','spindle','spindle_output',[0,500,1000,3000,6000],'rpm')]:
  outpath='machine.interface_profile.'+outkey
  unitpath='machine.interface_profile.'+key+'_unit' if key!='hotend' else 'machine.interface_profile.hotend_unit'
  if key=='bed':unitpath='machine.interface_profile.bed_unit'
  children=[note('Only an explicitly configured host output mapping enables these controls. Check the material and rated limits.'),meter('Output mapping',outpath)]
  for value in presets:
   wire_unit='pwm' if key=='fan' else unit
   wire_value=round(value*255/100) if key=='fan' else value
   display_unit='%' if key=='fan' else '°C' if key in ['hotend','bed'] else unit
   b=req(('Off' if value==0 else str(value)+' '+display_unit),'set_output',output_id={'expr':outpath},value=wire_value,unit=wire_unit)
   b['enabled_when']='machine.connection_state == "connected" && ('+outpath+' ?? "") != "" && machine.capabilities.set_output == true && '+unitpath+' == '+json.dumps(wire_unit)
   children.append(b)
  if key=='spindle':
   children.append(note('Normalized spindle mappings use fractions of the configured full-scale output, not RPM.'))
   for fraction in [0,0.1,0.25,0.5,0.75,1]:
    b=req(str(round(fraction*100))+' % spindle output','set_output',output_id={'expr':outpath},value=fraction,unit='normalized')
    b['enabled_when']='machine.connection_state == "connected" && ('+outpath+' ?? "") != "" && machine.capabilities.set_output == true && '+unitpath+' == "normalized"'
    children.append(b)
  page(key,label,children,'temperature' if key in ['hotend','bed'] else 'peripherals')
 page('filament','Filament preparation',[nav('Heat hotend first','hotend'),nav('Flow adjustment','flow'),note('Loading, unloading and retract calibration require a mapped extruder axis and a cold-extrusion policy.')]+unavailable('Load / unload filament','No guessed E-axis motion or vendor filament macro is sent.'),'prepare')
 page('leveling','Bed and calibration',[nav('Reference axes','homing'),nav('Probe observation','probe'),nav('Live Z adjustment','babystep')]+unavailable('Mesh bed leveling','A machine-specific verified probe routine is required; the generic intent service does not implement mesh cycles.'),'prepare')
 menu('prepare','Prepare machine',[('Reference axes','homing',None),('Move axes','motion',None),('Temperature','temperature','extruder'),('Filament','filament','extruder'),('Bed / calibration','leveling','printer'),('Work origin','work-offset',None),('Tool selection','tools','spindle')])
 menu('peripherals','Installed peripherals',[('Hotend','hotend','extruder'),('Heated bed','bed','heated_bed'),('Cooling fan','fan','fan'),('Spindle','spindle','spindle'),('Probe','probe','probe'),('Laser controls','laser-setup','laser'),('Pen / media','pen','plotter'),('Turning setup','turning','lathe')])
 page('tools','Tool selection',[meter('Current tool','machine.tool.value'),note('Tool selection may cause machine activity. Check the controller configuration and tool-change procedure.')]+[req('Select tool '+str(i),'set_tool',tool=i) for i in range(4)]+unavailable('Edit tool geometry / wear','The generic interface does not write tool tables.'),'prepare')
 page('diagnostics','Machine diagnostics',[meter('SD present','machine.sd_present'),meter('Network address','machine.network.ip'),meter('Probe','machine.probe'),meter('Power voltage','machine.power.voltage.value'),nav('Alarms','alarms'),nav('Axis observations','axis-info'),nav('Detected peripherals','discovery'),nav('Interface provenance','about')],'settings')
 page('axis-info','Axis observations',[meter(a.upper()+' machine','machine.machine_axes.'+a+'.value') for a in ['x','y','z']]+[meter(a.upper()+' homed','machine.homed.'+a) for a in ['x','y','z']]+[req('Refresh axes','refresh_status')],'diagnostics')
 menu('settings','Settings and information',[('Connection','connection',None),('Detect machine','discovery',None),('Interface preferences','preferences',None),('Machine configuration','machine-settings',None),('Manual console','console',None),('Diagnostics','diagnostics',None),('About this structure','about',None)])
 page('preferences','Interface preferences',[note('These preferences are session-local. Select interface family, theme and input scheme in the host controls.'),note('Jog default applies to all movement pages in this interface.'),row([state_button(str(s)+' mm','jog_step',s) for s in [0.01,0.1,1,10]]),meter('Selected jog step','session.jog_step'),button('Play short feedback tone',[{'kind':'play_sound','tone':{'frequency_hz':600,'duration_ms':70}}])],'settings')
 page('machine-settings','Machine configuration',[nav('Read installed configuration','discovery'),nav('Tool selection','tools'),nav('Work coordinates','work-offset')]+unavailable('Write steps/mm, acceleration, PID, network or EEPROM','Configuration writes are not exposed by the typed machine service. Edit the machine configuration using its reviewed maintenance procedure; then read it again.'),'settings')
 page('about','About '+title,[note('Authored Smoothie Control interface inspired by documented navigation; not vendor firmware or a pixel reproduction.'),note('Research includes partial graphs and inferred transitions. This implementation defines its own explicit returns.'),note('Structure: '+structure+'. Source records: '+', '.join(SOURCES[family])+'.'),note('Source-only authoring sprint: not compiled, tested, rendered or qualified on hardware.')],'settings')
 # Dedicated manufacturing task flows retain their own language and sequence.
 menu('stock','Stock and workholding',[('Reference machine','homing',None),('Choose tool','tools',None),('Set work origin','work-offset',None),('Inspect probe','probe',None),('Choose program','jobs',None)])
 page('pen','Pen and media',[note('Load and secure sheet / roll; check pen clearance before motion.'),nav('Jog pen carriage','motion'),nav('Set drawing origin','work-offset'),nav('Select pen tool','tools')]+unavailable('Pen up / down','Servo or switch mapping is installation-specific. No unverified pin, angle or M-code is guessed.'),'media')
 menu('media','Media setup',[('Load sheet / roll','media-load',None),('Pen setup','pen',None),('Drawing origin','work-offset',None),('Drawing speed','feed',None),('Choose plot','jobs',None)])
 page('media-load','Load and align media',[note('1. Load sheet or roll. 2. Align and clamp. 3. Raise pen with the machine-approved control. 4. Set drawing origin.'),nav('Move carriage','motion'),nav('Set origin','work-offset')]+unavailable('Automatic crop-mark alignment','No vision or registration-cycle capability is configured.'),'media')
 menu('laser-setup','Laser setup',[('Material and enclosure','laser-material',None),('Focus / Z','laser-focus',None),('Set origin','work-offset',None),('Feed override','feed',None),('Select file','jobs',None)])
 page('laser-material','Material / enclosure',[meter('Door observation','machine.door'),note('Check material suitability, extraction, cooling and enclosure interlocks. An unknown door observation is not a closed-door indication.')]+unavailable('Test fire / laser power','Manual firing requires a dedicated reviewed laser authority and output policy; this package deliberately has no firing command.'),'laser-setup')
 page('laser-focus','Focus setup',[nav('Jog focus Z','jog-z'),nav('Set Z work origin','zero-confirm')]+unavailable('Automatic focus / frame bounds','The machine interface does not expose a verified autofocus or non-firing boundary routine.'),'laser-setup')
 menu('turning','Turning setup',[('X / radial movement','jog-x',None),('Z / longitudinal movement','jog-z',None),('Workpiece origin','work-offset',None),('Tool selection','tools',None),('Spindle','spindle',None),('Turning cycles','cycles',None)])
 page('cycles','Turning cycles',[note('Toolpath generation remains in your CAM / machine program. Jog X is the configured axis unit; no radius/diameter conversion is assumed.')]+unavailable('Facing / roughing / threading / tapping','No conversational cycle generator or spindle synchronization contract exists in the generic machine service.')+[nav('Select turning program','jobs')],'turning')
 # Family-specific root menus and legacy hierarchy, with all extensions reachable.
 if family=='marlin':
  menu('main','Main',[('Info screen','home',None),('Motion','motion',None),('Temperature','temperature',None),('Tune','tune',None),('Configuration','configuration',None),('Print from media','jobs',None),('Change filament','filament',None),('About printer','about',None)])
  menu('configuration','Configuration',[('Advanced settings','advanced',None),('Machine detection','discovery',None),('UI preferences','preferences',None),('Extended controls','extensions',None)],'main')
  menu('advanced','Advanced settings',[('Machine parameters','machine-settings',None),('Work coordinates','work-offset',None),('Diagnostics','diagnostics',None)],'configuration')
  page('home','Info screen',status[:4]+[nav('Click / Main menu','main'),nav('Tune','tune'),nav('Stop','stop')]); parents['motion']='main';parents['temperature']='main'
 elif family=='smoothie-glcd':
  menu('main','Main menu',[('Watch','home',None),('Play','jobs',None),('Jog','jog-increment',None),('Prepare','prepare',None),('Extruder','filament',None),('Custom','custom',None),('Configure','settings',None),('Probe','probe',None),('Extended controls','extensions',None)])
  page('home','Watch',status[:4]+[nav('Main menu','main'),nav('Abort…','cancel-confirm')])
  page('jog-increment','Jog increment',[button(str(s)+' mm',[{'kind':'set_state','scope':'session','key':'jog_step','value':s},{'kind':'navigate','target':'motion.yaml','mode':'push'}]) for s in [10,1,0.1,0.01]],'main'); parents['motion']='jog-increment'
  page('custom','Custom menu',unavailable('Machine custom macros','Original GLCD custom commands depend on local configuration. Add reviewed typed actions instead of importing arbitrary command strings.'),'main')
 elif family=='prusa':
  menu('control','Control',[('Move axis','motion',None),('Temperature','temperature',None),('Calibration and tests','leveling',None),('Fan','fan',None)],'home')
  menu('info','Info',[('Sensor info','diagnostics',None),('Machine profile','discovery',None),('Version / provenance','about',None)],'home')
  menu('home','Home',[('Print','jobs',None),('Preheat','temperature',None),('Filament','filament',None),('Control','control',None),('Settings','settings',None),('Info','info',None),('Tune','tune',None),('Extended controls','extensions',None)])
 elif family=='printer':menu('home','Printer dashboard',[('Print','jobs',None),('Prepare','prepare',None),('Temperatures','temperature',None),('Filament','filament',None),('Current print','job',None),('Tune','tune',None),('Settings','settings',None),('Extended controls','extensions',None)])
 elif family=='cnc':menu('home','CNC operating modes',[('POSITION','status',None),('SETUP','stock',None),('JOG','motion',None),('AUTO / programs','jobs',None),('TOOLS / offsets','tools',None),('SPINDLE','spindle',None),('DIAGNOSTICS','diagnostics',None),('EXTENSIONS','extensions',None)])
 elif family=='lathe':menu('home','Lathe operating modes',[('POSITION X / Z','status',None),('MANUAL / SETUP','turning',None),('PROGRAM','jobs',None),('TOOL / OFFSETS','tools',None),('SPINDLE','spindle',None),('CYCLES','cycles',None),('DIAGNOSTICS','diagnostics',None),('EXTENSIONS','extensions',None)])
 elif family=='plotter':menu('home','Plot workflow',[('1 · Load media','media',None),('2 · Pen and origin','pen',None),('3 · Select drawing','jobs',None),('4 · Plot / pause','job',None),('Speed','feed',None),('Settings','settings',None),('Extended controls','extensions',None)])
 elif family=='laser':menu('home','Laser workflow',[('1 · Material / enclosure','laser-material',None),('2 · Focus / origin','laser-setup',None),('3 · Select artwork','jobs',None),('4 · Run / pause','job',None),('Speed','feed',None),('Diagnostics','diagnostics',None),('Extended controls','extensions',None)])
 else:
  menu('home','Universal workspace' if structure=='workspace' else 'Machine dashboard',[('Status','status',None),('Jobs','jobs',None),('Prepare printer','prepare','printer'),('CNC setup','stock','cnc'),('Laser setup','laser-setup','laser'),('Plotter media','media','plotter'),('Turning setup','turning','lathe'),('Move','motion',None),('Peripherals','peripherals',None),('Detect machine','discovery',None),('Settings','settings',None)])
  pages['home'].insert(0,meter('Machine','machine.machine_state'));pages['home'].insert(1,nav('Active job','job'))
 menu('extensions','Extended Smoothie controls',[('Status','status',None),('Jobs','jobs',None),('All preparation','prepare',None),('Motion / offsets','motion',None),('Installed peripherals','peripherals',None),('Tune','tune',None),('Settings','settings',None),('Stop','stop',None)])
 helpers={name:globals()[name] for name in ['node','text','nav','button','req','note','meter','row','input_field','state_button']}
 enhance_family(family,title,pages,titles,parents,helpers)
 availability=lambda key: family_page_availability(family,key)
 parameters, legacy_routes=add_parametric_pages(pages,titles,availability)
 observation_key='observe-axis'
 titles[observation_key], observation_title, pages[observation_key]=axis_observation_template(helpers,pages['observe-x'][0])
 parameters[observation_key]=(
  {'axis':{'values':list(AXES),'default':'x'}},
  observation_title,
  ' || '.join('(parameters.axis == "'+axis+'" && ('+availability('observe-'+axis)+'))' for axis in AXES),
 )
 pages['settings'].insert(0,nav('Choose interface','shared/device-v1/responsive/interfaces'))
 pages['settings'].insert(1,nav('Special presses','shared/gestures-v1/settings'))
 pages['settings'].insert(0,nav('Wi-Fi setup','shared/device-v1/responsive/wifi'))
 ethernet=nav('Ethernet','shared/device-v1/responsive/ethernet')
 ethernet['id']='ethernet-settings'
 ethernet['visible_when']='capabilities.target_pi ?? false'
 pages['settings'].insert(1,ethernet)
 login=nav('Raspberry Pi Login','shared/device-v1/responsive/raspberry-login')
 login.update(id='raspberry-login-settings',visible_when='capabilities.target_pi ?? false')
 pages['settings'].insert(2,login)
 pages['settings'].insert(0,nav('Machine health','health-center'))
 output=ROOT/family;output.mkdir(parents=True,exist_ok=True)
 # The folder is the inventory (plan U9): package.yaml lists no files and carries no hashes.
 def write_file(name,data,media='application/yaml'):
  raw=data.encode() if isinstance(data,str) else data
  (output/name).parent.mkdir(parents=True,exist_ok=True);(output/name).write_bytes(raw)
 write_file('interface.yaml',yaml({'schema_version':'0.1','id':family,'title':title,'description':structure.replace('-', ' ').capitalize()+' navigation for '+title+'.'})+'\n','application/vnd.smoothie-control.interface+yaml')
 # No remote/vendor assets: bundle the existing licensed Tabler icon set.
 for asset in sorted((PROJECT/'demos/3d-printer/icons').glob('*.png')):
  write_file('icons/'+asset.name,asset.read_bytes(),'image/png')
 write_file('icons/LICENSE.txt',(PROJECT/'demos/3d-printer/icons/LICENSE.txt').read_bytes(),'text/plain')
 write_file('theme.yaml',(PROJECT/'themes'/f'{theme_name}.yaml').read_bytes())
 def make_root(key,compact=False,wide=False,micro=False,version_children=None,version_title=None,semantic_fallback=False):
  source_children=adaptive_compact_home(family,helpers,detailed=semantic_fallback) if adaptive and key=='home' and compact and version_children is None else pages[key] if version_children is None else version_children
  children=json.loads(json.dumps(source_children)); serial=0
  if micro and key=='home' and family in ['printer','cnc','laser','plotter','lathe']:
   state=text('Unknown','concat(text(machine.machine_state ?? "Unknown"), " · ", text(machine.connection_state ?? "disconnected"))')
   state.update(max_lines=1,overflow='ellipsis')
   children=[state]+children[1:]
  # Explicitly frame the large layout as simultaneous status + task workspace.
  if wide:
   task=node('container',children=children,layout={'direction':'column','gap':8,'grow':1,'basis':0,'overflow':'scroll'})
   sidebar=node('container',children=json.loads(json.dumps(status[:4]))+[nav('Job','job'),nav('Coordinates','axis-info'),nav('Motion','motion'),nav('Settings','settings')],layout={'direction':'column','width':260,'shrink':0,'gap':6,'overflow':'scroll'},style={'background':'surface','radius':8})
   content=node('container',children=[sidebar,task],layout={'direction':'row','gap':14,'grow':1,'basis':0,'overflow':'clip'})
  else:
   content=node('container',children=children,layout={'direction':'column','gap':4 if compact or key=='home' else 12,'grow':1,'basis':0,'overflow':'scroll'},style={'background':'transparent'})
  back=button('Back',[{'kind':'back'}] if key!='home' else [],None if key!='home' else 'false')
  stop=nav('Stop','stop') if key!='stop' else req('Stop now','stop')
  setup=nav('Setup','settings');setup['a11y']['label']='Interface settings and machine health'
  footer=row([setup,stop] if key=='home' else [back,stop]);footer.setdefault('style',{})['background']='transparent';footer['layout'].update(height=28 if compact else 32 if key=='home' else 40,wrap=False)
  for b in footer['children']:
   b['layout'].update(grow=1,basis=0,height=28 if compact else 32 if key=='home' else 40)
   if key=='home':b['style']['text_role']='caption'
  heading_title=(version_title or titles[key])
  if key=='home':heading_title={'universal':'Universal','universal-small':'Universal','universal-large':'Workspace','printer':'Printer','cnc':'CNC','laser':'Laser','plotter':'Plotter','lathe':'Lathe','marlin':'Info screen','smoothie-glcd':'Watch','prusa':'Prusa'}[family] if version_title is None else version_title
  heading=text(heading_title);heading.update(max_lines=1,overflow='ellipsis');heading['layout']['height']=20 if compact else 34;heading['style']['text_role']='tiny_title' if compact else 'section'
  heading['layout'].update(grow=1,basis=0)
  if key=='home' and (semantic_fallback or (adaptive and micro)):
   flags=['printer','cnc','laser','plotter','lathe']
   pair=' || '.join('(machine.interface_profile.'+a+' == true && machine.interface_profile.'+b+' == true)' for i,a in enumerate(flags) for b in flags[i+1:])
   title_expr='('+pair+') ? "Hybrid" : '+''.join('machine.interface_profile.'+f+' == true ? "'+name+'" : ' for f,name in zip(flags,['Printer','CNC','Laser','Plotter','Lathe']))+'"Universal"'
   heading['bindings']={'text':title_expr}
  if key in parameters and version_title is None:
   heading['bindings']={'text':parameters[key][1]}
  section_icon='home' if key=='home' else 'folder'
  if key.startswith(('job','run-','live-job')):section_icon='player-play'
  elif key.startswith(('temperature','hotend','bed','thermal','setpoint-hotend','setpoint-bed')):section_icon='temperature-celsius'
  elif key.startswith(('laser','enclosure','artwork')):section_icon='flame'
  elif key.startswith(('media','pen','drawing','plot-')):section_icon='vector-bezier'
  elif key.startswith(('jog','motion','move-','observe-','axis','homing')):section_icon='arrows-move'
  elif key.startswith(('tool','work','zero','stock','spindle','turn','chuck','insert','coordinate')):section_icon='tools'
  elif key in ['settings','preferences','machine-settings','diagnostics','health-center','observation-center']:section_icon='settings'
  elif key in ['connection','discovery','connection-review','network-review']:section_icon='plug-connected'
  header_children=[]
  if not micro:
   icon=node('icon',asset='icons/'+section_icon+'.png',layout={'width':20 if compact else 24,'height':20 if compact else 24,'shrink':0},style={'foreground':'accent','background':'transparent'})
   if key in parameters:
    # Icon renderers paint the asset. The engine uses bound text as its accessible label.
    icon['bindings']={'text':parameters[key][1]}
   else:
    icon['a11y']={'label':titles[key]}
   header_children.append(icon)
  header=node('container',children=header_children+[heading],layout={'direction':'row','align':'center','gap':6,'height':20 if compact else 34,'shrink':0},style={'background':'transparent'})
  root=node('container',children=[header,content,footer],layout={'direction':'column','width':{'percent':100},'height':{'percent':100},'gap':3 if compact else 8,'padding':3 if compact else 10},style={'background':'background'})
  if not compact:decorate_root(family,key,root)
  def assign(n):
   nonlocal serial
   if n.get('id') not in ('ethernet-settings','raspberry-login-settings'):
    serial+=1;n.setdefault('id','n'+str(serial))
   if key=='home' and n.get('kind')=='button':
    if micro:n.pop('asset',None)
    target=next((a.get('target','') for actions in n.get('events',{}).values() for a in actions if a.get('kind')=='navigate'),'')
    if target not in ['stop.yaml','cancel-confirm.yaml']:
     if n.get('style',{}).get('background')!='accent':n.setdefault('style',{}).update(background='raised',foreground='foreground')
     if not micro and n.get('text') not in ['Setup','Stop']:
      icon={'jobs.yaml':'folder','job.yaml':'player-play','motion.yaml':'arrows-move','main.yaml':'grid-dots','tune.yaml':'adjustments-horizontal','settings.yaml':'settings','temperature.yaml':'temperature-celsius','filament.yaml':'printer'}.get(target,'tools')
      n.setdefault('asset','icons/'+icon+'.png')
   visibility_conditions=[]
   for actions in n.get('events',{}).values():
    for action in actions:
     target=action.get('target')
     if action.get('kind')=='navigate' and isinstance(target,str) and target.endswith('.yaml'):
      condition=family_page_availability(family,target[:-5])
      if condition:
       existing=n.get('visible_when')
       # Old thermal shortcuts assumed an extruder; a bed-only machine also
       # needs the shared temperature workspace.
       if target[:-5] in ['temperature','thermal-review'] and existing=='machine.interface_profile.extruder == true':existing=None
       n['visible_when']=condition if not existing or existing==condition else '('+existing+') && ('+condition+')'
      if target[:-5] in legacy_routes:
       destination, arguments=legacy_routes[target[:-5]]
       action['target']=destination+'.yaml'
       action['arguments']=arguments
     if action.get('kind')=='machine_request':
      intent=action.get('intent',{})
      axes=intent.get('axes',[]) if intent.get('kind')=='home' else intent.get('zero_axes',[]) if intent.get('kind')=='set_work_offset' else [intent.get('axis')] if intent.get('kind')=='jog' else []
      for axis in axes:
       if axis in ['x','y','z','a']:
        condition=family_page_availability(family,'jog-'+axis)
        if condition not in visibility_conditions:visibility_conditions.append(condition)
   if visibility_conditions:
    if n.get('visible_when'):visibility_conditions.insert(0,n['visible_when'])
    n['visible_when']=' && '.join('('+condition+')' for condition in visibility_conditions)
   if compact:
    if n['kind'] in ['button','number_input','text_input']:n['layout']['height']=28;n.setdefault('style',{})['text_role']='tiny_button'
    if n['kind']=='text':n['layout']['height']='auto';n.setdefault('style',{})['text_role']='caption'
   for child in n.get('children',[]):assign(child)
   children=n.get('children',[])
   if n['kind']=='container' and len(children)==2 and children[0]['kind']=='button' and children[1]['kind']=='text':
    link_button=children[0]
    if link_button.get('visible_when') and any(action.get('kind')=='navigate' for actions in link_button.get('events',{}).values() for action in actions):
     # Descriptive links are cards, not isolated buttons. Retire the caption
     # and card surface together so hidden operations leave no empty shells.
     n['visible_when']=link_button['visible_when'] if not n.get('visible_when') else '('+n['visible_when']+') && ('+link_button['visible_when']+')'
  assign(root)
  if key=='connection' and family in {'cnc','printer','laser'} and version_children is None:
   identity_status='live.controller_identity.status'
   identity=text('Controller firmware not verified',
    f'{identity_status} == "verified" ? concat("Smoothieware ", live.controller_identity.generation, " · ", live.controller_identity.firmware_version) : '
    f'{identity_status} == "verifying" ? "Verifying controller firmware…" : '
    f'{identity_status} == "rejected" ? "Controller firmware verification failed" : '
    f'{identity_status} == "unavailable" ? "Controller firmware verification unavailable" : "Controller firmware not verified"')
   identity.update(id='controller-firmware-identity',visible_when='capabilities.target_pi ?? false')
   assign(identity)
   connection_controls=(task if wide else content)['children']
   connection_controls[1]['bindings']={'text':'(capabilities.target_pi ?? false) ? ((live.controller_profile.endpoint ?? "") != "" ? concat("Configured: ", live.controller_profile.transport, " ", live.controller_profile.endpoint, " · Smoothieware ", live.controller_profile.generation) : "The Pi reads its controller profile at startup from /data/state/machine.yaml.") : "Connection selection and Connect / Disconnect belong to the host connection controls."'}
   connection_controls[-1]['visible_when']='!(capabilities.target_pi ?? false)'
   connection_controls.insert(1,identity)
   profile_setup=nav('Controller setup','shared/device-v1/responsive/controller-profile')
   profile_setup.update(id='controller-profile-link',visible_when='capabilities.target_pi ?? false')
   assign(profile_setup)
   connection_controls.insert(3,profile_setup)
  if key=='jobs' and family in {'cnc','printer','laser'} and version_children is None:
   local_programs=nav('Programs on this Pi','shared/device-v1/responsive/local-programs')
   local_programs.update(id='local-programs-link',visible_when='capabilities.target_pi ?? false')
   assign(local_programs)
   (task if wide else content)['children'].insert(0,local_programs)
  heading['layout']['height']=20 if compact else 34
  heading['style']['text_role']='tiny_title' if compact else 'section'
  if micro:
   def shrink(n):
    if n['kind'] in ['button','number_input','text_input']:n['layout']['height']=18;n.setdefault('style',{})['text_role']='micro'
    if n['kind']=='text':n['layout']['height']='auto';n.setdefault('style',{})['text_role']='micro'
    for child in n.get('children',[]):shrink(child)
   shrink(root);heading['style']['text_role']='micro';heading['layout']['height']=12;header['layout']['height']=12;footer['layout']['height']=18;root['layout'].update(gap=1,padding=4 if key=='home' else 1)
   # Inset only the title row at tiny rounded corners; keep task body height.
   if key!='home':header['layout']['padding']={'top':0,'right':3,'bottom':0,'left':3}
   if key=='home' and family=='prusa':content['children'][1]['layout']['gap']=2
  return root
 for key in pages:
  if key in legacy_routes:
   destination,arguments=legacy_routes[key]
   screen=route_alias(family+'-'+key,titles[key],destination,arguments)
   write_file(key+'.yaml','# Generated by ../generate.py; edit the authoring source to preserve changes.\n'+yaml(screen)+'\n')
   continue
  screen={'schema_version':'0.1','id':family+'-'+key,'title':titles[key],'session_defaults':{'jog_step':0.1,'job_path':''},'root':make_root(key,structure=='compact',structure=='workspace'),'variants':[{'max_width':319,'priority':10,'root':make_root(key,True,False)},{'max_height':159,'priority':20,'root':make_root(key,True,False,True)}]}
  if structure=='workspace':
   fallback={'max_width':699,'min_width':320,'priority':5,'root':make_root(key,adaptive and key=='home',False,semantic_fallback=adaptive and key=='home')}
   if adaptive and key=='home':fallback['min_height']=160
   screen['variants'].append(fallback)
  # A direct graph jump must explain a missing peripheral rather than exposing
  # an inappropriate control page. Normal navigation also hides these links.
  condition=family_page_availability(family,key)
  if key in parameters:
   screen['parameters'], _, condition=parameters[key]
  if condition:
   available_root=screen['root']
   unavailable_children=[note('Not installed for this machine.'),note('The profile updates automatically after connection.'),nav('Available tools','extensions')]
   screen['root']=make_root(key,structure=='compact',False,version_children=unavailable_children,version_title='Unavailable')
   for variant in screen['variants']:variant['when']=condition
   screen['variants'].append({'when':condition,'priority':1,'root':available_root})
   screen['variants'].extend([{'max_width':319,'priority':2,'root':make_root(key,True,False,version_children=unavailable_children,version_title='Unavailable')},{'max_height':159,'priority':3,'root':make_root(key,True,False,True,version_children=unavailable_children,version_title='Unavailable')}])
  if adaptive and key=='home':
   for order,(condition,version_children,version_title) in enumerate(home_versions(family,helpers)):
    priority=100+order*10
    # One responsive semantic tree avoids multiplying immutable nodes and
    # document bytes by every machine/viewport combination on embedded hosts.
    screen['variants'].append({'when':condition,'min_width':700 if structure=='workspace' else 320,'min_height':160,'priority':priority,'root':make_root(key,structure=='compact',structure=='workspace',version_children=version_children,version_title=version_title)})
  write_file(key+'.yaml','# Generated by ../generate.py; edit the authoring source to preserve changes.\n'+yaml(screen)+'\n')
 manifest={'schema_version':'0.1','package_id':'smoothie-control.interface.'+family,'package_version':'0.1.0','entry_screen':'home.yaml','theme':'theme.yaml','required_capabilities':[],'plugins':[]}
 (output/'package.yaml').write_text(yaml(manifest)+'\n')
 return {'id':family,'label':title,'path':family+'/package.yaml','entry_screen':'home.yaml','structure':structure,'theme':theme_name,'screen_count':len(pages),'sources':SOURCES[family],'status':'authored-unverified'}

catalogue=[author_family(*family) for family in FAMILIES]
(ROOT/'catalogue.json').write_text(json.dumps({'schema_version':'0.1','default_preserved':'demos/3d-printer','interfaces':catalogue},ensure_ascii=False,indent=2)+'\n')
# Read every local corpus record, including every graph node/edge and its evidence,
# to produce a durable authoring index. This does not validate the corpus or packages.
corpus=[]
for path in sorted((PROJECT/'docs/research/panel-research/data').glob('*.json')):
 raw=path.read_bytes(); document=json.loads(raw)
 records=document if isinstance(document,list) else [document]
 for record in records:
  if not isinstance(record,dict) or 'screens' not in record:continue
  corpus.append({'id':record.get('id'),'record':str(path.relative_to(PROJECT)),'sha256':hashlib.sha256(raw).hexdigest(),'screens':[{'id':s.get('id'),'title':s.get('title'),'evidence':s.get('evidence',[])} for s in record.get('screens',[])],'transitions':[{'from':e.get('from'),'to':e.get('to'),'action':e.get('action'),'conditions':e.get('conditions'),'evidence':e.get('evidence',[])} for e in record.get('transitions',[])],'sources':record.get('sources',[])})
# Retain references rather than another giant copied research dataset.
(ROOT/'research-index.json').write_text(json.dumps({'basis':'docs/research/panel-research/comparative-synthesis.md','records':[{'id':r['id'],'record':r['record'],'sha256':r['sha256'],'screens':len(r['screens']),'transitions':len(r['transitions'])} for r in corpus]},indent=2)+'\n')
print(json.dumps({'type':'artifact','path':str(ROOT/'catalogue.json'),'families':len(catalogue),'screens':sum(i['screen_count'] for i in catalogue),'research_records_read':len(corpus),'qualification':'source generation only; no tests or compilation'}))
