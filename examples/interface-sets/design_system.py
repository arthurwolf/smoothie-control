"""Shared, evidence-informed task authoring. This module never performs I/O.

Screen content is real observation or a clearly named operator instruction. Navigation
never starts a machine routine. Machine actions stay with the typed existing screens.
"""
from copy import deepcopy


def _kit(h):
    node, text, nav = h['node'], h['text'], h['nav']
    def label(value, role='caption', color='muted', bind=None):
        result = text(value, bind)
        result['style'].update(text_role=role, foreground=color, background='transparent')
        return result
    def panel(children, accent=False):
        return node('container', children=children,
                    layout={'direction':'column','gap':6,'padding':8,'shrink':0},
                    style={'background':'raised' if accent else 'surface','radius':12})
    def metric(name, expr, unit=''):
        binding = 'concat(text('+expr+' ?? "—"), '+repr(unit).replace("'", '"')+')'
        if expr in ('machine.job.elapsed_s.value', 'machine.job.remaining_s.value'):
            binding = expr.removesuffix('.value') + '.validity == "known" ? ' + binding + ' : "—"'
        return panel([label(name), label('—', 'section', 'foreground', binding)])
    def section(title, subtitle, children):
        return panel([label(title,'section','foreground'),label(subtitle,'caption')]+children)
    def link(title, target, description='', feature=None):
        result=nav(title,target)
        result['layout'].update(height=48)
        result['style'].update(radius=8)
        if feature:result['visible_when']='machine.interface_profile.'+feature+' == true'
        return panel([result,label(description)]) if description else result
    def grid(children):
        for child in children:child['layout'].update(grow=1,basis={'percent':45})
        return node('container',children=children,layout={'direction':'row','wrap':True,'gap':8,'shrink':0},style={'background':'transparent'})
    return node,label,panel,metric,section,link,grid


def _dashboard(kind,h):
    node,label,panel,metric,section,link,grid=_kit(h)
    names={'printer':('Print workspace','From preparation to the final layer'),
           'cnc':('Machining workspace','Reference • set up • run'),
           'laser':('Laser workspace','Material • focus • artwork'),
           'plotter':('Drawing workspace','Media • pen • origin'),
           'lathe':('Turning workspace','Workholding • tool • program'),
           'hybrid':('Multi-process workspace','Choose the operation that matches your installed toolhead'),
           'unknown':('Machine workspace','Waiting for automatic configuration discovery')}
    title,subtitle=names[kind]
    icon_asset={'printer':'printer','cnc':'hammer-drill','laser':'flame','plotter':'vector-bezier','lathe':'tools','hybrid':'assembly','unknown':'plug-connected'}[kind]
    state=label('Unknown','section','accent','text(machine.machine_state ?? "Unknown")')
    state.update(max_lines=1,overflow='ellipsis')
    state['layout'].update(width={'percent':100})
    connection=label('Disconnected','caption','muted','text(machine.connection_state ?? "disconnected")')
    connection.update(max_lines=1,overflow='ellipsis')
    connection['layout'].update(width={'percent':100})
    summary=node('container',children=[label('MACHINE STATE'),state,connection],layout={'direction':'column','gap':3,'grow':1,'basis':0,'shrink':0},style={'background':'transparent'})
    hero=panel([node('container',children=[summary,_schematic(kind,node)],layout={'direction':'row','gap':8,'align':'center','shrink':0},style={'background':'transparent'})],True)
    hero['style']['background']='transparent'
    hero['layout'].update(padding=0,gap=0)
    values=[]
    for axis in (['x','z'] if kind=='lathe' else ['x','y','z']):
        card=metric(axis.upper()+' position','machine.axes.'+axis+'.value',' mm')
        card['visible_when']=_axis_visible(axis,'universal' if kind in ('hybrid','unknown') else kind)
        values.append(card)
    if kind=='printer':
        hot=metric('Hotend','at(machine.temperatures, machine.interface_profile.hotend_output).value',' °C');hot['visible_when']='machine.interface_profile.extruder == true'
        bed=metric('Build plate','at(machine.temperatures, machine.interface_profile.bed_output).value',' °C');bed['visible_when']='machine.interface_profile.heated_bed == true'
        values=[hot,bed]
    if kind in ('cnc','lathe'):
        spindle=metric('Spindle','machine.spindle.speed.value',' rpm')
        spindle['visible_when']='machine.interface_profile.spindle == true'
        values.append(spindle)
    if kind=='laser':values.append(metric('Door','machine.door'))
    if kind=='hybrid':
        for name,expr,unit,condition in [
          ('Hotend','at(machine.temperatures, machine.interface_profile.hotend_output).value',' °C','machine.interface_profile.printer == true && machine.interface_profile.extruder == true'),
          ('Bed','at(machine.temperatures, machine.interface_profile.bed_output).value',' °C','machine.interface_profile.printer == true && machine.interface_profile.heated_bed == true'),
          ('Spindle','machine.spindle.speed.value',' rpm','machine.interface_profile.spindle == true && (machine.interface_profile.cnc == true || machine.interface_profile.lathe == true)'),
          ('Door','machine.door','','machine.interface_profile.laser == true'),
        ]:
            card=metric(name,expr,unit);card['visible_when']=condition;values.append(card)
    setup={'printer':'print-preflight','cnc':'milling-preflight','laser':'laser-preflight','plotter':'drawing-preflight','lathe':'turning-preflight','hybrid':'operation-center','unknown':'connection'}[kind]
    noun={'printer':'Print','cnc':'Program','laser':'Artwork','plotter':'Drawing','lathe':'Program','hybrid':'Job','unknown':'Job'}[kind]
    links=[link('Prepare',setup),link('Choose file','jobs'),link('Current job','job'),link('Move axes','motion')]
    for task in links:task['layout']['height']=40
    links[1]['style'].update(background='accent',foreground='on_accent')
    if kind=='hybrid':links[0]=link('Tasks','operation-center')
    for task,icon in zip(links,['tools','folder','player-play','arrows-move']):
        task['asset']='icons/'+icon+'.png'
        task['text']={'Choose file':'Files','Current job':'Job','Move axes':'Move'}.get(task['text'],task['text'])
        task['layout']['height']=44
        if task is not links[1]:task['style'].update(background='raised',foreground='foreground')
    return [hero,grid(links),grid(values)]


def home_versions(family,helpers):
    """Ordered mutually exclusive semantic home roots; screen variants own selection."""
    flags=['printer','cnc','laser','plotter','lathe']
    tests={f:'machine.interface_profile.'+f+' == true' for f in flags}
    hybrid=' || '.join('('+tests[a]+' && '+tests[b]+')' for i,a in enumerate(flags) for b in flags[i+1:])
    result=[]
    for flag in flags:
        when=tests[flag]+' && '+' && '.join('machine.interface_profile.'+other+' != true' for other in flags if other!=flag)
        result.append((when,_dashboard(flag,helpers),flag.title()))
    result.append(('('+hybrid+')',_dashboard('hybrid',helpers),'Hybrid'))
    return result


