#!/usr/bin/env python3
# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
raise SystemExit("Screen generation retired. Edit the YAML files directly. See CLAUDE.md.")
from pathlib import Path
from copy import deepcopy
from controller_files import controller_files
import argparse
import re
import os
import subprocess
import json, hashlib, shutil, importlib.util
from design_system import enhance_family, decorate_root, home_versions, adaptive_compact_home, axis_observation_template, override_ready, output_delivery_status, compact_output_delivery_status, compact_heater_presets, override_delivery_status, request_delivery_status, playback_delivery_status
from design_system import alarm_report, stale_age, PREPARATIONS, preparation_identity, compact_tool_selection_status, job_quantity, reported_filename
from header_icons import restore_header_icons
from icon_map import navigation_icon
from long_bar import compact_screen_json, long_bar_variants
from layout_refinements import refine_layout, align_workspace_rail
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from yaml_scalars import scalar_lines
from parametric_nodes import route_alias
from page_pruning import FamilyFiles, prune_absent_links, prune_hidden_controls
import frame_pass
from collections import Counter
FRAMES_ENABLED=os.environ.get('SMOOTHIE_FRAMES','0')=='1'
from operator_text import interface_text
from final_text import finish_text, emphasize_active_job
from final_structure import finish_structure
from parametric_pages import AXES, JOG_AXES, add_parametric_pages
from position_help import position_freshness_callout
from section_menu import marked_choice, section_divider, section_menu_links
from shared_tasks import SharedTaskPilot
from short_display import apply_short_display
from button_sizes import apply_button_sizes
from presentation import USED_ICONS, polish_screen

ROOT = Path(__file__).resolve().parent
PROJECT = ROOT.parent.parent
sys.path.insert(0, str(PROJECT / 'tools/screen-notes'))
from graph import BLOCK as SCREEN_NOTES


def write_generated(path, data):
    """Leave identical files in place, including the notes annotate.py refreshes after generation."""
    raw = data.encode() if isinstance(data, str) else data
    try:
        current = path.read_bytes()
    except FileNotFoundError:
        current = None
    if current == raw:
        return
    if (current and path.suffix == '.yaml' and current.endswith(raw)
            and path.name not in {'package.yaml', 'theme.yaml', 'interface.yaml', 'frame.yaml'}):
        prefix = current[:len(current) - len(raw)]
        try:
            notes = prefix.decode()
        except UnicodeDecodeError:
            notes = ''
        if SCREEN_NOTES.fullmatch(notes):
            return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(raw)


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output-root', type=Path, default=PROJECT,
                    help='write the generated examples tree under this root')
parser.add_argument('--shared-task-pilot', action='store_true',
                    help='generate CNC and Laser shared task candidates in an isolated output root')
parser.add_argument('--without-shared-machine-tasks', action='store_true',
                    help='regenerate the pre-migration comparison in an isolated output root')
parser.add_argument('--shared-information-wave', action='store_true',
                    help='include the identical leaf information screens in the isolated candidate')
parser.add_argument('--shared-preferences-wave', action='store_true',
                    help='include the other exact Preferences matches in the isolated candidate')
parser.add_argument('--shared-utilities-wave', action='store_true',
                    help='include exact matches for machine utilities in the isolated candidate')
parser.add_argument('--shared-process-wave', action='store_true',
                    help='include exact matches for file browsing and printer playback in the isolated candidate')
parser.add_argument('--shared-workflow-wave', action='store_true',
                    help='include exact matches for machine workflow screens in the isolated candidate')
parser.add_argument('--shared-parameter-wave', action='store_true',
                    help='include exact matches for parameterized screens in the isolated candidate')
arguments = parser.parse_args()
OUTPUT_PROJECT = arguments.output_root.resolve()
if (arguments.shared_information_wave or arguments.shared_preferences_wave or arguments.shared_utilities_wave
    or arguments.shared_process_wave or arguments.shared_workflow_wave or arguments.shared_parameter_wave) and not arguments.shared_task_pilot:
 parser.error('Shared task expansion requires --shared-task-pilot')
if (arguments.shared_task_pilot or arguments.without_shared_machine_tasks) and OUTPUT_PROJECT.is_relative_to(PROJECT):
 parser.error('Comparison generation requires an output root outside the checkout')
if arguments.shared_task_pilot and arguments.without_shared_machine_tasks:
 parser.error('Select either the shared task pilot or its pre-migration comparison')
SHARED_TASK_PILOT = SharedTaskPilot(information=not arguments.shared_task_pilot or arguments.shared_information_wave,
                                    preferences=not arguments.shared_task_pilot or arguments.shared_preferences_wave,
                                    utilities=not arguments.shared_task_pilot or arguments.shared_utilities_wave,
                                    processes=not arguments.shared_task_pilot or arguments.shared_process_wave,
                                    workflows=not arguments.shared_task_pilot or arguments.shared_workflow_wave,
                                    parameterized=not arguments.shared_task_pilot or arguments.shared_parameter_wave) if not arguments.without_shared_machine_tasks else None
OUTPUT_ROOT = OUTPUT_PROJECT / 'examples/interface-sets'
# Leave room below the 262144 byte source limit for the review notes added after generation.
SOURCE_BUDGET = 262144 - 2048
shared_layouts = {}  # destination -> (screen key, long-bar variant count), for serialising the shared body


# Smoothieware has nine work coordinate systems: G54 to G59, then G59.1 to G59.3.
WCS_NAME='(machine.work_offset.value <= 6 ? concat("G", text(53 + machine.work_offset.value)) : concat("G59.", text(machine.work_offset.value - 6)))'

# The device list each setpoint screen chooses from.
DEVICE_LIST={'hotend':'hotend','bed':'heater','spindle':'spindle'}

def device_links(kind,target):
  """One button per heater: its name, opening the temperature screen for that output."""
  link=button(kind.title(),[{'kind':'navigate','target':target,'mode':'push','arguments':{'device':'$index'}}])
  link.update(id=f'{kind}_open',bindings={'text':'$item.label'})
  link['repeat']={'items':f'machine.devices.{kind}','max':16}
  return node('container',id=f'{kind}_links',children=[link],layout={'direction':'column','gap':6,'shrink':0})

def device_rows(kind,on,unit,detail=None):
  """One row per mapped device of a kind: its name (a button when it has its own screen) and an on/off switch."""
  running='($item.value ?? 0) > 0'
  # Never derive a toggle command from a stale reading. Off has an explicit target.
  known='($item.validity == "known" && ($item.value ?? -1) >= 0)'
  stale=node('tag',id=f'{kind}_stale',text='Stale',visible_when='$item.validity == "stale"',
             layout={'width':56,'shrink':0})
  ready=f'$item.controllable == true && $item.unit == "{unit}" && machine.capabilities.set_output == true && machine.connection_state == "connected"'
  if detail:
   name=button(kind.title(),[{'kind':'navigate','target':detail['target'],'mode':'push','arguments':{detail['argument']:'$index'}}])
  else:
   name=text(kind.title())
  name.update(id=f'{kind}_name',bindings={'text':'$item.label'},layout={'height':48,'shrink':1,'grow':1,'basis':88,'min_width':0})
  toggle=node('switch',id=f'{kind}_switch',label=' ',size='small',layout={'width':56,'shrink':0},
     visible_when='$item.validity != "stale"',
     bindings={'value':f'{known} && {running}','disabled':f'!((({ready}) ?? false) && {known})'},
     events={'change':[{'kind':'machine_request','intent':{'kind':'set_output','output_id':{'expr':'$item.id'},
        'value':{'expr':f'(({running}) ?? false) ? 0 : {on}'},'unit':unit}}]},
     a11y={'label':kind.title()+' on or off'})
  off=button('Off',[{'kind':'machine_request','intent':{'kind':'set_output','output_id':{'expr':'$item.id'},'value':0,'unit':unit}}])
  off.update(id=f'{kind}_off',visible_when=f'!{known}',enabled_when=f'({ready}) ?? false',layout={'width':56,'height':48,'shrink':0})
  row=node('container',id=f'{kind}_row',children=[name,stale,off,toggle],layout={'direction':'row','wrap':True,'gap':8,'align':'center','shrink':0})
  row['repeat']={'items':f'machine.devices.{kind}','max':16}
  return node('container',id=f'{kind}_rows',children=[row],layout={'direction':'column','gap':6,'shrink':0})

def _drop_dead_buttons(children):
 """Remove buttons that can never act (disabled for good, no action) and containers they leave empty."""
 kept = []
 for child in children:
  if not isinstance(child, dict): kept.append(child); continue
  if (child.get('kind') == 'button' and child.get('enabled_when') == 'false'
      and not (child.get('events') or {}).get('activate')):
   continue
  if isinstance(child.get('children'), list):
   before = len(child['children'])
   child['children'] = _drop_dead_buttons(child['children'])
   if before and not child['children'] and child.get('kind') == 'container' and not child.get('text'):
    continue
  kept.append(child)
 return kept

def strip_engine_defaults(value):
 """Drop values the engine already assumes (contracts/spec: label falls back to the text, containers default to a
 column with stretch alignment and no wrap, an absent enabled_when/visible_when means true) and generic filler text."""
 if isinstance(value, list):
  for item in value: strip_engine_defaults(item)
  return value
 if not isinstance(value, dict): return value
 kind = value.get('kind')
 layout = value.get('layout')
 if kind == 'container' and isinstance(layout, dict):
  if layout.get('direction') == 'column': del layout['direction']
  if layout.get('align') == 'stretch': del layout['align']
  if layout.get('wrap') is False: del layout['wrap']
  if not layout: del value['layout']
 for gate in ('enabled_when', 'visible_when'):
  expression = value.get(gate)
  if isinstance(expression, str):
   while expression.startswith('true && '): expression = expression[len('true && '):]
   if expression == 'true': del value[gate]
   else: value[gate] = expression
 a11y = value.get('a11y')
 if isinstance(a11y, dict):
  if kind in ('button', 'text') and isinstance(value.get('text'), str) and a11y.get('label') == value['text'] and 'text' not in (value.get('bindings') or {}):
   del a11y['label']
  if not a11y: del value['a11y']
 for key, child in list(value.items()):
  if key == 'children' and isinstance(child, list):
   value[key] = _drop_dead_buttons(child)
  strip_engine_defaults(child) if isinstance(child, (dict, list)) else None
 return value

# Size ranges of the two size-named universal sets (decided 2026-12-09). Small: every round display and any rectangle
# narrower than 600 or shorter than 400 pixels. Large: rectangles at least 600 wide and 400 tall. Other sets keep every class.
LARGE_MIN_WIDTH, LARGE_MIN_HEIGHT = 600, 400

def variant_reaches(selector, family):
 """True when some viewport in the family's size range can select a variant with this selector."""
 shape = selector.get('shape')
 min_w, min_h = selector.get('min_width', 0), selector.get('min_height', 0)
 max_w, max_h = selector.get('max_width'), selector.get('max_height')
 if family == 'universal-large':
  if shape == 'round': return False
  return (max_w is None or max_w >= LARGE_MIN_WIDTH) and (max_h is None or max_h >= LARGE_MIN_HEIGHT)
 if family == 'universal-small':
  if shape in (None, 'round'): return True
  return min_w < LARGE_MIN_WIDTH or min_h < LARGE_MIN_HEIGHT
 return True

def prune_foreign_sizes(screen, family):
 """Drop variants that no display in the size-named set's range can select (selection of the others is unchanged)."""
 if family in ('universal-small', 'universal-large') and screen.get('variants'):
  kept = [variant for variant in screen['variants'] if variant_reaches(variant, family)]
  if kept: screen['variants'] = kept
  else: del screen['variants']
 return screen

def use_shared_icons(value):
 """Point every `icons/<name>.png` asset at the one shared icon folder (`shared/icons/`)."""
 if isinstance(value,dict):
  for field in ('asset','icon'):
   asset=value.get(field)
   if isinstance(asset,str) and asset.startswith('icons/'): value[field]='shared/'+asset
  for child in value.values(): use_shared_icons(child)
 elif isinstance(value,list):
  for child in value: use_shared_icons(child)
 return value


def decorate_steps(node):
 """Keep direction in the icon and accessible name, magnitude in the caption."""
 if node.get('kind') == 'button':
  text = node.get('text', '')
  match = re.fullmatch(r'([XYZABC] )?([−+-])\s*(\d.*)', text)
  if match:
   axis, sign, amount = match.groups()
   icon = 'plus' if sign == '+' else 'minus'
   node['asset'] = f'shared/icons/square-rounded-{icon}.png'
   node.setdefault('extensions', {})['smoothie:step-sign'] = sign
   node['text'] = (axis or '') + amount
   bindings = node.get('bindings', {})
   if 'text' in bindings:
    bindings['text'] = bindings['text'].replace((axis or '') + sign + ' ', axis or '')
   for field in ('smoothie:font-size', 'smoothie:icon-size'):
    node.get('extensions', {}).pop(field, None)
 for child in node.get('children', []):
  decorate_steps(child)

def screen_source(screen, header, family, key, long_bar_count):
 """Serialise one screen document within the source budget."""
 screen = prune_foreign_sizes(use_shared_icons(strip_engine_defaults(deepcopy(screen))), family)
 refine_layout(screen, key)
 if family == 'universal-large' and not FRAMES_ENABLED:
  for variant in [screen, *screen.get('variants', [])]:
   align_workspace_rail(variant['root'])
 finish_text(screen)
 apply_button_sizes(screen)
 emphasize_active_job(screen)
 finish_structure(screen, key, family)
 for variant in [screen, *screen.get("variants", [])]:
  decorate_steps(variant["root"])
 # Compact indentation keeps the largest adaptive documents within the source limit.
 indentation=1 if key in ('output-setpoint','move-axis','coordinate-system') or (family=='universal-large' and key in ('home','zero-work-origin','override-overview',*PLAYBACK_ROUTES)) else 2
 compact_nodes=key in ('coordinate-system','zero-work-origin') or (key in ('heater-presets','output-setpoint') and family=='universal-large')
 generated=header+yaml(screen,step=indentation,compact_nodes=compact_nodes)+'\n'
 if len(generated.encode())>SOURCE_BUDGET:
  generated=header+yaml(screen,step=1,compact_nodes=True)+'\n'
 if len(generated.encode())>SOURCE_BUDGET:
  generated=compact_screen_json(screen)
 if len(generated.encode())>SOURCE_BUDGET and long_bar_count:
  screen['variants']=[v for v in screen['variants'] if not (v.get('min_width'),v.get('max_width'),v.get('min_height'),v.get('max_height'))==(640,640,172,172)]
  print(json.dumps({'type':'warning','screen':family+'/'+key,'dropped':'long-bar variants','reason':'document over the source budget'}))
  generated=header+yaml(screen,step=1,compact_nodes=True)+'\n'
 return generated

shared_spec = importlib.util.spec_from_file_location('shared_device_screens', PROJECT/'examples/shared-screens/author.py')
shared_author = importlib.util.module_from_spec(shared_spec)
shared_spec.loader.exec_module(shared_author)
SHARED_FILES = shared_author.build_library(PROJECT)
for shared_path, shared_bytes in SHARED_FILES.items():
 shared_target = OUTPUT_PROJECT/'examples/shared-screens'/shared_path.removeprefix('shared/')
 write_generated(shared_target, shared_bytes)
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
INTERFACE_DESCRIPTIONS = {
 'universal':'Dashboard tiles adapt to the detected machine and its available tools.',
 'universal-small':'Compact controls leave more room for readings on small panels.',
 'universal-large':'A side menu keeps status and navigation beside the current task.',
 'printer':'Open temperatures, filament and the current print from Home.',
 'cnc':'Work position and shortcuts for jogging, setup and programs.',
 'plotter':'Follow media alignment, pen setup and drawing selection.',
 'laser':'Check the enclosure, focus and work origin before choosing artwork.',
 'lathe':'Radial X and longitudinal Z controls alongside turning setup.',
 'marlin':'Open the printer menu or tune a job from the status view.',
 'smoothie-glcd':'Watch the job, then open a menu with jog increments and probe readings.',
 'prusa':'Home tiles open preheat, filament, file selection and tuning.',
}
# Narrow round chords leave less space for headings than the rectangular compact layout.
SHORT_ROUND_TITLES = {
 'stop': 'Software stop',
 'machining-finish': 'Cut complete',
 'network-review': 'Network review',
 'observation-center': 'Machine readings',
 'extensions': 'Tools',
 'discovery': 'Hardware',
 'zero-confirm': 'Zero G54',
 'mill-reference': 'Mill reference',
 'laser-finish': 'Laser finished',
 'enclosure-review': 'Enclosure review',
 'turning-finish': 'Turning finished',
 'chuck-review': 'Chuck',
 'turn-reference': 'Turn guide',
 'turning-datum': 'Datum',
 'drawing-preflight': 'Drawing setup',
 'coordinate-reference': 'Axes & datum',
}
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

def yaml(value, indent=0, step=2, compact_nodes=False):
 """Serialize authored mappings as block YAML with unambiguous quoted scalars; long text becomes a folded `>-` block."""
 pad=' '*indent
 if isinstance(value,dict):
  lines=[]
  for key,item in value.items():
   if compact_nodes and key in ('a11y','style','layout','events'):
    lines.append(pad+str(key)+': '+json.dumps(item,ensure_ascii=False,separators=(',',':')))
   elif isinstance(item,(dict,list)) and item: lines.append(pad+str(key)+':\n'+yaml(item,indent+step,step,compact_nodes))
   else: lines.extend(scalar_lines(pad+str(key)+': ',item,indent+step))
  return '\n'.join(lines)
 if isinstance(value,list):
  lines=[]
  for item in value:
   if isinstance(item,(dict,list)) and item: lines.append(pad+'-\n'+yaml(item,indent+step,step,compact_nodes))
   else: lines.extend(scalar_lines(pad+'- ',item,indent+step))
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
 if job_kind=='job_pause':
  # The Linux host authorizes this control by its authored identity.
  n['id']='operator_pause'
 capability={'job_list':'job.list','job_select':'job.select','job_start':'job.start','job_pause':'job.pause',
             'job_resume':'job.resume','job_cancel':'job.cancel','stop':'stop'}.get(job_kind)
 if capability:
  gate='at(machine.capabilities, '+json.dumps(capability)+') == true'
  enabled='('+enabled+') && '+gate if enabled else gate
 job_gate={'job_select':f'({NO_ACTIVE_JOB})',
           'job_pause':'machine.job.state == "running"',
           'job_resume':'machine.job.state == "paused" && (machine.job.path ?? "") != ""',
           'job_cancel':'(machine.job.state == "running" || machine.job.state == "paused" || machine.job.state == "suspended" || machine.job.state == "pause_requested")'}.get(job_kind)
 if job_gate:enabled=enabled+' && '+job_gate
 if job_kind in ('job_pause','job_resume'):
  enabled+=' && (screen.playback_delivery.delivery ?? "") != "pending"'
 if enabled:
  n['enabled_when']=enabled
  job_disabled_reason={
   'job_pause':'Pause requires a running job and controller pause support.',
   'job_resume':'Resume requires a paused job with a reported file and controller resume support.',
   'job_cancel':'Cancel requires an active job and controller cancel support.',
  }.get(job_kind)
  n['a11y']['disabled_reason']=(
   'This action is unavailable; read the explanation on this screen.' if enabled=='false' else
   job_disabled_reason or 'Requires the appropriate observed state, connection, capability and host authorization.'
  )
 return n
def req(label,kind,**fields):
 return button(label,[{'kind':'machine_request','intent':{'kind':kind,**fields}}],'true')
ACTIVE_JOB_STATES=('running','starting','pause_requested','resume_requested','cancelling','suspended','paused')
NO_ACTIVE_JOB=' && '.join(f'(machine.job.state ?? "") != "{state}"' for state in ACTIVE_JOB_STATES)
IDLE_WITHOUT_JOB=('machine.machine_state == "Idle" && '
                  '(machine.timestamp ?? 0) > 0 && '+NO_ACTIVE_JOB)
# A jog may follow another jog while the controller still reports Jog, so moves can accumulate.
JOG_READY=IDLE_WITHOUT_JOB.replace('machine.machine_state == "Idle"','(machine.machine_state == "Idle" || machine.machine_state == "Jog")',1)+' && machine.capabilities.jog == true'

def configured_axis(axis):
 if axis is None:
  # The shared Move axis page binds its readouts to its four-value axis argument.
  label='parameters.axis == "x" ? "X" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : parameters.axis == "a" ? "A" : parameters.axis == "b" ? "B" : "C"'
  return f'((machine.configured_axes ?? null) == null ? parameters.axis : at(machine.configured_axes, ({label})))'
 return f'((machine.configured_axes ?? null) == null ? "{axis}" : machine.configured_axes.{axis.upper()})'

def axis_measurement(axis,field,space='axes'):
 if axis is not None and space=='axes':
  # The engine's axis slot already resolves the configured ID.
  return f'machine.axis_slots.{axis.upper()}.axis.{field}'
 return f'at(at(machine.{space}, {configured_axis(axis)}), "{field}")'

def axis_reading(axis,unknown='—',prefix='',*,space='axes',required_state=None,while_moving=False):
 """Read one axis. While a file runs its units may change, so a moving value is shown without a unit."""
 value=axis_measurement(axis,'value',space)
 unit=axis_measurement(axis,'unit',space)
 usable=(f'{axis_measurement(axis,"validity",space)} == "known" '
         f'&& {value} != null && ({unit} ?? "") != ""')
 if required_state:usable=f'{required_state} && {usable}'
 other=json.dumps(unknown)
 if while_moving:
  other=f'({unit} ?? "") == "controller_length" && ({value} ?? null) != null ? concat({json.dumps(prefix)}, text({value})) : {other}'
 return f'{usable} ? concat({json.dumps(prefix)}, text({value}), " ", {unit}) : {other}'

def supports_y_axis(turning_workspace):
 xy_role='machine.interface_profile.printer == true || machine.interface_profile.cnc == true || machine.interface_profile.laser == true || machine.interface_profile.plotter == true'
 return xy_role if turning_workspace else 'machine.interface_profile.lathe != true || '+xy_role

def motion_positions(family):
 """Read the same configured axes as the jog controls, independently of jog permission."""
 title=text('Current position')
 title['style'].update(text_role='button',foreground='accent')
 rows=[]
 for axis in JOG_AXES:
  letter=axis.upper()
  slot=f'machine.axis_slots.{letter}'
  present=f'({slot}.id ?? "") != "" || (machine.configured_axes.{letter} ?? "") != ""'
  if axis=='y':
   # Respect the turning profile even when the controller publishes a spare Y slot.
   present=f'({present}) && ({supports_y_axis(family == "lathe")})'
  label=text(letter)
  label['style'].update(text_role='button',foreground='accent')
  reading=axis_reading(axis,'No reading',required_state='(machine.timestamp ?? 0) > 0')
  value=text('No reading',f'{slot}.axis.validity == "stale" ? "Stale" : ({reading})')
  value.update(id='motion_position_'+axis,text_align='end')
  value['layout'].update(grow=1,basis=0,min_width=0)
  rows.append(node('container',visible_when=present,children=[label,value],
                   layout={'direction':'row','align':'center','gap':4,'grow':1,'basis':24,'shrink':0}))
 empty=text('No axes reported')
 empty['visible_when']='!('+' || '.join('('+r['visible_when']+')' for r in rows)+')'
 return node('container',id='motion_positions',children=[title,*rows,empty],
             layout={'grow':1,'basis':0,'min_width':0,'gap':4,'padding':8,'overflow':'scroll'},
             style={'background':'surface','radius':12})

def axis_reference(axis):
 return f'(at(machine.homed, {configured_axis(axis)}) ?? "")'

def zero_origin(label,index,axes,ready,family):
 ids=[configured_axis(axis) for axis in axes]
 joined=ids[0] if len(ids)==1 else 'concat('+', " ", '.join(ids)+')'
 action={'kind':'machine_request','intent':{'kind':'set_work_offset','index':index,
         'zero_axes':{'expr':f'split({joined}, " ")'}}}
 configured=' && '.join(f'({axis_id} ?? "") != ""' for axis_id in ids)
 control=button(label,[action],f'({ready}) && ({configured})')
 control['asset']='icons/focus-centered.png'
 allowed=[family_page_availability(family,'jog-'+axis) for axis in axes]
 control['visible_when']=' && '.join(f'({condition})' for condition in allowed if condition) or 'true'
 if axes!=['z']:
  control['visible_when']+=' && parameters.scope != "z"'
 else:
  control['enabled_when']+=f' && (parameters.scope != "z" || (machine.work_offset.validity == "known" && machine.work_offset.value == {index}))'
 return control

def jog_axis_ready(axis):
 return f'{axis_measurement(axis,"unit")} == "mm" && {axis_measurement(axis,"validity")} == "known"'

# An expired status is not a busy machine, so it has its own words.
STATUS_STALE='((machine.machine_state ?? "") == "" || machine.machine_state == "unknown" || machine.machine_state == "Unknown")'

def jog_unavailable_reason(axis):
 return (
         '(machine.timestamp ?? 0) <= 0 ? "Wait for controller status." : '
         f'!({NO_ACTIVE_JOB}) ? "Wait for the job to finish." : '
         '(machine.capabilities.jog ?? false) != true ? "Jog not permitted" : '
         f'{STATUS_STALE} ? "Status stale" : '
         '((machine.machine_state ?? "") != "Idle" && (machine.machine_state ?? "") != "Jog") ? "Wait for Idle" : '
         f'{axis_measurement(axis,"validity")} == "stale" ? "Refresh the axis position." : '
         '"A current millimetre reading is required."')