def enhance_family(family,title,pages,titles,parents,helpers):
    node,label,panel,metric,section,link,grid=_kit(helpers)
    req=helpers['req']
    adaptive=family.startswith('universal')
    kind=family if family in ('printer','cnc','laser','plotter','lathe') else 'printer'
    def page(key,name,children,parent='workspace-guide'):
        pages[key]=children;titles[key]=name;parents[key]=parent
    def guide(key,name,lead,steps,links,parent='workspace-guide'):
        page(key,name,[panel([label(name,'section','foreground'),label(lead)])]+
             [section(str(i+1).zfill(2)+'  '+heading,body,[]) for i,(heading,body) in enumerate(steps)]+
             [link(a,b) for a,b in links],parent)
    if adaptive:pages['home']=_dashboard('unknown',helpers)
    elif family not in ('marlin','smoothie-glcd','prusa'):pages['home']=_dashboard(kind,helpers)
    else:
        pages['home'].insert(0,panel([label(title,'section','foreground'),label('Machine state','caption',bind='text(machine.machine_state ?? "Unknown")')]))
    if family in ('marlin','smoothie-glcd'):
        connection_card=metric('Connection','machine.connection_state')
        connection_card['children'][1]['style']['text_role']='caption'
        connection_card['children'][1].update(max_lines=1,overflow='ellipsis')
        pages['home']=[label('Unknown','section','accent','text(machine.machine_state ?? "Unknown")'),label('No selected file','caption','muted','text(machine.job.path ?? "No selected file")'),grid([metric('Progress','machine.job.percent.value',' %'),connection_card]),grid([link('Main menu','main'),link('Tune','tune')])]
    if family=='prusa':
        actions=pages['home'][1:]
        for action in actions:action['layout']['height']=44
        actions[0]['style'].update(background='accent',foreground='on_accent')
        state=label('Unknown','caption','muted','concat(text(machine.machine_state ?? "Unknown"), " · ", text(machine.connection_state ?? "disconnected"))')
        state.update(max_lines=1,overflow='ellipsis')
        pages['home']=[state,grid(actions)]
    axis_metrics=[]
    for axis in ['x','y','z','a']:
        card=metric(axis.upper(),'machine.axes.'+axis+'.value',' configured units' if axis=='a' else ' mm')
        card['visible_when']=_axis_visible(axis,family)
        axis_metrics.append(card)
    pages['status']=[panel([label('Live machine','section','foreground'),label('Unknown','section','accent','text(machine.machine_state ?? "Unknown")')]),grid(axis_metrics),grid([metric('Job state','machine.job.state'),metric('Progress','machine.job.percent.value',' %')]),link('Detailed observations','observation-center'),req('Refresh observations','refresh_status')]
    original_job=deepcopy(pages['job'])
    pages['job']=[panel([label('Current job','caption'),label('No selected job','section','foreground','text(machine.job.path ?? "No selected job")'),label('Unknown','caption','accent','text(machine.job.state ?? "unknown")')]),grid([metric('Complete','machine.job.percent.value',' %'),metric('Elapsed','machine.job.elapsed_s.value',' s'),metric('Remaining','machine.job.remaining_s.value',' s')]),section('Running controls','Requests are confirmed by fresh controller observations.',original_job[5:]),link('Job recovery guide','job-recovery')]
    page('workspace-guide','Workspace guide',[section('A deliberate operating sequence','Prepare the machine, review the selected program, then run with clear observations.',[link('Preparation library','preflight-center'),link('Job lifecycle','job-center'),link('Machine health','health-center'),link('Motion and coordinates','coordinate-center'),link('Care and inspection','care-center')])],'settings')
    page('preflight-center','Preparation library',[link('Print preparation','print-preflight',feature='printer' if adaptive else None),link('Milling preparation','milling-preflight',feature='cnc' if adaptive else None),link('Laser preparation','laser-preflight',feature='laser' if adaptive else None),link('Drawing preparation','drawing-preflight',feature='plotter' if adaptive else None),link('Turning preparation','turning-preflight',feature='lathe' if adaptive else None)])
    page('operation-center','Choose operation',[link('Printing','print-preflight',feature='printer'),link('Milling / routing','milling-preflight',feature='cnc'),link('Laser','laser-preflight',feature='laser'),link('Plotting','drawing-preflight',feature='plotter'),link('Turning','turning-preflight',feature='lathe'),label('Only operations reported by automatic configuration discovery are shown. A discovered module does not grant command authority.')])
    # Distinct inspection routes: each page has its own practical decision and continuation.
    specs=[
      ('print-preflight','Print preparation','A clear path from cold machine to reviewed print.', [('Build surface','Inspect adhesion, debris and clearance.'),('Material path','Check spool, filament path and material compatibility.'),('Thermal setup','Use mapped hotend and bed controls; verify actual readings.')],[('Build surface','build-surface'),('Material path','material-path'),('Temperatures','temperature'),('Choose print','jobs')]),
      ('milling-preflight','Milling preparation','Establish the mechanical setup before loading a program.', [('Workholding','Secure stock and inspect cutter travel.'),('Reference','Home only where a reviewed homing sequence exists.'),('Coordinates','Verify the active work offset and tool datum.')],[('Workholding','workholding-review'),('Reference','homing'),('Datum','datum-review'),('Choose program','jobs')]),
      ('laser-preflight','Laser preparation','Prepare material, enclosure and focus before artwork.', [('Material','Verify the material is approved for this laser.'),('Enclosure','Check extraction and physical interlocks.'),('Focus','Set focus using the machine-approved procedure.')],[('Material','laser-material-review'),('Enclosure','enclosure-review'),('Focus','laser-focus'),('Choose artwork','jobs')]),
      ('drawing-preflight','Drawing preparation','Align media and establish a clean drawing origin.', [('Media','Load, align and clamp the sheet or roll.'),('Pen','Inspect pen seating and clearance.'),('Origin','Set the drawing datum with pen raised.')],[('Media','media-alignment'),('Pen','pen-inspection'),('Origin','datum-review'),('Choose drawing','jobs')]),
      ('turning-preflight','Turning preparation','Confirm workholding, tool and coordinate convention.', [('Chuck','Inspect grip, protrusion and clearance.'),('Tool','Verify insert, orientation and tool number.'),('Coordinates','Check X units and Z datum; no diameter conversion is assumed.')],[('Chuck','chuck-review'),('Tool','tool-inspection'),('Datum','turning-datum'),('Choose program','jobs')]),
    ]
    common=[
      ('build-surface','Build surface','A clean surface is a physical check.', 'Inspect debris, surface condition and nozzle clearance.', 'temperature'),
      ('material-path','Material path','Avoid loading against a cold or obstructed tool.', 'Inspect spool travel, guides and extruder engagement. This interface does not run a load macro.', 'filament'),
      ('first-layer','First-layer review','Observe the machine rather than assuming adhesion.', 'Check extrusion, adhesion and clearance. Use live Z only when authorized and appropriate.', 'babystep'),
      ('print-finish','Print finished','A finished program is not proof the part is ready to handle.', 'Confirm motion has stopped and temperatures are suitable before removing the part.', 'status'),
      ('workholding-review','Workholding review','Keep every clamp outside the intended cutting envelope.', 'Inspect fixation, stock protrusion and clearance. No automatic fixture check is claimed.', 'stock'),
      ('tool-inspection','Tool inspection','Verify the physical tool before selecting its controller number.', 'Check seating, wear and the approved tool-change procedure.', 'tools'),
      ('datum-review','Datum review','Machine and work coordinates serve different purposes.', 'Review the active work offset. Zeroing changes the program datum, not the machine reference.', 'work-offset'),
      ('clearance-review','Clearance review','Check the complete path before motion.', 'Inspect stock, clamps and travel. The interface does not simulate program bounds.', 'motion'),
      ('cutting-review','Cutting review','Review the program outside this generic controller.', 'Check tool, units, spindle direction and cutting parameters in the approved CAM workflow.', 'job-review'),
      ('machining-finish','Machining finished','Inspect only after motion and hazardous outputs stop.', 'Check the actual machine before unclamping or measuring the part.', 'status'),
      ('laser-material-review','Laser material review','Material approval is installation-specific.', 'Verify composition and suitability. No material recipe or assumed power is supplied.', 'laser-material'),
      ('enclosure-review','Enclosure review','An unknown door observation does not establish a safe enclosure.', 'Inspect extraction, cooling and physical interlocks. Software observations do not replace interlocks.', 'laser-material'),
      ('laser-focus-review','Focus review','Use the approved focus method for your lens and material.', 'Check material thickness and clearance. No automatic focus or test-fire action is supplied.', 'laser-focus'),
      ('artwork-review','Artwork review','Confirm the machine-selected file matches the intended artwork.', 'Check scale, units, origin and operation parameters in the source workflow.', 'job-review'),
      ('laser-finish','Laser operation finished','Keep extraction running according to the installation procedure.', 'Confirm output is off and the material can be safely handled.', 'status'),
      ('media-alignment','Media alignment','Straight media prevents drift throughout the drawing.', 'Inspect edges, feed rollers and clamps. No automatic alignment cycle is claimed.', 'media-load'),
      ('pen-inspection','Pen inspection','A tool number does not prove the pen is seated.', 'Inspect pen seating, tip condition and physical lift control.', 'pen'),
      ('drawing-review','Drawing review','Review scale and origin before plotting.', 'Confirm paper size, units and machine-side file selection. No clipping preview is available.', 'job-review'),
      ('drawing-finish','Drawing finished','Raise and park the pen with the installation-approved procedure.', 'Confirm the carriage has stopped before removing the media.', 'status'),
      ('chuck-review','Chuck and stock','Rotating stock needs a reviewed physical setup.', 'Inspect grip, protrusion, guards and tool clearance before spindle operation.', 'turning'),
      ('turning-datum','Turning datum','X may use radius or diameter conventions in the program.', 'This interface sends configured axis units unchanged. Verify the program convention and Z face datum.', 'work-offset'),
      ('insert-review','Insert review','Match the insert and holder to the operation.', 'Inspect edge condition, orientation and clearance. Tool geometry is not written here.', 'tools'),
      ('turning-finish','Turning finished','Confirm spindle and axes have stopped.', 'Use the machine-approved removal and measurement procedure.', 'status'),
      ('job-path-review','Machine file path','The machine SD and panel content SD are different stores.', 'Choose a returned machine file or commit its full machine-side path before selection.', 'jobs'),
      ('job-ready','Ready to start','Selection and start are separate deliberate actions.', 'Verify the selected path, physical setup and program review before requesting start.', 'job-review'),
      ('job-pause-guide','Pausing a job','Pause behavior depends on the machine service and firmware.', 'Request pause and verify fresh reported state before approaching the machine.', 'job'),
      ('job-resume-guide','Resuming a job','Recheck the interruption before continuing.', 'Inspect material, tool and machine state; resume only through the authorized running controls.', 'job'),
      ('job-cancel-guide','Cancelling a job','Cancellation ends the current job.', 'Check actual motion and outputs afterward; cancellation is not a safety-rated stop.', 'cancel-confirm'),
      ('job-recovery','After an interruption','Do not assume a disconnected program can resume.', 'Reconnect through host controls, refresh observations and inspect the actual machine before deciding.', 'connection'),
      ('motion-step-guide','Choosing a jog step','Use small increments near tools, stock and limits.', 'Each jog press is bounded. Start with fine movement and verify the configured units.', 'motion'),
      ('homing-review','Before homing','Homing is a physical movement sequence.', 'Inspect travel, fixtures and configured reference switches before issuing the request.', 'homing'),
      ('coordinate-reference','Coordinate reference','Machine reference and work datum are distinct.', 'Review homed observations and the active work offset separately.', 'axis-info'),
      ('offset-review','Offset review','Changing a datum affects subsequent program movement.', 'Verify sign, coordinate system and current position before committing an offset.', 'work-offset'),
      ('z-offset-review','Home Z offset review','Home offset is not a live work-origin adjustment.', 'M206 Z takes effect after homing and is not persisted by this interface.', 'z-offset'),
      ('thermal-review','Thermal mapping review','Output identity and units must be explicit.', 'Only mapped host outputs enable controls. Verify the expected hotend or bed mapping.', 'temperature'),
      ('fan-review','Cooling review','Fan control requires a mapped PWM output.', 'Verify mapping and observed cooling before changing a running process.', 'fan'),
      ('spindle-review','Spindle mapping review','RPM and normalized output are different units.', 'Only the configured mapping enables matching controls; verify rated tool and machine limits.', 'spindle'),
      ('probe-review','Probe observation','An input reading is not a calibrated probing cycle.', 'Inspect probe state and wiring. No generic automated cycle is offered.', 'probe'),
      ('connection-review','Connection review','A connection is not machine readiness.', 'Use host connection setup, then refresh status and review alarms before acting.', 'connection'),
      ('alarm-review','Alarm review','Diagnose the cause before any recovery.', 'Inspect the reported alarm and physical machine. No guessed reset command is sent.', 'alarms'),
      ('sd-review','Machine SD review','A partial listing may omit files.', 'Refresh the bounded listing or enter a full machine-side path. Directories are not runnable jobs.', 'jobs'),
      ('network-review','Network review','The interface only displays reported network information.', 'Configure transport through the host; credentials and network writes are not authored here.', 'connection'),
      ('care-surface','Surface care','Follow the machine and material maintenance procedure.', 'Inspect contamination and damage while the machine is in an appropriate stopped state.', 'status'),
      ('care-motion','Motion-system inspection','Maintenance requires the installation-approved isolation procedure.', 'Inspect wear, obstruction and lubrication requirements. This page performs no maintenance movement.', 'axis-info'),
      ('care-tool','Tool care','Inspect tooling under the approved stopped/isolation procedure.', 'Review wear, seating and replacement requirements before the next operation.', 'tools'),
      ('care-record','Maintenance record','Keep maintenance records in your established machine log.', 'This interface does not invent a maintenance database or claim an inspection was completed.', 'about'),
    ]
    for spec in specs:guide(*spec,parent='preflight-center')
    for key,name,lead,body,target in common:
        guide(key,name,lead,[('Inspect',body)],[('Open relevant controls',target)])
    page('job-center','Job lifecycle',[link(name,key) for key,name in [('job-path-review','Choose and select'),('job-ready','Ready to start'),('job-pause-guide','Pause'),('job-resume-guide','Resume'),('job-cancel-guide','Cancel'),('job-recovery','Recover after interruption')]])
    page('coordinate-center','Motion and coordinates',[link(name,key) for key,name in [('motion-step-guide','Jog increments'),('homing-review','Machine reference'),('coordinate-reference','Coordinate systems'),('offset-review','Work origin'),('z-offset-review','Home Z offset')]])
    page('care-center','Care and inspection',[link(name,key) for key,name in [('care-surface','Surface'),('care-motion','Motion system'),('care-tool','Tooling'),('care-record','Maintenance record')]])
    page('health-center','Machine health',[grid([metric('Connection','machine.connection_state'),metric('State','machine.machine_state')]),link('Alarms','alarm-review'),link('Connection','connection-review'),link('Machine SD','sd-review'),link('Network','network-review'),link('All observations','observation-center')])
    page('observation-center','Observed machine state',[link('Axis positions and reference','axis-info'),link('Thermal outputs','thermal-review',feature='extruder' if adaptive else None),link('Cooling','fan-review',feature='fan' if adaptive else None),link('Spindle','spindle-review',feature='spindle' if adaptive else None),link('Probe input','probe-review',feature='probe' if adaptive else None),link('Controller configuration','discovery')])
    pages['prepare'].insert(0,link('Guided preparation','preflight-center','Review the setup for the intended operation'))
    pages['settings'].insert(0,link('Workspace guide','workspace-guide','Operating sequences, inspection and recovery'))
    pages['extensions'].insert(0,link('Task library','workspace-guide'))
    # Every authored inspection remains reachable through a compact topic index.
    groups={'print-reference':['build-surface','material-path','first-layer','print-finish'],
            'mill-reference':['workholding-review','tool-inspection','datum-review','clearance-review','cutting-review','machining-finish'],
            'laser-reference':['laser-material-review','enclosure-review','laser-focus-review','artwork-review','laser-finish'],
            'plot-reference':['media-alignment','pen-inspection','drawing-review','drawing-finish'],
            'turn-reference':['chuck-review','turning-datum','insert-review','turning-finish'],
            'output-reference':['thermal-review','fan-review','spindle-review','probe-review']}
    for key,items in groups.items():page(key,key.replace('-',' ').title(),[link(titles[item],item) for item in items])
    pages['workspace-guide'].extend(link(titles[key],key) for key in groups)
    _functional_pages(family,pages,titles,parents,helpers)
    _job_states(family,pages,helpers)
    _refine_action_hierarchy(pages,titles,helpers)


def decorate_root(family,key,root):
    """Apply layout rhythm without assigning IDs or overriding compact text roles."""
    result=root
    if family=='universal-small':return result
    result.setdefault('layout',{}).update(padding=8,gap=8)
    def walk(n):
        if n.get('kind')=='button':
            n.setdefault('style',{}).update(radius=8)
        for child in n.get('children',[]):walk(child)
    walk(result)
    return result


def axis_observation_template(helpers, original_heading):
    """Build one observation body with axis-specific readouts and movement links."""
    _, _, _, metric, _, link, grid = _kit(helpers)
    title = 'Axis observations'
    axis_label = 'parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X"'
    heading = deepcopy(original_heading)
    icon, caption, _ = heading['children']
    reference_title = 'concat(' + axis_label + ', " position and reference")'
    del icon['a11y']['label']
    icon['bindings'] = {'text': reference_title}
    caption['text'] = 'Axis position and reference'
    caption['bindings'] = {'text': reference_title}
    endstop = lambda suffix: 'at(machine.endstops, concat(' + axis_label + ', "' + suffix + '"))'
    endstop_status = (
        '(at(machine.endstops, ' + axis_label + ') ?? at(machine.endstops, parameters.axis) ?? '
        'concat("Min ", ' + endstop('_min') + ' ?? "—", " · Max ", '
        + endstop('_max') + ' ?? "—"))'
    )
    body = [
        heading,
        grid([metric(caption, 'at(machine.' + field + ', parameters.axis).value')
              for caption, field in (('Displayed', 'axes'), ('Machine', 'machine_axes'), ('Work', 'work_axes'))]),
        grid([metric('Homed', 'at(machine.homed, parameters.axis)'),
              metric('Endstops', endstop_status)]),
        metric('Reading validity', 'at(machine.axes, parameters.axis).validity'),
        helpers['req']('Refresh observations', 'refresh_status'),
    ]
    for mode in ('fine', 'coarse'):
        route = link(mode.title() + ' movement', 'move-axis')
        route['events']['activate'][0]['arguments'] = {
            'axis': {'expr': 'parameters.axis'},
            'mode': mode,
        }
        body.append(route)
    return title, 'concat(' + axis_label + ', " observations")', body