def filament_controls(firmware_check_available):
 """Single presses only. The machine adapter rechecks the live tool and heat at handoff."""
 supported='(at(machine.capabilities, "jog.extruder") ?? false)'
 verified='(at(machine.capabilities, "jog.extruder.verified") ?? false)'
 ready='(at(machine.capabilities, "jog.extruder.ready") ?? false)'
 reason=text('Filament feed unavailable',
             '(machine.capabilities.jog ?? false) != true ? "Jog unavailable · check control permission and profile" : '
             f'!{supported} ? "Feed unavailable · requires a configured V2 extruder" : '
             f'!{verified} ? "Verify the controller firmware" : '
             'machine.interface_profile.tool_count != 1 ? "Feed requires one mapped hotend" : '
             f'!({NO_ACTIVE_JOB}) ? "Wait for the job to finish" : '
             f'{STATUS_STALE} ? "Status stale" : '
             'machine.machine_state != "Idle" ? "Wait for Idle" : '
             '(machine.job.state ?? "unknown") == "unknown" && !(at(machine.capabilities, "jog.extruder.idle") ?? false) ? "Waiting for playback status" : '
             f'!{ready} ? "Check hotend · 170 °C minimum and within 5 °C of target" : '
             '"Feed speed · 1 mm/s"')
 verify=req('Check controller firmware','query',query_kind='firmware_identity')
 verify['visible_when']=f'{supported} && !{verified} && ({firmware_check_available})'
 moves=[]
 for distance in (1,5):
  actions=[]
  for direction,sign,icon in [('Load',1,'arrow-down'),('Unload',-1,'arrow-up')]:
   action=req(f'{direction} {distance} mm','jog',axis='E',delta=sign*distance,feed_rate=60)
   action.update(id=f'filament_{direction.lower()}_{distance}',asset=f'icons/{icon}.png',
                 enabled_when=f'machine.capabilities.jog == true && {supported} && {verified} && {ready}')
   action['a11y'].update(disabled_reason='Check controller support, idle state and hotend readings.')
   # Wrap the pair below 258 px. A lone action can shrink to a narrow chord.
   action['layout'].update(grow=1,basis=126,shrink=1,min_width=0)
   actions.append(action)
  moves.append(row(actions))
 return [reason,verify,*moves,nav('Hotend controls','hotend'),nav('Print flow','flow')]

def rotary_jog_context(axis):
 return (f'at(machine.status_machine_axes, {configured_axis(axis)})',
         f'at(machine.configured_axis_limits, {configured_axis(axis)})')

def jog_button(label,axis,delta,enabled='true',*,feed_rate=None,allow_rotary=False):
 if feed_rate is None:feed_rate=60 if axis=='z' else 300
 ready=jog_axis_ready(axis)
 limits=f'at(machine.configured_axis_limits, {configured_axis(axis)})'
 limit=f'{limits}.max_feed_rate'
 requested_feed=feed_rate['expr'] if isinstance(feed_rate,dict) else str(feed_rate)
 if allow_rotary and axis in 'abc':
  position,limits=rotary_jog_context(axis)
  rotary=f'{axis_measurement(axis,"unit")} == "degree"'
  amount=delta['expr'] if isinstance(delta,dict) else str(delta)
  target=f'({position}.value + ({amount}))'
  ready=(f'({ready}) || (({rotary}) && at(machine.capabilities, "jog.rotary") == true && '
         f'{position}.unit == "degree" && {position}.validity == "known" && '
         f'{position}.observed_at == machine.timestamp && {position}.value != null && '
         f'{limits}.min != null && {limits}.max != null && ({limit} ?? 0) > 0 && '
         f'{target} >= {limits}.min && {target} <= {limits}.max)')
  requested_feed=f'(({rotary}) ? 60 : ({requested_feed}))'
 feed_rate={'expr':f'min(({requested_feed}), floor(({limit} ?? ({requested_feed})) * 1000000) / 1000000)'}
 ready=f'({ready}) && ({limit} ?? ({requested_feed})) >= 0.000001'
 action={'kind':'machine_request','intent':{'kind':'jog','axis':{'expr':configured_axis(axis)},'delta':delta,'feed_rate':feed_rate}}
 control=button(label,[action],f'({JOG_READY}) && ({ready}) && ({enabled})')
 control['a11y']['disabled_reason']='Requires an idle controller and a current position in supported units.'
 return control

def precise_jog_controls(axis):
 key='precise_delta_'+axis
 value='screen.'+key
 unit='configured units' if axis in 'abc' else 'mm'
 scope_open='(screen.precise_jog ?? (parameters.entry != "steps")) == true'
 editor=input_field(key,f'{axis.upper()} signed distance ({unit})',0,True,-10,10)
 editor['step']=0.01
 editor['bindings']['value']=value+' ?? 0'
 editor['events']['change'][0]['scope']='screen'
 apply=jog_button('Move by distance',axis,{'expr':value},
                  f'{value} != null && {value} != 0 && {value} >= -10 && {value} <= 10',allow_rotary=True)
 heading=text(f'Move {axis.upper()} by ({unit})')
 if axis in 'abc':
  heading['bindings']={'text':f'{axis_measurement(axis,"unit")} == "degree" ? '
                      f'"Move {axis.upper()} by (°)" : "Move {axis.upper()} by (mm)"'}
 panel=node('container',visible_when=scope_open,
            children=[heading,editor,apply],
            layout={'direction':'column','gap':6,'shrink':0})
 return panel
def note(label):return text(label)
def unavailable(label,reason):
 control=button(label,[],'false')
 control['a11y']['disabled_reason']=reason
 return [control,note(reason)]
def input_field(key,label,initial='',numeric=False,min_value=0,max_value=100):
 n=node('number_input' if numeric else 'text_input',id=key,value=initial,layout={'height':44,'shrink':0},a11y={'label':label},bindings={'value':'session.'+key+' ?? '+json.dumps(initial)},events={'change':[{'kind':'set_state','scope':'session','key':key,'value':{'expr':'screen.draft_'+key}}]})
 if key=='job_path':n['events']['change'][0]['value']={'expr':'screen.draft_job_path == "" ? "" : substr(screen.draft_job_path, 0, 4) == "/sd/" ? screen.draft_job_path : concat("/sd/", screen.draft_job_path)'}
 if numeric:n.update(min=min_value,max=max_value,step=1)
 else:n.update(max_length=128,placeholder='e.g. /sd/job.gcode' if key=='job_path' else label)
 return n
def meter(label,expression,*,numeric=False):
 caption=text(label);caption['style'].update(text_role='caption',foreground='muted')
 binding='text('+expression+' ?? "No reading")'
 if expression == 'machine.job.path':binding=reported_filename()
 if expression in ('machine.job.percent.value','machine.job.elapsed_s.value','machine.job.remaining_s.value'):
  validity = expression.removesuffix('.value') + '.validity'
  if expression == 'machine.job.percent.value':
   validity = '(' + validity + ' ?? "unknown")'
  if expression.endswith('_s.value'):binding=job_quantity(expression,' s')
  binding = validity + ' == "known" ? ' + binding + ' : "No reading"'
 value=text('—',binding);value['style'].update(text_role='mono' if numeric else 'section',foreground='foreground')
 card=node('container',children=[caption,value],layout={'direction':'column','gap':3,'padding':10,'shrink':0},style={'background':'surface','radius':10})
 if expression=='machine.probe':card['visible_when']=page_availability('probe')
 return card

def host_measurement_text(reading,unit,suffix):
 return (f'{reading}.validity == "known" && {reading}.unit == "{unit}" && {reading}.value != null '
         f'? concat(text({reading}.value), " {suffix}") : '
         f'{reading}.validity == "stale" ? {stale_age(reading)} : "Unavailable"')

Z_DELIVERY_KEYS = {'babystep': 'live_z_delivery', 'z-offset': 'home_z_delivery'}
REFERENCE_DELIVERY_KEY = 'homing_delivery'
TOOL_DELIVERY_KEY = 'tool_selection_delivery'
TOOL_DELIVERY_ROUTES = ('tools','tool-detail')
COORDINATE_DELIVERY_KEY = 'work_coordinate_delivery'
COORDINATE_DELIVERY_ROUTES = ('work-offset','zero-confirm','coordinate-system','zero-work-origin')
PLAYBACK_ROUTES = ('job','run-printer','run-cnc','run-laser','run-plotter','run-lathe')
OUTPUT_DELIVERY_ROUTES = ('output-setpoint','heater-presets','fan','spindle')
PARAMETRIC_PROFILE_CONTROLS = ('heater-presets','output-setpoint','override-overview','override-adjust','override-presets')


def page_availability(key, turning_workspace=False):
 """One condition governs a specialized root and every authored link to it."""
 groups={
  'extruder':['hotend','filament','flow','adjust-flow','presets-flow','setpoint-hotend'],
  'heated_bed':['bed','setpoint-bed'],
  'spindle':['spindle','setpoint-spindle','setpoint-spindle-normalized','spindle-review'],
  'fan':['fan','setpoint-fan','fan-review'],
  'probe':['probe','probe-review'],
  'printer':['print-preflight','leveling','babystep','run-printer'],
  'cnc':['stock','milling-preflight','run-cnc'],
  'laser':['laser-focus','laser-material','laser-setup','speed','adjust-speed','presets-speed','laser-preflight','run-laser'],
  'plotter':['media','media-load','pen','drawing-preflight','run-plotter'],
  'lathe':['turning','turning-preflight','run-lathe'],
 }
 # The *-review names are authoring-only pages: they gate links before being folded into real screens.
 if key in ['temperature','thermal-review']:
  return '(machine.interface_profile.extruder == true || machine.interface_profile.heated_bed == true)'
 for feature,keys in groups.items():
  if key in keys:return 'machine.interface_profile.'+feature+' == true'
 for axis in JOG_AXES:
  if key in ['jog-'+axis,'move-'+axis+'-fine','move-'+axis+'-coarse','observe-'+axis]:
   condition=f'(at(machine.axes, {configured_axis(axis)}) ?? null) != null'
   if axis=='y':
    condition+=' && ('+supports_y_axis(turning_workspace)+')'
   return condition
 return None
# Filament and flow need an extruder, so only printer and universal sets carry them.
# Bed heating stays detection-gated everywhere: a bed-only machine keeps thermal access.
EXTRUDER_PAGES = ('hotend','filament','flow','adjust-flow','presets-flow','setpoint-hotend')
REQUIRES_EXCLUDED={'jog-axis','move-axis','observe-axis'}  # these keep their own axis-specific reason
def family_page_availability(family,key):
 """A named process family carries its own process; universal keeps detected lanes."""
 condition=page_availability(key,turning_workspace=family=='lathe')
 if family.startswith('universal'):return condition
 process='printer' if family in ['marlin','smoothie-glcd','prusa'] else family
 for lane in ['printer','cnc','laser','plotter','lathe']:
  if condition=='machine.interface_profile.'+lane+' == true':return None if process==lane else 'false'
 if process!='printer' and key in EXTRUDER_PAGES:return 'false'
 if key=='z-offset' and process in ['laser','plotter']:return 'false'
 # Peripheral controls remain contingent on detected installed modules even
 # inside a process-specific family. A named family grants no output mapping.
 return condition
def row(children):return node('container',children=children,layout={'direction':'row','wrap':True,'gap':6,'shrink':0})
def state_button(label,key,value):return button(label,[{'kind':'set_state','scope':'session','key':key,'value':value}])
def numeric_presets(values,key,unit,min_width):
 presets=[]
 for value in values:
  preset=state_button(str(value),key,value)
  preset['a11y']['label']=f'{value} {unit}'
  preset['layout']['min_width']=min_width
  presets.extend(marked_choice(preset,f'session.{key} == {value}'))
 return row(presets)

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
 status=[meter('State','machine.machine_state'),meter('File','machine.job.path'),meter('Progress (%)','machine.job.percent.value',numeric=True)]
 page('status','Status',status+[note('Check freshness and refresh observations before acting.'),req('Refresh status','refresh_status'),nav('Job controls','job'),nav('Alarms','alarms')])
 offset_known=('machine.work_offset.validity == "known" && '
               'machine.work_offset.value >= 1 && machine.work_offset.value <= 9 && '
               # A fraction names no work system: 2.5 must not read as G55.5.
               'trunc(machine.work_offset.value) == machine.work_offset.value')
 link_state='(machine.connection_state ?? "disconnected")'
 config_capability='at(machine.capabilities, "query.machine_config")'
 config_supported=config_capability+' == true'
 config_status='(machine.interface_profile.status ?? "unknown")'
 read_config=req('Read machine configuration','query',query_kind='machine_config')
 read_config['enabled_when']+=f' && {config_supported} && {config_status} != "loading"'
 read_config['a11y']['disabled_reason']='Requires controller configuration read support and no read in progress.'
 config_feedback=(
   f'{config_capability} == null ? "Configuration read support unknown" : '
   f'{config_capability} == false ? "Configuration read unsupported" : '
   f'{config_status} == "loading" ? "Reading configuration…" : '
   f'{config_status} == "error" ? "Read failed · retry" : '
   f'{config_status} == "ready" ? "Configuration read" : "Ready to read configuration"')
 # Surface positive detections first and keep all absent hardware in one readout.
 hardware={'printer':'Printer','cnc':'CNC','laser':'Laser','plotter':'Plotter','lathe':'Lathe',
           'extruder':'Extruder','heated_bed':'Heated bed','spindle':'Spindle','probe':'Probe','fan':'Fan'}
 detected=[]
 absent=[]
 for feature,caption in hardware.items():
  present=f'(machine.interface_profile.{feature} ?? false)'
  reading=text(caption+' detected')
  reading['visible_when']=f'{config_status} == "ready" && {present}'
  detected.append(reading)
  absent.append(f'{present} ? "" : " · {caption}"')
 missing=text('Not detected', 'concat("Not detected", '+', '.join(absent)+')')
 missing.update(wrap='word',visible_when=f'{config_status} == "ready" && !('+
                ' && '.join(f'(machine.interface_profile.{key} ?? false)' for key in hardware)+')')
 page('discovery','Detected hardware',[
   text('Reading machine profile',config_feedback),read_config,*detected,missing,
   meter('Configuration source','machine.interface_profile.source'),
 ])
 connection_status_expression=(
   f'{link_state} == "connected" ? ((machine.machine_state ?? "") == "" || machine.machine_state == "unknown" || machine.machine_state == "Unknown" '
   '? "Connected · waiting for machine state" : concat("Connected · ", text(machine.machine_state))) : '
   f'{link_state} == "connecting" ? "Connecting to controller…" : '
   f'{link_state} == "closing" ? "Disconnecting from controller…" : '
   f'{link_state} == "error" ? "Controller connection failed" : "Controller disconnected"')
 def connection_status():return text('Controller disconnected',connection_status_expression)
 connection_guidance='Choose a controller in host connection settings.'
 connection_guidance_text=(f'{link_state} == "connected" ? "Review connection and alarms before operating." : '
      f'{link_state} == "connecting" || {link_state} == "closing" ? "Wait for the connection to settle." : '
      +json.dumps(connection_guidance))
 firmware_check_available='!(capabilities.target_pi ?? false) && '+link_state+' == "connected" && at(machine.capabilities, "query.firmware_identity") == true'
 firmware_check=req('Check controller firmware','query',query_kind='firmware_identity')
 firmware_check['visible_when']=firmware_check_available
 motion_firmware_status=text('XY map or rotary available')
 motion_firmware_status['visible_when']=(firmware_check_available+' && '
      '((machine.capabilities.move_absolute_xy ?? false) || (at(machine.capabilities, "jog.rotary") ?? false))')
 connection_actions=[req('Refresh status','refresh_status'),nav('Machine configuration','discovery'),
                     nav('Connection review','connection-review')]
 for action,caption in zip(connection_actions,('Refresh','Detect','Link review')):
  action['text']=caption
  action['layout'].update(grow=1,basis=0)
 page('connection','Connection',[connection_status(),text(connection_guidance,connection_guidance_text),
      node('container',children=connection_actions,layout={'direction':'row','gap':6,'shrink':0}),
      nav('Alarms','alarms'),text('Configuration',config_feedback),firmware_check,motion_firmware_status],'settings')
 review_actions=[nav('Connection','connection'),nav('Alarms','alarms'),req('Refresh','refresh_status')]
 for action in review_actions:action['layout'].update(grow=1,basis=0)
 page('connection-review','Connection review',[connection_status(),
      node('container',children=review_actions,layout={'direction':'row','gap':6,'shrink':0}),
      text('Configuration',config_feedback),
      text('Job state unavailable','(machine.job.state ?? "unknown") == "unknown" ? "Job state unavailable" : concat("Job · ", machine.job.state)'),
      text('Work system unavailable',f'(({offset_known}) ?? false) ? concat("Work system · ", {WCS_NAME}) : "Work system unavailable"'),
      text('Open Connection to check controller setup.',
           f'{link_state} == "connected" ? "Refresh and inspect alarms before operating." : '
           f'{link_state} == "connecting" || {link_state} == "closing" ? "Wait for the connection to settle." : '
           '"Open Connection to check controller setup."')],'preflight-center')
 page('jobs','Files',controller_files(node,text,button,nav,req,input_field,NO_ACTIVE_JOB))
 # The controller reports its canonical /sd/ path even after a relative selection.
 requested_path='(session.job_path ?? "")'
 reviewed_path=f'(substr({requested_path}, 0, 4) == "/sd/" ? {requested_path} : concat("/sd/", {requested_path}))'
 reviewed_job_matches=f'({requested_path} != "" && (machine.job.path ?? "") == {reviewed_path})'
 start_available='machine.job.state == "selected" && '+reviewed_job_matches
 start_context=f'concat(text(machine.connection_epoch ?? 0), ":", text(machine.session_id ?? -1), ":", machine.job.path ?? "", ":", machine.job.state ?? "", ":", {requested_path})'
 start_captured='(screen.start_context ?? "") != ""'
 start_ready=f'(machine.machine_state ?? "") == "Idle" && ({start_available}) && ({start_captured}) && !(screen.start_changed ?? false) && screen.start_context == ({start_context})'
 start_job={'kind':'job_start','path':{'expr':'screen.start_path'}}
 page('job-review','Review before start',[button('Start selected job',[{'kind':'machine_request','intent':start_job}],
      f'({start_ready}) && (at(machine.capabilities, "job.start") ?? false) == true && '
      '(screen.job_start_delivery ?? "") != "pending" && '
      '(screen.job_start_delivery ?? "") != "uncertain" && (screen.job_start_delivery ?? "") != "acknowledged"')],'jobs')

 page('job','Active job',[meter('File','machine.job.path'),meter('State','machine.job.state'),meter('Progress %','machine.job.percent.value'),meter('Elapsed seconds','machine.job.elapsed_s.value'),meter('Remaining seconds','machine.job.remaining_s.value'),req('Pause','job_pause'),req('Resume','job_resume'),nav('Cancel job…','cancel-confirm'),nav('Tune running job','tune')])
 cancel_active='(machine.job.state == "running" || machine.job.state == "paused" || machine.job.state == "suspended" || machine.job.state == "pause_requested" || machine.job.state == "resume_requested")'
 cancel_context=f'concat(text(machine.connection_epoch ?? 0), ":", text(machine.session_id ?? -1), ":", text({cancel_active}), ":", machine.job.path ?? "")'
 cancel_captured='(screen.cancel_context ?? "") != ""'
 cancel_available=f'(machine.job.path ?? "") != "" && {cancel_active}'
 cancel_matches=f'({cancel_captured}) && !(screen.cancel_changed ?? false) && screen.cancel_context == ({cancel_context})'
 cancel_path=text('Job path unavailable',
                  '(screen.cancel_path ?? "") != "" ? concat("Reviewing: ", screen.cancel_path) : '
                  '(machine.job.path ?? "") != "" ? concat("Reported: ", machine.job.path) : '
                  '(machine.job.reported_name ?? "") != "" ? concat("Last report · ", machine.job.reported_name) : '
                  '(session.job_path ?? "") != "" ? concat("Last choice · unverified: ", session.job_path) : "Job path unavailable"')
 cancel_status=text('Job state unavailable',
                    'machine.job.state == "cancelling" ? "Cancellation requested" : '
                    '(screen.cancel_changed ?? false) ? "Job changed. Reopen cancellation." : '
                    '(screen.job_cancel_delivery ?? "") == "pending" ? "Sending cancellation…" : '
                    '(screen.job_cancel_delivery ?? "") == "not_sent" ? "Cancellation was not sent. Check the controller and retry." : '
                    '(screen.job_cancel_delivery ?? "") == "uncertain" ? "Cancellation outcome unknown. Check the controller before retrying." : '
                    '(screen.job_cancel_delivery ?? "") == "acknowledged" ? "Cancellation acknowledged. Check machine motion and outputs." : '
                    'machine.job.state == "selected" ? "File selected. No active job to cancel." : '
                    'machine.job.state == "idle" ? "No active job to cancel." : '
                    'concat("Reported job: ", text(machine.job.state ?? "unknown"))')
 cancel_actions=[button('Keep job',[{'kind':'back'}]),
                 button('Cancel job now',[{'kind':'machine_request','intent':{'kind':'job_cancel','path':{'expr':'screen.cancel_path'}}}],
                        f'{cancel_matches} && (screen.job_cancel_delivery ?? "") != "pending" && '
                        '(screen.job_cancel_delivery ?? "") != "uncertain" && '
                        '(screen.job_cancel_delivery ?? "") != "acknowledged"')]
 for action in cancel_actions:action['layout'].update(grow=1,basis=0)
 page('cancel-confirm','Cancel job?',[cancel_path,cancel_status,
      node('container',children=cancel_actions,layout={'direction':'row','gap':6,'shrink':0}),
      note('After cancellation, verify that machine motion and outputs have stopped.')],'job')
 stop_observation=text('Machine state unknown',
   'concat("Reported machine state: ", text(machine.machine_state ?? "unknown"))')
 stop_delivery='(screen.stop_delivery ?? "")'
 stop_feedback=text('',f'{stop_delivery} == "pending" ? "Sending Stop request…" : '
   f'{stop_delivery} == "not_sent" ? "Stop request not sent." : '
   f'{stop_delivery} == "uncertain" ? "Stop outcome unknown. Check the machine." : '
   f'{stop_delivery} == "acknowledged" ? "Stop acknowledged. Verify motion and outputs." : '
   '"Software Stop unavailable on this connection."')
 stop_feedback['visible_when']=f'{stop_delivery} != "" || ((at(machine.capabilities, "stop") ?? false) != true)'
 stop_feedback['style']['text_role']='caption'
 page('stop','Software stop',[stop_observation,stop_feedback,
      note('Use the physical emergency stop if immediate safety is at risk. Verify machine motion and outputs after a software stop.'),
      nav('Inspect alarms','alarms')])
 alarm_count='(len(machine.alarm_messages) ?? -1)'
 alarm_messages=text('Alarm status unavailable',alarm_report(details=True))
 read_alarms=button('Read alarms',[{'kind':'show_dialog','text_expr':'join(machine.alarm_messages, "\\n\\n")',
     'dialog':{'id':'read-alarms','text':'Alarm observations unavailable',
               'choices':[{'id':'done','label':'Done'}],'cancelable':True}}])
 read_alarms['id']='read-alarm-messages'
 read_alarms['visible_when']=f'{alarm_count} > 0'
 alarm_messages['style'].update(text_role='section')
 alarm_messages['text_align']='center'
 alarm_panel=node('container',children=[alarm_messages],
      layout={'direction':'column','justify':'center','align':'stretch','padding':10,'grow':1,'basis':0,'min_height':34},
      style={'background':'surface','radius':10})
 alarm_readings=[meter('State','machine.machine_state'),meter('Probe','machine.probe'),meter('Door','machine.door')]
 for reading in alarm_readings:
  reading['layout'].update(grow=1,basis=0,min_width=0,padding={'top':8,'right':5,'bottom':8,'left':6})
  for line in reading['children']:line.update(wrap='none',max_lines=1)
 alarm_actions=[read_alarms,req('Refresh','refresh_status'),nav('Connection','connection')]
 for action in alarm_actions:action['layout'].update(grow=1,basis=0)
 page('alarms','Alarms',[alarm_panel,
      node('container',children=alarm_readings,layout={'direction':'row','align':'stretch','gap':6,'shrink':0}),
      node('container',children=alarm_actions,layout={'direction':'row','gap':6,'shrink':0})],'diagnostics')
 menu('motion','Manual movement',[(f'Jog {axis.upper()}','jog-'+axis,None) for axis in JOG_AXES]+
      [('Filament setup','filament','extruder'),('Reference axes','homing',None),('Work coordinates','work-offset',None),
       ('Z offset','z-offset',None),('Probe','probe','probe'),('Exact preset','preferences',None)])
 for axis in JOG_AXES:
  steps=node('axis_jog_steps',label=axis.upper(),feed_rate=60 if axis=='z' else 300,
             bindings={'axis':configured_axis(axis)},visible_when='(screen.precise_jog ?? (parameters.entry != "steps")) == false',
             a11y={'label':f'{axis.upper()} jog steps'})
  children=[steps]
  if axis in 'abc':
   rotary=f'{axis_measurement(axis,"unit")} == "degree"'
   steps['visible_when']+=f' && !({rotary})'
   children.append(node('axis_jog_steps',label=axis.upper(),unit='degree',feed_rate=60,
                 bindings={'axis':configured_axis(axis)},visible_when=f'(screen.precise_jog ?? (parameters.entry != "steps")) == false && ({rotary})',
                 a11y={'label':f'{axis.upper()} rotary jog steps'}))
  children.append(precise_jog_controls(axis))
  children.append(nav('Reference '+axis.upper(),'homing'))
  page('jog-'+axis,'Jog '+axis.upper(),children,'motion')
 console_context='concat(text(machine.connection_epoch ?? 0), ":", text(machine.session_id ?? 0), ":", text(machine.capabilities.console ?? false))'
 console_editor=input_field('console_text','Controller command')
 console_active='!(screen.console_context_changed ?? false)'
 console_editor.update(max_length=127,bindings={'value':'screen.console_text ?? ""'},visible_when=console_active)
 console_editor['events']['change'][0]['scope']='screen'
 console_status=text('Console access unknown.',
     '(screen.console_context_changed ?? false) ? "Controller changed. Draft cleared. Reopen after reconnecting." : '
     'machine.capabilities.console == null ? "Console access unknown. Refresh in Diagnostics." : '
     'machine.capabilities.console == false ? "Console access is disabled for this controller." : '
     '(screen.console_text ?? "") == "" ? "Finish editing to review the command." : "Ready to send. Verify input mode and reconnect after sending."')
 console_send=button('Send command',[{'kind':'machine_request','intent':{'kind':'console_command',
     'text':{'expr':'screen.console_text'}}}],
     console_active+' && machine.capabilities.console == true && (screen.console_text ?? "") != ""')
 console_send['a11y']['disabled_reason']='Finish editing and verify console access before sending.'
 # A fresh instance discards the old editor buffer as well as the committed draft.
 reopen=nav('Reopen console','console')
 reopen['events']['activate'][0]['mode']='replace'
 reopen['visible_when']='(screen.console_context_changed ?? false) && machine.connection_state == "connected" && machine.capabilities.console == true'
 console_send['visible_when']=console_active
 check_identity=nav('Check firmware in Connection','connection')
 check_identity['visible_when']=firmware_check_available
 page('console','Manual console',[console_status,console_editor,console_send,reopen,check_identity,
      nav('Diagnostics','diagnostics')],'settings')
 z_offset_editor=input_field('z_offset','Home Z offset in millimetres',0,True,-50,50)
 # The draft survives Back, like the heater and fan drafts.
 z_offset_editor.update(step=0.1,bindings={'value':'session.z_offset ?? 0'})
 z_offset_ready=f'({IDLE_WITHOUT_JOB}) && machine.capabilities.z_offset == true && ({jog_axis_ready("z")})'
 z_offset_apply=button('Apply home Z offset',[{'kind':'machine_request','intent':{'kind':'set_z_offset',
                       'value':{'expr':'session.z_offset'}}}],f'({z_offset_ready}) && session.z_offset != null && session.home_z_delivery != "pending"')
 z_offset_status=text('Home Z offset unavailable',
                      '(machine.capabilities.z_offset ?? false) == false ? "Home offset unavailable on this controller" : '
                      f'!({z_offset_ready}) ? "Wait for Idle and a reported Z axis" : '
                      'session.z_offset == null ? "Enter offset in mm · applies after homing" : '
                      'concat("Draft ", text(session.z_offset), " mm · applies after homing")')
 page('z-offset','Home Z offset',[z_offset_status,z_offset_editor,z_offset_apply,
      note('The new reference takes effect after the next homing cycle. This screen does not save it to controller storage.'),
      nav('Set a work origin','work-offset'),nav('Live Z adjustment','babystep')],'motion')
 reference_rows=[]
 home_ready=IDLE_WITHOUT_JOB+' && machine.capabilities.home == true'
 for axis in JOG_AXES:
  observed=axis_reference(axis)
  reference=text('Reference unknown',
                 f'{observed} == "known_homed" ? "{axis.upper()} referenced" : '
                 f'{observed} == "known_unhomed" ? "{axis.upper()} not referenced" : "{axis.upper()} reference unknown"')
  reference['layout'].update(grow=1,basis=0)
  target=configured_axis(axis)
  action=button('Reference '+axis.upper(),[{'kind':'machine_request','intent':{'kind':'home',
      'axes':{'expr':f'split({target}, " ")'}}}],home_ready+
      f' && ({target} ?? "") != "" && (session.{REFERENCE_DELIVERY_KEY} ?? "") != "pending"')
  action['layout'].update(grow=1,basis=0)
  reference_rows.append(node('container',children=[reference,action],layout={'direction':'row','align':'center','gap':6,'shrink':0},
                             visible_when=(family_page_availability(family,'jog-'+axis) or 'true') if axis in 'xyz'
                             else f'(machine.axis_slots.{axis.upper()}.id ?? "") != ""'))
 refresh_reference=button('Refresh',[{'kind':'machine_request','intent':{'kind':'query','query_kind':'homing'}}],
                          'at(machine.capabilities, "query.homing") == true')
 refresh_reference['a11y']['label']='Refresh reference status'
 clearance=text('Referencing not permitted',
                '(machine.timestamp ?? 0) == 0 ? "No status yet" : '
                '(machine.capabilities.home ?? false) != true ? "Referencing not permitted" : "Wait for Idle"')
 clearance['visible_when']=f'!(({home_ready}) ?? false)'
 clearance['id']='homing_clearance'
 page('homing','Reference axes',[clearance,*reference_rows,
      note('The controller reports reference status separately.')],'motion')
 offset_status=text('Active system: Unavailable',
                    f'(({offset_known}) ?? false) ? concat("Active system: ", {WCS_NAME}) : "Active system: Unavailable"')
 offset_ready=home_ready.replace('machine.capabilities.home', 'machine.capabilities.work_offset')
 offset_ready+=f' && (session.{COORDINATE_DELIVERY_KEY} ?? "") != "pending"'
 offset_choices=[]
 for index in range(1,10):
  code=f'G{53+index}' if index<=6 else f'G59.{index-6}'
  choice=button(code,[{'kind':'machine_request','intent':{'kind':'set_work_offset','index':index}}],
                f'({offset_ready}) && !(({offset_known}) && machine.work_offset.value == {index})')
  choice['layout'].update(grow=1,basis=0)
  pair=marked_choice(choice,f'({offset_known}) && machine.work_offset.value == {index}')
  # The active cell is safe to inspect even when changing systems is locked.
  pair[1]['events']=nav(code,'coordinate-'+code.lower().replace('.','-'))['events']
  pair[1]['a11y']['description']='Inspect active work coordinates'
  pair[0]['a11y']['description']='Select this work system on the controller'
  offset_choices.extend(pair)
 offset_rows=[node('container',children=offset_choices[start:start+6],layout={'direction':'row','gap':6,'shrink':0})
              for start in range(0,len(offset_choices),len(offset_choices)//3)]
 page('work-offset','Select work system',[offset_status,nav('Set G54 origin…','zero-confirm'),*offset_rows],'motion')
 map_slots={a:'machine.axis_slots.'+a.upper() for a in 'xy'}
 map_limits={a:slot+'.limits' for a,slot in map_slots.items()}
 map_position={a:slot+'.work' for a,slot in map_slots.items()}
 map_bounds=' && '.join(f'({v}.max ?? -1000000000) > ({v}.min ?? 1000000000)' for v in map_limits.values())
 map_sample=' && '.join(f'{v}.validity == "known" && {v}.unit == "mm" && {v}.value >= {map_limits[a]}.min && {v}.value <= {map_limits[a]}.max' for a,v in map_position.items())
 crosshair_ready=f'({map_bounds}) ? (({offset_known}) && ({map_sample}) && {map_position["x"]}.observed_at == {map_position["y"]}.observed_at) ?? false : false'
 map_current=f'{map_position["x"]}.observed_at == machine.timestamp'
 # An observed machine/work displacement can reveal rebasing within the same G-code frame.
 # It remains optional preview evidence because some controllers omit MPos.
 map_origin=[]
 map_paired=[]
 map_displacement={}
 for a,work in map_position.items():
  machine=map_slots[a]+'.machine'
  paired=(f'({machine}.validity ?? "") == "known" && ({machine}.unit ?? "") == "mm" && '
          f'({work}.validity ?? "") == "known" && ({work}.unit ?? "") == "mm" && '
          f'({machine}.observed_at ?? -1) == ({work}.observed_at ?? -2)')
  map_paired.append(f'({paired}) && {work}.observed_at == machine.timestamp')
  map_displacement[a]=f'{machine}.value - {work}.value'
  map_origin.append(f'(({paired}) ? text(round(({map_displacement[a]}) * 100)) : "—")')
 map_identity='concat(text(machine.connection_epoch ?? 0), ":", text(machine.session_id ?? -1), ":", ' \
              f'text(({offset_known}) ? machine.work_offset.value : -1), ' + ', '.join(
               f'":", text({limits}.{endpoint} ?? "—")' for limits in map_limits.values() for endpoint in ('min','max')) + ')'
 map_identity='concat('+map_identity+', ":", '+', ":", '.join([*(f'{slot}.id ?? "—"' for slot in map_slots.values()),*map_origin])+')'
 def map_coordinate(axis,value):
  limits=map_limits[axis]
  fraction=f'(({value}) - {limits}.min) / ({limits}.max - {limits}.min)'
  return f'w * (0.04 + 0.92 * ({fraction}))' if axis=='x' else f'h * (0.96 - 0.92 * ({fraction}))'
 x,y=(map_coordinate(a,map_position[a]+'.value') for a in 'xy')
 target_valid=(f'({crosshair_ready}) ? ((screen.target_session ?? -1) == machine.session_id && '
               '(screen.target_frame ?? -1) == machine.work_offset.value && ' +
               ' && '.join(f'(screen.absolute_{a} ?? -1000000000) >= {v}.min && (screen.absolute_{a} ?? 1000000000) <= {v}.max'
                           for a,v in map_limits.items()) + ') : false')
 tx,ty=(map_coordinate(a,'screen.absolute_'+a) for a in 'xy')
 delivery='(screen.absolute_delivery ?? "")'
 pending_move=f'{delivery} == "pending"'
 map_move_ready=(f'({crosshair_ready}) ? ({IDLE_WITHOUT_JOB}) && !({pending_move}) && '
                 'machine.capabilities.move_absolute_xy == true && '
                 + ' && '.join(map_paired) + ' : false')
 move_ready=f'({target_valid}) && ({map_move_ready}) && {delivery} == ""'
 move_reported=(f'({target_valid}) && ({delivery} == "acknowledged" || ({pending_move})) && '
                f'{map_current} && machine.timestamp > (screen.absolute_sent_sample ?? 0) && '
                '(machine.machine_state == "Run" || machine.machine_state == "Jog")')
 arrival_position=' && '.join(f'{v}.value >= screen.absolute_{a} - 0.01 && {v}.value <= screen.absolute_{a} + 0.01'
                              for a,v in map_position.items())
 move_arrived=(f'({target_valid}) && {delivery} == "acknowledged" && machine.machine_state == "Idle" && '
               '(screen.absolute_sent_sample ?? 0) > 0 && machine.timestamp > screen.absolute_sent_sample && '
               f'{map_position["x"]}.observed_at == machine.timestamp && {arrival_position}')

 def map_line(x0,y0,x1,y1,condition,color='foreground'):
  return {'kind':'line','points':[{'x':'='+x0,'y':'='+y0},{'x':'='+x1,'y':'='+y1}],
          'color':color,'width':1.4,'if':'='+condition}
 def map_state(key,expression):
  return {'kind':'set_state','scope':'screen','key':key,'value':{'expr':expression}}
 target_identity=[map_state('target_session','machine.session_id'),map_state('target_frame','machine.work_offset.value'),
                  map_state('absolute_delivery','""')]
 move_target={'x':{'expr':'screen.absolute_x'},'y':{'expr':'screen.absolute_y'},
              'session_id':{'expr':'screen.target_session'},'work_offset':{'expr':'screen.target_frame'},
              **{'origin_'+a:{'expr':value} for a,value in map_displacement.items()}}
 move_feed=f'min(120, min({map_limits["x"]}.max_feed_rate ?? 120, {map_limits["y"]}.max_feed_rate ?? 120))'
 move_action={'kind':'machine_request',
              'intent':{'kind':'move_absolute_xy','absolute_target':move_target,'feed_rate':{'expr':move_feed}}}
 submit_move=[move_action,map_state('absolute_sent_sample','machine.timestamp'),map_state('absolute_armed','false')]
 confirm_move=button('Go',[{**move_action,'if':move_ready},*submit_move[1:]],move_ready)
 confirm_move['a11y']['label']='Move to selected XY target'
 confirm_move['visible_when']='machine.capabilities.move_absolute_xy == true'

 pointer_x='(pointer.x / w - 0.04) / 0.92'
 pointer_y='(0.96 - pointer.y / h) / 0.92'
 select_target=[]
 for a,fraction in [('x',pointer_x),('y',pointer_y)]:
  limits=map_limits[a]
  select_target.append(map_state('absolute_'+a,f'clamp(round(({limits}.min + clamp({fraction}, 0, 1) * ({limits}.max - {limits}.min)) * 100) / 100, {limits}.min, {limits}.max)'))
 # Allow one logical pixel for touch-coordinate quantization at the drawn edge.
 on_work_area=' && '.join(f'{axis} >= -1 / (0.92 * {length}) && {axis} <= 1 + 1 / (0.92 * {length})'
                           for axis,length in ((pointer_x,'w'),(pointer_y,'h')))
 tap_select=f'(pointer.x ?? -1) >= 0 && ({on_work_area})'
 tap_ready=f'(screen.absolute_tap_selected ?? false) && (screen.absolute_armed ?? false) && ({map_move_ready})'
 arm=button('Arm tap move',[map_state('absolute_armed','!(screen.absolute_armed ?? false)')],map_move_ready)
 arm['bindings']={'text':'(screen.absolute_armed ?? false) ? "Disarm tap move" : "Arm tap move"'}
 arm['visible_when']='machine.capabilities.move_absolute_xy == true'
 arm['a11y']['label']='Arm or disarm one tap to move'
 work_area=node('canvas',id='absolute_work_area',
                layout={'width':{'percent':100},'grow':1,'basis':0},
                a11y={'label':'XY work position preview'},enabled_when=f'({crosshair_ready}) && !({pending_move})',
                events={'activate':[map_state('absolute_tap_selected',tap_select),
                                    map_state('absolute_tap_valid',tap_ready),
                                    *[{**action,'if':'screen.absolute_tap_selected == true'}
                                      for action in [*select_target,*target_identity]],
                                    *[{**action,'if':'screen.absolute_tap_valid == true'} for action in submit_move],
                                    map_state('absolute_tap_valid','false'),map_state('absolute_tap_selected','false')]},
                draw=[{'kind':'rect','x':'=w * 0.04','y':'=h * 0.04','width':'=w * 0.92','height':'=h * 0.92','fill':'raised'},
                      *[{'kind':'line','points':[{'x':f'=w * {0.04+0.92*f:.2f}','y':'=h * 0.04'},{'x':f'=w * {0.04+0.92*f:.2f}','y':'=h * 0.96'}],'color':'grid','width':1} for f in (0.25,0.5,0.75)],
                      *[{'kind':'line','points':[{'x':'=w * 0.04','y':f'=h * {0.04+0.92*f:.2f}'},{'x':'=w * 0.96','y':f'=h * {0.04+0.92*f:.2f}'}],'color':'grid','width':1} for f in (0.25,0.5,0.75)],
                      map_line(x,y,tx,ty,move_reported,'accent'),
                      map_line(f'({x}) - 6',y,f'({x}) + 6',y,crosshair_ready),
                      map_line(x,f'({y}) - 6',x,f'({y}) + 6',crosshair_ready),
                      map_line(f'({tx}) - 6',ty,f'({tx}) + 6',ty,target_valid,'accent'),
                      map_line(tx,f'({ty}) - 6',tx,f'({ty}) + 6',target_valid,'accent')])
 map_missing=(f'!(({map_bounds}) ?? false) ? "No travel limits reported" : '
              f'!(({offset_known}) ?? false) ? "Work system not reported" : "No current XY position"')
 map_status=text('XY position unavailable',
                 f'({crosshair_ready}) ? concat("X ", text({map_position["x"]}.value), " · Y ", text({map_position["y"]}.value), " mm") : {map_missing}')
 target_status=text('Select a target on the map',f'({target_valid}) ? concat("Target X ", text(screen.absolute_x), " · Y ", text(screen.absolute_y), " mm") : "Select a target on the map"')
 map_preview_only=f'({crosshair_ready}) && (machine.capabilities.move_absolute_xy ?? false) == false'
 delivery_status=text('',f'({delivery} == "uncertain")'
                         ' ? "Move outcome uncertain"'
                         f' : ({delivery} == "not_sent") ? "Move not sent"'
                         f' : ({move_arrived}) ? "At requested position"'
                         f' : ({move_reported}) ? "Controller reports motion"'
                         f' : ({pending_move}) ? "Waiting for controller"'
                         f' : ({delivery} == "acknowledged") ? "Command acknowledged"'
                         f' : ({map_preview_only}) ? "Position preview only" : ""')
 delivery_status['visible_when']=f'{delivery} != "" || ({map_preview_only})'
 target_fields=[]
 for a in 'xy':
  key='absolute_entry_'+a
  limits=map_limits[a]
  draft='screen.draft_'+key
  field=node('number_input',id=key,min=-1000000,max=1000000,step=0.1,
             layout={'height':40,'grow':1,'basis':0,'shrink':0},
             a11y={'label':f'Target {a.upper()} in millimetres'},
             bindings={'value':f'({target_valid}) ? screen.absolute_{a} : {map_position[a]}.value'},
             enabled_when=f'({crosshair_ready}) && !({pending_move})',
             events={'change':[map_state('absolute_'+a,f'clamp({draft}, {limits}.min, {limits}.max)'),*target_identity]})
  target_fields.append(field)
 target_editor=node('container',children=target_fields,layout={'direction':'row','gap':6,'shrink':0},
                    visible_when=f'(screen.edit_target ?? false) && ({crosshair_ready})')
 for a in 'xy':
  other='y' if a=='x' else 'x'
  target_fields[0 if a=='x' else 1]['events']['change'].insert(0,map_state('absolute_'+other,
    f'({target_valid}) ? screen.absolute_{other} : {map_position[other]}.value'))
 target_entry=button('XY',[map_state('edit_target','!(screen.edit_target ?? false)')],crosshair_ready)
 target_entry['a11y']['label']='Edit target coordinates'
 page('absolute-move','Absolute move',[offset_status,map_status,target_status,delivery_status,arm,work_area,target_editor],'motion')
 page('zero-confirm','Set G54 origin',[note('Set the chosen G54 axes to zero at the current position. This changes machining coordinates.'),
      *[zero_origin('Zero G54 '+label,1,axes,offset_ready,family)
        for label,axes in [('X and Y',['x','y']),('Z',['z']),('X and Z',['x','z'])]]],'work-offset')
 probe_state=text('Probe signal unavailable',
                  'machine.probe == "triggered" ? "Probe triggered" : '
                  'machine.probe == "open" ? "Probe open" : "Probe signal unavailable"')
 probe_state['visible_when']=page_availability('probe')
 probe_z=text('Reported Z unavailable',axis_reading('z','Reported Z unavailable','Reported Z: '))
 page('probe','Probe and reference',[probe_state,probe_z,deepcopy(offset_status),
      nav('Inspect work systems','coordinate-systems'),req('Refresh controller status','refresh_status'),nav('Select work system','work-offset'),
      note('Probe updates depend on the controller and host input mapping. Use the machine’s reviewed routine for probing cycles.')],'motion')
 menu('tune','Tune job',[('Feed presets','feed',None),('Laser presets','speed','laser'),('Flow presets','flow','extruder'),('Temperatures','temperature','extruder'),('Fan','fan','fan'),('Live Z adjustment','babystep','printer')],'job')
 fan_count='(len(machine.devices.fan) ?? 0)'
 fan_link=next(action for action in pages['tune'] if action['text']=='Fan')
 fan_link['visible_when']=fan_count+' <= 1'
 fans_link=nav('Fans','fans');fans_link['id']='tune_fans_link';fans_link['visible_when']=fan_count+' > 1'
 switches_link=nav('Switches','switches');switches_link['id']='tune_switches_link';switches_link['visible_when']='(len(machine.devices.switch) ?? 0) > 0'
 at_fan=pages['tune'].index(fan_link)+1;pages['tune'][at_fan:at_fan]=[fans_link,switches_link]
 def unmapped():
  line=text('Some outputs are not mapped','concat(text(machine.devices.unmapped_count), " not mapped")')
  line['id']='unmapped_outputs';line['visible_when']='(machine.devices.unmapped_count ?? 0) > 0'
  return line
 page('fans','Fans',[unmapped(),device_rows('fan',255,'pwm',detail={'target':'fan.yaml','argument':'fan'})],'tune')
 page('switches','Switches',[unmapped(),device_rows('switch',1,'switch')],'peripherals')
 for target in ['feed','speed','flow']:
  reading='machine.overrides.'+target
  known=f'{reading}.validity == "known"'
  observed=text('Reported override unavailable',
                f'({known}) ? concat("Reported: ", text({reading}.value), "%") : "Reported override unavailable"')
  ready=override_ready(target)
  choices=[]
  for value in ((25,50,75,100) if target=='speed' else (50,75,100,110,125)):
   choice=button(f'{value}%', [{'kind':'machine_request','intent':{'kind':'set_override','target':target,'percent':value}}],
                 f'({ready}) && session.override_{target}_delivery != "pending" && !(({known}) && {reading}.value == {value})')
   choice['layout'].update(grow=1,basis=0)
   choices.append(choice)
  page(target,('Laser power scale' if target=='speed' else target.title()+' override'),
       [observed,node('container',children=choices,layout={'direction':'row','gap':4,'shrink':0}),
        note('Presets request a percentage. The displayed value updates when the controller reports it.')],'tune')
 live_z_idle=home_ready.replace('machine.capabilities.home', 'machine.capabilities.babystep')
 live_z_state='at(split(machine.machine_state ?? "", ":"), 0)'
 live_z_job=('(at(machine.capabilities, "babystep.during_job") ?? false) == true && '
             '(machine.job.state == "running" || machine.job.state == "paused") && '
             f'({live_z_state} == "Run" || {live_z_state} == "Hold" || '
             f'(machine.job.state == "paused" && {live_z_state} == "Idle"))')
 live_z_ready=(f'(machine.timestamp ?? 0) > 0 && machine.connection_state == "connected" && machine.capabilities.babystep == true && '
               f'{jog_axis_ready("z")} && (({live_z_idle}) || ({live_z_job}))')
 live_z_controls=[]
 for label,delta in [('Z −0.01 mm',-0.01),('Z +0.01 mm',0.01)]:
  action=button(label,[{'kind':'machine_request','intent':{'kind':'set_babystep','axis':{'expr':configured_axis('z')},'delta':delta}}],live_z_ready+' && session.live_z_delivery != "pending"')
  action['layout'].update(grow=1,basis=0)
  live_z_controls.append(action)
 page('babystep','Live Z adjustment',
      [text('Reported Z unavailable',f'{jog_axis_ready("z")} ? '
            f'concat("Reported Z: ", text({axis_measurement("z","value")}), " mm") : "Reported Z unavailable"'),
       text('Check clearance before stepping.',
            f'machine.capabilities.babystep != true ? "Live Z unsupported" : '
            f'!({jog_axis_ready("z")}) ? "Requires a current Z reading" : '
            f'!({live_z_ready}) ? "Live Z unavailable in this state" : "Check clearance before stepping."'),
       node('container',children=live_z_controls,layout={'direction':'row','gap':6,'shrink':0}),
       text('Total adjustment unavailable · reported Z may exclude it.'),
       text('Live Z scope',
            '(at(machine.capabilities, "babystep.during_job") ?? false) ? '
            '"Live Z during playback supported. A 0.01 mm step may leave reported Z unchanged." : '
            '"Idle only. A 0.01 mm step may leave reported Z unchanged."')],'tune')
 pages['babystep'][-1]['visible_when']='machine.capabilities.babystep == true'
 menu('temperature','Temperature controls',[('Hotend','hotend','extruder'),('Heated bed','bed','heated_bed')],'prepare')
 many_heaters='(len(machine.devices.hotend) ?? 0) > 1 || (len(machine.devices.heater) ?? 0) > 1'
 for action in pages['temperature']:
  if action.get('text') in ('Hotend','Heated bed'):
   action['visible_when']=f'!({many_heaters})'
   stem='hotend' if action['text']=='Hotend' else 'bed'
   action['asset']='icons/'+navigation_icon(stem)+'.png'
   def temperature(collection):
    return f'at(machine.{collection}, machine.interface_profile.{stem}_output ?? "")'
   def current(source):
    return f'{source}.validity == "known" && {source}.unit == "celsius" && {source}.value != null'
   measured,target=temperature('temperatures'),temperature('targets')
   # The link always names its heater; a missing target never hides a current measurement.
   action['bindings']={'text':(
    f'({current(measured)} && {current(target)}) ?? false ? concat("{action["text"]} ", text({measured}.value), " → ", text({target}.value), " °C") : '
    f'({current(measured)}) ?? false ? concat("{action["text"]} ", text({measured}.value), " °C") : '
    f'({measured}.validity ?? "") == "stale" ? "{action["text"]} · stale" : "{action["text"]} · no data"')}
 heaters_link=nav('Heaters','heaters');heaters_link['id']='heaters_link';heaters_link['visible_when']=many_heaters
 pages['temperature'].append(heaters_link)
 page('heaters','Heaters',[device_links('hotend','hotend.yaml'),device_links('heater','bed.yaml')],'temperature')
 fan_mapping='at(machine.fan_by_slot, parameters.fan)'
 fan_output=f'({fan_mapping}.id ?? (parameters.fan == "0" ? machine.interface_profile.fan_output : ""))'
 fan_unit=f'({fan_mapping}.unit ?? (parameters.fan == "0" ? machine.interface_profile.fan_unit : ""))'
 fan_context=f'concat(text(machine.session_id ?? 0), ":", {fan_output} ?? "")'
 for key,label,feature,outkey,presets,unit in [('hotend','Hotend','extruder','hotend_output',[0,170,190,200,210,220],'celsius'),('bed','Heated bed','heated_bed','bed_output',[0,40,50,60,80,100],'celsius'),('fan','Cooling fan','fan','fan_output',[0,25,50,75,100],'percent'),('spindle','Spindle','spindle','spindle_output',[0,500,1000,3000,6000],'rpm')]:
  outpath='machine.interface_profile.'+outkey
  unitpath='machine.interface_profile.'+key+'_unit' if key!='hotend' else 'machine.interface_profile.hotend_unit'
  if key=='bed':unitpath='machine.interface_profile.bed_unit'
  if key=='fan':outpath,unitpath=fan_output,fan_unit
  # A heater or spindle opened from its list names its own output; opened directly it is the profile's first.
  if key in ('hotend','bed','spindle'):
   # Screen parameters take listed values only, so the list passes the row number.
   chosen=f'at(machine.devices.{DEVICE_LIST[key]}_slot, parameters.device ?? "-1")'
   outpath=f'({chosen}.id ?? {outpath})'
   unitpath=f'(at(machine.device, {outpath} ?? "").unit ?? {unitpath})'
  guidance=[note('Only an explicitly configured host output mapping enables these controls. Check the material and rated limits.'),meter('Output mapping',outpath)]
  heater=key in ('hotend','bed')
  children=[] if heater else guidance
  preset_buttons=[]
  for value in presets:
   wire_unit='pwm' if key=='fan' else unit
   wire_value=round(value*255/100) if key=='fan' else value
   display_unit='%' if key=='fan' else '°C' if key in ['hotend','bed'] else unit
   b=req(('Off' if value==0 else str(value)+' '+display_unit),'set_output',output_id={'expr':outpath},value=wire_value,unit=wire_unit)
   b['enabled_when']='('+outpath+' ?? "") != "" && machine.capabilities.set_output == true && '+unitpath+' == '+json.dumps(wire_unit)
   if key=='hotend':b['enabled_when']+=f' && (({chosen}.active ?? true) == true)'
   delivery='output_zero_delivery' if wire_value==0 else 'output_setpoint_delivery'
   b['enabled_when']+=f' && (screen.{delivery} ?? "") != "pending"'
   if key=='fan':
    b['enabled_when']+=f' && screen.fan_context == {fan_context}'
    b['layout'].update(grow=1,basis=0,min_width=48)
   preset_buttons.append(b)
  if heater:
   for start in range(0,len(preset_buttons),3):
    group=preset_buttons[start:start+3]
    for preset in group:preset['layout'].update(grow=1,basis=0)
    children.append(node('container',children=group,layout={'direction':'row','gap':6,'shrink':0}))
   children.extend(guidance)
  elif key=='fan':
   guidance[1]['visible_when']=fan_count+' > 1'
   observed=f'at(machine.outputs, {fan_output})'
   readings=meter('Reported cooling',f'{observed}.validity == "known" && {observed}.unit == "pwm" ? concat(text(round({observed}.value * 100 / 255)), "%") : "Unavailable"',numeric=True)
   children=[readings,row(preset_buttons),*guidance]
  else:children.extend(preset_buttons)
  if key=='spindle':
   children.append(note('Normalized spindle mappings use fractions of the configured full-scale output, not RPM.'))
   for fraction in [0,0.1,0.25,0.5,0.75,1]:
    b=req(str(round(fraction*100))+' % spindle output','set_output',output_id={'expr':outpath},value=fraction,unit='normalized')
    b['enabled_when']='('+outpath+' ?? "") != "" && machine.capabilities.set_output == true && '+unitpath+' == "normalized"'
    delivery='output_zero_delivery' if fraction==0 else 'output_setpoint_delivery'
    b['enabled_when']+=f' && (screen.{delivery} ?? "") != "pending"'
    children.append(b)
  page(key,label,children,'temperature' if key in ['hotend','bed'] else 'peripherals')
 page('filament','Filament',filament_controls(firmware_check_available),'prepare')
 calibration_reference=text('Z reference unknown',
      f'{axis_reference("z")} == "known_homed" ? "Z referenced" : '
      f'{axis_reference("z")} == "known_unhomed" ? "Z not referenced" : "Z reference unknown"')
 page('leveling','Bed and calibration',[
      calibration_reference,nav('Reference axes','homing'),
      probe_state,nav('Probe observation','probe'),
      probe_z,nav('Live Z adjustment','babystep'),
      nav('Home Z offset','z-offset'),
      note('Use the machine’s verified probing routine to build or refresh a bed mesh.')],'prepare')
 menu('prepare','Prepare machine',[('Reference axes','homing',None),('Move axes','motion',None),('Temperature','temperature','extruder'),('Filament','filament','extruder'),('Bed / calibration','leveling','printer'),('Work origin','work-offset',None)])
 prepare_tool_link=nav('Tool selection','tools')
 if adaptive:
  prepare_tool_link['visible_when']='machine.capabilities.tool == true || machine.interface_profile.spindle == true'
  pages['prepare'].insert(2,prepare_tool_link)
 else:
  pages['prepare'].append(prepare_tool_link)
 menu('peripherals','Installed peripherals',[('Hotend','hotend','extruder'),('Heated bed','bed','heated_bed'),('Cooling fan','fan','fan'),('Spindle','spindle','spindle'),('Probe','probe','probe'),('Laser controls','laser-setup','laser'),('Pen / media','pen','plotter'),('Turning setup','turning','lathe')])
 many_spindles='(len(machine.devices.spindle) ?? 0) > 1'
 for at_spindle,action in enumerate(pages['peripherals']):
  if action.get('text')=='Spindle':
   action['visible_when']=f'({action.get("visible_when","true")}) && !({many_spindles})'
   spindles_link=nav('Spindles','spindles');spindles_link['id']='spindles_link';spindles_link['visible_when']=many_spindles
   pages['peripherals'].insert(at_spindle+1,spindles_link)
   page('spindles','Spindles',[device_links('spindle','spindle.yaml')],'peripherals')
   break
 tool_known='machine.connection_state == "connected" && machine.tool.validity == "known" && (machine.tool.value ?? -1) >= 0'
 tool_ready=f'({IDLE_WITHOUT_JOB}) && machine.capabilities.tool == true'
 tool_request_ready=f'({tool_ready}) && (session.{TOOL_DELIVERY_KEY} ?? "") != "pending"'
 tool_observation=text('Current tool unavailable',
                       f'(({tool_known}) ?? false) ? concat("Controller reports T", text(machine.tool.value)) : "Current tool unavailable"')
 tool_status=text('Tool selection unavailable',
                  '(machine.capabilities.tool ?? false) == false ? "Tool selection unavailable on this controller" : '
                  f'({tool_ready}) ? "Check the tool-change area before selecting" : "Wait for the controller to report Idle"')
 # One button per selectable tool; the machine reports how many there are.
 choice=button('Tool',[{'kind':'machine_request','intent':{'kind':'set_tool','tool':'$number'}}],
               f'({tool_request_ready}) && !(({tool_known}) && machine.tool.value == $item.value)')
 choice['id']='select_tool';choice['bindings']={'text':'$item.label'};choice['a11y']['label']='Select tool $index'
 choice['layout'].update(grow=1,basis=72,min_width=56);choice['repeat']={'items':'machine.devices.tool','max':16}
 tool_rows=[node('container',id='tool_buttons',children=[choice],layout={'direction':'row','wrap':True,'gap':6,'shrink':0})]
 page('tools','Tool selection',[tool_observation,tool_status,*tool_rows]+
      unavailable('Edit tool geometry / wear','Tool tables are maintained on the controller.'),'prepare')
 diagnostic_actions=[req('Refresh status','refresh_status'),nav('Connection','connection'),nav('Alarms','alarms')]
 diagnostic_actions[0]['text']='Refresh'
 for action in diagnostic_actions:action['layout'].update(grow=1,basis=0)
 diagnostic_voltage=meter('Voltage (V)','machine.power.voltage.value',numeric=True)
 diagnostic_voltage['children'][1]['bindings']['text']=host_measurement_text('machine.power.voltage','volt','V')
 diagnostic_readings=[meter('SD present','machine.sd_present'),meter('Network address','machine.network.ip'),
                      meter('Probe','machine.probe'),diagnostic_voltage]
 page('diagnostics','Machine diagnostics',[text('Waiting for state','(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for state" : text(machine.machine_state)'),
      node('container',children=diagnostic_actions,layout={'direction':'row','gap':6,'shrink':0}),
      *diagnostic_readings,nav('Axis observations','axis-info'),nav('Detect machine','discovery')],'settings')
 axis_readings=[]
 for axis in JOG_AXES:
  position=meter(axis.upper()+' machine','machine.machine_axes.'+axis+'.value',numeric=True)
  position['children'][1]['bindings']['text']=axis_reading(axis,'Unavailable',space='machine_axes')
  reference=axis_reference(axis)
  reference_status=(
      f'{reference} == "known_homed" ? "Homed" : '
      f'{reference} == "known_unhomed" ? "Not referenced" : "Reference unknown"')
  homed=text('Reference unknown',reference_status);homed['style'].update(text_role='caption',foreground='muted')
  position['children'].append(homed)
  position['layout'].update(grow=1,basis=0,min_width=0,justify='center',padding={'top':8,'right':5,'bottom':8,'left':6})
  for line in position['children']:line.update(wrap='none',max_lines=1)
  position['visible_when']=(family_page_availability(family,'jog-'+axis) or 'true') if axis in 'xyz' else f'(machine.axis_slots.{axis.upper()}.id ?? "") != ""'
  axis_readings.append(position)
 axis_tiles=node('container',children=axis_readings,
      layout={'direction':'row','wrap':True,'align':'stretch','gap':6,'grow':1,'basis':0,'min_height':44,'shrink':0})
 axis_warning=position_freshness_callout(text, (
  axis_measurement(axis,'validity','machine_axes') for axis in 'xyz'
 ))
 page('axis-info','Axis positions',[axis_warning,axis_tiles,req('Refresh','refresh_status')],'diagnostics')
 menu('settings','Settings and information',[('Connection','connection',None),('Detect machine','discovery',None),('Interface preferences','preferences',None),('Tools and coordinates','machine-settings',None),('Manual console','console',None),('Diagnostics','diagnostics',None),('About this structure','about',None)])
 jog_step_choices=numeric_presets([0.01,0.1,1,10],'jog_step','mm',54)
 for choice in jog_step_choices['children']:
  choice['layout'].update(grow=1,basis=0)
 page('preferences','Interface preferences',[
  meter('Exact preset (mm)','session.jog_step'),
  text('Use in Exact · X, Y or Z'),
  jog_step_choices,
  text('Draft only. Fixed steps stay unchanged.'),
  {**button('Test feedback tone',[{'kind':'play_sound','tone':{'frequency_hz':600,'duration_ms':70}}]),'asset':'icons/volume.png'},
 ],'settings')
 config_readback=nav('Detected hardware','discovery')
 config_readback['a11y']['label']='Open machine configuration readback'
 page('machine-settings','Tools and coordinates',[
  note('Change settings through controller maintenance. Then read the configuration again.'),
  config_readback,nav('Tool selection','tools'),nav('Work coordinates','work-offset'),
 ],'settings')
 # Dedicated manufacturing task flows retain their own language and sequence.
 menu('stock','Stock and workholding',[('Reference machine','homing',None),('Choose tool','tools',None),('Set work origin','work-offset',None),('Inspect probe','probe',None),('Choose program','jobs',None)])
 def drawing_position():
  # Report work coordinates only. A drawing transformation is not available here.
  x=axis_reading('x','X unavailable','X ',space='work_axes',required_state=offset_known)
  y=axis_reading('y','Y unavailable','Y ',space='work_axes',required_state=offset_known)
  return text('Drawing coordinates unavailable',
              f'(({offset_known}) ?? false) ? concat("Work ", {WCS_NAME}, " · ", ({x}), " · ", ({y})) : "Work system unavailable"')
 page('pen','Pen and media',[text('Pen assignments not reported.'),drawing_position(),note('Load and secure sheet / roll; check pen clearance before motion.'),nav('Jog pen carriage','motion'),nav('Set drawing origin','work-offset'),nav('Tool numbers','tools')]+unavailable('Pen up / down','Servo or switch mapping is installation-specific. No unverified pin, angle or M-code is guessed.'),'media')
 menu('media','Media setup',[('Align media','media-load',None),('Pen setup','pen',None),('Inspect drawing origin','coordinate-systems',None),('Select work system','work-offset',None),('Drawing speed','feed',None),('Choose plot','jobs',None)])
 page('media-load','Align media',[text('Manual alignment · no crop-mark sensor control'),drawing_position(),note('1. Load sheet or roll. 2. Align and clamp. 3. Raise pen with the machine-approved control. 4. Set drawing origin.'),nav('Move carriage','motion'),nav('Set origin','work-offset')]+unavailable('Automatic crop-mark alignment','No vision or registration-cycle capability is configured.'),'media')
 menu('laser-setup','Laser setup',[('Enclosure status','laser-material',None),('Focus / Z','laser-focus',None),('Set origin','work-offset',None),('Feed override','feed',None),('Select file','jobs',None)])
 page('laser-material','Enclosure status',[meter('Door observation','machine.door'),note('Check material suitability, extraction, cooling and enclosure interlocks. An unknown door observation is not a closed-door indication.')]+unavailable('Test fire / laser power','Manual firing requires a dedicated reviewed laser authority and output policy; this package deliberately has no firing command.'),'laser-setup')
 page('laser-focus','Focus setup',[text('Autofocus and framing unavailable'),
      nav('Jog focus Z','jog-z'),nav('Set Z work origin','zero-confirm')],'laser-setup')
 menu('turning','Turning setup',[('X · Radial','jog-x',None),('Z · Longitudinal','jog-z',None),('Workpiece origin','work-offset',None),('Tool selection','tools',None),('Spindle','spindle',None)])
 # Family-specific root menus and legacy hierarchy, with all extensions reachable.
 if family=='marlin':
  menu('main','Main',[
   ('Choose file','jobs',None),('Temperature','temperature',None),('Tune','tune',None),
   ('Filament settings','filament',None),('Motion','motion',None),('Info screen','home',None),
   ('Configuration','configuration',None),
  ])
  menu('configuration','Configuration',[('Advanced settings','advanced',None),('Machine detection','discovery',None),('UI preferences','preferences',None),('More controls','extensions',None)],'main')
  menu('advanced','Advanced settings',[('Tools and coordinates','machine-settings',None),('Work coordinates','work-offset',None),('Diagnostics','diagnostics',None)],'configuration')
  page('home','Info screen',status[:4]+[nav('Click / Main menu','main'),nav('Tune','tune'),nav('Stop','stop')]); parents['motion']='main';parents['temperature']='main'
 elif family=='smoothie-glcd':
  menu('main','Main menu',[('Watch','home',None),('Choose file','jobs',None),('Jog','jog-increment',None),('Prepare','prepare',None),('Extruder','filament',None),('Custom · empty','custom',None),('Configure','settings',None),('Probe','probe',None),('More controls','extensions',None)])
  page('home','Watch',status[:4]+[nav('Main menu','main'),nav('Abort…','cancel-confirm')])
  page('jog-increment','Jog increment',[button(str(s)+' mm',[{'kind':'set_state','scope':'session','key':'jog_step','value':s},{'kind':'navigate','target':'motion.yaml','mode':'push'}]) for s in [10,1,0.1,0.01]],'main'); parents['motion']='jog-increment'
  page('custom','Custom menu',unavailable('Machine custom macros','Original GLCD custom commands depend on local configuration. Add reviewed typed actions instead of importing arbitrary command strings.'),'main')
 elif family=='prusa':
  menu('control','Control',[('Move axis','motion',None),('Temperature','temperature',None),('Fan','fan',None),('Calibration and tests','leveling',None)],'home')
  move,temperature,fan,calibration=pages['control']
  thermal_heading=note('Temperature and fan')
  thermal_routes=(family_page_availability(family,key) or 'true' for key in ('temperature','fan'))
  thermal_heading['visible_when']=' || '.join(f'(({condition}) ?? false)' for condition in thermal_routes)
  calibration_heading=note('Calibration')
  calibration_heading['visible_when']=family_page_availability(family,'leveling') or 'true'
  pages['control']=[note('Motion'),move,thermal_heading,temperature,fan,calibration_heading,calibration]
  menu('info','Info',[('Sensor info','diagnostics',None),('Machine profile','discovery',None)],'home')
  menu('home','Home',[('Choose file','jobs',None),('Preheat','temperature',None),('Filament','filament',None),('Control','control',None),('Settings','settings',None),('Info','info',None),('Tune','tune',None),('More controls','extensions',None)])
 elif family=='printer':menu('home','Printer dashboard',[('Choose file','jobs',None),('Prepare','prepare',None),('Temperatures','temperature',None),('Filament','filament',None),('Current print','job',None),('Tune','tune',None),('Settings','settings',None),('More controls','extensions',None)])
 elif family=='cnc':menu('home','CNC operating modes',[('POSITION','status',None),('SETUP','stock',None),('JOG','motion',None),('AUTO / programs','jobs',None),('TOOLS / offsets','tools',None),('SPINDLE','spindle',None),('DIAGNOSTICS','diagnostics',None),('EXTENSIONS','extensions',None)])
 elif family=='lathe':menu('home','Lathe operating modes',[('POSITION X / Z','status',None),('MANUAL / SETUP','turning',None),('PROGRAM','jobs',None),('TOOL / OFFSETS','tools',None),('SPINDLE','spindle',None),('DIAGNOSTICS','diagnostics',None),('EXTENSIONS','extensions',None)])
 elif family=='plotter':menu('home','Plot workflow',[('1 · Media setup','media',None),('2 · Pen and origin','pen',None),('3 · Select drawing','jobs',None),('4 · Plot / pause','job',None),('Speed','feed',None),('Settings','settings',None),('More controls','extensions',None)])
 elif family=='laser':menu('home','Laser workflow',[('1 · Material / enclosure','laser-material',None),('2 · Focus / origin','laser-setup',None),('3 · Select artwork','jobs',None),('4 · Run / pause','job',None),('Speed','feed',None),('Diagnostics','diagnostics',None),('More controls','extensions',None)])
 else:
  menu('home','Universal workspace' if structure=='workspace' else 'Machine dashboard',[('Status','status',None),('Jobs','jobs',None),('Prepare printer','prepare','printer'),('CNC setup','stock','cnc'),('Laser setup','laser-setup','laser'),('Plotter media','media','plotter'),('Turning setup','turning','lathe'),('Move','motion',None),('Peripherals','peripherals',None),('Detect machine','discovery',None),('Settings','settings',None)])
  pages['home'].insert(0,meter('Machine','machine.machine_state'));pages['home'].insert(1,nav('Active job','job'))
 menu('extensions','More controls',[('Status','status',None),('Jobs','jobs',None),('All preparation','prepare',None),('Motion / offsets','motion',None),('Installed peripherals','peripherals',None),('Tune','tune',None),('Settings','settings',None)])
 helpers={name:globals()[name] for name in ['node','text','nav','button','req','note','meter','row','input_field','state_button','numeric_presets','jog_button']}
 helpers.update(tool_ready=tool_request_ready,tool_known=tool_known,offset_ready=offset_ready,offset_known=offset_known,
                axis_reading=axis_reading,axis_reference=axis_reference,axis_measurement=axis_measurement,
                jog_unavailable_reason=jog_unavailable_reason,linear_move_ready=f'({JOG_READY}) && ({jog_axis_ready(None)})',
                zero_origin=zero_origin)
 availability=lambda key: family_page_availability(family,key)
 helpers['availability']=availability
 helpers['axis_available']=lambda axis: availability('jog-'+axis)
 helpers['work_system_name']=WCS_NAME
 helpers['reviewed_job_matches']=reviewed_job_matches
 helpers['position_freshness_callout']=lambda fields: position_freshness_callout(text, fields)
 helpers['host_measurement_text']=host_measurement_text
 inspection_guides=enhance_family(family,title,pages,titles,parents,helpers,availability)
 # Capture the destination on navigation. A later fixture change must never
 # redirect an open confirmation to another system.
 def origin_links(focus):
  for index in range(1,10):
   code=str(53+index) if index<=6 else f'59.{index-6}'
   link=nav(f'Set G{code} origin…','zero-confirm' if index==1 else 'zero-g'+code.replace('.','-'))
   if focus:
    link['text']=link['a11y']['label']=f'Set G{code} Z origin…'
    link['events']['activate'][0]['arguments']={'scope':'z'}
   link['visible_when']=f'(({offset_known}) ?? false) && machine.work_offset.value == {index}'
   yield link
 for route in ('work-offset','laser-focus'):
  if route not in pages:continue
  for index,item in enumerate(pages[route]):
   if item.get('text') in ('Set G54 origin…','Set Z work origin'):
    pages[route][index:index+1]=list(origin_links(route=='laser-focus'))
    break
 pages['zero-confirm'].insert(0,deepcopy(offset_status))
 parameters, legacy_routes=add_parametric_pages(pages,titles,availability)
 parameters['fan']=(
  {'fan':{'values':[str(index) for index in range(32)],'default':'0'}},
  f'({fan_output} ?? "") == "" || (at(machine.fan_by_slot, "1").id ?? "") == "" ? "Cooling fan" : concat("Cooling fan · ", {fan_output})',
  availability('fan'),
 )
 for link in pages['fan']:
  if link.get('text')=='Numeric setpoint':
   link['visible_when']='parameters.fan == "0"'
 parameters['jog-axis'][0]['entry']={'values':['steps','exact','preset'],'default':'steps'}
 for movement_key,axes in (('jog-axis',JOG_AXES),('move-axis',AXES)):
  jog_availability=' : '.join(
   f'parameters.axis == "{axis}" ? ({availability("jog-"+axis) or "true"})' for axis in axes)
  arguments,title_binding,_=parameters[movement_key]
  parameters[movement_key]=(arguments,title_binding,jog_availability+' : false')
 observation_key='observe-axis'
 titles[observation_key], observation_title, pages[observation_key]=axis_observation_template(helpers)
 parameters[observation_key]=(
  {'axis':{'values':list(AXES),'default':'x'}},
  observation_title,
  ' || '.join('(parameters.axis == "'+axis+'" && ('+availability('observe-'+axis)+'))' for axis in AXES),
 )
 settings_links=pages['settings']
 connection_link=next(item for item in settings_links if item.get('text')=='Connection')
 settings_links.remove(connection_link)
 health=nav('Health','health-center')
 health['a11y']['label']='Machine health'
 interfaces=nav('Interface','shared/device-v1/responsive/interfaces')
 interfaces['a11y']['label']='Choose interface'
 wifi=nav('Wi-Fi','shared/device-v1/responsive/wifi')
 wifi['a11y']['label']='Wi-Fi setup'
 for item in (health,connection_link,interfaces,wifi):
  item['layout'].update(grow=1,basis=0)
 ethernet=nav('Ethernet','shared/device-v1/responsive/ethernet')
 ethernet.update(id='ethernet-settings',visible_when='capabilities.target_pi ?? false')
 login=nav('Raspberry Pi Login','shared/device-v1/responsive/raspberry-login')
 login.update(id='raspberry-login-settings',visible_when='capabilities.target_pi ?? false')
 health_links=node('container',children=[health,connection_link],layout={'direction':'row','gap':6,'shrink':0})
 panel_links=[
  node('container',children=[interfaces,wifi],layout={'direction':'row','gap':6,'shrink':0}),
  nav('Display and sound','shared/device-v1/responsive/display-settings'),
  nav('Input capabilities','shared/device-v1/responsive/input-capabilities'),
  ethernet,login,nav('Special presses','shared/gestures-v1/settings')]
 if adaptive:
  pages['settings']=[note('Connection and health'),health_links,note('Panel and network'),*panel_links,
                     note('Service and reference'),*settings_links]
 else:
  pages['settings']=[health_links,*panel_links,*settings_links]
 output=OUTPUT_ROOT/family;output.mkdir(parents=True,exist_ok=True)
 # The folder is the inventory (plan U9): package.yaml lists no files and carries no hashes.
 def write_file(name,data,media='application/yaml'):
  write_generated(output/name, data)
 write_file('interface.yaml',yaml({'schema_version':'0.1','id':family,'title':title,'description':INTERFACE_DESCRIPTIONS[family]})+'\n','application/vnd.smoothie-control.interface+yaml')
 # No remote/vendor assets: bundle the existing licensed Tabler icon set.
 write_file('theme.yaml',(PROJECT/'themes'/f'{theme_name}.yaml').read_bytes())
 def make_root(key,compact=False,wide=False,micro=False,version_children=None,version_title=None,semantic_fallback=False,short_jog=False,short_round=False,short_home=False,short_map=False,short_job_review=False,motion_roomy=False):
  source_children=adaptive_compact_home(family,helpers,detailed=semantic_fallback) if adaptive and key=='home' and compact and version_children is None else pages[key] if version_children is None else version_children
  children=json.loads(json.dumps(source_children)); serial=0
  if key in ('laser-setup','media') and not compact and not micro and version_children is None:
   for action in children:
    if action.get('kind')=='button':
     action['layout'].update(grow=1,min_height=action['layout']['height'],max_height=64)
  if key=='homing' and not micro and version_children is None:
   for axis,reference_row in zip('XYZ',children[1:4]):
    readback=reference_row['children'][0]
    readback['text']=f'{axis} reference unknown'
    readback['bindings']['text']=readback['bindings']['text'].replace(
        ' not referenced',' unreferenced')
    readback['style']['text_role']='caption'
  jog_workspace=key=='jog-axis' and version_title is None
  if jog_workspace:
   exact_axes=[]
   for axis in JOG_AXES:
    choice=button(axis.upper(),[{'kind':'navigate','target':'jog-axis.yaml','mode':'replace',
                               'arguments':{'axis':axis,'entry':'exact'}}],f'parameters.axis != "{axis}"')
    choice['a11y']['label']='Exact '+axis.upper()
    choice['a11y']['disabled_reason']='Already editing '+axis.upper()+'.'
    choice['visible_when']=availability('jog-'+axis) or 'true'
    choice['layout'].update(grow=1,basis=0,min_width=44,height=36)
    exact_axes.extend(marked_choice(choice,f'parameters.axis == "{axis}"'))
   selector=row(exact_axes)
   selector['visible_when']='screen.precise_jog ?? (parameters.entry != "steps")'
   children.insert(0,selector)
   # Enter a fresh editor so a prior text buffer cannot mask the new draft.
   preset=nav('Draft preset','jog-axis')
   preset['events']['activate'][0].update(mode='replace',arguments={'axis':{'expr':'parameters.axis'},'entry':'preset'})
   preset['bindings']={'text':'concat("Use +", text(session.jog_step ?? 0.1), " mm")'}
   preset['visible_when']='(screen.precise_jog ?? (parameters.entry != "steps")) && (parameters.axis == "x" || parameters.axis == "y" || parameters.axis == "z")'
   children.append(preset)
  if key in ('absolute-move','health-center','job-recovery','cancel-confirm','stop'):wide=False
  if key=='absolute-move':
   _, _, target, delivery, arm_control, map_canvas, exact_editor=children
   position=text('XY unavailable',f'({crosshair_ready}) ? concat(({map_current}) ? "" : "Last ", {WCS_NAME}, '
                 f'" · X", text({map_position["x"]}.value), " Y", text({map_position["y"]}.value), " mm") : "XY unavailable"')
   position.update(max_lines=1,overflow='ellipsis')
   position['visible_when']=crosshair_ready
   target['visible_when']=target_valid
   target.update(max_lines=1,overflow='ellipsis')
   if compact:arm_control['layout']['height']=24
   map_canvas['layout']['min_height']=24
   unavailable=text('XY position unavailable',
                    f'!({map_bounds}) ? "XY travel limits missing" : !(({offset_known}) ?? false) ? "Work system unknown" : "Refresh XY position"')
   unavailable['visible_when']=f'!({crosshair_ready})'
   xy_inline=(compact or micro) and not short_map
   if xy_inline:
    # The 240 px round footer holds three words: exact entry sits beside the tap control.
    inline_entry=json.loads(json.dumps(target_entry))
    inline_entry['layout'].update(grow=1,basis=0,height=24)
    arm_control['layout'].update(grow=2,basis=0)
    controls_row=node('container',children=[arm_control,inline_entry],layout={'direction':'row','gap':4,'shrink':0})
    children=[unavailable,map_canvas,controls_row,target,delivery,exact_editor] if micro else [
              position,unavailable,target,delivery,controls_row,map_canvas,exact_editor]
   else:
    # Readings beside the tap control: the map keeps the height.
    readings=node('container',children=[position,unavailable,target,delivery],
                  layout={'direction':'column','gap':2,'grow':1,'basis':0,'min_width':0})
    arm_control['layout'].update(width=220,shrink=0)
    status_row=node('container',children=[readings,arm_control],
                    layout={'direction':'row','align':'center','gap':8,'shrink':0})
    children=[status_row,map_canvas,exact_editor]
  if jog_workspace:
   compact=True
   wide=False
  if key=='motion' and compact:
   axis_links=children[:len(JOG_AXES)]
   for axis,link in zip(JOG_AXES,axis_links):
    link['text']=axis.upper()
    link['layout'].update(grow=1,basis=0)
   axis_rows=[node('container',children=axis_links[:3],layout={'direction':'row','gap':4,'shrink':0}),
              node('container',children=axis_links[3:],layout={'direction':'row','gap':4,'shrink':0},
                   visible_when=' || '.join('(('+family_page_availability(family,'jog-'+a)+') ?? false)' for a in JOG_AXES[3:]))]
   children=[*axis_rows,*children[len(JOG_AXES):]]
  if compact and key=='home' and family in ('printer','cnc','laser','plotter','lathe'):
   state=text('Waiting for state','(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for state" : text(machine.machine_state)')
   state.update(max_lines=1,overflow='ellipsis')
   children=[state]+children[1:]
  if key=='job-review':
   review_start=next(child for child in children if child.get('id')=='review-start')
   children.remove(review_start)
   review_start['text']='Start'
   if short_job_review:
    choose_file=children[0]
    empty_selection=choose_file['visible_when']
    missing_file=text('No file selected')
    missing_file['layout'].update(grow=1,basis=0)
    choose_file['layout']['width']=160
    children[0]=node('container',children=[missing_file,choose_file],
                     layout={'direction':'row','align':'center','gap':8,'shrink':0},
                     visible_when=empty_selection)
    children[1]['children'][0]['visible_when']=f'!({empty_selection})'
    # Keep controller warnings visible when an empty job is not reported idle.
    children[2]['visible_when']=f'!(({empty_selection}) && machine.job.state == "idle")'
  # Explicitly frame the large layout as simultaneous status + task workspace.
  if short_map:
   map_canvas['layout']={'grow':1,'basis':0}
   arm_control['layout'].pop('width',None)
   arm_control['layout'].update(grow=1,basis=34,min_height=34)
   controls=node('container',children=[position,unavailable,target,delivery,arm_control,exact_editor],
                 layout={'direction':'column','width':200,'shrink':0,'gap':4,'overflow':'scroll'})
   content=node('container',children=[map_canvas,controls],
                layout={'direction':'row','align':'stretch','gap':6,'grow':1,'basis':0,'overflow':'clip'})
  elif wide:
   if key=='home':
    # The sidebar already shows the machine state: the task pane keeps only the destinations and live values.
    children=[child for child in children if 'MACHINE STATE' not in json.dumps(child)]
   if key=='status':
    # The sidebar already shows state, job and progress: the task pane keeps the positions.
    children=[child for child in children if not (child.get('kind')=='text' and 'machine_state' in json.dumps(child))]
    for child in children:
     if child.get('layout',{}).get('wrap'):
      child['children']=[tile for tile in child['children'] if 'machine.job.' not in json.dumps(tile)]
   task=node('container',children=children,layout={'direction':'column','gap':8,'grow':1,'basis':0,'overflow':'scroll'})
   destinations=('job','axis-info','motion','settings')
   sidebar=node('container',children=deepcopy(status[:4])+section_menu_links(key,parents,destinations),layout={'direction':'column','width':260,'shrink':0,'gap':6,'overflow':'scroll'},style={'background':'surface','radius':8})
   columns=[sidebar,section_divider(),task]
   content=node('container',children=columns,layout={'direction':'row','gap':14,'grow':1,'basis':0,'overflow':'clip'})
  else:
   content=node('container',children=children,layout={'direction':'column','gap':4 if compact or key=='home' else 12,'grow':1,'basis':0,'overflow':'scroll'},style={'background':'transparent'})
  if key=='about':
   (task if wide else content)['a11y']={'label':'Interface research references','role':'region'}
  back=button('Back',[{'kind':'back'}] if key!='home' else [],None if key!='home' else 'false')
  stop=nav('Stop','stop') if key!='stop' else req('Stop','stop')
  if key=='stop':stop['a11y']['label']='Send stop now'
  setup=nav('Settings','settings');setup['a11y']['label']='Interface settings and machine health'
  footer_buttons=[setup,stop] if key=='home' else [back,stop]
  if key=='job-review':footer_buttons.insert(1,review_start)
  if jog_workspace:
   precise=button('Exact',[map_state('precise_jog','!(screen.precise_jog ?? (parameters.entry != "steps"))')])
   precise['id']='jog_distance_mode'
   precise['bindings']={'text':'(screen.precise_jog ?? (parameters.entry != "steps")) ? "Steps" : "Exact"'}
   precise['a11y']={'description':'Switch between signed jog steps and exact distance entry.'}
   footer_buttons.insert(1,precise)
  if key=='motion' and motion_roomy:
   axis_options=[(axis,availability('jog-'+axis) or 'true') for axis in JOG_AXES]
   axis_choice=' : '.join(f'({condition}) ? "{axis}"' for axis,condition in axis_options)+' : "x"'
   available=' || '.join(f'({condition})' for _,condition in axis_options)
   selected_y='(screen.motion_xy_wheel.axis_sel ?? 0) == 1'
   axis_choice=f'{selected_y} ? "y" : ({axis_choice})'
   available=f'{selected_y} ? ({availability("jog-y") or "true"}) : ({available})'
   exact=button('Exact',[{'kind':'navigate','target':'jog-axis.yaml','mode':'push',
                          'arguments':{'axis':{'expr':axis_choice},'entry':'exact'}}],available)
   exact['bindings']={'text':f'{selected_y} ? "Exact Y" : "Exact"'}
   exact['a11y'].update(label='Exact move',disabled_reason='No configured axis available for entry.')
   footer_buttons.insert(1,exact)
  if key=='motion' or jog_workspace:
   absolute=nav('XY map','absolute-move')
   absolute['a11y']['label']='Absolute move'
   footer_buttons.insert(-1,absolute)
  if key=='absolute-move':footer_buttons[1:1]=json.loads(json.dumps([confirm_move] if xy_inline else [target_entry,confirm_move]))
  if key=='homing':footer_buttons.insert(1,json.loads(json.dumps(refresh_reference)))
  footer=row(footer_buttons);footer.setdefault('style',{})['background']='transparent';footer['layout'].update(height=28 if compact else 32 if key=='home' else 40,wrap=False)
  if key=='absolute-move':footer['layout']['gap']=2
  for b in footer['children']:
   b['layout'].update(grow=1,basis=0,height=28 if compact else 32 if key=='home' else 40)
   if key in ('home','absolute-move'):b['style']['text_role']='caption'
   if key in ('motion','homing') and not micro:
    b.update(wrap='none',max_lines=1,text_align='center')
    b['style']['text_role']='caption'
  heading_title=(version_title or titles[key])
  if key=='home':heading_title={'universal':'Universal','universal-small':'Universal','universal-large':'Workspace','printer':'Printer','cnc':'CNC','laser':'Laser','plotter':'Plotter','lathe':'Lathe','marlin':'Info screen','smoothie-glcd':'Watch','prusa':'Prusa'}[family] if version_title is None else version_title
  long_heading=not compact and len(heading_title)>=20
  if key=='about':
   heading_title={'marlin':'About Marlin','universal-large':'About Workspace'}.get(family,heading_title)
  if key=='machine-settings':
   heading_title='Tools and coordinates'
  heading=text(heading_title);heading.update(max_lines=1 if micro else 3 if long_heading else 2,overflow='ellipsis')
  if key=='job-review':
   # The file is named once, on the first line of the page.
   heading.update(text='Review job',max_lines=1)
  if key=='absolute-move' and micro:
   # The top chord of a 240 px circle holds about sixteen characters.
   heading['bindings']={'text':f'({crosshair_ready}) ? concat("X", text({map_position["x"]}.value), " Y", text({map_position["y"]}.value)) : "XY map"'}
  heading['layout'].update(shrink=1,min_width=116 if long_heading else 0)
  heading['style']['background']='transparent'
  # The title names the configured machine, not the interface set: a CNC router shown through the printer set reads "CNC".
  if key=='home' and adaptive and version_title is None:
   flags=['printer','cnc','laser','plotter','lathe']
   pair=' || '.join('(machine.interface_profile.'+a+' == true && machine.interface_profile.'+b+' == true)' for i,a in enumerate(flags) for b in flags[i+1:])
   title_expr='('+pair+') ? "Hybrid" : '+''.join('machine.interface_profile.'+f+' == true ? "'+name+'" : ' for f,name in zip(flags,['Printer','CNC','Laser','Plotter','Lathe']))+'"'+(heading_title if not adaptive else 'Universal')+'"'
   heading['bindings']={'text':title_expr}
  if key in parameters:
   heading['bindings']={'text':parameters[key][1]}
  if jog_workspace:
   def position_label(axis):
    measurement=axis_measurement(axis,"value")
    rotary_position,_=rotary_jog_context(axis)
    if axis in 'abc':
     return (f'{axis_measurement(axis,"unit")} == "degree" ? '
             f'(at(machine.capabilities, "jog.rotary") != true ? "Rotary jog unavailable" : '
             f'{rotary_position}.validity != "known" || {rotary_position}.observed_at != machine.timestamp ? "No current angle" : '
             f'concat(text({rotary_position}.value ?? "—"), " °")) : ')
    return ''
   positions=' : '.join(
    f'parameters.axis == "{axis}" ? ({position_label(axis)}({axis_measurement(axis,"validity")} ?? "") != "known" ? "No position" : '
    f'({axis_measurement(axis,"unit")} ?? "") != "mm" ? "Unsupported axis units" : '
    f'concat(text({axis_measurement(axis,"value")} ?? "—"), " mm"))' for axis in JOG_AXES)
   jog_status=(
           f'!({NO_ACTIVE_JOB}) ? "Job active" : '
           '(machine.timestamp ?? 0) == 0 ? "No status yet" : '
           '(machine.capabilities.jog ?? false) == false ? "Jog not permitted" : '
           f'{STATUS_STALE} ? "Status stale" : '
           '((machine.machine_state ?? "") != "Idle" && (machine.machine_state ?? "") != "Jog") ? "Wait for Idle" : '
           f'({positions} : "No position")')
   heading['bindings']['text']=f'concat(({parameters[key][1]}), " · ", ({jog_status}))'
  # Use the same task symbol on the entry control and its destination.
  section_icon=navigation_icon(key)
  if section_icon=='chevron-right':section_icon='folder'
  header_children=[]
  if key.startswith('override-'):
   for override,asset in (('feed','gauge'),('flow','droplet'),('speed','flame')):
    header_children.append(node('icon',asset=f'icons/{asset}.png',
       visible_when=f'parameters.override == "{override}"',
       layout={'width':12 if micro else 20 if compact else 24,
               'height':12 if micro else 20 if compact else 24,'shrink':0},
       style={'foreground':'accent','background':'transparent'}))
  elif not micro:
   icon=node('icon',asset='icons/'+section_icon+'.png',layout={'width':20 if compact else 24,'height':20 if compact else 24,'shrink':0},style={'foreground':'accent','background':'transparent'})
   if key in parameters:
    # Icon renderers paint the asset. The engine uses bound text as its accessible label.
    icon['bindings']={'text':parameters[key][1]}
   else:
    icon['a11y']={'label':titles[key]}
   header_children.append(icon)
  header_layout={'direction':'row','align':'center','justify':'center','gap':6,'height':'auto','shrink':0}
  if not micro:header_layout['min_height']=20 if compact else 34
  header=node('container',children=header_children+[heading],layout=header_layout,style={'background':'transparent'})
  root=node('container',children=[header,content,footer],layout={'direction':'column','width':{'percent':100},'height':{'percent':100},'gap':3 if compact else 8,'padding':3 if compact else 10},style={'background':'background'})
  if key in ('motion','homing') and compact and not micro:
   header['children']=[heading]
   root['layout']['padding']={'top':5,'right':3,'bottom':14,'left':3}
  if key in OUTPUT_DELIVERY_ROUTES:
   root['children'].insert(1,output_delivery_status(helpers))
  if key in ('override-overview','override-adjust'):
   root['children'].insert(1,override_delivery_status(helpers))
  if key in Z_DELIVERY_KEYS and version_title is None:
   root['children'].insert(1,request_delivery_status(helpers,'session.'+Z_DELIVERY_KEYS[key]))
  if key=='homing' and version_title is None:
   root['children'].insert(1,request_delivery_status(helpers,'session.'+REFERENCE_DELIVERY_KEY))
  if key in TOOL_DELIVERY_ROUTES and version_title is None:
   root['children'].insert(1,request_delivery_status(helpers,'session.'+TOOL_DELIVERY_KEY))
  if key in COORDINATE_DELIVERY_ROUTES and version_title is None:
   coordinate_status=request_delivery_status(helpers,'session.'+COORDINATE_DELIVERY_KEY)
   delivery_visible=coordinate_status['visible_when']
   delivery_text=coordinate_status['bindings']['text']
   unsupported='Zero unsupported' if key in ('zero-confirm','zero-work-origin') else 'Selection unsupported'
   blocked_reason=(
                   '(machine.timestamp ?? 0) <= 0 ? "Wait for status" : '
                   'machine.machine_state == "Alarm" ? "Review alarm" : '
                   f'!({NO_ACTIVE_JOB}) ? "Job active" : '
                   f'(machine.capabilities.work_offset ?? false) != true ? "{unsupported}" : '
                   f'{STATUS_STALE} ? "Status stale" : '
                   f'(machine.machine_state ?? "") != "Idle" ? "Wait for Idle" : "{unsupported}"')
   coordinate_status['bindings']['text']=f'({delivery_visible}) ? ({delivery_text}) : ({blocked_reason})'
   coordinate_status['visible_when']=f'({delivery_visible}) || !(({offset_ready}) ?? false)'
   root['children'].insert(1,coordinate_status)
  if key in PLAYBACK_ROUTES and version_title is None:
   # Delivery describes a request. Only an observed state belongs in the heading.
   subject=heading_title.removesuffix(' monitor')
   heading['bindings']={'text':(
       f'(machine.timestamp ?? 0) <= 0 ? {json.dumps(heading_title)} : '
       'at(split(machine.machine_state ?? "", ":"), 0) == "Hold" ? "Feed hold" : '
       f'machine.job.state == "running" ? {json.dumps(subject+" running")} : '
       f'machine.job.state == "paused" ? {json.dumps(subject+" paused")} : '
       f'{json.dumps(heading_title)}')}
   root['children'].insert(1,playback_delivery_status(helpers))
  if not compact:decorate_root(family,key,root)
  if key=='absolute-move' and not micro:
   root['layout']['padding']={'top':3 if compact else 8,'right':2,'bottom':16 if compact else 8,'left':2}
  home_shortcut_ids={'jobs.yaml':'home-choose-file','job.yaml':'home-current-job','motion.yaml':'home-move-axes'}
  def assign(n):
   nonlocal serial
   if n.get('id') not in ('ethernet-settings','raspberry-login-settings','operator_pause_observed','pause_request_feedback','read-alarm-messages','review-choose-first-file','homing_clearance'):
    serial+=1;n.setdefault('id','n'+str(serial))
   if key=='home' and n.get('kind')=='button':
    if micro:n.pop('asset',None)
    target=next((a.get('target','') for actions in n.get('events',{}).values() for a in actions if a.get('kind')=='navigate'),'')
    if adaptive and target in home_shortcut_ids:n['id']=home_shortcut_ids[target]
    if target not in ['stop.yaml','cancel-confirm.yaml']:
     if n.get('style',{}).get('background')!='accent':n.setdefault('style',{}).update(background='raised',foreground='foreground')
     if not micro and n.get('a11y',{}).get('label')!='Interface settings and machine health' and n.get('text')!='Stop':
      icon={'jobs.yaml':'folder','job.yaml':'list-details','motion.yaml':'arrows-move','main.yaml':'grid-dots','tune.yaml':'adjustments-horizontal','settings.yaml':'settings','temperature.yaml':'temperature-celsius','filament.yaml':'printer'}.get(target,'tools')
      n.setdefault('asset','icons/'+icon+'.png')
   visibility_conditions=[]
   for actions in n.get('events',{}).values():
    for action in actions:
     target=action.get('target')
     if action.get('kind')=='navigate' and isinstance(target,str) and target.endswith('.yaml'):
      if key=='job' and target=='job-recovery.yaml':
       action['arguments']={'return_to':'job'}
      # A screen shared between sets must not differ per set, so there the machine profile alone decides.
      shared_body=SHARED_TASK_PILOT is not None and key in SHARED_TASK_PILOT.family_routes.get(family,{})
      condition=(page_availability(target[:-5]) if shared_body and target[:-5] in EXTRUDER_PAGES
                 else family_page_availability(family,target[:-5]))
      # Mutually exclusive operation routes already guard their own availability.
      # The fallback menu also handles a pending or empty profile.
      if condition and n.get('id') != 'adaptive-tasks':
       existing=n.get('visible_when')
       # Old thermal shortcuts assumed an extruder; a bed-only machine also
       # needs the shared temperature workspace.
       if target[:-5] in ['temperature','thermal-review'] and existing=='machine.interface_profile.extruder == true':existing=None
       n['visible_when']=condition if not existing or existing==condition else '('+existing+') && ('+condition+')'
      if target[:-5] in legacy_routes:
       destination, arguments=legacy_routes[target[:-5]]
       action['target']=destination+'.yaml'
       action['arguments']={**action.get('arguments',{}),**arguments}
     if action.get('kind')=='machine_request':
      intent=action.get('intent',{})
      axes=intent.get('axes',[]) if intent.get('kind')=='home' else intent.get('zero_axes',[]) if intent.get('kind')=='set_work_offset' else [intent.get('axis')] if intent.get('kind')=='jog' else []
      for axis in axes:
       if axis in JOG_AXES:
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
  if key=='output-editors':
   # Derive the empty state only after shared-profile gates have been assigned.
   links=[item for item in children if item.get('kind')=='button']
   if links and all('visible_when' in item for item in links):
    empty=note('No output setpoints available')
    empty['visible_when']='!('+' || '.join('((' + item['visible_when'] + ') ?? false)' for item in links)+')'
    assign(empty)
    children.append(empty)
  vertical_choices={
   'temperature':(60,{'Hotend','Heated bed'}),
   'filament':(52,{'Hotend controls','Print flow'}),
   'prepare':(56,{'Reference axes','Move axes','Tool selection','Work origin'}),
   'leveling':(58,{'Reference axes','Probe observation','Live Z adjustment','Home Z offset'}),
   'work-offset':(56,{'Inspect work systems','Set G54 origin…'}),
   'peripherals':(56,{'Hotend','Heated bed','Cooling fan','Spindle','Probe','Laser controls','Pen / media','Turning setup'}),
  }
  if key in vertical_choices and not micro and not short_round and content['layout']['direction']=='column':
   height_limit, labels=vertical_choices[key]
   for action in content['children']:
    if action.get('kind')=='button' and action.get('text') in labels:
     action_layout=action['layout']
     action_layout.update(grow=1,min_height=action_layout['height'],max_height=height_limit)
  if key=='tool-detail' and compact:
   # A disconnect can disable the focused request while the body stays scrolled.
   # Keep the controller readback with the fixed delivery status.
   readback=content['children'].pop(0)
   root['children'].insert(root['children'].index(content),readback)
  if key=='home' and compact and not micro and (short_home or family in ('marlin','smoothie-glcd','prusa')):
   action_group=next((child for child in content['children'] if child.get('id') in ('milling-shortcuts','watch-actions')),
                     content['children'][1])
   for action in action_group['children']:
    action['layout']['height']=36
    if family=='prusa' and action.get('text')=='More controls':
     action['text']='More'
  if short_round:
   # Lift the fixed actions into a wider part of the display chord.
   root['layout']['padding']={'top':3,'right':3,'bottom':14,'left':3}
   header['children']=[heading]
   for action in footer['children']:
    action.update(wrap='none',text_align='center')
   if key=='work-offset':
    heading['text']='Select system'
    choice=next(child for child in content['children'] if child.get('id')=='inspect-work-systems')
    choice['text']='Inspect systems'
    readback=next(child for child in content['children'] if child.get('text')==offset_status['text'])
    readback['text']='Active: unknown'
    readback['bindings']['text']=f'(({offset_known}) ?? false) ? concat("Active: ", {WCS_NAME}) : "Active: unknown"'
  if adaptive and key=='home' and compact and not micro and not short_home and version_children is None:
   for action in content['children'][1]['children']:
    action['layout']['height']=44
  if key=='jobs':
   browser=next(c for c in (task if wide else content)['children'] if c.get('id')=='file_browser')
   if short_round:
    root['layout']['padding']['bottom']=7
    root['layout']['gap']=1
    header['layout']['min_height']=16
    footer['layout']['gap']=4
  if key=='connection' and family in {'cnc','printer','laser'} and version_children is None:
   identity_status='(live.controller_identity.status ?? "unverified")'
   identity=text('Controller firmware not verified',
    f'{identity_status} == "verified" ? concat("Smoothieware ", live.controller_identity.generation, " · ", live.controller_identity.firmware_version) : '
    f'{identity_status} == "verifying" ? "Verifying controller firmware…" : '
    f'{identity_status} == "rejected" ? "Controller firmware verification failed" : '
    f'{identity_status} == "unavailable" ? "Controller firmware verification unavailable" : "Controller firmware not verified"')
   identity.update(id='controller-firmware-identity',visible_when='capabilities.target_pi ?? false')
   assign(identity)
   connection_controls=(task if wide else content)['children']
   connection_controls[1]['bindings']={'text':'(capabilities.target_pi ?? false) ? ((live.controller_profile.endpoint ?? "") != "" ? concat("Configured: ", live.controller_profile.transport, " ", live.controller_profile.endpoint, " · Smoothieware ", live.controller_profile.generation) : "The Pi reads its controller profile at startup from /data/state/machine.yaml.") : ('+connection_guidance_text+')'}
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
   browser['children'].append(local_programs)
  compact_preparation_title=key.endswith('-preflight') or key in inspection_guides or key in ('operation-center','preflight-center','mill-reference')
  compact_monitor_title=key.startswith('run-') or key in (observation_key,'jog-axis','move-axis')
  heading['style']['text_role']='tiny_title' if compact else 'compact_title' if long_heading or compact_preparation_title or compact_monitor_title or key in ('motion','homing') else 'title'
  if micro:
   editing=key in ('jobs','job-review','output-setpoint')
   def shrink(n):
    if n['kind'] in ('button','number_input','text_input'):
     n['layout']['height']=26 if editing else 18
     n.setdefault('style',{})['text_role']='micro'
    if n['kind']=='text':n['layout']['height']='auto';n.setdefault('style',{})['text_role']='micro'
    if n['kind']=='list':n.setdefault('style',{})['text_role']='caption'
    for child in n.get('children',[]):shrink(child)
   shrink(root)
   heading['style']['text_role']='micro'
   heading['layout']['height']=header['layout']['height']=12
   footer['layout']['height']=26 if editing else 18
   if editing:footer['layout']['gap']=6
   root['layout'].update(gap=1,padding=4 if key=='home' else 1)
   # Inset only the title row at tiny rounded corners; keep task body height.
   if key!='home':header['layout']['padding']={'top':0,'right':3,'bottom':0,'left':3}
   if key=='home' and family=='prusa':content['children'][1]['layout']['gap']=2
  if jog_workspace and short_jog:
   header['children'].remove(icon)
   heading['max_lines']=1
   header['layout']['height']=20
  elif jog_workspace and not micro:
   # Keep the fixed footer readable at the narrow lower chord.
   header['children'].remove(icon)
   root['layout']['padding']={'top':3,'right':3,'bottom':13,'left':3}
   shortcuts=footer['children'][1:-1]
   del footer['children'][1:-1]
   content['children'].append(node('container',id='jog-shortcuts',children=shortcuts,
                                   layout={'direction':'row','gap':4,'shrink':0}))

  if key=='job-recovery':
   recovery_status=next(child for child in content['children'] if child.get('text')=='Job state unavailable')
   existing=recovery_status['bindings']['text']
   delivery='(screen.status_refresh_delivery ?? "")'
   recovery_status['bindings']['text']=(f'{delivery} == "pending" ? "Checking job…" : '
      f'{delivery} == "not_sent" ? "Refresh not sent" : '
      f'{delivery} == "uncertain" ? "Refresh unconfirmed" : '+existing)
  return root
 family_files=FamilyFiles(output, write_generated)
 built_screens={}
 for key in pages:
  if key not in parameters and family_page_availability(family,key)=='false':continue
  if key in legacy_routes:
   destination,arguments=legacy_routes[key]
   screen=route_alias(family+'-'+key,titles[key],destination,arguments)
   family_files.stub(key+'.yaml','# Generated by ../generate.py; edit the authoring source to preserve changes.\n'+yaml(screen)+'\n')
   continue
  short_height=380 if key=='absolute-move' else 179 if key=='output-setpoint' or key in Z_DELIVERY_KEYS else 159
  round_preparation_titles={'homing-review':'Homing','offset-review':'Datum','machine-settings':'Setup',
                            'coordinate-center':'Motion','preflight-center':'Prepare','operation-center':'Operation',
                            'care-center':'Care','prepare':'Prepare','tune':'Tune',
                            'workspace-guide':'All tasks','health-center':'Health','output-reference':'Outputs',
                            'sd-review':'Machine SD','network-review':'Network','live-inputs':'Inputs',
                            'live-power':'Power','live-network':'Network','diagnostics':'Diagnostics',
                            'stock':'Stock setup','media-load':'Align media','laser-material':'Enclosure',
                            'about':'About'}
  if family_page_availability(family,'z-offset')!='false':
   round_preparation_titles['z-offset-review']='Z offset'
   round_preparation_titles['z-offset']='Home Z'
  round_inspection_titles={'build-surface':'Surface','workholding-review':'Workholding',
                           'laser-focus-review':'Focus','media-alignment':'Align media',
                           'insert-review':'Insert','coordinate-reference':'Axes/datum','care-motion':'Motion care',
                           'material-path':'Material','first-layer':'First layer','print-finish':'Print done',
                           'tool-inspection':'Tool check','datum-review':'Datum','clearance-review':'Clearance',
                           'cutting-review':'Cutting','machining-finish':'Cut complete',
                           'laser-material-review':'Material','enclosure-review':'Enclosure',
                           'artwork-review':'Artwork','laser-finish':'Laser done',
                           'pen-inspection':'Pen check','drawing-review':'Drawing','drawing-finish':'Plot done',
                           'chuck-review':'Chuck','turning-datum':'Lathe datum','turning-finish':'Turning done',
                           'care-surface':'Surface care','care-tool':'Tool care','care-record':'Care log'}
  round_operation_titles={
      'print-reference':'Print guide','mill-reference':'Mill guide','laser-reference':'Laser guide',
      'plot-reference':'Plot guide','turn-reference':'Lathe guide',
      'print-preflight':'Print prep','milling-preflight':'Mill prep','laser-preflight':'Laser prep',
      'drawing-preflight':'Drawing','turning-preflight':'Lathe prep',
  }
  round_peripheral_titles={'thermal-review':'Thermal','fan-review':'Cooling',
                           'spindle-review':'Spindle','probe-review':'Probe'}
  round_fallback_titles={**round_operation_titles,**round_peripheral_titles}
  round_guide_titles={**round_inspection_titles,**round_fallback_titles}
  extended_round_routes=('homing','tools','tool-detail','coordinate-systems','motion-step-menu','move-axis',*round_preparation_titles,
                         'override-overview','override-presets','override-adjust',observation_key)
  round_control_max=319 if key in (*OUTPUT_DELIVERY_ROUTES,*COORDINATE_DELIVERY_ROUTES,*extended_round_routes,'z-offset-review') else 240
  if key=='operation-center':
   round_control_max=359
  short_preflight=key.endswith('-preflight')
  short_guide=short_preflight or key in inspection_guides
  short_rectangle={'shape':'rect','min_height':160,'max_height':240}
  screen={'schema_version':'0.1','id':family+'-'+key,'title':titles[key],'session_defaults':{'jog_step':0.1,'job_path':''},'root':make_root(key,structure=='compact',structure=='workspace'),'variants':[{'max_width':319,'priority':10,'root':make_root(key,True,False)},{'max_height':short_height,'priority':20,'root':make_root(key,True,False,True)}]}
  if short_guide or key in ('operation-center','preflight-center'):
   screen['variants'].append({**short_rectangle,'priority':25,'root':make_root(key,compact=True)})

  if key=='alarm-review':
   round_alarm=make_root(key,compact=True,short_round=True)
   round_alarm['layout'].update(gap=0,padding={'top':5,'right':0,'bottom':22,'left':0})
   header,body,footer=round_alarm['children'][0],round_alarm['children'][-2],round_alarm['children'][-1]
   header['layout']['min_height']=14
   heading=header['children'][0]
   heading.update(wrap='none',max_lines=1)
   heading['style']['text_role']='caption'
   if key=='alarm-review':
    heading.update(text='Alarm',a11y={'label':'Alarm review'})
   primary=next(child for child in body['children'] if child.get('text') in ('Read alarms','View alarms'))
   primary.update(text='Read' if key=='alarms' else 'Alarms',wrap='none',max_lines=1)
   primary['layout']['height']=20
   primary['style']['text_role']='caption'
   body['layout']['gap']=2
   footer['layout'].update(gap=2,height=20)
   for action in footer['children']:
    action.update(max_lines=1)
    action['layout']['height']=20
    action['style']['text_role']='caption'
   screen['variants'].append({'shape':'round','max_width':240,'min_height':160,'max_height':240,
                              'priority':25,'root':round_alarm})

  if key=='cancel-confirm':
   round_cancel=make_root(key,compact=True,short_round=True)
   round_cancel['layout'].update(gap=0,padding={'top':5,'right':0,'bottom':22,'left':0})
   header,body,footer=round_cancel['children'][0],round_cancel['children'][-2],round_cancel['children'][-1]
   header['layout']['min_height']=14
   heading=header['children'][0]
   heading.update(wrap='none',max_lines=1)
   heading['style']['text_role']='caption'
   heading['bindings']={'text':'(screen.cancel_changed ?? false) ? "Job changed" : '
                       'machine.job.state == "cancelling" ? "Cancelling" : '
                       '(screen.job_cancel_delivery ?? "") == "pending" ? "Sending…" : '
                       '(screen.job_cancel_delivery ?? "") == "not_sent" ? "Not sent" : '
                       '(screen.job_cancel_delivery ?? "") == "uncertain" ? "Unconfirmed" : '
                       '(screen.job_cancel_delivery ?? "") == "acknowledged" ? "Acknowledged" : "Cancel job?"'}
   body['layout']['gap']=2
   reviewed_path,delivery,actions,guidance=body['children']
   reviewed_path['style']['text_role']='caption'
   delivery['style']['text_role']='caption'
   body['children']=[reviewed_path,delivery,guidance]
   round_cancel['children'].insert(-1,actions)
   actions['layout']['height']=20
   actions['layout']['gap']=2
   footer['layout'].update(gap=2,height=20)
   for action in [*actions['children'],*footer['children']]:
    action.update(wrap='none',max_lines=1)
    action['layout']['height']=20
    action['style']['text_role']='caption'
   actions['children'][1]['text']='Cancel'
   screen['variants'].append({'shape':'round','max_width':240,'min_height':160,'max_height':240,
                              'priority':27,'root':round_cancel})
   if family!='universal-small':
    roomy_cancel=deepcopy(round_cancel)
    roomy_actions,roomy_footer=roomy_cancel['children'][-2:]
    roomy_actions['children'][1]['text']='Cancel job now'
    for action_row in (roomy_actions,roomy_footer):
     action_row['layout']['height']=36
     for action in action_row['children']:
      action['layout']['height']=36
    screen['variants'].append({'shape':'round','max_width':479,'min_height':320,'max_height':479,
                               'priority':28,'root':roomy_cancel})

  if key=='job-recovery':
   round_recovery=make_root(key,compact=True,short_round=True)
   round_recovery['layout'].update(gap=0,padding={'top':5,'right':0,'bottom':22,'left':0})
   header,body,footer=round_recovery['children'][0],round_recovery['children'][-2],round_recovery['children'][-1]
   header['layout']['min_height']=14
   heading=header['children'][0]
   heading.update(text='Recovery',wrap='none',max_lines=1,a11y={'label':'After an interruption'})
   heading['style']['text_role']='caption'
   heading['bindings']={'text':'(screen.status_refresh_delivery ?? "") == "pending" ? "Checking…" : '
                       '(screen.status_refresh_delivery ?? "") == "not_sent" ? "Not sent" : '
                       '(screen.status_refresh_delivery ?? "") == "uncertain" ? "Unconfirmed" : "Recovery"'}
   state,path,connection,links,guidance=body['children']
   state['bindings']['text']=state['bindings']['text'].replace('Controller reports ','')
   body['layout']['gap']=2
   body['children']=[state,links,path,guidance]
   body['a11y']={'label':'Recovery instructions and last reported job','role':'region'}
   round_recovery['children'].insert(1,connection)
   connection['layout'].update(height=20,gap=2)
   links['layout']['gap']=2
   footer['layout'].update(gap=2,height=20)
   connection['children'][0]['text']='Connect'
   connection['children'][1]['text']='Refresh'
   for action in [*connection['children'],*links['children'],*footer['children']]:
    action.update(wrap='none',max_lines=1)
    action['layout']['height']=20
    action['style']['text_role']='caption'
   screen['variants'].append({'shape':'round','max_width':240,'min_height':160,'max_height':240,
                              'priority':27,'root':round_recovery})
  if key=='job-recovery':
   screen['state_defaults']={'status_refresh_delivery':''}
   screen['parameters']={'return_to':{'values':['dashboard','job'],'default':'dashboard'}}

  if key in ('job-pause-guide','job-resume-guide','job-path-review','job-ready','job-cancel-guide','job-center'):
   round_guide=make_root(key,compact=True,short_round=True)
   round_guide['layout'].update(gap=2,padding={'top':8,'right':0,'bottom':22,'left':0})
   header,body,footer=round_guide['children']
   heading=header['children'][0]
   heading.update(wrap='none',max_lines=1)
   heading['style']['text_role']='caption'
   if key!='job-center':
    body['a11y']={'label':'Job guidance','role':'region'}
   short_action_labels={'Browse machine files':'Browse files','Review cancellation':'Review cancel',
                        'File selection guide':'Files guide','Cancellation guide':'Cancel guide',
                        'After an interruption':'Recovery'}
   actions=body['children'] if key=='job-center' else body['children'][:1]
   for action in actions:
    action['text']=short_action_labels.get(action['text'],action['text'])
    action['layout']['height']=22
    action.update(wrap='none',max_lines=1)
    action['style']['text_role']='caption'
   footer['layout'].update(height=24,gap=2)
   for action in footer['children']:
    action.update(wrap='none',max_lines=1)
    action['layout']['height']=24
    action['style']['text_role']='caption'
   screen['variants'].append({'shape':'round','max_width':240,'min_height':160,'max_height':240,
                              'priority':27,'root':round_guide})
   if key=='job-center' and family!='universal-small':
    roomy_guide=deepcopy(round_guide)
    roomy_body,roomy_footer=roomy_guide['children'][-2:]
    for action in roomy_body['children']:
     action['layout']['height']=40
    roomy_footer['layout']['height']=32
    for action in roomy_footer['children']:
     action['layout']['height']=32
    screen['variants'].append({'shape':'round','max_width':479,'min_height':320,'max_height':479,
                               'priority':28,'root':roomy_guide})
  if key=='job-review':
   screen['variants'].append({**short_rectangle,'min_width':420,'priority':25,
                              'root':make_root(key,compact=True,short_job_review=True)})
   round_review=make_root(key,compact=True,short_round=True)
   round_review['layout']['padding'].update(top=0,bottom=22,left=0,right=0)
   round_review['layout']['gap']=0
   header=round_review['children'][0]
   header['layout']['min_height']=14
   heading=header['children'][0]
   heading.update(max_lines=1)
   heading['style']['text_role']='caption'
   body=round_review['children'][-2]
   body['layout']['gap']=2
   file_card=body['children'][1]
   file_card['layout'].update(padding=0,gap=0)
   state_row=file_card['children'][1]
   state_row['layout']['gap']=3
   state_label=state_row['children'][0]
   state_label.update(text='State',a11y={'label':'Reported job state'})
   choose_file=body['children'][0]
   empty_idle='('+choose_file['visible_when']+') && machine.job.state == "idle"'
   file_label=file_card['children'][0]
   file_label['bindings']['text']=empty_idle+' ? "No file · idle" : '+file_label['bindings']['text']
   state_row['visible_when']='!('+empty_idle+')'
   footer=round_review['children'][-1]
   footer['layout'].update(gap=2,height=20)
   for control in footer['children']:
    control.update(max_lines=1)
    control['layout']['height']=20
    control['style']['text_role']='caption'
   screen['variants'].append({'shape':'round','max_width':240,'min_height':160,'max_height':240,
                              'priority':25,'root':round_review})
  if key=='home' and not adaptive:
   screen['variants'].append({'shape':'rect','min_height':160,'max_height':240,'priority':25,
                              'root':make_root(key,compact=True,short_home=True)})
  if key in OUTPUT_DELIVERY_ROUTES:
   screen['state_defaults']={'output_setpoint_delivery':'','output_zero_delivery':''}
  if key=='stop':
   screen['state_defaults']={'stop_delivery':''}
  if key in PLAYBACK_ROUTES:
   screen['state_defaults']={'playback_delivery':{},'status_refresh_delivery':''}
  if key in ('override-overview','override-adjust'):
   screen['session_defaults'].update({f'override_{target}_delivery':'' for target in ('feed','flow','speed')})
  if key in Z_DELIVERY_KEYS:
   screen['session_defaults'][Z_DELIVERY_KEYS[key]]=''
  if key=='homing':
   screen['session_defaults'][REFERENCE_DELIVERY_KEY]=''
  if key in TOOL_DELIVERY_ROUTES:
   screen['session_defaults'][TOOL_DELIVERY_KEY]=''
  if key in COORDINATE_DELIVERY_ROUTES:
   screen['session_defaults'][COORDINATE_DELIVERY_KEY]=''
  if key in ('jog-axis','absolute-move'):
   screen['variants']=[variant for variant in screen['variants'] if 'max_width' not in variant]
  # Jog and Absolute move define their own adaptive workspace roots.
  if structure=='workspace' and key not in ('jog-axis','absolute-move'):
   fallback={'max_width':699,'min_width':320,'priority':5,'root':make_root(key,adaptive and key=='home',False,semantic_fallback=adaptive and key=='home')}
   if adaptive and key=='home':fallback['min_height']=160
   screen['variants'].append(fallback)
  # Remember which preparation was viewed, never infer machine mode or approval.
  for feature,target,_,_ in PREPARATIONS:
   if adaptive and key==target:
    screen['on_enter']=[{'kind':'set_state','scope':'session','key':'last_preparation',
                         'value':{'expr':preparation_identity(feature)}}]
  if key=='job-review':
   screen['parameters']={'return_to':{'values':['new_list','file_list'],'default':'new_list'}}
   capture_guard=f'!({start_captured}) && ({start_available})'
   screen['on_change']=[{'id':'track_start_selection','watch':start_context,'initial':True,'then':[
       {**map_state('start_changed','true'),'if':f'({start_captured}) && screen.start_context != ({start_context})'},
       {**map_state('start_path','machine.job.path'),'if':capture_guard},
       {**map_state('start_context',start_context),'if':capture_guard}]}]
  if key=='cancel-confirm':
   capture_guard=f'!({cancel_captured}) && ({cancel_available})'
   screen['on_change']=[{'id':'track_reviewed_job','watch':cancel_context,'initial':True,'then':[
       {**map_state('cancel_changed','true'),'if':f'({cancel_captured}) && screen.cancel_context != ({cancel_context})'},
       {**map_state('cancel_path','machine.job.path'),'if':capture_guard},
       {**map_state('cancel_context',cancel_context),'if':capture_guard}]}]
  if key=='absolute-move':
   screen['on_change']=[{'id':'clear_target_on_coordinate_context_change','watch':map_identity,
                         'then':[map_state('target_session','-1'),map_state('edit_target','false'),
                                 map_state('absolute_armed','false')]},
                        {'id':'disarm_when_motion_unavailable','watch':map_move_ready,
                         'then':[map_state('absolute_armed','false')]}]
   screen['on_leave']=[map_state('absolute_armed','false'),
                       {**map_state('absolute_delivery','"uncertain"'),'if':pending_move}]
  if key=='console':
   screen['on_change']=[{'id':'clear_console_on_controller_change','watch':console_context,
                         'then':[map_state('console_text','""'),map_state('console_context_changed','true')]}]
  if key=='z-offset':
   screen['on_change']=[{'id':'clear_home_offset_on_connection_change',
                         'watch':'concat(text(machine.connection_epoch ?? 0), ":", text(machine.session_id ?? 0))',
                         'then':[{'kind':'set_state','scope':'session','key':'z_offset','value':{'expr':'null'}}]}]
   if family_page_availability(family,key)!='false':
    status_reading, editor, apply_offset, guidance, *links = deepcopy(pages[key])
    draft=text('0 mm','concat(text(session.z_offset ?? 0), " mm")')
    draft.update(text_align='center',a11y={'label':'Draft home Z offset'})
    draft['style']['text_role']='medium_section'
    for action in (editor,apply_offset):
     action['layout'].update(grow=1,basis=0,height=42)
    edit_row=node('container',children=[editor,apply_offset],
       layout={'direction':'row','gap':6,'shrink':0})
    for action in links:
     action['layout'].update(height=32)
    adjustment=node('container',children=[draft,edit_row],
       layout={'direction':'column','grow':1,'basis':0,'align':'stretch','justify':'center','gap':6})
    context=node('container',children=[status_reading,guidance,*links],
       layout={'direction':'column','grow':1,'basis':0,'gap':4})
    workspace=node('container',children=[adjustment,context],
       layout={'direction':'row','align':'stretch','gap':12,'shrink':0})
    screen['variants'].append({'shape':'rect','min_width':540,'min_height':160,'max_height':220,'priority':25,
                               'root':make_root(key,version_children=[workspace])})
  if key=='fan':
   screen['on_enter']=[map_state('fan_context',fan_context)]
  if key==observation_key:
   can_poll=f'at(machine.capabilities, "query.status") == true'
   status_query={'kind':'machine_request','if':can_poll,'intent':{'kind':'query','query_kind':'status'}}
   screen['on_enter']=[{'kind':'start_timer','key':'axis_readback','delay_ms':1000,
                        'repeat':True,'then':[status_query]}]
  if key=='override-presets':
   choices, requested, *apply_links = deepcopy(pages[key])
   screen['variants'].append({'shape':'rect','min_width':320,'min_height':160,'max_height':240,'priority':24,
                              'root':make_root(key,compact=True)})
   choices['layout'].update(grow=3,basis=0,wrap=False,align='center')
   review=node('container',children=[requested,*apply_links],
      layout={'direction':'column','grow':2,'basis':0,'align':'stretch','gap':4})
   workspace=node('container',children=[choices,review],
      layout={'direction':'row','align':'center','gap':12,'shrink':0})
   screen['variants'].append({'shape':'rect','min_width':540,'min_height':160,'max_height':220,'priority':25,
                              'root':make_root(key,compact=True,version_children=[workspace])})
  if key=='heater-presets':
   observations,first_row,second_row,*remaining=pages[key]
   short_presets={**first_row,'children':first_row['children']+second_row['children']}
   screen['variants'].append({'min_width':420,'min_height':160,'max_height':240,'priority':25,
                              'root':make_root(key,compact=True,version_children=[observations,short_presets,*remaining])})
  if key=='tools':
   observation,readiness,choices,*remaining=pages[key]
   screen['variants'].append({**short_rectangle,'min_width':420,'priority':25,
                              'root':make_root(key,compact=True,version_children=[observation,readiness,choices,*remaining])})
  if key=='tool-detail':
   screen['variants'].append({**short_rectangle,'min_width':420,'priority':25,
                              'root':make_root(key,compact=True)})
  if key in ('homing','work-offset','zero-confirm','override-overview','override-adjust','babystep','probe','connection','connection-review','diagnostics','alarms','console','health-center','job-recovery','cancel-confirm','stop','jobs','settings'):
   screen['variants'].append({'min_height':160,'max_height':240,'priority':25,'root':make_root(key,compact=True,short_round=key in ('jobs','work-offset'))})
  if key=='absolute-move':
   screen['variants'].append({'shape':'rect','min_width':480,'min_height':160,'max_height':240,'priority':26,
                              'root':make_root(key,compact=True,short_map=True)})
  if key=='jobs':
   screen['on_enter']=[{'kind':'machine_request','intent':{'kind':'job_list','path':'/sd'},
     'if':'machine.connection_state == "connected" && (at(machine.capabilities, "job.list") ?? false) && (machine.job_listing.complete ?? false) == false && (len(machine.job_listing.items) ?? 0) == 0 && (machine.job_listing.prefix ?? "") == ""'}]
   screen['variants'].append({'shape':'rect','min_width':760,'min_height':400,'priority':26,
                              'root':make_root(key,wide=structure=='workspace')})
   screen['variants'].append({'shape':'round','min_height':320,'max_height':479,'max_width':479,
                              'priority':27,'root':make_root(key,compact=True,short_round=True)})
  if key in PLAYBACK_ROUTES:
   # Retain space for controller state and recovery below delivery feedback.
   screen['variants'].append({'shape':'rect','min_width':420,'min_height':160,'max_height':240,'priority':25,
                              'root':make_root(key,compact=True)})
  if key=='jog-axis':
   screen['on_enter']=[
    {**map_state('precise_delta_'+axis,'session.jog_step ?? 0.1'),
     'if':f'parameters.entry == "preset" && parameters.axis == "{axis}" && (screen.precise_delta_{axis} ?? null) == null'}
    for axis in 'xyz']
   screen['variants'].append({'shape':'rect','min_width':320,'min_height':160,'max_height':199,'priority':26,
                              'root':make_root(key,compact=True,short_jog=True)})
  if key in (
   'preferences','job-path-review','job-ready','job-cancel-guide','job-pause-guide','job-resume-guide','job-center',
   'alarm-review','sd-review','network-review','homing-review','offset-review','machine-settings',
   'coordinate-center','care-center','observation-center','prepare','tune',
  ):
   screen['variants'].append({**short_rectangle,'priority':26,'root':make_root(key,compact=True)})
  if key=='work-offset':
   # Nine systems do not fit one short row: five then four, each choice being a button and its current twin.
   short_rows=[{**offset_rows[0],'children':offset_choices[:10]},{**offset_rows[1],'children':offset_choices[10:]}]
   first_row=pages[key].index(offset_rows[0])
   # Both rows come before the origin shortcut, so every choice shows at once on a 160 px display.
   active_system,*origin_shortcuts=pages[key][:first_row]
   short_content=[active_system]+short_rows+origin_shortcuts+pages[key][first_row+len(offset_rows):]
   screen['variants'].append({'shape':'rect','min_height':160,'max_height':240,'priority':26,
                              'root':make_root(key,compact=True,version_children=short_content)})
   round_root=make_root(key,compact=True,short_round=True)
   round_root['layout']['padding']['top']=8
   heading=round_root['children'][0]['children'][0]
   heading.update(text='Work system',wrap='none',max_lines=1,a11y={'label':'Select work system'})
   heading['style']['text_role']='caption'
   round_max=319 if family=='universal-small' else 479
   screen['variants'].append({'shape':'round','max_width':round_max,'min_height':160,'max_height':round_max,
                              'priority':40,'root':round_root})
  if key=='turning' and family=='lathe':
   radial,longitudinal,*other_setup=deepcopy(pages[key])
   for action in (radial,longitudinal):action['layout'].update(grow=1,basis=0)
   paired_axes=node('container',children=[radial,longitudinal],
                    layout={'direction':'row','gap':8,'shrink':0})
   screen['variants'].append({'shape':'rect','min_width':420,'min_height':241,'priority':26,
                              'root':make_root(key,version_children=[paired_axes,*other_setup])})
  if key=='motion':
   has_axis={a:family_page_availability(family,'jog-'+a) or 'true' for a in ('x','y','z')}
   xy_gate=f"({has_axis['x']}) && ({has_axis['y']}) && ({jog_axis_ready('x')}) && ({jog_axis_ready('y')})"
   z_gate=f"({has_axis['z']}) && ({jog_axis_ready('z')})"
   jog_ready=JOG_READY
   wheel=node('axis_pad',id='motion_xy_wheel',size='medium',feed_rate=300,max_step=10,show_home=False,
              bindings={'axis_x':configured_axis('x'),'axis_y':configured_axis('y')},
              a11y={'label':'XY jog wheel'})
   xy_ready=f'(({xy_gate}) && ({jog_ready})) ?? false'
   selection=text('Active axis',f'!({xy_ready}) ? ({jog_unavailable_reason("x")}) : '
                  '(screen.motion_xy_wheel.axis_sel ?? 0) == 1 ? "Y active" : "X active"')
   selection.update(text_align='center')
   selection['style']['text_role']='caption'
   xy=node('container',children=[selection,wheel],
           visible_when=f"({has_axis['x']}) && ({has_axis['y']})",layout={'direction':'column','gap':4,'shrink':0})
   # An expired status disables the wheel in place. It never swaps a control for a sentence under a finger.
   wheel['enabled_when']=xy_ready
   vertical=node('z_control',id='motion_z_control',direct_steps=True,show_home=False,
                 feed_rate=60,max_step=10,confirm_above=10,layout={'width':220},
                 bindings={'axis':configured_axis('z')},
                 visible_when=f"({has_axis['z']})",enabled_when=f'(({z_gate}) && ({jog_ready})) ?? false',
                 a11y={'label':'Z axis jog control','disabled_reason':'Requires an idle controller and a current Z position in mm.'})
   # Reserve both footprints even when telemetry expires during a touch.
   def motion_slot(control,width,axis):
    blocked=text('Jog unavailable',jog_unavailable_reason(axis))
    blocked['visible_when']=f'!(({control["visible_when"]}) ?? false)'
    return node('container',children=[control,blocked],
                layout={'direction':'column','width':width,'justify':'center','shrink':0})

   def wheel_layout(min_width,min_height,priority,*,large=False,sidebar=False,compact=False):
    # The navigation rail consumes 290 px. Reserve the jog targets first,
    # then let the position readout take the remaining width.
    wheel['size']='large' if large else 'small' if sidebar and min_height == 360 else 'medium'
    z_width=184 if compact else 220
    vertical['layout']['width']=z_width
    workspace=node('container',children=[motion_slot(deepcopy(xy),260 if large else 200,'x'),
                                         motion_slot(deepcopy(vertical),z_width,'z'),motion_positions(family)],
                   layout={'direction':'row','align':'stretch','gap':8 if compact else 12,
                           'height':292 if large else 232,'shrink':0})
    return {'min_width':min_width,'min_height':min_height,'shape':'rect','priority':priority,
            'root':make_root(key,wide=sidebar,version_children=[workspace,*deepcopy(pages[key])],motion_roomy=True)}

   screen['variants'].extend([wheel_layout(720,360,30),wheel_layout(560,440,31,compact=True),
                              wheel_layout(720,440,35,large=True)])
   screen['variants'].append({'max_height':240,'min_height':160,'priority':25,
                              'root':make_root(key,compact=True)})
   if family=='universal-large':
    screen['variants'].append(wheel_layout(900,360,36,sidebar=True,compact=True))
  # A direct graph jump must explain a missing peripheral rather than exposing
  # an inappropriate control page. Normal navigation also hides these links.
  condition=family_page_availability(family,key)
  if key in parameters:
   screen['parameters'], _, condition=parameters[key]
  if key in ('zero-confirm','zero-work-origin') or key.startswith('zero-g'):
   screen.setdefault('parameters',{})['scope']={'values':['all','z'],'default':'all'}
  if key in DEVICE_LIST:
   screen['parameters']={'device':{'values':[str(index) for index in range(-1,16)],'default':'-1'}}
  if condition and condition!='false' and key not in REQUIRES_EXCLUDED and key not in parameters:  # parametric screens read parameters, which `requires` cannot see
   # Task 16 pilot: the engine swaps in its shared placeholder while the requirement is not met.
   screen['requires']=condition
   condition=None
  if condition:
   available_root=screen['root']
   unavailable_children=[note('Not installed for this machine.'),note('The machine profile identifies installed tools.'),nav('Available tools','extensions')]
   if key in ('jog-axis','move-axis','observe-axis'):
    no_status='(machine.timestamp ?? 0) <= 0'
    reason=text('Axis unavailable.',
                f'{no_status} ? "Wait for controller status." : '
                '"This axis is unavailable in the current setup."')
    if key=='jog-axis':reason['text']='Jog unavailable.'
    recovery=nav('Manual movement','motion') if key=='jog-axis' else nav('Machine status','status')
    unavailable_children=[reason,recovery]
   # Only profile gates can be resolved by loading a controller profile.
   profile_gate=condition==page_availability(key) and condition.startswith(
       ('machine.interface_profile.','(machine.interface_profile.'))
   uses_profile_recovery=key not in ('jog-axis','move-axis','observe-axis') and (
       short_guide or key=='leveling' or condition=='false' or profile_gate or key in PARAMETRIC_PROFILE_CONTROLS)
   if uses_profile_recovery:
    unavailable_state=note('This screen is outside the current interface.')
    available_tools=nav('Available tools','extensions')
    unavailable_children=[unavailable_state,available_tools]
    if condition!='false':
     profile_failed=f'{config_status} == "error"'
     fixed_argument = key in ('override-overview','override-adjust','override-presets') and family_page_availability(family,'speed')=='false'
     fixed_reason = 'parameters.override == "speed" ? "Unavailable in this interface." : ' if fixed_argument else ''
     if fixed_argument:profile_failed=f'parameters.override != "speed" && ({profile_failed})'
     unavailable_state=text('Waiting for the machine profile.',
                            fixed_reason+
                            f'{config_status} == "error" ? "Could not read the machine profile." : '
                            f'{config_status} != "ready" ? "Waiting for the machine profile." : '
                            + ('"Bed calibration is unavailable for the current machine."' if key=='leveling' else
                               '"This operation is not in the machine profile."' if short_preflight else
                               '"This control is unavailable for the current machine."' if key in PARAMETRIC_PROFILE_CONTROLS else
                               '"This guide is unavailable for the current machine."'))
     available_tools['visible_when']=f'!({profile_failed})'
     configuration=nav('Machine configuration','discovery')
     configuration['visible_when']=profile_failed
     unavailable_children=[unavailable_state,available_tools,configuration]
   # The unavailable state belongs in the body. Keep the requested destination in the title.
   unavailable_children[0].setdefault('id','unavailable-reason')
   pending_title=titles[key]
   screen['root']=make_root(key,structure=='compact',False,version_children=unavailable_children,version_title=pending_title)
   for variant in screen['variants']:variant['when']=condition
   screen['variants'].append({'when':condition,'priority':4 if key=='jog-axis' else 1,'root':available_root})
   compact_unavailable=make_root(key,True,False,version_children=unavailable_children,version_title=pending_title)
   screen['variants'].extend([{'max_width':319,'priority':2,'root':compact_unavailable},{'max_height':short_height,'priority':3,'root':make_root(key,True,False,True,version_children=unavailable_children,version_title=pending_title)}])
   if uses_profile_recovery:
    # Keep the reason and recovery action readable within the short round chord.
    round_children=deepcopy(unavailable_children)
    round_reason=round_children[0]
    round_reason['style']['text_role']='caption'
    reason_bindings=round_reason.get('bindings')
    if reason_bindings:
     reason_bindings['text']=reason_bindings['text'].replace(
         'Unavailable in this interface.','Interface limit').replace(
         'Could not read the machine profile.','Profile read failed').replace(
         'Waiting for the machine profile.','Profile loading').replace(
         'This guide is unavailable for the current machine.','Not supported').replace(
         'This control is unavailable for the current machine.','Not supported').replace(
         'Bed calibration is unavailable for the current machine.','Not supported').replace(
         'This operation is not in the machine profile.', 'No plotter' if key=='drawing-preflight' else 'Missing from profile')
    else:
     round_reason['text']='Interface limit'
    round_actions=(('Tools','Available tools'),('Controller','Controller configuration'))
    for action,(label,accessible_label) in zip(round_children[1:],round_actions):
     action.update(text=label,wrap='none',max_lines=1,text_align='center')
     action['a11y']['label']=accessible_label
    round_unavailable=make_root(key,True,False,version_children=round_children,version_title=round_fallback_titles.get(key,pending_title))
    round_unavailable['layout'].update(gap=1,padding={'top':19,'right':3,'bottom':3,'left':3})
    header=round_unavailable['children'][0]
    round_unavailable['children'][-2]['layout']['gap']=1
    footer=round_unavailable['children'][-1]
    header['children']=[header['children'][-1]]
    header['layout']['min_height']=16
    round_heading=header['children'][0]
    round_heading.update(wrap='none',max_lines=1)
    if 'bindings' not in round_heading:
     # The Unavailable heading needs the full width of the stepped chord.
     round_unavailable['layout']['gap']=0
     round_unavailable['layout']['padding'].update(top=20,right=0,left=0)
    if key in PARAMETRIC_PROFILE_CONTROLS and key.startswith('override-'):
     round_heading['bindings']['text']=round_heading['bindings']['text'].replace('Laser power scale','Laser scale')
    for action in footer['children']:
     action.update(wrap='none',max_lines=1,text_align='center')
    if key=='z-offset-review' or key in round_fallback_titles:
     fallback_title=round_fallback_titles.get(key,'Z offset')
     fallback_label='Home Z offset unavailable' if key=='z-offset-review' else titles[key]+' unavailable'
     round_heading.update(text=fallback_title,a11y={'label':fallback_label})
     round_heading['style']['text_role']='caption'
     footer['layout'].update(gap=2,height=22)
     for action in footer['children']:
      action['layout']['height']=22
      action['style']['text_role']='caption'
    if key in OUTPUT_DELIVERY_ROUTES:
     compact_output_delivery_status(round_unavailable['children'][1],round_unavailable['children'][-2])
    unavailable_max=319 if key in round_fallback_titles else round_control_max
    short_round={'shape':'round','max_width':unavailable_max,'min_height':160,'max_height':unavailable_max,'priority':35,
                 'when':f'!(({condition}) ?? false)','root':round_unavailable}
    screen['variants'].append(short_round)
    # Taller round layouts can move the footer into a wider stepped chord.
    taller_round=deepcopy(round_unavailable)
    taller_round['layout']['padding']['bottom']=14
    screen['variants'].append({**short_round,'min_height':177,'priority':36,'root':taller_round})
    if key=='fan' and family!='universal-small':
     roomy_unavailable=deepcopy(taller_round)
     roomy_heading=roomy_unavailable['children'][0]['children'][0]
     roomy_heading['text']='Cooling fan'
     roomy_heading['style']['text_role']='tiny_title'
     screen['variants'].append({**short_round,'min_height':320,'max_width':479,'max_height':479,
                                'priority':37,'root':roomy_unavailable})
    if key=='override-overview':
     roomy_unavailable=deepcopy(taller_round)
     roomy_unavailable['children'][0]['children'][0]['style']['text_role']='tiny_title'
     reason,tools=roomy_unavailable['children'][-2]['children'][:2]
     reason['bindings']['text']=reason['bindings']['text'].replace('"Interface limit"','"Unavailable in this interface."')
     tools['text']='Available tools'
     screen['variants'].append({**short_round,'min_height':320,'max_width':479,'max_height':479,
                                'priority':37,'root':roomy_unavailable})
    if key in round_operation_titles:
     roomy_unavailable=deepcopy(screen['root'])
     roomy_header=roomy_unavailable['children'][0]
     roomy_heading=roomy_header['children'][-1]
     roomy_header['children']=[roomy_heading]
     roomy_heading.update(text=round_operation_titles[key],wrap='none',max_lines=1,
                          a11y={'label':titles[key]+' unavailable'})
     roomy_heading['style']['text_role']='tiny_title'
     screen['variants'].append({'shape':'round','min_width':320,'min_height':320,'priority':35,
                                'when':short_round['when'],'root':roomy_unavailable})
    if key in round_peripheral_titles:
     screen['variants'].append({'shape':'round','min_width':320,'min_height':320,'priority':35,
                                'when':short_round['when'],'root':taller_round})
   if short_guide:
    screen['variants'].append({**short_rectangle,'priority':6,
                              'root':make_root(key,compact=True,version_children=unavailable_children,version_title=pending_title)})
   if key=='leveling':
    # Keep the recovery link above the short viewport's scroll edge.
    screen['variants'].append({**short_rectangle,'priority':6,'when':f'!(({condition}) ?? false)',
                              'root':make_root(key,compact=True,version_children=[
                               *unavailable_children[1:],unavailable_children[0]],version_title=pending_title)})
  if adaptive and key=='home':
   for order,(condition,version_children,version_title) in enumerate(home_versions(family,helpers)):
    priority=100+order*10
    # One responsive semantic tree avoids multiplying immutable nodes and
    # document bytes by every machine/viewport combination on embedded hosts.
    screen['variants'].append({'when':condition,'min_width':700 if structure=='workspace' else 320,'min_height':160,'priority':priority,'root':make_root(key,structure=='compact',structure=='workspace',version_children=version_children,version_title=version_title)})
   screen['variants'].append({'shape':'rect','min_width':420,'min_height':160,'max_height':240,'priority':200,
                              'root':make_root(key,compact=True,semantic_fallback=True,short_home=True)})
  short_round_output=key in OUTPUT_DELIVERY_ROUTES
  short_round_override=key in ('override-adjust','override-overview','override-presets')
  short_round_controls=short_round_output or short_round_override or key in ('move-axis','motion-step-menu',observation_key,'homing','tool-detail','tools','coordinate-system','coordinate-systems','zero-work-origin',*round_preparation_titles)
  if key in SHORT_ROUND_TITLES or short_round_controls or key in round_guide_titles:
   # Reuse the compact bodies and preserve their availability guards.
   for variant in list(screen['variants']):
    if variant.get('max_width')!=319 or 'max_height' in variant or variant.get('when')=='false':
     continue
    if (short_round_override or short_round_output) and variant['priority']!=10:
     continue
    inspect_available=key in round_guide_titles and variant['priority']==10
    if key in round_guide_titles and not inspect_available and key not in SHORT_ROUND_TITLES:
     continue
    compact_round_controls=short_round_controls or inspect_available
    root=deepcopy(variant['root'])
    # Give the header a wider chord on round layouts that step the usable width.
    root['layout']['padding']={'top':5,'right':3,'bottom':5,'left':3}
    for control in root['children'][-1]['children']:
     control.update(wrap='none',max_lines=1,text_align='center')
    header=root['children'][0]
    heading=header['children'][-1]
    header['children']=[heading]
    if compact_round_controls:
     # Bring the fixed actions into a wider chord without changing the scrollable body.
     root['layout'].update(gap=1,padding={'top':5,'right':0,'bottom':18,'left':0})
     footer=root['children'][-1]
     footer['layout'].update(height=22,gap=2)
     for control in footer['children']:
      control['layout']['height']=22
      control['style']['text_role']='caption'
     if key==observation_key:
      heading.update(text='Axis readings',wrap='none',max_lines=1)
      heading['bindings']['text']=heading['bindings']['text'].replace(' observations',' readings')
     if key=='homing':
      root['layout'].update(gap=0,padding={'top':3,'right':0,'bottom':30,'left':0})
      header['layout']['min_height']=16
      heading.update(text='Reference',wrap='none',max_lines=1,a11y={'label':'Reference axes'})
      heading['style']['text_role']='caption'
      footer['children'][1]['layout'].update(grow=0,basis=44,min_width=44)
     if key=='tools':
      root['layout'].update(gap=0,padding={'top':1,'right':0,'bottom':6,'left':0})
      header['layout']['min_height']=14
      heading.update(text='Tools',wrap='none',max_lines=1,a11y={'label':'Tool selection'})
      heading['style']['text_role']='caption'
      compact_tool_selection_status(root)
     if short_round_output:
      root['layout'].update(gap=0,padding={'top':3,'right':0,'bottom':12,'left':0})
      header['layout']['min_height']=16
      heading.update(wrap='none',max_lines=1)
      heading['style']['text_role']='caption'
      if key=='output-setpoint':
       heading['bindings']['text']=heading['bindings']['text'].replace('Spindle RPM','Set RPM').replace('Spindle 0–1','Set 0–1')
       for readout_row in root['children'][-2]['children']:
        for card in readout_row.get('children',[]):
         caption=(card.get('children') or [{}])[0]
         if caption.get('text')=='Reported target':
          caption.update(text='Target',a11y={'label':'Reported target'})
         if family=='universal-small' and caption.get('text')=='Measured':
          caption.update(text='Actual',wrap='none',max_lines=1,a11y={'label':'Measured temperature'})
      compact_output_delivery_status(root['children'][1],root['children'][-2])
      if key=='heater-presets':
       heading['bindings']['text']=heading['bindings']['text'].replace('Heated bed','Bed heat')
       compact_heater_presets(root['children'][-2])
     if short_round_override:
      root['layout']['padding']['bottom']=12
      heading.update(wrap='none',max_lines=1)
      if key=='override-adjust':
       labels=(('Feed %','Set feed %'),('Flow %','Set flow %'),('Laser %','Set laser %'))
      else:
       heading['style']['text_role']='caption'
       labels=(('Feed % presets','Feed presets'),('Flow % presets','Flow presets'),
               ('Laser % presets','Laser presets'),('Laser power scale','Laser scale'))
      for old,new in labels:
       heading['bindings']['text']=heading['bindings']['text'].replace('"'+old+'"','"'+new+'"')
      if key=='override-overview':
       body=root['children'][-2]
       for choices in body['children']:
        if not choices.get('children') or choices['children'][0].get('text') not in ('25%','50%'):
         continue
        choices['layout'].update(wrap=True,gap=4)
        for choice in choices['children']:
         choice.update(wrap='none',max_lines=1,text_align='center')
         choice['layout'].update(basis=44,min_width=44)
     if key in ('coordinate-system','coordinate-systems','motion-step-menu','zero-work-origin',*round_preparation_titles,*round_guide_titles):
      root['layout'].update(gap=0,padding={'top':3,'right':0,'bottom':4,'left':0})
      header['layout']['min_height']=14
      heading.update(wrap='none',max_lines=1)
      heading['style']['text_role']='caption'
      if key in round_preparation_titles:
       label=heading['text'] if key in ('about','machine-settings') else titles[key]
       heading.update(text=round_preparation_titles[key],a11y={'label':label})
       if key in ('workspace-guide','health-center','output-reference','sd-review','diagnostics'):
        root['layout']['padding']['top']=10
      if key=='operation-center':
       reason=root['children'][1]['children'][0]
       reason.update(text='Reading machine profile.')
       reason['bindings']['text']=reason['bindings']['text'].replace(
           'The machine profile could not be read.','Profile read failed.').replace(
           'No supported operations were reported.','No operations reported.').replace(
           'Waiting for the machine profile.','Reading machine profile.')
      peripheral_primary_labels={'sd-review':('Browse machine files','Files'),
                                 'live-inputs':('Refresh observations','Refresh'),
                                 'live-power':('Refresh observations','Refresh'),
                                 'live-network':('Controller connection','Connection')}
      if key in peripheral_primary_labels:
       label,compact_label=peripheral_primary_labels[key]
       primary=next(child for child in root['children'][1]['children'] if child.get('text')==label)
       primary.update(text=compact_label,a11y={**primary.get('a11y',{}),'label':label},wrap='none',max_lines=1)
       primary['style']['text_role']='caption'
      if key=='diagnostics':
       diagnostic_status,diagnostic_row,*diagnostic_observations=root['children'][1]['children']
       diagnostic_status['style']['text_role']='caption'
       diagnostic_refresh,diagnostic_connection,diagnostic_alarms=diagnostic_row['children']
       diagnostic_refresh['visible_when']=diagnostic_refresh['enabled_when']
       for control in diagnostic_row['children']:
        control.update(wrap='none',max_lines=1,text_align='center')
        control['style']['text_role']='caption'
        control['layout']={'height':28,'shrink':0}
       root['children'][1]['children']=[diagnostic_status,diagnostic_refresh,diagnostic_connection,
                                       diagnostic_alarms,*diagnostic_observations]
      if key=='workspace-guide':
       section=root['children'][1]['children'][0]['children']
       section[:]=section[2:]+section[:2]
      if inspect_available:
       if key not in ('build-surface','laser-focus-review','insert-review'):
        root['layout']['padding']['top']=10
       heading.update(text=round_guide_titles[key],a11y={'label':titles[key]})
      if key=='machine-settings':
       controls=root['children'][1]['children']
       controls[0],controls[1]=controls[1],controls[0]
      if key=='coordinate-systems':
       heading.update(text='Inspect',a11y={'label':'Inspect work systems'})
      if key=='motion-step-menu':
       heading['bindings']['text']='parameters.mode == "fine" ? "Fine" : "Coarse"'
     if key=='zero-work-origin':
      delivery,body=root['children'][1:3]
      for full,short in [('Request pending.','Pending'),('Request not sent.','Not sent'),
                         ('Request accepted. Check readings.','Accepted'),
                         ('Delivery unknown. Check controller before retrying.','Uncertain')]:
       delivery['bindings']['text']=delivery['bindings']['text'].replace(full,short)
      guidance=deepcopy(body['children'][0])
      guidance.update(id='zero_delivery_guidance',text='Check coordinate readings.',
                      visible_when='session.work_coordinate_delivery == "acknowledged" || session.work_coordinate_delivery == "uncertain"')
      guidance['bindings']={'text':'session.work_coordinate_delivery == "uncertain" ? "Check controller before retrying." : "Check coordinate readings."'}
      body['children'].insert(0,guidance)
      readback=next(child for child in body['children'] if child.get('children')
                    and child['children'][0].get('text')=='Reported active system')
      body['children'].remove(readback)
      value=readback['children'][1]
      value.update(text='Active unknown',wrap='word',text_align='center')
      value['style']['text_role']='caption'
      value['bindings']['text']='concat("Active ", '+value['bindings']['text'].replace('"Unavailable"','"unknown"')+')'
      root['children'].insert(2,value)
     if key=='tool-detail':
      readback=next(child for child in root['children']
                    if child.get('children') and child['children'][0].get('text')=='Reported tool')
      value=readback['children'][1]
      value.update(text='Reported: no data',wrap='word',text_align='start')
      value.pop('max_lines',None)
      value['layout'].pop('width',None)
      value['bindings']['text']='concat("Reported: ", '+value['bindings']['text'].replace('"No data"','"no data"')+')'
      readback['children']=[value]
    else:
     heading['text']=SHORT_ROUND_TITLES[key] if variant['priority']==10 else 'Not available'
    if key=='stop':
     body=root['children'][1]
     observation,feedback,advisory,alarms=body['children']
     verify_motion=deepcopy(advisory)
     verify_motion.update(id='stop_verify_motion',text='Verify machine motion and outputs after a software stop.')
     advisory['text']='Danger? Use physical E-stop.'
     observation['text']='Machine state unknown'
     observation['bindings']['text']=observation['bindings']['text'].replace('Reported machine state: ','Reported: ')
     body['layout']['gap']=1
     body['children']=[advisory,feedback,observation,verify_motion,alarms]
    round_variant_max=319 if inspect_available else round_control_max
    if key=='output-setpoint' and family!='universal-small':
     # Keep the readout and request controls together through the 466 px round profile.
     round_variant_max=479
    screen['variants'].append({**variant,'shape':'round','min_height':160,'max_height':round_variant_max,
                                **({'max_width':round_variant_max} if compact_round_controls else {}),
                                'priority':variant['priority']+30,'root':root})
    if key=='about' and family!='universal-small':
     roomy_about=deepcopy(root)
     about_body,about_footer=roomy_about['children'][-2:]
     about_body['children'][0]['text']=title
     roomy_about['layout']['padding'].update(top=6,bottom=18)
     about_footer['layout']['height']=32
     for action in about_footer['children']:
      action['layout']['height']=32
     screen['variants'].append({**variant,'shape':'round','min_height':320,'max_width':479,'max_height':479,
                                'priority':41,'root':roomy_about})
    if key=='tune' and family!='universal-small':
     roomy_tune=deepcopy(root)
     roomy_tune['layout']['padding'].update(top=6,bottom=18)
     tune_body,tune_footer=roomy_tune['children'][-2:]
     for choice in tune_body['children']:
      if choice['kind']=='button':
       choice['layout']['height']=32
     tune_footer['layout']['height']=32
     for action in tune_footer['children']:
      action['layout']['height']=32
     screen['variants'].append({**variant,'shape':'round','min_height':320,'max_width':479,'max_height':479,
                                'priority':41,'root':roomy_tune})
    if key=='fan' and family!='universal-small':
     roomy_fan=deepcopy(root)
     roomy_fan['layout']['padding'].update(top=6,bottom=18)
     fan_body,fan_footer=roomy_fan['children'][-2:]
     for control in fan_body['children']:
      if control.get('text')=='Only an explicitly configured host output mapping enables these controls. Check the material and rated limits.':
       control['text']='Requires a configured host output. Check material and rated limits.'
      if control.get('children') and control['children'][0].get('text')=='Output mapping':
       control['layout'].update(direction='row',gap=4,padding=3)
       control['children'][1]['layout'].update(shrink=1,min_width=0)
      if control['kind']=='button':
       control['layout']['height']=34
     fan_footer['layout']['height']=32
     for action in fan_footer['children']:
      action['layout']['height']=32
     screen['variants'].append({**variant,'shape':'round','min_height':320,'max_width':479,'max_height':479,
                                'priority':41,'root':roomy_fan})
    if key=='override-overview':
     roomy_override=deepcopy(root)
     roomy_override['layout']['padding'].update(top=6,bottom=18)
     roomy_choices=next(child for child in roomy_override['children'][-2]['children']
                        if child.get('children') and child['children'][0].get('text')=='50%')
     for choice in roomy_choices['children']:
      choice['layout']['grow']=0
     roomy_footer=roomy_override['children'][-1]
     roomy_footer['layout']['height']=32
     for action in roomy_footer['children']:
      action['layout']['height']=32
     screen['variants'].append({**variant,'shape':'round','min_height':320,'max_width':479,'max_height':479,
                                'priority':41,'root':roomy_override})
    if key=='coordinate-systems':
     roomy_origins=deepcopy(root)
     roomy_header,roomy_body,roomy_footer=roomy_origins['children']
     roomy_header['children'][0]['text']='Inspect systems'
     roomy_header['children'][0]['style']['text_role']='tiny_title'
     roomy_origins['layout']['padding'].update(top=6,bottom=18)
     for choice in roomy_body['children']:
      choice['layout']['height']=34
     roomy_footer['layout']['height']=32
     for action in roomy_footer['children']:
      action['layout']['height']=32
     screen['variants'].append({'shape':'round','min_height':320,'max_width':479,'max_height':479,
                                'priority':41,'root':roomy_origins})
  if key in ('connection','connection-review','preflight-center'):
   compact=next(v for v in screen['variants'] if v.get('priority')==10)
   round_setup=deepcopy(compact['root'])
   setup_header,setup_body,setup_footer=round_setup['children']
   setup_heading=setup_header['children'][-1]
   if key=='preflight-center':
    setup_heading.update(text='Prep library',a11y={'label':'Preparation library'})
   setup_heading.update(wrap='none',max_lines=1)
   setup_header['children']=[setup_heading]
   round_setup['layout']['padding']={'top':6,'right':0,'bottom':18,'left':0}
   for child in setup_body['children']:
    for action in ([child] if child['kind']=='button' else child.get('children',[])):
     if action['kind']=='button':
      action['layout']['height']=34
      action.update(wrap='none',max_lines=1)
      if key=='connection-review' and action.get('text')=='Connection':
       action['layout']['grow']=1.5
   setup_footer['layout']['height']=32
   for action in setup_footer['children']:
    action.update(wrap='none',max_lines=1)
    action['layout']['height']=32
   screen['variants'].append({'shape':'round','min_height':320,'max_width':479,'max_height':479,
                              'priority':41,'root':round_setup})
   if key in ('connection','connection-review'):
    small_setup=deepcopy(round_setup)
    small_header,small_body,small_footer=small_setup['children']
    if key=='connection-review':
     small_heading=small_header['children'][-1]
     small_heading.update(text='Link review',a11y={'label':'Connection review'})
    small_setup['layout'].update(gap=2,padding={'top':6,'right':0,'bottom':12,'left':0})
    children=small_body['children']
    action_row=next(child for child in children if any(action.get('text')=='Refresh' for action in child.get('children',[])))
    primary,secondary=action_row['children'][0],action_row['children'][1:]
    action_row['children']=[primary]
    secondary_row=deepcopy(action_row)
    secondary_row.update(id='connection-secondary-actions',children=secondary)
    for action in (primary,*secondary):
     action['layout']['height']=28
    children.remove(action_row)
    children[1:1]=[action_row,secondary_row]
    small_footer['layout']['height']=28
    for action in small_footer['children']:
     action['layout']['height']=28
    screen['variants'].append({'shape':'round','min_height':241,'max_width':319,'max_height':319,
                               'priority':42,'root':small_setup})
    tight_setup=deepcopy(small_setup)
    tight_header,tight_body,tight_footer=tight_setup['children']
    tight_setup['layout'].update(gap=0,padding={'top':7,'right':0,'bottom':12,'left':0})
    tight_header['layout'].update(min_height=15)
    tight_heading=tight_header['children'][-1]
    tight_heading['style']['text_role']='caption'
    tight_body['layout']['gap']=1
    if key=='connection':
     status_readback=tight_body['children'][0]
     status_readback['text']='Disconnected'
     status_readback['bindings']['text']=status_readback['bindings']['text'].replace(
         'Controller disconnected','Disconnected').replace('Connecting to controller…','Connecting…').replace(
         'Disconnecting from controller…','Disconnecting…').replace('Controller connection failed','Connection failed')
     guidance=next(node for node in tight_body['children']
                   if 'Review connection and alarms before operating.' in node.get('bindings',{}).get('text',''))
     guidance['bindings']['text']=guidance['bindings']['text'].replace(
         'Review connection and alarms before operating.','Review link and alarms.').replace(
         'Wait for the connection to settle.','Wait for the connection.')

    tight_primary=tight_body['children'][1]
    tight_secondary=tight_body['children'][2]
    if key=='connection-review':
     tight_primary['children'][0].update(text='Setup',a11y={'label':'Connection'})
    for action in (*tight_primary['children'],*tight_secondary['children'],*tight_footer['children']):
     action['layout']['height']=22
     action['style']['text_role']='caption'
    tight_primary['layout']['gap']=2
    tight_secondary['layout']['gap']=2
    if key=='connection':
     tight_body['children'][1:3]=[tight_secondary,tight_primary]
    tight_footer['layout'].update(gap=2,height=22)
    screen['variants'].append({'shape':'round','min_height':160,'max_width':240,'max_height':240,
                               'priority':42,'root':tight_setup})
   if key=='preflight-center':
    tight_library=deepcopy(round_setup)
    library_header,library_body,library_footer=tight_library['children']
    library_header['children'][-1].update(text='Prepare',a11y={'label':'Preparation library'})
    tight_library['layout'].update(gap=0,padding={'top':7,'right':0,'bottom':12,'left':0})
    library_header['layout'].update(min_height=15)
    library_header['children'][-1]['style']['text_role']='caption'
    for action in library_body['children']:
     action['text']=action['text'].replace(' preparation',' setup')
     action['layout']['height']=28
     action['style']['text_role']='caption'
    library_footer['layout'].update(gap=2,height=22)
    for action in library_footer['children']:
     action['layout']['height']=22
     action['style']['text_role']='caption'
    screen['variants'].append({'shape':'round','min_height':160,'max_width':240,'max_height':240,
                               'priority':42,'root':tight_library})
   large_setup=deepcopy(round_setup)
   large_header,large_body,large_footer=large_setup['children']
   large_heading=large_header['children'][-1]
   if key=='preflight-center':
    large_heading.update(text='Preparation library')
   large_heading['style']['text_role']='compact_title'
   large_setup['layout']['padding'].update(top=10,bottom=22)
   for child in large_body['children']:
    for action in ([child] if child['kind']=='button' else child.get('children',[])):
     if action['kind']=='button':
      action['layout']['height']=40
      action['style']['text_role']='button'
   large_footer['layout']['height']=40
   for action in large_footer['children']:
    action['layout']['height']=40
   screen['variants'].append({'shape':'round','min_height':480,
                              'priority':42,'root':large_setup})
  if key=='output-editors':
   compact=next(variant for variant in screen['variants'] if variant['priority']==10)
   round_outputs=deepcopy(compact['root'])
   round_outputs['layout'].update(gap=2,padding={'top':6,'right':0,'bottom':18,'left':0})
   header,body,footer=round_outputs['children']
   heading_node=header['children'][-1]
   heading_node.update(text='Output setpoints',wrap='none',max_lines=1,a11y={'label':'Mapped output controls'})
   header['children']=[heading_node]
   for action in body['children']:
    if action['kind']!='button':continue
    action['layout']['height']=38
    action['style']['text_role']='button'
   footer['layout']['height']=32
   for action in footer['children']:
    action['layout']['height']=32
    action.update(wrap='none',max_lines=1)
   screen['variants'].append({'shape':'round','min_height':320,'max_height':479,'max_width':479,
                              'priority':41,'root':round_outputs})
  if key=='coordinate-center':
   compact=next(variant for variant in screen['variants'] if variant['priority']==10)
   round_motion=deepcopy(compact['root'])
   round_motion['layout'].update(gap=2,padding={'top':6,'right':0,'bottom':18,'left':0})
   header,body,footer=round_motion['children']
   heading_node=header['children'][-1]
   heading_node.update(text='Motion',wrap='none',max_lines=1,a11y={'label':'Motion and coordinates'})
   header['children']=[heading_node]
   for action in body['children']:
    action['layout']['height']=30
    action['style']['text_role']='button'
   footer['layout']['height']=32
   for action in footer['children']:
    action['layout']['height']=32
    action.update(wrap='none',max_lines=1)
   screen['variants'].append({'shape':'round','min_height':320,'max_height':479,'max_width':479,
                              'priority':41,'root':round_motion})
  if key=='settings' and family!='universal-small':
   compact_settings=next(v for v in screen['variants'] if v.get('priority')==10)
   settings=deepcopy(compact_settings['root'])
   settings_header,settings_body,settings_footer=settings['children']
   settings_heading=settings_header['children'][-1]
   settings_heading.update(text='Settings',wrap='none',max_lines=1,a11y={'label':'Settings and information'})
   settings_heading['style']['text_role']='tiny_title'
   settings_header['children']=[settings_heading]
   settings['layout']['padding']={'top':6,'right':0,'bottom':18,'left':0}
   for child in settings_body['children']:
    for action in ([child] if child['kind']=='button' else child.get('children',[])):
     if action['kind']=='button':
      action['layout']['height']=32
   settings_footer['layout']['height']=32
   for action in settings_footer['children']:
    action.update(wrap='none',max_lines=1)
    action['layout']['height']=32
   screen['variants'].append({'shape':'round','min_height':320,'max_width':479,'max_height':479,
                              'priority':41,'root':settings})
  round_reference_routes=('workspace-guide','health-center','output-reference','sd-review','network-review',
                          'live-inputs','live-power','live-network','diagnostics')
  roomy_guarded_reference=key in (*round_operation_titles,*round_peripheral_titles) and not short_preflight and condition!='false'
  roomy_round_preparation_routes=('homing-review','offset-review','care-center','prepare','tune','care-motion',
                                 *round_reference_routes)
  roomy_small_move=key=='move-axis' and family=='universal-small'
  if roomy_guarded_reference or roomy_small_move or key in ('tools','tool-detail','zero-confirm','coordinate-system','motion-step-menu','zero-work-origin',
             *roomy_round_preparation_routes) or (key=='z-offset' and key in round_preparation_titles):
   roomy_base=available_root if roomy_guarded_reference and condition else screen['root']
   roomy_layouts=[({'min_width':320},roomy_base)]
   if roomy_small_move:
    roomy_layouts.append(({'min_width':320,'priority':41,'when':condition},available_root))
   if family=='universal-large':
    medium=next(variant for variant in screen['variants'] if variant['priority']==5)
    roomy_layouts=[({'min_width':medium['min_width'],'max_width':medium['max_width']},medium['root'])]
    if key in ('coordinate-system','zero-work-origin'):
     heading=screen['root']['children'][0]['children'][-1]
     heading.update(wrap='none',max_lines=1)
     heading['style']['text_role']='compact_title'
    else:
     roomy_layouts.append(({'min_width':medium['max_width']+1},roomy_base))
   for widths,base in roomy_layouts:
    root=deepcopy(base)
    header=root['children'][0]
    heading=header['children'][-1]
    header['children']=[heading]
    heading.update(wrap='none',max_lines=1)
    if key=='tools':
     heading.update(text='Tools',a11y={'label':'Tool selection'})
    if key=='zero-confirm':
     heading.update(text=SHORT_ROUND_TITLES[key],a11y={'label':'Set G54 origin'})
    if key=='motion-step-menu':
     heading['bindings']['text']='parameters.mode == "fine" ? "Fine motion" : "Coarse motion"'
    if key=='care-motion':
     heading.update(text='Motion inspection',a11y={'label':titles[key]})
    if key in round_reference_routes:
     heading.update(text=round_preparation_titles[key],a11y={'label':titles[key]})
    if roomy_guarded_reference:
     heading.update(text=round_fallback_titles[key],a11y={'label':titles[key]})
    heading['style']['text_role']='tiny_title'
    if roomy_small_move:
     root['layout']['padding']={'top':3,'right':3,'bottom':22,'left':3}
     for control in root['children'][-1]['children']:
      control.update(wrap='none',max_lines=1)
    screen['variants'].append({'shape':'round',**widths,'min_height':320,'priority':widths.get('priority',40),'root':root,
                               **({'when':condition} if roomy_guarded_reference and condition else {})})
  if family=='universal-small' and key in ('health-center','operation-center','output-reference','print-reference','workspace-guide'):
   guide_roots=[variant for variant in screen['variants'] if variant.get('shape')=='round'
                and variant.get('min_height')==320
                and variant.get('priority') in ({35,40} if key=='print-reference' else {40})]
   if key=='operation-center':
    guide_roots=[{'root':screen['root']}]
   for variant in guide_roots:
    root=deepcopy(variant['root'])
    header,body,footer=root['children']
    heading=header['children'][-1]
    header['children']=[heading]
    heading.update(wrap='none',max_lines=1)
    heading['style']['text_role']='compact_title'
    if key=='operation-center':
     heading.update(text='Operations',a11y={'label':'Choose operation'})
    root['layout'].update(gap=4,padding={'top':16,'right':0,'bottom':12,'left':0})
    body['layout']['gap']=5
    def guide_typography(control):
     style=control.get('style',{})
     if control['kind']=='text' and style.get('text_role')=='caption':
      style['text_role']='body'
     elif control['kind']=='button':
      style['text_role']='button'
      control['layout']['height']=34
     for child in control.get('children',[]):
      guide_typography(child)
    guide_typography(body)
    if key=='health-center':
     for child in body['children']:
      for action in child.get('children',[]):
       if action.get('text')=='Connection':
        action.update(text='Link',wrap='none',max_lines=1)
    if key=='output-reference':
     mapping_labels={'Thermal mapping review':'Heater mapping','Spindle mapping review':'Spindle mapping'}
     for action in body['children']:
      if action.get('text') in mapping_labels:
       action['text']=mapping_labels[action['text']]
       action['layout']['height']=44
    if key=='workspace-guide':
     section=body['children'][0]
     actions=[child for child in section['children'] if child['kind']=='button']
     next(child for child in actions if child.get('text')=='Motion and coordinates')['text']='Motion'
     guidance=next(child for child in section['children'] if child.get('text','').startswith('Prepare the machine'))
     body['children']=[*actions,*body['children'][1:],guidance]
    footer['layout']['height']=34
    for action in footer['children']:
     action['layout']['height']=34
     action['style']['text_role']='button'
    screen['variants'].append({**({'when':variant['when']} if 'when' in variant else {}),
                               'shape':'round','min_width':320,'min_height':320,'max_width':479,'max_height':479,
                               'priority':42,'root':root})
  if key==observation_key:
   roomy_layouts=[{'root':screen['root'],'priority':0},
                  *(variant for variant in screen['variants'] if variant['priority'] in (1,5))]
   for variant in roomy_layouts:
    root=deepcopy(variant['root'])
    header=root['children'][0]
    heading=header['children'][-1]
    header['children']=[heading]
    heading.update(text='Axis readings',wrap='none',max_lines=1)
    heading['bindings']['text']=heading['bindings']['text'].replace(' observations',' readings')
    heading['style']['text_role']='tiny_title'
    if family=='universal-small':
     root['layout']['padding']={'top':3,'right':3,'bottom':22,'left':3}
     for control in root['children'][-1]['children']:
      control.update(wrap='none',max_lines=1)
    if family=='universal-small' and variant['priority']==1:
     # Position values need the full chord when their captions and units are visible.
     body=root['children'][-2]
     positions=next(child for child in body['children'] if len(child.get('children',[]))==3
                    and child['children'][0].get('children',[{}])[0].get('text')=='Displayed position')
     reference=body['children'][body['children'].index(positions)+1]
     for readings in (positions,reference):
      readings['layout'].update(direction='column',wrap=False,gap=2)
      for card in readings['children']:
       card['layout'].pop('basis',None)
       card['layout'].update(grow=0,shrink=0,gap=2,padding=3)
    screen['variants'].append({'min_width':320,**variant,'shape':'round',
                               'min_height':320,'priority':40+variant['priority'],'root':root})
  if family=='universal-large' and key=='live-power':
   medium=next(v for v in screen['variants'] if v.get('priority')==5)
   rails=deepcopy(medium['root'])
   header,body,controls=rails['children']
   heading=header['children'][-1]
   heading.update(text_rotation=-90,wrap='none',max_lines=1,layout={'shrink':0})
   heading['style'].update(text_role='caption')
   icon=header['children'][0]
   icon['layout'].update(width=18,height=18)
   header['layout']={'direction':'column','align':'center','justify':'center','gap':6,'padding':6,'shrink':0}
   header['style'].update(background='surface',radius=8)
   readings=body['children'][-1]
   readings['layout'].update(wrap=False)
   for card in readings['children']:
    card['layout'].update(basis=0,grow=1,min_width=0)
   controls['layout']={'direction':'column','align':'stretch','shrink':0,'gap':6}
   for control,icon in zip(controls['children'],('arrow-left','player-stop')):
    control.update(asset='icons/'+icon+'.png',icon_stack=True,wrap='none',max_lines=1)
    control['layout']={'basis':0,'grow':1}
   rails['children']=[header,body,controls]
   rails['layout'].update(direction='row',align='stretch',gap=8)
   screen['variants'].append({'shape':'rect','min_width':540,'max_width':699,
                              'min_height':160,'max_height':220,'priority':30,'root':rails})
  if key=='preferences':
   compact_preferences=next(variant for variant in screen['variants'] if variant['priority']==10)
   round_preferences=deepcopy(compact_preferences)
   round_preferences.update(shape='round',min_width=160,priority=45)
   presets=round_preferences['root']['children'][1]['children'][2]
   for choice in presets['children']:
    choice['layout']['basis']={'percent':45}
   screen['variants'].append(round_preferences)
  added_long_bar=[]
  if (family,key)!=('universal-large','live-power'):
   added_long_bar=long_bar_variants(screen)
   screen['variants'].extend(added_long_bar)
  if key=='preferences':
   # These four presets fit in one row on a full panel. Compact variants keep wrapping.
   if structure not in ('compact','workspace'):
    screen['root']['children'][1]['children'][2]['layout']['wrap']=False
  restore_header_icons(screen)
  compact_task_titles={
      **{name:round_preparation_titles[name] for name in ('stock','media-load','laser-material')},
      'filament':'Filament','output-editors':'Output controls','preferences':'Preferences',
      'settings':'Settings',
      'axis-info':'Axis readings',observation_key:'Axis readings',
  }
  if key in compact_task_titles:
   for variant in screen['variants']:
    if variant.get('shape')=='round' or variant.get('max_width')==319 or variant.get('max_height')==240:
     heading=variant['root']['children'][0]['children'][-1]
     if heading.get('text')==titles[key]:
      heading.update(text=compact_task_titles[key],a11y={'label':titles[key]})
     if key=='preferences' and variant.get('shape')=='round' and heading.get('text')=='Preferences':
      heading.update(wrap='none',max_lines=1)
      heading['style']['text_role']='caption'
  prune_hidden_controls(screen)
  if SHARED_TASK_PILOT is not None and SHARED_TASK_PILOT.family_routes.get(family,{}).get(key):
   prune_absent_links(screen,{name+'.yaml' for name in pages if name in parameters or family_page_availability(family,name)!='false'})
  interface_text(screen)
  # Presentation is decided last, once every behaviour pass has finished with the tree.
  polish_screen(screen,key=key,dashboard=key in ('home','override-adjust'),prune=lambda candidate:prune_foreign_sizes(candidate,family))
  if SHARED_TASK_PILOT is not None:
   screen=SHARED_TASK_PILOT.relocate(family,key,screen,route_alias)
   destination=SHARED_TASK_PILOT.family_routes.get(family,{}).get(key)
   if destination:shared_layouts[destination]=(key,len(added_long_bar))
  if key=='home':
   screen.setdefault('extensions',{})['smoothie:requires-controller']=True
  apply_short_display(screen,icons='shared/icons/',root=key=='home',machine_status=key not in ('home','status'))  # the home screen shows the machine state itself
  if 'smoothie-control:route-alias' in screen.get('extensions',{}):
   generated=screen_source(screen,'# Generated by ../generate.py; edit the authoring source to preserve changes.\n',family,key,len(added_long_bar))
   family_files.stub(key+".yaml",generated,keep=True)
   continue
  if key in ('fans','switches'):
   # Component expansion is counted over every layout in the file (512 per screen), and 16 switch rows take 144 of
   # it per layout. The list scrolls at every size, so only the layouts that really differ are kept.
   screen['variants']=[v for v in screen.get('variants',[]) if v.get('shape')=='round']
  family_files.screen(key+'.yaml',screen)
  built_screens[key]=(screen,len(added_long_bar))
 frame,frame_opt_outs=frame_pass.apply(family,{key:built[0] for key,built in built_screens.items()}) if FRAMES_ENABLED else (None,{key:'frames disabled' for key in built_screens})
 print(json.dumps({'type':'frame_pass','family':family,'screens':len(built_screens),'frame':frame is not None,'opted_out':len(frame_opt_outs),'reasons':dict(Counter(frame_opt_outs.values()))}))
 if frame is not None:
  family_files.keep.add('frame.yaml')
  write_file('frame.yaml','# Generated by ../generate.py (frame_pass.py): the page header and footer shared by this set.\n'+yaml(frame,step=2)+'\n')
 for key,(screen,long_bars) in built_screens.items():
  opt_out_note=''
  if frame is not None and key in frame_opt_outs:
   screen['frame']='none'
   opt_out_note='# frame: none because '+frame_opt_outs[key]+'.\n'
  header='# Generated by ../generate.py; edit the authoring source to preserve changes.\n'+opt_out_note
  write_file(key+'.yaml',screen_source(screen,header,family,key,long_bars))
 manifest={'schema_version':'0.1','package_id':'smoothie-control.interface.'+family,'package_version':'0.1.0','entry_screen':'home.yaml','theme':'theme.yaml','required_capabilities':[],'plugins':[]}
 if SHARED_TASK_PILOT is not None:
  required=SHARED_TASK_PILOT.requirements(family,family_files.screens|set(family_files.stubs))
  if required:manifest['required_content']=required
 if frame is not None:
  manifest['frame']='frame.yaml'
  manifest['required_content']=sorted({*manifest.get('required_content',[]),'frame.yaml'})
 family_files.manifest=manifest  # written once the shared pages are finished: they add their own links
 return {'id':family,'label':title,'path':family+'/package.yaml','entry_screen':'home.yaml','structure':structure,'theme':theme_name,'screen_count':0,'sources':SOURCES[family],'status':'authored-unverified'},family_files

authored=[author_family(*family) for family in FAMILIES]
catalogue=[entry for entry,_ in authored]
# One icon folder for every interface set: examples/shared-screens/icons (referenced as shared/icons/<name>.png).
SHARED_ICONS=OUTPUT_PROJECT/'examples/shared-screens/icons'
SHARED_ICONS.mkdir(parents=True,exist_ok=True)
for asset in sorted((PROJECT/'demos/3d-printer/icons').glob('*.png')):
 write_generated(SHARED_ICONS/asset.name, asset.read_bytes())
write_generated(SHARED_ICONS/'LICENSE.txt', (PROJECT/'demos/3d-printer/icons/LICENSE.txt').read_bytes())
for icon in sorted(USED_ICONS):
 if not (SHARED_ICONS/(icon+'.png')).exists():
  write_generated(SHARED_ICONS/(icon+'.png'), (PROJECT/'assets/icons/tabler/png'/(icon+'.png')).read_bytes())
finished_links={}
if SHARED_TASK_PILOT is not None:
 for destination,screen in SHARED_TASK_PILOT.definitions():
  apply_short_display(screen,icons='shared/icons/',machine_status=shared_layouts[destination][0] not in ('home','status'))  # the status screen shows the machine state itself
  path=OUTPUT_PROJECT/'examples/shared-screens'/(destination.removeprefix('shared/')+'.yaml')
  path.parent.mkdir(parents=True,exist_ok=True)
  key,long_bar_count=shared_layouts[destination]
  source=screen_source(screen,'# Generated by examples/interface-sets/generate.py.\n','shared',key,long_bar_count)
  finished_links[destination]=set(re.findall(r'"?target"?: ?"([^"]+[.]yaml)"',source))
  write_generated(path, source)
for entry,family_files in authored:
 manifest=family_files.manifest
 local=family_files.screens|set(family_files.stubs)
 links={target for destination,targets in finished_links.items() if destination+'.yaml' in manifest.get('required_content',[])
        for target in targets if target in local}
 if links:manifest['required_content']=sorted({*manifest['required_content'],*links})
 write_generated(OUTPUT_ROOT/entry['id']/'package.yaml', yaml(manifest)+'\n')
 requirements=SHARED_TASK_PILOT.requirements(entry['id'],family_files.screens|set(family_files.stubs)) if SHARED_TASK_PILOT is not None else ()
 entry['screen_count']=family_files.finish(requirements)
assert all(isinstance(item['label'],str) and item['label']==family[1]
           for item,family in zip(catalogue,FAMILIES)), 'Interface catalogue labels must retain their family names'
write_generated(OUTPUT_ROOT/'catalogue.json', json.dumps({'schema_version':'0.1','default_preserved':'demos/3d-printer','interfaces':catalogue},ensure_ascii=False,indent=2)+'\n')
# Read every local corpus record, including every graph node/edge and its evidence,
# to produce a durable authoring index. This does not validate the corpus or packages.
corpus=[]
for path in sorted((PROJECT/'docs/research/panel-research/data').glob('*.json')):
 raw=path.read_bytes(); document=json.loads(raw)
 records=document if isinstance(document,list) else [document]
 for record in records:
  if not isinstance(record,dict) or 'screens' not in record:continue
  corpus.append({'id':record.get('id'),'record':str(path.relative_to(PROJECT)),
                 'sha256':hashlib.sha256(raw).hexdigest(),
                 'screens':len(record.get('screens',[])), 'transitions':len(record.get('transitions',[]))})
write_generated(OUTPUT_ROOT/'research-index.json', json.dumps({
 'basis':'docs/research/panel-research/comparative-synthesis.md', 'records':corpus},indent=2)+'\n')
print(json.dumps({'type':'artifact','path':str(OUTPUT_ROOT/'catalogue.json'),'families':len(catalogue),'screens':sum(i['screen_count'] for i in catalogue),'research_records_read':len(corpus),'qualification':'source generation only; no tests or compilation'}))
# Restore each screen's review notes (description and routes) on the regenerated files.
subprocess.run([sys.executable,str(PROJECT/'tools/screen-notes/annotate.py'),'--project',str(OUTPUT_PROJECT)],check=True)