def _functional_pages(family,pages,titles,parents,h):
    """Focused operator surfaces using only the existing typed machine intents."""
    node,label,panel,metric,section,link,grid=_kit(h)
    button,req,field,row,state_button=(h[k] for k in ('button','req','input_field','row','state_button'))
    connected='machine.connection_state == "connected"'
    def add(key,title,children,parent):
        pages[key]=children;titles[key]=title;parents[key]=parent
    def command(title,intent,enabled=connected):
        return button(title,[{'kind':'machine_request','intent':intent}],enabled)
    def heading(title,description,icon):
        return panel([node('icon',asset='icons/'+icon+'.png',layout={'width':24,'height':24,'shrink':0},style={'foreground':'accent','background':'transparent'},a11y={'label':title}),label(title,'section','foreground'),label(description)])
    adaptive=family.startswith('universal')
    fine=[];coarse=[];observations=[]
    position = metric('Position', 'at(machine.axes, parameters.axis).value')
    position['children'][1]['bindings'] = {'text': 'concat(text(at(machine.axes, parameters.axis).value ?? "—"), parameters.axis == "a" ? " configured units" : " mm")'}
    motion_observations = grid([
        metric('Machine position','at(machine.machine_axes, parameters.axis).value'),
        metric('Reference','at(machine.homed, parameters.axis)'),
    ])
    for axis in ['x','y','z','a']:
        unit='configured units' if axis=='a' else 'mm'
        fine_mode = 'parameters.mode == "fine"'
        fine_feed, coarse_feed = (30, 60) if axis == 'z' else (60, 300)
        controls=[]
        for direction, sign in [('−', -1), ('+', 1)]:
            stem = axis.upper()+' '+direction+' '
            motion = command(stem+'0.01 '+unit, {
                'kind':'jog', 'axis':axis,
                'delta':{'expr':f'{fine_mode} ? {sign * 0.01} : {sign}'},
                'feed_rate':{'expr':f'{fine_mode} ? {fine_feed} : {coarse_feed}'},
            }, connected+' && machine.capabilities.jog == true')
            motion.pop('a11y')
            motion['bindings'] = {'text': f'{fine_mode} ? "{stem}0.01 {unit}" : "{stem}1 {unit}"'}
            controls.append(motion)
        axis_expr = {'expr': 'parameters.axis'}
        next_mode = {'expr': f'{fine_mode} ? "coarse" : "fine"'}
        switch_mode = link('Switch to coarse', 'move-axis')
        switch_mode.pop('a11y')
        switch_mode['bindings'] = {'text': f'{fine_mode} ? "Switch to coarse" : "Switch to fine"'}
        switch_mode['events']['activate'][0]['arguments'] = {'axis': axis_expr, 'mode': next_mode}
        axis_observations = link('Axis observations', 'observe-axis')
        axis_observations['events']['activate'][0]['arguments'] = {'axis': axis_expr}
        for mode in ('fine', 'coarse'):
            key='move-'+axis+'-'+mode
            add(key,axis.upper()+' · '+mode+' motion',[
                heading(axis.upper()+' axis',mode.title()+' movement · one bounded request per press','arrows-move'),
                position,grid(controls),motion_observations,
                label('Use configured machine units. Inspect clearance before every movement.'),
                switch_mode,axis_observations],'motion')
            axis_link=link(axis.upper(),key)
            axis_link['visible_when']=_axis_visible(axis,family)
            (fine if mode=='fine' else coarse).append(axis_link)
        obs='observe-'+axis
        add(obs,axis.upper()+' observations',[
            heading(axis.upper()+' position and reference','Unknown or stale observations require refresh and inspection.','ruler-measure'),
            grid([metric('Displayed','machine.axes.'+axis+'.value'),metric('Machine','machine.machine_axes.'+axis+'.value'),metric('Work','machine.work_axes.'+axis+'.value')]),
            grid([metric('Homed','machine.homed.'+axis),metric('Endstop','machine.endstops.'+axis)]),
            metric('Reading validity','machine.axes.'+axis+'.validity'),req('Refresh observations','refresh_status'),
            link('Fine movement','move-'+axis+'-fine'),link('Coarse movement','move-'+axis+'-coarse')],'axis-info')
        observation_link=link(axis.upper(),obs)
        observation_link['visible_when']=_axis_visible(axis,family)
        observations.append(observation_link)
    add('fine-motion','Fine motion',[heading('Fine positioning','0.01 increments for deliberate adjustment','focus-2'),grid(fine)],'motion')
    add('coarse-motion','Coarse motion',[heading('Travel positioning','1-unit increments; inspect the full travel path','arrows-move'),grid(coarse)],'motion')
    pages['motion'][:0]=[link('Fine positioning','fine-motion'),link('Travel positioning','coarse-motion')]
    pages['axis-info'][:0]=observations
    # Numeric overrides are session drafts, followed by an explicit apply request.
    for target,title,feature in [('feed','Feed override',None),('flow','Extrusion flow','extruder'),('speed','Laser power scale','laser')]:
        key='adjust-'+target;state='operator_'+target+'_percent';expr='session.'+state
        current='machine.overrides.'+target+'.value'
        add(key,title,[heading(title,'Adjust the committed request, then apply it to the controller.','ruler-measure'),
            grid([metric('Reported',current,' %'),metric('Requested',expr,' %')]),
            field(state,'Requested percentage',100,True,0,200),
            grid([button('−5%',[{'kind':'set_state','scope':'session','key':state,'value':{'expr':'max(0, ('+expr+' ?? 100) - 5)'}}]),button('+5%',[{'kind':'set_state','scope':'session','key':state,'value':{'expr':'min(200, ('+expr+' ?? 100) + 5)'}}])]),
            command('Apply percentage',{'kind':'set_override','target':target,'percent':{'expr':expr}},connected+' && machine.capabilities.override == true && '+expr+' != null && '+expr+' >= 0 && '+expr+' <= 200'),
            label('The machine profile enforces its own allowed range. Laser scale is not spindle RPM.' if target=='speed' else 'The machine profile enforces its own allowed range; a request is not an observed result.'),
            link('Preset percentages',target)],'tune')
        presets='presets-'+target
        add(presets,title+' presets',[heading(title,'Choose a request value; apply separately.','ruler-measure'),row([state_button(str(value)+' %',state,value) for value in [50,75,100,110,125]]),metric('Requested',expr,' %'),link('Review and apply',key)],key)
        pages[target].insert(0,link('Precision adjustment',key))
        pages[key].append(link('Set request from preset',presets))
        item=link(title,key,feature=feature if adaptive else None);pages['tune'].insert(0,item)
    # Output editors cannot issue anything without an explicit matching host mapping.
    output_links=[]
    output_specs=[('hotend','Hotend setpoint','celsius',0,300,5,'extruder','temperature-celsius'),('bed','Build plate setpoint','celsius',0,120,5,'heated_bed','temperature-celsius'),('fan','Cooling PWM','pwm',0,255,16,'fan','tools'),('spindle','Spindle RPM','rpm',0,24000,100,'spindle','tools'),('spindle-normalized','Spindle normalized','normalized',0,1,0.05,'spindle','tools')]
    for output,title,unit,minimum,maximum,increment,feature,icon in output_specs:
        stem='spindle' if output.startswith('spindle') else output
        key='setpoint-'+output;state='operator_'+output.replace('-','_')+'_value';expr='session.'+state
        mapping='machine.interface_profile.'+stem+'_output';mapped_unit='machine.interface_profile.'+stem+'_unit'
        actual='at(machine.temperatures, '+mapping+').value' if unit=='celsius' else 'at(machine.outputs, '+mapping+').value'
        gate=connected+' && machine.capabilities.set_output == true && ('+mapping+' ?? "") != "" && '+mapped_unit+' == "'+unit+'"'
        apply_gate=gate+' && '+expr+' != null && '+expr+' >= '+str(minimum)+' && '+expr+' <= '+str(maximum)
        editor=field(state,'Requested '+unit,0,True,minimum,maximum)
        editor['step']=increment
        add(key,title,[heading(title,'Only a matching explicit output mapping enables requests.','temperature-celsius' if unit=='celsius' else icon),
            metric('Observed',actual,' '+unit),metric('Requested',expr,' '+unit),editor,
            grid([button('−'+str(increment),[{'kind':'set_state','scope':'session','key':state,'value':{'expr':'max('+str(minimum)+', ('+expr+' ?? 0) - '+str(increment)+')'}}]),button('+'+str(increment),[{'kind':'set_state','scope':'session','key':state,'value':{'expr':'min('+str(maximum)+', ('+expr+' ?? 0) + '+str(increment)+')'}}])]),
            command('Apply committed setpoint',{'kind':'set_output','output_id':{'expr':mapping},'value':{'expr':expr},'unit':unit},apply_gate),
            command('Request output off',{'kind':'set_output','output_id':{'expr':mapping},'value':0,'unit':unit},gate),
            metric('Configured output',mapping),metric('Configured units',mapped_unit),label('Editor bounds are not machine ratings. The host mapping and machine policy may impose stricter limits.')],stem)
        pages[stem].insert(0,link('Numeric setpoint'+(' · normalized' if unit=='normalized' else ''),key))
        output_links.append(link(title,key,feature=feature if adaptive else None))
    add('output-editors','Mapped output controls',[heading('Outputs','Setpoints use the configured output identity and wire units.','tools')]+output_links,'peripherals')
    pages['peripherals'].insert(0,link('Precision output controls','output-editors'))
    # G54..G59 selection and focused zero requests use the existing offset contract.
    offsets=[]
    for index in range(1,7):
        key='coordinate-g'+str(53+index);name='G'+str(53+index)
        add(key,name+' coordinate system',[heading(name+' work coordinates','Select the coordinate system before reviewing its origin.','ruler-measure'),
            metric('Reported active system','machine.work_offset.value'),
            grid([metric(axis.upper()+' work','machine.work_axes.'+axis+'.value',' mm') for axis in ['x','y','z']]),
            command('Select '+name,{'kind':'set_work_offset','index':index},connected+' && machine.capabilities.work_offset == true'),
            label('Zeroing changes the program datum at the current position. Inspect setup before confirming.'),
            link('Review '+name+' zero request','zero-g'+str(53+index))],'work-offset')
        zero='zero-g'+str(53+index)
        add(zero,'Zero '+name+' origin',[heading('Confirm '+name+' origin','Each action selects this coordinate system and zeros only named axes.','focus-2'),
            metric('Reported active system','machine.work_offset.value'),
            command('Zero '+name+' X / Y',{'kind':'set_work_offset','index':index,'zero_axes':['x','y']},connected+' && machine.capabilities.work_offset == true'),
            command('Zero '+name+' Z',{'kind':'set_work_offset','index':index,'zero_axes':['z']},connected+' && machine.capabilities.work_offset == true'),
            command('Zero '+name+' X / Z',{'kind':'set_work_offset','index':index,'zero_axes':['x','z']},connected+' && machine.capabilities.work_offset == true'),
            link('Review coordinate observations',key)],key)
        offsets.append(link(name,key))
    add('coordinate-systems','Work coordinate systems',[heading('Work origins','G54 through G59 · select, observe, deliberately zero','ruler-measure')]+offsets,'work-offset')
    pages['work-offset'].insert(0,link('Select coordinate system','coordinate-systems'))
    # Tools: four explicit selection/review surfaces, no invented geometry table.
    for number in range(4):
        key='tool-'+str(number)
        add(key,'Tool '+str(number),[heading('Tool '+str(number),'Check the physical tool and machine-approved change procedure.','tools'),metric('Reported tool','machine.tool.value'),
            command('Request tool '+str(number),{'kind':'set_tool','tool':number},connected+' && machine.capabilities.tool == true'),
            link('Inspect tooling','tool-inspection'),link('Work coordinate systems','coordinate-systems'),label('Selection may cause machine activity. Tool geometry and wear are not edited here.')],'tools')
        pages['tools'].insert(number,link('Tool '+str(number)+' details',key))
    # Each process has a genuinely different observation surface during operation.
    runs=[('printer','Print monitor',[('Hotend','at(machine.temperatures, machine.interface_profile.hotend_output).value',' °C'),('Build plate','at(machine.temperatures, machine.interface_profile.bed_output).value',' °C'),('Layer','machine.job.layer.value',''),('Layers','machine.job.layer_count.value','')],'flow'),
          ('cnc','Machining monitor',[('X','machine.axes.x.value',' mm'),('Y','machine.axes.y.value',' mm'),('Z','machine.axes.z.value',' mm'),('Spindle','machine.spindle.speed.value',' rpm')],'feed'),
          ('laser','Laser monitor',[('Door','machine.door',''),('Laser observation','machine.laser.power.value',''),('X','machine.axes.x.value',' mm'),('Y','machine.axes.y.value',' mm')],'speed'),
          ('plotter','Drawing monitor',[('X','machine.axes.x.value',' mm'),('Y','machine.axes.y.value',' mm'),('Tool','machine.tool.value','')],'feed'),
          ('lathe','Turning monitor',[('X configured units','machine.axes.x.value',''),('Z','machine.axes.z.value',' mm'),('Spindle','machine.spindle.speed.value',' rpm'),('Tool','machine.tool.value','')],'feed')]
    for process,title,values,override in runs:
        key='run-'+process
        cards=[]
        for name,expr,unit in values:
            card=metric(name,expr,unit)
            if name=='Hotend':card['visible_when']='machine.interface_profile.extruder == true'
            if name=='Build plate':card['visible_when']='machine.interface_profile.heated_bed == true'
            if name=='Spindle':card['visible_when']='machine.interface_profile.spindle == true'
            cards.append(card)
        add(key,title,[heading(title,'Fresh controller observations, with separate deliberate running controls.','player-play'),
            label('No selected program','section','foreground','text(machine.job.path ?? "No selected program")'),grid([metric('State','machine.job.state'),metric('Progress','machine.job.percent.value',' %')]),grid(cards),
            grid([command('Pause',{'kind':'job_pause'}),command('Resume',{'kind':'job_resume'})]),
            link('Adjust '+('laser scale' if override=='speed' else override),'adjust-'+override),link('Cancel…','cancel-confirm'),link('Recovery guide','job-recovery')],'job')
        if adaptive or process==('printer' if family in ('marlin','smoothie-glcd','prusa') else family):pages['job'].insert(0,link(title,key,feature=process if adaptive else None))
    add('live-inputs','Live inputs',[heading('Machine inputs','Only reported observations are displayed.','plug-connected'),grid([metric('Probe','machine.probe'),metric('Door','machine.door'),metric('Coolant','machine.coolant'),metric('Light','machine.light')]),req('Refresh observations','refresh_status')],'diagnostics')
    add('live-power','Power observations',[heading('Power','Host-reported power observations; no power switching.','plug-connected'),grid([metric('State','machine.power.state'),metric('Voltage','machine.power.voltage.value',' V'),metric('Current','machine.power.current.value',' A')]),req('Refresh observations','refresh_status')],'diagnostics')
    add('live-network','Network observations',[heading('Network','Reported connection details; host setup owns configuration.','wifi'),metric('Address','machine.network.ip'),metric('Network','machine.network.ssid'),grid([metric('Connected','machine.network.connected'),metric('Signal','machine.network.rssi.value',' dBm')]),link('Host connection guidance','connection')],'diagnostics')
    add('live-job-time','Job timing',[heading('Job timing','Unknown values remain unknown; no predicted times are invented.','player-play'),grid([metric('Elapsed','machine.job.elapsed_s.value',' s'),metric('Remaining','machine.job.remaining_s.value',' s')]),grid([metric('Processed','machine.job.progress.value',' bytes'),metric('Total','machine.job.total.value',' bytes')]),req('Refresh observations','refresh_status')],'job')
    pages['diagnostics'][:0]=[link('Inputs','live-inputs'),link('Power','live-power'),link('Network','live-network')]
    pages['job'].append(link('Detailed timing','live-job-time'))


def _schematic(kind,node):
    """Small static context illustration; never a measured preview or toolpath."""
    def line(points,color='diagram'):
        return {'kind':'line','points':[{'x':x,'y':y} for x,y in points],'color':color,'width':2}
    drawings={
      'printer':[line([(8,52),(8,8),(84,8),(84,52)]),line([(8,24),(84,24)]),line([(46,22),(46,34)],'accent'),line([(20,48),(72,48)],'accent')],
      'cnc':[line([(8,52),(84,52)]),line([(16,50),(16,34),(76,34),(76,50)],'accent'),line([(46,8),(46,30)]),line([(34,8),(58,8)])],
      'laser':[line([(8,50),(8,12),(84,12),(84,50),(8,50)]),line([(46,16),(46,32)],'accent'),line([(20,42),(72,42)])],
      'plotter':[line([(14,8),(78,8),(78,52),(14,52),(14,8)]),line([(8,22),(84,22)]),line([(48,20),(48,36)],'accent')],
      'lathe':[line([(8,18),(24,18),(24,44),(8,44),(8,18)]),line([(24,24),(70,24),(70,38),(24,38)],'accent'),line([(60,50),(60,42),(72,42)]),line([(8,54),(84,54)])],
      'hybrid':[line([(8,12),(40,12),(40,44),(8,44),(8,12)],'accent'),line([(52,12),(84,12),(84,44),(52,44),(52,12)]),line([(40,28),(52,28)])],
      'unknown':[line([(8,12),(84,12),(84,48),(8,48),(8,12)]),line([(32,54),(60,54)])],
    }
    return node('container',children=[node('canvas',draw=drawings[kind],layout={'width':92,'height':60,'shrink':0},a11y={'label':'Static '+kind+' illustration, not a live preview'}),node('text',text='SCHEMATIC',wrap='word',layout={'height':'auto','shrink':0},style={'text_role':'caption','foreground':'muted','background':'transparent'})],layout={'direction':'column','gap':0,'shrink':0},style={'background':'transparent'})


def _axis_visible(axis,family):
    """Unreported axes stay absent; pure turning workspaces use X/Z."""
    if family=='lathe' and axis in ('y','a'):return 'false'
    expression='machine.axes.'+axis+' != null'
    if family.startswith('universal') and axis in ('y','a'):
        other=' || '.join('machine.interface_profile.'+kind+' == true' for kind in ('printer','cnc','laser','plotter'))
        expression+=' && (machine.interface_profile.lathe != true || '+other+')'
    return expression


def _job_states(family,pages,h):
    """Distinct observed lifecycle states, with no invented acknowledgements."""
    node,label,panel,metric,section,link,grid=_kit(h)
    has_file='(machine.job.path ?? "") != ""'
    empty=section('No selected job','Choose a machine-side file before reviewing or starting.',[link('Choose file','jobs')])
    empty['visible_when']='(machine.job.path ?? "") == ""'
    unknown=section('Job state unknown','Refresh observations and inspect the machine before deciding what to do.',[h['req']('Refresh observations','refresh_status'),link('Recovery guidance','job-recovery')])
    unknown['visible_when']='machine.job.state == "unknown" || machine.job.state == null'
    selected=section('File selected','Selection does not start motion or outputs.',[link('Review before start','job-review')])
    selected['visible_when']='machine.job.state == "selected"'
    complete=section('Program complete','Verify actual motion, outputs and handling conditions before removing the work.',[link('Machine observations','status'),link('Choose next file','jobs')])
    complete['visible_when']='machine.job.state == "complete"'
    for process in ['printer','cnc','laser','plotter','lathe']:
        key='run-'+process
        if key in pages:
            # Specialized observations may still help during idle setup, but
            # do not masquerade as a selected/running job dashboard.
            body=node('container',children=pages[key],layout={'direction':'column','gap':8,'shrink':0})
            body['visible_when']=has_file
            pages[key]=[deepcopy(empty),deepcopy(unknown),body,deepcopy(selected),deepcopy(complete)]
    body=node('container',children=pages['job'],layout={'direction':'column','gap':8,'shrink':0})
    body['visible_when']=has_file
    pages['job']=[empty,unknown,selected,complete,body]
    # Review is informational, not a safety interlock. Checks are not remembered
    # as fictitious completed work and cannot outlive the selected file.
    old=pages['job-review']
    start=next(child for child in old if any(action.get('kind')=='machine_request' and action.get('intent',{}).get('kind')=='job_start' for actions in child.get('events',{}).values() for action in actions))
    reviews={
      'printer':('Print readiness',[('Surface','Inspect adhesion, nozzle clearance and the build surface.'),('Material','Verify spool path, filament and material suitability.'),('Heat','Review mapped hotend / bed setpoints and fresh readings.')],[('Thermal controls','temperature'),('First-layer guidance','first-layer')]),
      'cnc':('Machining readiness',[('Fixture','Check stock grip and clamp / cutter clearance.'),('Tool','Verify tool identity, seating and approved change procedure.'),('Datum','Confirm the active work system, units and program origin.')],[('Tool selection','tools'),('Work coordinates','coordinate-systems')]),
      'laser':('Laser readiness',[('Material','Verify laser-compatible material and extraction.'),('Enclosure','Inspect physical interlocks, cooling and guards.'),('Focus / origin','Check focus and artwork scale/origin in the approved workflow.')],[('Enclosure / material','laser-material'),('Focus / origin','laser-setup')]),
      'plotter':('Drawing readiness',[('Media','Check alignment, feed and clamp clearance.'),('Pen','Verify pen seating and approved physical lift control.'),('Drawing','Check scale, media bounds and chosen origin.')],[('Media setup','media'),('Pen / origin','pen')]),
      'lathe':('Turning readiness',[('Workholding','Inspect chuck grip, protrusion and guard clearance.'),('Tool','Verify insert condition, tool number and orientation.'),('Datum','Confirm X radius/diameter convention and Z face datum.')],[('Turning setup','turning'),('Work coordinates','coordinate-systems')]),
    }
    process='printer' if family in ['marlin','smoothie-glcd','prusa'] else family
    blocks=[]
    for kind,(title,checks,routes) in reviews.items():
        if not family.startswith('universal') and process!=kind:continue
        block=section(title,'Physical checks are operator review; this page does not certify readiness.',[label(str(index+1)+' · '+name+' — '+description,'body','foreground') for index,(name,description) in enumerate(checks)]+[link(name,target) for name,target in routes])
        if family.startswith('universal'):block['visible_when']='machine.interface_profile.'+kind+' == true'
        blocks.append(block)
    selected_file=section('Selected machine file','Check that this is the intended controller-side program.',[label('No file selected','section','foreground','text(machine.job.path ?? "No file selected")'),metric('Reported job state','machine.job.state')])
    pages['job-review']=[selected_file]+blocks+[label('Start acts on the machine-selected file. The host still checks authority, capabilities and machine state.'),start,link('Current job','job'),link('Choose another file','jobs')]


def adaptive_compact_home(family,h,detailed=False):
    """One adaptive tree for cramped viewports, without six semantic copies."""
    node,label,panel,metric,section,link,grid=_kit(h)
    state=label('Unknown','label','accent','concat(text(machine.machine_state ?? "Unknown"), " · ", text(machine.connection_state ?? "disconnected"))')
    state.update(max_lines=1,overflow='ellipsis')
    state['layout']['width']={'percent':100}
    actions=[link('Tasks','operation-center'),link('Choose file','jobs'),link('Current job','job'),link('Move axes','motion')]
    actions[1]['style'].update(background='accent',foreground='on_accent')
    for task,icon in zip(actions,['tools','folder','player-play','arrows-move']):
        if detailed:
            task['asset']='icons/'+icon+'.png'
            task['text']={'Choose file':'Files','Current job':'Job','Move axes':'Move'}.get(task['text'],task['text'])
        if task is not actions[1]:task['style'].update(background='raised',foreground='foreground')
    children=[state,grid(actions)]
    if detailed:
        values=[]
        for name,expr,unit,condition in [
          ('Hotend','at(machine.temperatures, machine.interface_profile.hotend_output).value',' °C','machine.interface_profile.printer == true && machine.interface_profile.extruder == true'),
          ('Bed','at(machine.temperatures, machine.interface_profile.bed_output).value',' °C','machine.interface_profile.printer == true && machine.interface_profile.heated_bed == true'),
          ('Spindle','machine.spindle.speed.value',' rpm','machine.interface_profile.spindle == true && (machine.interface_profile.cnc == true || machine.interface_profile.lathe == true)'),
          ('Door','machine.door','','machine.interface_profile.laser == true'),
        ]:
            card=metric(name,expr,unit);card['visible_when']=condition;values.append(card)
        for axis in ['x','y','z']:
            card=metric(axis.upper(),'machine.axes.'+axis+'.value',' mm');card['visible_when']=_axis_visible(axis,'universal');values.append(card)
        children.append(grid(values))
    return children


def _refine_action_hierarchy(pages,titles,h):
    """Recompose task controls without altering requests or runtime conditions."""
    node,label,panel,metric,section,link,grid=_kit(h)
    def description(intro):
        return intro['children'][-1]
    def caption(value):
        value['style']['text_role']='caption'
        value.update(max_lines=2,overflow='ellipsis')
        return value
    def short_action(action,text):
        action['text']=text  # Keep its descriptive accessibility label.
        return action
    for output,title in [('hotend','Hotend °C'),('bed','Bed °C'),('fan','Fan PWM'),('spindle','Spindle RPM'),('spindle-normalized','Spindle 0–1')]:
        key='setpoint-'+output
        intro,observed,requested,editor,steps,apply,off,mapping,units,bounds=pages[key]
        controls=panel([editor,steps,label('Apply changes the mapped output.'),grid([short_action(apply,'Apply'),short_action(off,'Off')])])
        pages[key]=[controls,observed,requested,description(intro),mapping,units,bounds]
        titles[key]=title
    for target,title in [('feed','Feed %'),('flow','Flow %'),('speed','Laser scale %')]:
        key='adjust-'+target
        intro,readings,editor,steps,apply,explanation,*routes=pages[key]
        pages[key]=[panel([label('Requested percentage'),editor,steps,short_action(apply,'Apply %')]),readings,description(intro),explanation]+routes
        titles[key]=title
        key='presets-'+target
        intro,choices,requested,review=pages[key]
        pages[key]=[description(intro),choices,review,requested]
        titles[key]=title+' presets'
    for axis in ['x','y','z','a']:
        for mode in ['fine','coarse']:
            key='move-'+axis+'-'+mode
            intro,position,controls,observations,caution,*routes=pages[key]
            pages[key]=[description(intro),caution,controls,position,observations]+routes
            titles[key]=axis.upper()+' '+mode
    for index in range(54,60):
        name='G'+str(index);key='coordinate-g'+str(index)
        intro,active,positions,select,caution,review=pages[key]
        pages[key]=[description(intro),select,caution,review,active,positions]
        titles[key]=name
        key='zero-g'+str(index)
        intro,active,xy,z,xz,review=pages[key]
        pages[key]=[description(intro),xy,z,xz,active,review]
        titles[key]='Zero '+name
    for number in range(4):
        key='tool-'+str(number)
        intro,reported,request,inspection,coordinates,consequence=pages[key]
        pages[key]=[description(intro),consequence,request,reported,inspection,coordinates]
    for process,title in [('printer','Print'),('cnc','Machining'),('laser','Laser'),('plotter','Drawing'),('lathe','Turning')]:
        key='run-'+process
        body=pages[key][2]
        intro,path,state,readings,controls,adjust,cancel,recovery=body['children']
        body['children']=[caption(path),controls,state,adjust,cancel,readings,description(intro),recovery]
        titles[key]=title
    # Keep lifecycle wrappers and all their conditional visibility intact.
    body=pages['job'][-1]
    items=body['children']
    running=next(item for item in items if item.get('kind')=='container' and item.get('children') and item['children'][0].get('text')=='Running controls')
    context=next(item for item in items if item.get('kind')=='container' and item.get('children') and item['children'][0].get('text')=='Current job')
    context['children']=context['children'][1:]
    caption(context['children'][0])
    running_description=running['children'][1]
    running['children']=running['children'][2:]+[running_description]
    body['children']=[context,running]+[item for item in items if item is not context and item is not running]
    titles['job']='Job'
    # Readiness content stays ahead of Start; compact the duplicated file heading.
    review=pages['job-review']
    selected=review[0]
    file_guidance=selected['children'][1]
    path,reported=selected['children'][2:]
    caption(path)
    reported['layout'].update(direction='row',gap=6,padding=0)
    for item in reported['children']:item['style']['text_role']='caption'
    selected['children']=[path,reported,file_guidance]
    for block in review[1:]:
        if block.get('kind')=='container' and block.get('children') and block['children'][0].get('text','').endswith('readiness'):
            block['children'][0]['style']['text_role']='caption'
    titles['job-review']='Review job'
