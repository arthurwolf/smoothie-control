# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Shared, evidence-informed task authoring. This module never performs I/O.

Screen content is real observation or a clearly named operator instruction. Navigation
never starts a machine routine. Machine actions stay with the typed existing screens.
"""
from copy import deepcopy
import json
from final_text import job_tile_text, reported_filename


def job_quantity(expr, unit):
    """Format the observed value only after the caller validates freshness."""
    if unit == ' s':
        seconds = f'mod(floor({expr}), 60)'
        return (f'concat(text(floor({expr} / 60)), "m ", '
                f'{seconds} < 10 ? "0" : "", text({seconds}), "s")')
    if unit == ' bytes':
        return (f'{expr} >= 1000000 ? concat(fmt({expr} / 1000000, 1), " MB") : '
                f'{expr} >= 1000 ? concat(fmt({expr} / 1000, 1), " kB") : concat(text({expr}), " B")')
    return f'concat(text({expr}), {json.dumps(unit)})'


def _rotary_configured(axis):
    """A, B and C appear only when the machine reports them; X, Y and Z keep their own availability rule."""
    return f'(machine.axis_slots.{axis.upper()}.id ?? "") != ""' if axis in 'abc' else None


def override_ready(target):
    ready = f'machine.capabilities.override == true && at(machine.capabilities, "override.{target}") == true'
    if target in ('speed', 'flow'):
        other = 'flow' if target == 'speed' else 'speed'
        ready += f' && (at(machine.capabilities, "override.{other}") ?? false) == false'
    return ready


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
    def metric(name, expr, unit='', missing='—'):
        binding = 'concat(text('+expr+' ?? '+json.dumps(missing,ensure_ascii=False)+'), '+repr(unit).replace("'", '"')+')'
        if unit:
            binding = '(('+expr+') ?? null) == null ? "No reading" : ('+binding+')'
        if expr in ('machine.job.percent.value', 'machine.job.elapsed_s.value', 'machine.job.remaining_s.value'):
            validity = expr.removesuffix('.value') + '.validity'
            if expr == 'machine.job.percent.value':
                validity = '(' + validity + ' ?? "unknown")'
            binding = f'({validity} ?? "unknown") == "known" && {expr} != null ? {job_quantity(expr, unit)} : "No reading"'
        card = panel([label(name), label('—', 'mono' if unit else 'section', 'foreground', binding)])
        if expr == 'machine.probe':
            card['visible_when'] = 'machine.interface_profile.probe == true'
        return card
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


def alarm_report(details=False):
    """Positive reports survive gaps in telemetry. An empty array alone cannot establish coverage."""
    count='(len(machine.alarm_messages) ?? -1)'
    present=r'join(machine.alarm_messages, "\n\n")' if details else f'concat("Reported alarms: ", text({count}))'
    return (f'{count} > 0 ? {present} : '
            'substr(lower(machine.machine_state ?? ""), 0, 5) == "alarm" ? "Alarm · cause unknown" : '
            f'{count} < 0 || (machine.timestamp ?? 0) <= 0 || (machine.machine_state ?? "") == "" || '
            'machine.machine_state == "Unknown" || machine.machine_state == "unknown" ? '
            '"Alarm status unavailable" : "No alarms reported"')


def stale_age(source):
    """Age at render time. Never present an absent or future timestamp as fresh."""
    sample=f'({source}.observed_at ?? 0)'
    return (f'({sample} > 0 && (time.ms ?? 0) >= {sample} ? '
            f'concat("Stale · ", text(floor((time.ms - {sample}) / 1000)), " s") : "Stale")')


def _dashboard_status():
    return 'text(machine.machine_state ?? "Waiting for status")'

def _home_reading(link,metric,name,expr,unit):
    """Make heater readings useful entry points without selecting an arbitrary device."""
    if unit!=' °C':
        return metric(name,expr,unit,missing='No reading')
    stem='hotend' if name=='Hotend' else 'bed'
    collection='hotend' if stem=='hotend' else 'heater'
    source=expr.removesuffix('.value')
    card=link(name,stem)
    card['asset']='icons/'+('flame' if stem=='hotend' else 'bed')+'.png'
    card['bindings']={'text':(
        f'({source}.validity == "known" && {source}.unit == "celsius" && {expr} != null) ?? false ? '
        f'concat("{name} ", text({expr}), " °C") : ({source}.validity ?? "") == "stale" ? "{name} · stale" : "{name} · no data"')}
    multiple=f'(len(machine.devices.{collection}) ?? 0) > 1'
    direct=card['events']['activate'][0]
    direct['if']=f'!({multiple})'
    card['events']['activate'].append({'kind':'navigate','target':'heaters.yaml','mode':'push','if':multiple})
    return card


def _dashboard(kind,h,*,milling_home=False):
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
    state=label('Waiting for status','section','accent',_dashboard_status())
    state.update(max_lines=1,overflow='ellipsis')
    state['layout'].update(width={'percent':100})
    summary=node('container',children=[label('MACHINE STATE'),state],layout={'direction':'column','gap':3,'grow':1,'basis':0,'shrink':0},style={'background':'transparent'})
    hero=panel([node('container',children=[summary,_schematic(kind,node)],layout={'direction':'row','gap':8,'align':'center','shrink':0},style={'background':'transparent'})],True)
    hero['style']['background']='transparent'
    hero['layout'].update(padding=0,gap=0)
    values=[]
    for axis in [*(['x','z'] if kind=='lathe' else ['x','y','z']),'a','b','c']:
        card=panel([label(axis.upper()+' position'),label('—','section','foreground',h['axis_reading'](axis,while_moving=True))])
        card['visible_when']=_rotary_configured(axis) or h['axis_available'](axis) or 'true'
        values.append(card)
    if kind=='printer':
        hot=_home_reading(link,metric,'Hotend','at(machine.temperatures, machine.interface_profile.hotend_output).value',' °C');hot['visible_when']='machine.interface_profile.extruder == true'
        bed=_home_reading(link,metric,'Build plate','at(machine.temperatures, machine.interface_profile.bed_output).value',' °C');bed['visible_when']='machine.interface_profile.heated_bed == true'
        no_heat=label('Heater configuration unavailable','body','foreground',
                      'machine.interface_profile.status == "ready" ? "No heaters configured" : "Heater configuration unavailable"')
        no_heat['visible_when']='!(machine.interface_profile.extruder ?? false) && !(machine.interface_profile.heated_bed ?? false)'
        values=[hot,bed,no_heat]
    if kind in ('cnc','lathe'):
        spindle=metric('Spindle','machine.spindle.speed.value',' rpm')
        spindle['visible_when']='machine.interface_profile.spindle == true'
        values.append(spindle)
    if kind=='laser':values.append(metric('Door','machine.door',missing='No reading'))
    if kind=='hybrid':
        for name,expr,unit,condition in [
          ('Hotend','at(machine.temperatures, machine.interface_profile.hotend_output).value',' °C','machine.interface_profile.printer == true && machine.interface_profile.extruder == true'),
          ('Bed','at(machine.temperatures, machine.interface_profile.bed_output).value',' °C','machine.interface_profile.printer == true && machine.interface_profile.heated_bed == true'),
          ('Spindle','machine.spindle.speed.value',' rpm','machine.interface_profile.spindle == true && (machine.interface_profile.cnc == true || machine.interface_profile.lathe == true)'),
          ('Door','machine.door','','machine.interface_profile.laser == true'),
        ]:
            card=_home_reading(link,metric,name,expr,unit);card['visible_when']=condition;values.append(card)
    setup={'printer':'print-preflight','cnc':'milling-preflight','laser':'laser-preflight','plotter':'drawing-preflight','lathe':'turning-preflight','hybrid':'operation-center','unknown':'connection'}[kind]
    noun={'printer':'Print','cnc':'Program','laser':'Artwork','plotter':'Drawing','lathe':'Program','hybrid':'Job','unknown':'Job'}[kind]
    links=[link('Prepare',setup),link('Choose file','jobs'),link('Current job','job'),link('Move axes','motion')]
    for task in links:task['layout']['height']=40
    links[2]['style'].update(background='accent',foreground='on_accent')
    if kind=='hybrid':links[0]=link('Tasks','operation-center')
    for task,icon in zip(links,['tools','folder','list-details','arrows-move']):
        task['asset']='icons/'+icon+'.png'
        task['text']={'Choose file':'Files','Current job':'Job','Move axes':'Move'}.get(task['text'],task['text'])
        task['layout']['height']=44
        if task is not links[2]:task['style'].update(background='raised',foreground='foreground')
    _show_active_job(links[2])
    for card in values:
        if card['kind']!='container':continue
        card['layout'].update(padding={'top':2,'right':6,'bottom':2,'left':6},gap=1)
        card['children'][-1]['style']['text_role']='body'
    if milling_home:
        for action,title in zip(links,('Setup','Programs','Job','Jog')):
            action.update(text=title,a11y={'label':'Current job' if title=='Job' else title})
        _show_active_job(links[2])
        axis_text=', "  ", '.join(f'({h["axis_reading"](axis, axis.upper()+" —", axis.upper()+" ", space="work_axes", while_moving=True)})'
                                    for axis in 'xyz')
        position=label('Work position · X —  Y —  Z —','caption','foreground',f'concat("Work position · ", {axis_text})')
        shortcuts=grid([links[3],links[0],links[1],links[2]])
        shortcuts['id']='milling-shortcuts'
        return [hero,position,shortcuts,*values[3:]]
    return [hero,grid(links),grid(values)]


def _show_active_job(link):
    """Keep the job destination visible while identifying the reported playback phase."""
    link['bindings']={'text':job_tile_text(link['text'])}


def home_versions(family,helpers):
    """Ordered mutually exclusive semantic home roots; screen variants own selection."""
    flags=['printer','cnc','laser','plotter','lathe']
    tests={f:'machine.interface_profile.'+f+' == true' for f in flags}
    hybrid=' || '.join('('+tests[a]+' && '+tests[b]+')' for i,a in enumerate(flags) for b in flags[i+1:])
    result=[]
    for flag in flags:
        when=tests[flag]+' && '+' && '.join('machine.interface_profile.'+other+' != true' for other in flags if other!=flag)
        result.append((when,_dashboard(flag,helpers),'CNC' if flag=='cnc' else flag.title()))
    result.append(('('+hybrid+')',_dashboard('hybrid',helpers),'Hybrid'))
    return result


PREPARATIONS = (
        ('printer','print-preflight','Print preparation','Printing'),
        ('cnc','milling-preflight','Milling preparation','Milling / routing'),
        ('laser','laser-preflight','Laser preparation','Laser'),
        ('plotter','drawing-preflight','Drawing preparation','Plotting'),
        ('lathe','turning-preflight','Turning preparation','Turning'),
)


def preparation_identity(feature):
    """Controller-scoped history label only. Every configured checklist remains visible."""
    return (f'concat("{feature}:", text(machine.session_id ?? -1), ":", '
            'text(machine.connection_epoch ?? 0))')


def only_operation(feature, choices):
    """Match exactly one supported task after discovery has completed."""
    conditions = ['(machine.interface_profile.status ?? "unknown") == "ready"',
                  f'(machine.interface_profile.{feature} ?? false) == true']
    conditions.extend(f'(machine.interface_profile.{other} ?? false) != true'
                      for other,*_ in choices if other != feature)
    return ' && '.join(conditions)


def enhance_family(family,title,pages,titles,parents,helpers,availability):
    node,label,panel,metric,section,link,grid=_kit(helpers)
    req=helpers['req']
    adaptive=family.startswith('universal')
    kind=family if family in ('printer','cnc','laser','plotter','lathe') else 'printer'
    def page(key,name,children,parent='workspace-guide'):
        pages[key]=children;titles[key]=name;parents[key]=parent
    if adaptive:pages['home']=_dashboard('unknown',helpers)
    elif family not in ('marlin','smoothie-glcd','prusa'):
        pages['home']=_dashboard(kind,helpers,milling_home=family=='cnc')
    else:
        pages['home'].insert(0,panel([label(title,'section','foreground'),label('Machine state','caption',bind='text(machine.machine_state ?? "Unknown")')]))
    if family=='prusa':
        actions=pages['home'][1:]
        for action in actions:action['layout']['height']=44
        actions[0]['style'].update(background='accent',foreground='on_accent')
        state=label('Unknown','caption','muted','text(machine.machine_state ?? "Unknown")')
        state.update(max_lines=1,overflow='ellipsis')
        pages['home']=[state,grid(actions)]
    has_status = '(machine.timestamp ?? 0) > 0'
    axis_metrics=[]
    for axis in 'xyzabc':
        reading = helpers['axis_reading'](axis, required_state=has_status)
        card=panel([label(axis.upper()),label('—','section','foreground',f'({reading}) ?? "—"')])
        card['visible_when']=availability('jog-'+axis) or 'true'
        axis_metrics.append(card)
    job_state = metric('Job state','machine.job.state')
    job_progress = metric('Progress','machine.job.percent.value',' %')
    observed_state = f'{has_status} && (machine.machine_state ?? "") != "" && machine.machine_state != "Unknown" && machine.machine_state != "unknown"'
    reported_state = f'{observed_state} ? machine.machine_state : "Waiting for status"'
    if family in ('marlin','smoothie-glcd'):
        home_file=label('File unavailable','body','foreground',
                        f'concat("File · ", {reported_filename()})')
        home_file.update(wrap='char',max_lines=2,overflow='ellipsis')
        watch_actions=grid([link('Menu','main'),link('Tune','tune')])
        watch_actions['id']='watch-actions'
        watch_actions['layout'].update(grow=1,basis=48,min_height=36,max_height=76)
        pages['home'] = [
            label('Waiting for status','section','accent',reported_state),
            grid([deepcopy(job_state),deepcopy(job_progress)]),
            home_file,watch_actions,
        ]
    status_actions = [link('Detailed observations','observation-center'),req('Refresh observations','refresh_status')]
    for action, caption in zip(status_actions, ('Details', 'Refresh')):
        action['text'] = caption
        action['layout'].update(grow=1,basis=0)
    pages['status'] = [
        label('Waiting for status','section','accent',reported_state),
        node('container',children=status_actions,layout={'direction':'row','gap':6,'shrink':0}),
        grid(axis_metrics+[job_state,job_progress]),
    ]
    job_progress['children'][1]['style']['text_role']='section'
    original_job=deepcopy(pages['job'])
    pages['job']=[panel([label('Current job','caption'),label('No selected job','section','foreground','text(machine.job.path ?? "No selected job")'),label('Unknown','caption','accent','text(machine.job.state ?? "unknown")')]),grid([metric('Complete','machine.job.percent.value',' %'),metric('Elapsed','machine.job.elapsed_s.value',' s'),metric('Est. left','machine.job.remaining_s.value',' s')]),section('Running controls','Requests are confirmed by fresh controller observations.',original_job[5:]),link('Job recovery','job-recovery')]
    for card in pages['job'][1]['children']:
        card['layout'].update(basis=116,min_width=0)
    # A named set offers its own process only; a universal set offers whatever is detected.
    preparation_choices = [choice for choice in PREPARATIONS if availability(choice[1]) != 'false']
    sole_target = preparation_choices[0][1] if len(preparation_choices) == 1 else None
    def preparation_entry(title,description=''):
        # A menu with one item is a wasted tap: open the sole applicable checklist
        # directly, and keep the library for several operations or none.
        if sole_target:
            return [link(title,sole_target,description)]
        shortcuts,sole_conditions=[],[]
        for feature,target,_,_ in preparation_choices:
            sole=only_operation(feature,preparation_choices)
            shortcut=link(title,target,description)
            shortcut['visible_when']=sole
            shortcuts.append(shortcut)
            sole_conditions.append('('+sole+')')
        library_entry=link(title,'preflight-center',description)
        library_entry['visible_when']='!('+' || '.join(sole_conditions)+')'
        return [*shortcuts,library_entry]
    page('workspace-guide','All tasks',[section('A deliberate operating sequence','Prepare the machine, review the selected program, then run with clear observations.',[*preparation_entry('Preparation library'),link('Job workflow','job-center'),link('Machine health','health-center'),link('Motion and coordinates','coordinate-center')])],'settings')
    library = [link(guide_title,target,feature=feature)
               for feature,target,guide_title,_ in preparation_choices]
    for action in library:
        action['style'].update(background='raised',foreground='foreground')
    operation_choices = preparation_choices
    operations = [link(operation_title,target,feature=feature)
                  for feature,target,_,operation_title in operation_choices]
    authority_note = label('Only operations reported by automatic configuration discovery are shown. A discovered module does not grant command authority.')
    profile_status = '(machine.interface_profile.status ?? "unknown")'
    ready = f'({profile_status} == "ready")'
    has_operation = '(' + ' || '.join(
        f'(machine.interface_profile.{feature} ?? false) == true'
        for feature,_,_,_ in operation_choices
    ) + ')'
    for action in [*library,*operations]:
        action['visible_when'] = f'{ready} && ({action["visible_when"]})'
    reason = label('Waiting for the machine profile.','section','accent',
                   f'{profile_status} == "error" ? "The machine profile could not be read." : '
                   f'{profile_status} == "ready" ? "No supported operations were reported." : '
                   '"Waiting for the machine profile."')
    reason['visible_when'] = f'!({ready} && {has_operation})'
    tools = link('Available tools','extensions')
    tools['visible_when'] = f'{ready} && !{has_operation}'
    recovery = [reason,tools]
    library = [*deepcopy(recovery),*library]
    operations = [*recovery,*operations]
    authority_note['visible_when'] = f'{ready} && {has_operation}'
    page('preflight-center','Preparation library',library)
    page('operation-center','Choose operation',[*operations,authority_note])
    # Distinct inspection routes: each page has its own practical decision and continuation.
    specs=[
      ('print-preflight','Print preparation',[('Build surface','build-surface'),('Material path','material-path'),('Temperatures','temperature'),('Choose print','jobs')]),
      ('milling-preflight','Milling preparation',[('Workholding','workholding-review'),('Reference','homing'),('Datum','datum-review'),('Choose program','jobs')]),
      ('laser-preflight','Laser preparation',[('Material','laser-material-review'),('Enclosure','enclosure-review'),('Focus','laser-focus'),('Choose artwork','jobs')]),
      ('drawing-preflight','Drawing preparation',[('Load and align media','media-load'),('Set up pen','pen'),('Review drawing origin','coordinate-systems'),('Choose drawing','jobs')]),
      ('turning-preflight','Turning preparation',[('Chuck','chuck-review'),('Tool','tool-inspection'),('Datum','turning-datum'),('Choose program','jobs')]),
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
      ('artwork-review','Artwork review','Open Review job to confirm the selected artwork file.', 'Check scale, units, origin and operation parameters in the source workflow.', 'job-review'),
      ('laser-finish','Laser operation finished','Keep extraction running according to the installation procedure.', 'Confirm output is off and the material can be safely handled.', 'status'),
      ('media-alignment','Media alignment','Straight media prevents drift throughout the drawing.', 'Inspect edges, feed rollers and clamps. No automatic alignment cycle is claimed.', 'media-load'),
      ('pen-inspection','Pen inspection','A tool number does not prove the pen is seated.', 'Inspect pen seating, tip condition and physical lift control.', 'pen'),
      ('drawing-review','Drawing review','Open Review job to confirm the selected drawing file.', 'Check scale, origin, paper size, units and drawing bounds in the source file.', 'job-review'),
      ('drawing-finish','Drawing finished','Raise and park the pen with the installation-approved procedure.', 'Confirm the carriage has stopped before removing the media.', 'status'),
      ('chuck-review','Chuck and stock','Rotating stock needs a reviewed physical setup.', 'Inspect grip, protrusion, guards and tool clearance before spindle operation.', 'turning'),
      ('turning-datum','Turning datum','X may use radius or diameter conventions in the program.', 'This interface sends configured axis units unchanged. Verify the program convention and Z face datum.', 'work-offset'),
      ('insert-review','Insert review','Match the insert and holder to the operation.', 'Inspect edge condition, orientation and clearance. Tool geometry is not written here.', 'tools'),
      ('turning-finish','Turning finished','Confirm spindle and axes have stopped.', 'Use the machine-approved removal and measurement procedure.', 'status'),
      ('motion-step-guide','Choosing a jog step','Use small increments near tools, stock and limits.', 'Each jog press is bounded. Start with fine movement and verify the configured units.', 'motion'),
      ('homing-review','Before homing','Homing is a physical movement sequence.', 'Inspect travel, fixtures and configured reference switches before issuing the request.', 'homing'),
      ('coordinate-reference','Coordinate reference','Machine reference and work datum are distinct.', 'Review homed observations and the active work offset separately.', 'axis-info'),
      ('offset-review','Offset review','Changing a datum affects subsequent program movement.', 'Verify sign, coordinate system and current position before committing an offset.', 'work-offset'),
      ('z-offset-review','Home Z offset review','Home offset is not a live work-origin adjustment.', 'M206 Z takes effect after homing and is not persisted by this interface.', 'z-offset'),
      ('thermal-review','Thermal mapping review','Output identity and units must be explicit.', 'Only mapped host outputs enable controls. Verify the expected hotend or bed mapping.', 'temperature'),
      ('fan-review','Cooling review','Fan control requires a mapped PWM output.', 'Verify mapping and observed cooling before changing a running process.', 'fan'),
      ('spindle-review','Spindle mapping review','RPM and normalized output are different units.', 'Only the configured mapping enables matching controls; verify rated tool and machine limits.', 'spindle'),
      ('probe-review','Probe observation','An input reading is not a calibrated probing cycle.', 'Inspect probe state and wiring. No generic automated cycle is offered.', 'probe'),
    ]
    for key,name,links in specs:
        page(key,name,[link(caption,target) for caption,target in links],'preflight-center')
    recovery_status=label('Job state unavailable','section','foreground',
      'machine.job.state == "paused" ? "Controller reports paused" : '
      'machine.job.state == "suspended" ? "Controller reports suspended" : '
      'machine.job.state == "running" ? "Controller reports running" : '
      'machine.job.state == "idle" ? "No active job" : '
      'machine.job.state == "selected" ? "File selected · not started" : '
      'machine.job.state == "complete" ? "Controller reports complete" : "Job state unconfirmed"')
    recovery_file=label('Job path unavailable','caption','foreground',
      '(machine.job.path ?? "") == "" ? "Job path unavailable" : concat("Last reported: ", machine.job.path)')
    recovery_refresh=helpers['req']('Refresh status','refresh_status')
    recovery_refresh['enabled_when']+=' && (screen.status_refresh_delivery ?? "") != "pending"'
    recovery_refresh['a11y']['disabled_reason']='Wait for the current refresh.'
    recovery_actions=[link('Connection','connection'),recovery_refresh]
    job_link=link('Job','job')
    job_link['bindings']={'text':'parameters.return_to == "job" ? "Return to job" : "Job"'}
    job_link.pop('a11y',None)
    job_link['events']['activate'][0]['if']='parameters.return_to != "job"'
    job_link['events']['activate'].append({'kind':'back','if':'parameters.return_to == "job"'})
    review_actions=[link('Alarms','alarms'),job_link]
    for item in recovery_actions+review_actions:
        item['layout'].update(grow=1,basis=0)
    page('job-recovery','After an interruption',[recovery_status,recovery_file,
        node('container',children=recovery_actions,layout={'direction':'row','gap':6,'shrink':0}),
        node('container',children=review_actions,layout={'direction':'row','gap':6,'shrink':0}),
        label('Inspect the machine and compare its reported job with the interrupted program before deciding whether to continue.')],'job')

    control_labels = {
        'about': 'About this interface', 'alarms': 'View alarms',
        'axis-info': 'View axes', 'babystep': 'Live Z controls',
        'cancel-confirm': 'Review cancellation', 'connection': 'Connection status',
        'fan': 'Fan controls', 'filament': 'Filament controls',
        'homing': 'Homing controls', 'job': 'Current job', 'job-review': 'Review job',
        'jobs': 'Browse machine files', 'laser-focus': 'Focus setup',
        'laser-material': 'Enclosure status', 'media-load': 'Align media',
        'motion': 'Movement controls', 'pen': 'Pen controls', 'probe': 'Probe status',
        'spindle': 'Spindle controls', 'status': 'Status', 'stock': 'Stock setup',
        'temperature': 'Temperature controls', 'tools': 'Tool controls',
        'turning': 'Turning setup', 'work-offset': 'Work coordinates', 'z-offset': 'Home Z offset',
    }
    destination_first = (
        'thermal-review','fan-review','spindle-review','probe-review',
        'motion-step-guide','homing-review','offset-review',
    )
    for key,name,lead,body,target in common:
        if key in destination_first:
            page(key,name,[link(control_labels[target],target),label(lead),label(body)])
        else:
            page(key,name,[panel([label(lead),label(body,'body','foreground')]),
                           link(control_labels[target],target)])
    page('job-pause-guide','Pause a job',[link('Current job','job'),
        label('Pause behavior varies by controller. Verify its latest state before approaching the machine.')])
    page('job-resume-guide','Resume a job',[link('Current job','job'),
        label('Check the tool, material and machine state after an interruption. Resume only when authorized.')])
    page('job-path-review','Machine file',[link('Browse machine files','jobs'),
        label('Machine files are stored separately from panel screens. Choose a listed file or enter its full machine-side path.')])
    page('job-cancel-guide','Cancel a job',[link('Review cancellation','cancel-confirm'),
        label('Cancellation ends the job. Check motion and outputs afterward. Use the physical emergency stop if immediate action is needed.')])
    page('job-ready','Before start',[link('Review job','job-review'),
        label('Selecting a file does not start it. Verify the selected path, machine setup and program before starting.')])
    page('alarm-review','Alarm review',[link('View alarms','alarms'),
        label('Inspect the reported alarm and the machine before deciding how to recover.')])
    page('sd-review','Machine SD',[link('Browse machine files','jobs'),
        label('A partial listing can omit files. Refresh the list or enter the full path of a machine-side file.')])
    page('network-review','Network review',[link('Connection status','connection'),
        label('Review reported network information here. Set up transport and credentials in the host.')])
    review_file=link('Review job','job-review')
    review_file['visible_when']='machine.job.state == "selected" && (machine.job.path ?? "") != ""'
    cancel_job=link('Review cancellation','cancel-confirm')
    cancel_job['visible_when']=('machine.job.state == "running" || machine.job.state == "paused" || '
                                'machine.job.state == "suspended" || machine.job.state == "pause_requested"')
    page('job-center','Job workflow',[link('Machine SD','jobs'),review_file,
        link('Current job','job'),cancel_job,link('Job recovery','job-recovery')])
    page('coordinate-center','Motion and coordinates',[link(name,key) for key,name in [('motion-step-guide','Jog increments'),('homing-review','Machine reference'),('coordinate-reference','Coordinate systems'),('offset-review','Work origin'),('z-offset-review','Home Z offset')]])
    alarm_summary=label('Alarm status unavailable','caption','foreground',alarm_report())
    health_links=[link('Alarms','alarms'),link('Connection','connection')]
    for item in health_links:
        item['layout'].update(grow=1,basis=0)
    page('health-center','Machine health',[panel([label('Machine status','section','foreground',_dashboard_status()),alarm_summary]),
        node('container',children=health_links,layout={'direction':'row','gap':6,'shrink':0}),
        link('Machine SD','sd-review'),link('Network observations','live-network'),link('Diagnostics','diagnostics'),link('All observations','observation-center')])
    page('observation-center','Readings and controls',[link('Axis positions','axis-info'),link('Thermal outputs','thermal-review',feature='extruder' if adaptive else None),link('Cooling','fan-review',feature='fan' if adaptive else None),link('Spindle','spindle-review',feature='spindle' if adaptive else None),link('Probe input','probe-review',feature='probe' if adaptive else None),link('Detect machine','discovery')])
    pages['prepare'][0:0]=preparation_entry('Guided preparation','Review the setup for the intended operation')
    pages['settings'].insert(0,link('All tasks','workspace-guide','Operating sequences, inspection and recovery'))
    pages['extensions'].insert(0,link('All tasks','workspace-guide'))
    # Output and probe mappings share one index.
    groups={
            'output-reference':['thermal-review','fan-review','spindle-review','probe-review']}
    for key,items in groups.items():page(key,key.replace('-',' ').title(),[link(titles[item],item) for item in items])
    outputs = groups['output-reference']
    output_available = ' || '.join('('+availability(item)+' ?? false)' for item in outputs)
    for action in pages['output-reference']:
        action['visible_when'] = ready
    empty_outputs = label('Checking mappings…','caption','foreground',
                          f'{profile_status} == "error" ? "Mapping check failed." : '
                          f'{profile_status} != "ready" ? "Checking mappings…" : '
                          '"No output or probe mappings reported."')
    empty_outputs['visible_when'] = f'!({ready} && ({output_available}))'
    output_configuration = link('Controller','discovery')
    output_configuration['visible_when'] = f'{profile_status} == "error"'
    pages['output-reference'].extend([empty_outputs,output_configuration])
    pages['workspace-guide'].extend(link(titles[key],key) for key in groups)
    _functional_pages(family,pages,titles,parents,helpers)
    _job_states(family,pages,helpers)
    _refine_action_hierarchy(pages,titles,helpers)
    _inline_operator_guidance(pages, titles, parents, common, label, sole_target)
    return set()


def _inline_operator_guidance(pages, titles, parents, common, label, sole_preparation=None):
    destinations = {
        'build-surface': 'print-preflight',
        'first-layer': 'run-printer',
        'print-finish': 'run-printer',
        'workholding-review': 'milling-preflight',
        'clearance-review': 'milling-preflight',
        'machining-finish': 'run-cnc',
        'laser-finish': 'run-laser',
        'drawing-finish': 'run-plotter',
        'turning-finish': 'run-lathe',
        'artwork-review': 'laser-preflight',
        'drawing-review': 'drawing-preflight',
        'enclosure-review': 'laser-material',
        'chuck-review': 'turning',
        'motion-step-guide': 'jog-x',
    }
    completion_guides = {
        'run-printer': 'print-finish', 'run-cnc': 'machining-finish',
        'run-laser': 'laser-finish', 'run-plotter': 'drawing-finish',
        'run-lathe': 'turning-finish',
    }
    routes = {}
    for key, title, lead, detail, original_target in common:
        target = destinations.get(key, original_target)
        if key == 'motion-step-guide':
            target = next((candidate for candidate in ('jog-increment', 'jog-x')
                           if candidate in pages), target)
        routes[key] = target
        guidance = label(detail)
        if key in completion_guides.values():
            complete = deepcopy(pages[target][1])
            complete['children'].append(guidance)
            pages[target][1] = complete
            continue
        if key == 'first-layer':
            guidance['visible_when'] = 'machine.job.state == "running"'
        if key.startswith('care-'):
            guidance['text'] = f'{title}. {detail}'
        if key == 'spindle-review':
            guidance['text'] = 'Spindle speed is measured in RPM. Normalized output is a fraction of the configured range. Check the rated limits.'
        if key == 'z-offset-review':
            guidance['text'] = f'{lead} {detail}'
        if key == 'datum-review':
            actions = pages[target]
            zero_index = next(index for index, action in enumerate(actions)
                              if action.get('text') == 'Set G54 origin…')
            actions.insert(zero_index, guidance)
            continue
        if key == 'motion-step-guide':
            for jog_page in ('jog-x', 'jog-y', 'jog-z', 'jog-a', 'jog-b', 'jog-c'):
                pages[jog_page].append(deepcopy(guidance))
            if target == 'jog-increment':
                pages[target].append(guidance)
        else:
            pages[target].append(guidance)

    messages = {
        'job-path-review': ('jobs', 'Enter the full machine-side path if the file is absent from the list. Panel screens use separate storage.', None),
        'sd-review': ('jobs', 'A partial list can omit files. Refresh the list before choosing a file.', None),
        'job-ready': ('job-review', 'Verify the selected path, machine setup and program before starting.', None),
        'job-pause-guide': ('job', 'Verify the controller has paused before approaching the machine.', 'machine.job.state == "running" || machine.job.state == "paused"'),
        'job-resume-guide': ('job', 'Check the tool, material and machine state before resuming.', 'machine.job.state == "paused"'),
        'job-cancel-guide': ('cancel-confirm', 'After canceling, confirm motion and outputs have stopped. Use the physical emergency stop if immediate action is needed.', None),
        'alarm-review': ('alarms', 'Inspect the reported alarm and the machine before deciding how to recover.', None),
        'network-review': ('connection', 'Configure network transport and credentials in the host.', None),
    }
    for key, (target, message, condition) in messages.items():
        routes[key] = target
        guidance = label(message)
        if condition:
            guidance['visible_when'] = condition
        if key == 'job-cancel-guide':
            pages[target][-1]['text'] = message
        else:
            pages[target].append(guidance)

    routes['output-reference'] = 'observation-center'
    if sole_preparation:
        routes['preflight-center'] = routes['operation-center'] = sole_preparation

    def redirect(children, current):
        redirected = []
        direct_targets = set()
        for child in children:
            actions = child.get('events', {}).get('activate', [])
            navigation = next((action for action in actions if action.get('kind') == 'navigate'), None)
            old_target = navigation.get('target', '').removesuffix('.yaml') if navigation else ''
            if old_target in routes:
                target = routes[old_target]
                if target == current or target in direct_targets:
                    continue
                direct_targets.add(target)
                navigation['target'] = target + '.yaml'
                child['text'] = titles[target]
                child.setdefault('a11y', {})['label'] = titles[target]
            if 'children' in child:
                child['children'] = redirect(child['children'], current)
            redirected.append(child)
        return redirected

    for key in routes:
        del pages[key], titles[key], parents[key]
    for key, children in pages.items():
        pages[key] = redirect(children, key)
        if parents.get(key) in routes:
            parents[key] = routes[parents[key]]



def decorate_root(family,key,root):
    """Apply layout rhythm without assigning IDs or overriding compact text roles."""
    result=root
    if family=='universal-small':return result
    # Leave enough room for a focused row between the scroll cues on short displays.
    result.setdefault('layout',{}).update(padding=8,gap=3)
    def walk(n):
        if n.get('kind')=='button':
            n.setdefault('style',{}).update(radius=8)
        for child in n.get('children',[]):walk(child)
    walk(result)
    return result


def axis_observation_template(helpers):
    """Build one observation body with axis-specific readouts and movement links."""
    _, label, _, metric, _, link, grid = _kit(helpers)
    title = 'Axis observations'
    axis_label = 'parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X"'
    axis_id = f'((machine.configured_axes ?? null) == null ? parameters.axis : at(machine.configured_axes, {axis_label}))'
    positions = []
    for caption, field in (('Displayed position', 'axes'), ('Machine position', 'machine_axes'), ('Work position', 'work_axes')):
        reading = f'at(machine.{field}, {axis_id})'
        measurement = metric(caption, reading + '.value')
        measurement['children'][1]['bindings']['text'] = (
            f'{reading}.validity == "known" && {reading}.value != null && '
            f'({reading}.unit ?? "") != "" ? concat(text({reading}.value), " ", {reading}.unit) : '
            f'{reading}.validity == "stale" ? {stale_age(reading)} : "Unavailable"'
        )
        positions.append(measurement)
    reference = f'at(machine.homed, {axis_id})'
    reference_metric = metric('Reference', reference)
    reference_metric['children'][1]['bindings']['text'] = (
        f'{reference} == "known_homed" ? "Referenced" : '
        f'{reference} == "known_unhomed" ? "Not referenced" : "Unknown"'
    )
    endstop = lambda suffix: 'at(machine.endstops, concat(' + axis_label + ', "' + suffix + '"))'
    low, high = (f'({endstop(suffix)} ?? "unknown")' for suffix in ('_min', '_max'))
    # Two readings side by side do not fit a card, so equal ends share one word and only known ends are named.
    endstop_status = (
        f'(at(machine.endstops, {axis_label}) ?? at(machine.endstops, {axis_id}) ?? '
        f'({low} == "unknown" && {high} == "unknown" ? "Not reported" : '
        f'{low} == {high} ? concat("Both ", {low}) : '
        f'{high} == "unknown" || {low} == "triggered" ? concat("Min ", {low}) : concat("Max ", {high})))'
    )
    body = [
        label('Machine status', bind=_dashboard_status()),
        helpers['position_freshness_callout']((
            f'at(machine.{field}, {axis_id}).validity'
            for field in ('axes', 'machine_axes', 'work_axes')
        )),
        helpers['req']('Refresh', 'refresh_status'),
        grid(positions),
        grid([reference_metric, metric('Endstops', endstop_status)]),
    ]
    for mode in ('fine', 'coarse'):
        route = link(mode.title() + ' movement', 'move-axis')
        route['events']['activate'][0]['arguments'] = {
            'axis': {'expr': 'parameters.axis'},
            'mode': mode,
        }
        body.append(route)
    body.append(link('Work coordinates','work-offset'))
    return title, 'concat(' + axis_label + ', " observations")', body


def _functional_pages(family,pages,titles,parents,h):
    """Focused operator surfaces using only the existing typed machine intents."""
    node,label,panel,metric,section,link,grid=_kit(h)
    button,req,field,row=(h[k] for k in ('button','req','input_field','row'))
    def add(key,title,children,parent):
        pages[key]=children;titles[key]=title;parents[key]=parent
    def command(title,intent,enabled='true'):
        return button(title,[{'kind':'machine_request','intent':intent}],enabled)
    def heading(title,description,icon):
        return panel([node('icon',asset='icons/'+icon+'.png',layout={'width':24,'height':24,'shrink':0},style={'foreground':'accent','background':'transparent'},a11y={'label':title}),label(title,'section','foreground'),label(description)])
    adaptive=family.startswith('universal')
    fine=[];coarse=[];observations=[]
    available_axes=[]
    position = label('Position unavailable', 'caption', 'foreground',
                     h['axis_reading'](None, 'Work position unavailable', 'Work position ', space='work_axes'))
    readiness = label('', bind=h['jog_unavailable_reason'](None))
    readiness['visible_when'] = f'!(({h["linear_move_ready"]}) ?? false)'
    reference = h['axis_reference'](None)
    machine_position = label('Machine position')
    motion_observations = grid([
        panel([machine_position,
               label('Unavailable', 'caption', 'foreground',
                     h['axis_reading'](None, 'Unavailable', space='machine_axes'))]),
        panel([label('Reference'), label('Unknown', 'caption', 'foreground',
              f'{reference} == "known_homed" ? "Referenced" : '
              f'{reference} == "known_unhomed" ? "Not referenced" : "Unknown"')]),
    ])
    if family == 'universal-small':
        machine_position.update(text='Machine pos.', a11y={'label': 'Machine position'})
        motion_observations['layout'].update(direction='column', wrap=False, gap=3)
        for card in motion_observations['children']:
            layout = card['layout']
            del layout['grow'], layout['basis']
            layout.update(padding=4, gap=2)
    rotary_a = f'parameters.axis != "x" && parameters.axis != "y" && parameters.axis != "z" && ({h["axis_measurement"](None,"unit")} ?? "") == "degree"'
    movement_readiness = {**readiness, 'visible_when': f'!({rotary_a}) && ({readiness["visible_when"]})'}
    rotary_explanation = label('Rotary axis. Jog in degree steps.')
    rotary_jog = link('Jog rotary axis', 'jog-axis')
    rotary_jog['events']['activate'][0]['arguments'] = {'axis': {'expr': 'parameters.axis'}}
    for item in (rotary_explanation,rotary_jog):
        item['visible_when'] = rotary_a
    for axis in ['x','y','z','a','b','c']:
        fine_mode = 'parameters.mode == "fine"'
        fine_feed, coarse_feed = (30, 60) if axis == 'z' else (60, 300)
        controls=[]
        for direction, sign in [('−', -1), ('+', 1)]:
            stem = axis.upper()+' '+direction+' '
            motion = h['jog_button'](
                stem+'0.01 mm', axis, {'expr':f'{fine_mode} ? {sign * 0.01} : {sign}'},
                feed_rate={'expr':f'{fine_mode} ? {fine_feed} : {coarse_feed}'},
            )
            motion['a11y'].pop('label')
            motion['bindings'] = {'text': f'{fine_mode} ? "{stem}0.01 mm" : "{stem}1 mm"'}
            controls.append(motion)
        axis_expr = {'expr': 'parameters.axis'}
        next_mode = {'expr': f'{fine_mode} ? "coarse" : "fine"'}
        switch_mode = link('Switch to coarse', 'move-axis')
        switch_mode['events']['activate'][0]['mode']='replace'
        switch_mode.pop('a11y')
        switch_mode['bindings'] = {'text': f'{fine_mode} ? "Coarse · 1 mm" : "Fine · 0.01 mm"'}
        switch_mode['events']['activate'][0]['arguments'] = {'axis': axis_expr, 'mode': next_mode}
        axis_observations = link('Axis observations', 'observe-axis')
        axis_observations['events']['activate'][0]['arguments'] = {'axis': axis_expr}
        movement_controls = grid(controls)
        movement_controls['visible_when'] = f'!({rotary_a})'
        guidance = label('One bounded movement per press.')
        guidance['visible_when'] = f'!({rotary_a})'
        for mode in ('fine', 'coarse'):
            key='move-'+axis+'-'+mode
            add(key,axis.upper()+' · '+mode+' motion',[
                position,rotary_jog,movement_controls,movement_readiness,rotary_explanation,
                motion_observations,switch_mode,axis_observations,guidance],'motion')
            axis_link=link(axis.upper(),key)
            _limit_turning_axis(axis_link,axis,family)
            if mode=='fine' and axis_link.get('visible_when')!='false':
                allowed=h['axis_available'](axis)
                turning_limit=axis_link.get('visible_when')
                if turning_limit:
                    allowed=f'({allowed}) && ({turning_limit})'
                available_axes.append(f'(({allowed}) ?? false)')
            (fine if mode=='fine' else coarse).append(axis_link)
        obs='observe-'+axis
        add(obs,axis.upper()+' observations',[
            heading(axis.upper()+' position and reference','Unknown or stale observations require refresh and inspection.','ruler-measure'),
            grid([metric('Displayed','machine.axes.'+axis+'.value'),metric('Machine','machine.machine_axes.'+axis+'.value'),metric('Work','machine.work_axes.'+axis+'.value')]),
            grid([metric('Homed','machine.homed.'+axis),metric('Endstop','machine.endstops.'+axis)]),
            metric('Reading validity','machine.axes.'+axis+'.validity'),req('Refresh observations','refresh_status'),
            link('Fine movement','move-'+axis+'-fine'),link('Coarse movement','move-'+axis+'-coarse')],'axis-info')
        observation_link=link(axis.upper(),obs)
        _limit_turning_axis(observation_link,axis,family)
        observations.append(observation_link)
    no_axes=label('No axes reported. Check controller status.')
    no_axes['visible_when']='!('+' || '.join(available_axes)+')'
    add('fine-motion','Fine motion',[label('0.01 mm per step','section','foreground'),grid(fine),no_axes],'motion')
    add('coarse-motion','Coarse motion',[label('1 mm per step','section','foreground'),grid(coarse),no_axes],'motion')
    pages['motion'].extend([link('Fine · 0.01 mm','fine-motion'),link('Coarse · 1 mm','coarse-motion')])
    for observation_link in observations:observation_link['layout'].update(grow=1,basis=0)
    pages['axis-info'][2:2]=[node('container',children=observations,layout={'direction':'row','gap':6,'shrink':0})]
    # Numeric overrides are session drafts, followed by an explicit apply request.
    for target,title,editor_label,feature in [
        ('feed','Feed override','Adjust feed %',None),
        ('flow','Extrusion flow','Adjust flow %','extruder'),
        ('speed','Laser power scale','Adjust laser %','laser'),
    ]:
        key='adjust-'+target;state='operator_'+target+'_percent';expr='session.'+state
        reading='machine.overrides.'+target
        reported=f'{reading}.validity == "known" ? concat(text({reading}.value), "%") : "—"'
        add(key,title,[heading(title,'Finish editing to review. Apply sends the value.','ruler-measure'),
            label('Reported unavailable','mono','foreground',reported),
            field(state,'Requested percentage',100,True,0,200),
            grid([button('−5%',[{'kind':'set_state','scope':'session','key':state,'value':{'expr':'max(0, ('+expr+' ?? 100) - 5)'}}]),button('+5%',[{'kind':'set_state','scope':'session','key':state,'value':{'expr':'min(200, ('+expr+' ?? 100) + 5)'}}])]),
            command('Apply percentage',{'kind':'set_override','target':target,'percent':{'expr':expr}},override_ready(target)+f' && session.override_{target}_delivery != "pending" && '+expr+' != null && '+expr+' >= 0 && '+expr+' <= 200'),
            label('The machine profile enforces its own allowed range. Laser scale is not spindle RPM.' if target=='speed' else 'The machine profile enforces its own allowed range; a request is not an observed result.'),
            link('Preset percentages',target)],'tune')
        if target=='flow':
            # M221 acts on the selected extruder only: say which one, and offer the choice when there are several.
            several='(len(machine.devices.tool) ?? 0) > 1'
            applies=label('Tool unknown','caption','foreground','machine.tool.validity == "known" ? concat("Applies to T", text(machine.tool.value)) : "Tool unknown"')
            choose=link('Select tool','tools');choose['id']='flow_tool_link'
            applies['visible_when']=several;choose['visible_when']=several
            pages[key].extend([applies,choose])
        presets='presets-'+target
        values = [25,50,75,100] if target == 'speed' else [50,75,100,110,125]
        choices = h['numeric_presets'](values,state,'%',44)
        for choice in choices['children']:
            choice.update(text_align='center',wrap='none',max_lines=1)
            choice['layout'].update(grow=1,basis=0)
        requested = metric('Draft percentage',expr,' %')
        requested['children'][1]['bindings']['text'] = f'({expr} ?? -1) == -1 ? "Choose a preset" : concat(text({expr}), "%")'
        apply = link('Review draft',key)
        add(presets,title+' presets',[choices,requested,apply],key)
        pages[target].append(link('Precision adjustment',key))
        pages[key].append(link('Set request from preset',presets))
        item=link(editor_label,key,feature=feature if adaptive else None)
        observed_name={'feed':'Feed','flow':'Flow','speed':'Laser'}[target]
        item['bindings']={'text':(
            f'({reading}.validity ?? "") == "known" && '
            f'{reading}.value != null ? concat("{observed_name} ", text({reading}.value), "% · Edit") : "{editor_label}"'
        )}
        tune_links = [entry for entry in pages['tune']
                      if entry.get('events',{}).get('activate',[{}])[0].get('target') != target+'.yaml']
        preset_link = link('Presets',presets,feature=feature if adaptive else None)
        group = section({'feed':'Feed','flow':'Flow','speed':'Laser power'}[target],
                        '',[grid([item,preset_link])])
        del group['children'][1]
        group['visible_when'] = h['availability'](target) or 'true'
        pages['tune'] = [group,*tune_links]
    # Output editors cannot issue anything without an explicit matching host mapping.
    output_links=[]
    output_specs=[('hotend','Hotend setpoint','celsius',0,300,5,'extruder','temperature-celsius'),('bed','Build plate setpoint','celsius',0,120,5,'heated_bed','temperature-celsius'),('fan','Cooling setpoint','pwm',0,100,5,'fan','tools'),('spindle','Spindle RPM','rpm',0,24000,100,'spindle','tools'),('spindle-normalized','Spindle normalized','normalized',0,1,0.05,'spindle','tools')]
    for output,title,unit,minimum,maximum,increment,feature,icon in output_specs:
        stem='spindle' if output.startswith('spindle') else output
        key='setpoint-'+output;state='operator_'+output.replace('-','_')+'_value';expr='session.'+state
        mapping='machine.interface_profile.'+stem+'_output';mapped_unit='machine.interface_profile.'+stem+'_unit'
        readings='machine.temperatures' if unit=='celsius' else 'machine.outputs'
        actual='at('+readings+', '+mapping+')'
        display_unit='°C' if unit=='celsius' else unit
        def readout(source, show_age=False):
            stale=stale_age(source) if show_age else '"Stale"'
            value=f'concat(text({source}.value), " {display_unit}")'
            if unit=='pwm':
                value=f'concat(text(round({source}.value * 100 / 255)), "% · ", text({source}.value), " / 255")'
            return (f'({mapping} ?? "") == "" ? "Not mapped" : ({mapped_unit} ?? "") != "{unit}" ? "Wrong unit" : '
                    f'({source}.unit ?? "") == "{unit}" && ({source}.validity ?? "") == "known" && {source}.value != null ? '
                    f'{value} : ({source}.validity ?? "") == "stale" ? {stale} : "Unavailable"')
        def readings_panel(show_age=False):
            measured=panel([label('Measured'),label('Unavailable','section','foreground',readout(actual,show_age))])
            if unit!='celsius':
                return measured
            target=readout(f'at(machine.targets, {mapping})',show_age)
            return grid([measured,panel([label('Reported target'),label('Unavailable','section','foreground',target)])])
        # Only the preset and filament views have room for both sample ages.
        observation=readings_panel()
        gate='machine.capabilities.set_output == true && ('+mapping+' ?? "") != "" && '+mapped_unit+' == "'+unit+'"'
        apply_gate=gate+' && '+expr+' != null && '+expr+' >= '+str(minimum)+' && '+expr+' <= '+str(maximum)
        # The fan is drafted in percent and converted once, when the request is sent.
        editor=field(state,'Requested '+('percent' if unit=='pwm' else unit),0,True,minimum,maximum)
        editor['step']=1 if unit in ('celsius','pwm') else increment
        requested_value=f'round({expr} * 255 / 100)' if unit=='pwm' else expr
        add(key,title,[heading(title,'Only a matching explicit output mapping enables requests.','temperature-celsius' if unit=='celsius' else icon),
            observation,metric('Draft target',expr,' '+('%' if unit=='pwm' else display_unit)),editor,
            grid([button('−'+str(increment),[{'kind':'set_state','scope':'session','key':state,'value':{'expr':'max('+str(minimum)+', ('+expr+' ?? 0) - '+str(increment)+')'}}]),button('+'+str(increment),[{'kind':'set_state','scope':'session','key':state,'value':{'expr':'min('+str(maximum)+', ('+expr+' ?? 0) + '+str(increment)+')'}}])]),
            command('Apply setpoint',{'kind':'set_output','output_id':{'expr':mapping},'value':{'expr':requested_value},'unit':unit},apply_gate),
            command('Request output off',{'kind':'set_output','output_id':{'expr':mapping},'value':0,'unit':unit},gate),
            label('Editor bounds are not machine ratings. The host mapping and machine policy may impose stricter limits.')],stem)
        editor_label={'spindle':'Spindle RPM','spindle-normalized':'Spindle 0–1'}.get(output,'Numeric setpoint')
        editor_link=link(editor_label,key)
        if unit in ('celsius','pwm'):
            suffix=' °C' if unit=='celsius' else '%'
            editor_link['bindings']={'text':f'{expr} == null ? "{editor_label}" : concat("Edit draft · ", text({expr}), "{suffix}")'}
        overview_link=link(title,key,feature=feature if adaptive else None)
        if stem=='spindle':
            matching_spindle=f'machine.interface_profile.spindle == true && ({mapping} ?? "") != "" && {mapped_unit} == "{unit}"'
            # The numeric editor drives the first spindle only.
            matching_spindle+=f' && (at(machine.devices.spindle_slot, parameters.device ?? "-1").id ?? {mapping}) == {mapping}'
            editor_link['visible_when']=matching_spindle
            overview_link['visible_when']=matching_spindle
        if unit=='celsius':
            slot='heater' if stem=='bed' else stem
            editor_link['visible_when']=f'(at(machine.devices.{slot}_slot, parameters.device ?? "-1").id ?? {mapping}) == {mapping}'
        pages[stem].insert(2 if unit=='celsius' else 0,editor_link)
        if unit=='celsius':
            pages[stem].insert(0,readings_panel(show_age=True))
        if output=='hotend':
            pages['filament'].insert(0,readings_panel(show_age=True))
        symbol = {'hotend':'flame', 'bed':'bed', 'fan':'windmill'}.get(output, 'rotate-clockwise')
        overview_link['asset'] = f'icons/{symbol}.png'
        output_links.append(overview_link)
    add('output-editors','Mapped output controls',output_links,'peripherals')
    pages['peripherals'].insert(0,link('Precision output controls','output-editors'))
    # G54..G59 selection and focused zero requests use the existing offset contract.
    reported_system = metric('Reported active system','machine.work_offset.value')
    reported_system['children'][1]['bindings']['text'] = (
        f'({h["offset_known"]}) ? (machine.work_offset.value <= 6 ? concat("G", text(53 + machine.work_offset.value)) : concat("G59.", text(machine.work_offset.value - 6))) : "Unavailable"'
    )
    offsets=[]
    for index in range(1,10):
        code=str(53+index) if index<=6 else f'59.{index-6}';suffix=code.replace('.','-')
        key='coordinate-g'+suffix;name='G'+code
        # Only G54 through G59 share the system parameter. Extended offsets have fixed routes.
        active_system = f'({h["offset_known"]}) && (machine.work_offset.value <= 6 ? concat("G", text(53 + machine.work_offset.value)) : concat("G59.", text(machine.work_offset.value - 6))) == parameters.system'
        if index > 6:
            active_system = f'({h["offset_known"]}) && machine.work_offset.value == {index}'
        axis_cards=[]
        for axis in 'xyz':
            reading=h['axis_reading'](axis,space='work_axes',required_state=active_system)
            card=panel([label(axis.upper()+' work'),label('—','mono','foreground',reading)])
            card['visible_when']=h['axis_available'](axis) or 'true'
            axis_cards.append(card)
        add(key,name+' coordinate system',[heading(name+' work coordinates','Select the coordinate system before reviewing its origin.','ruler-measure'),
            deepcopy(reported_system),
            node('container',children=[
                {**label('Reported position appears when this system is active.'),
                 'visible_when':f'!({active_system})'},
                grid(axis_cards),
            ],layout={'direction':'column','gap':6,'shrink':0}),
            command('Select '+name,{'kind':'set_work_offset','index':index},
                    f'({h["offset_ready"]}) && !(({h["offset_known"]}) && machine.work_offset.value == {index})'),
            label('Zero sets the program datum here.'),
            link('Review '+name+' zero request','zero-g'+suffix)],'work-offset')
        zero='zero-g'+suffix
        add(zero,'Zero '+name+' origin',[heading('Confirm '+name+' origin','This changes the named axes in '+name+' at the current position. It does not select '+name+'.','focus-2'),
            deepcopy(reported_system),
            *[h['zero_origin']('Zero '+name+' '+label_text,index,axes,h['offset_ready'],family)
              for label_text,axes in [('X / Y',['x','y']),('Z',['z']),('X / Z',['x','z'])]],
            link('Positions',key)],key)
        offsets.append(link(name,key))
    add('coordinate-systems','Inspect work systems',offsets,'work-offset')
    inspect_systems=link('Inspect work systems','coordinate-systems')
    inspect_systems['id']='inspect-work-systems'
    pages['work-offset'].append(inspect_systems)
    # Tools: four explicit selection/review surfaces, no invented geometry table.
    tool_value = label('No data', 'mono', 'foreground',
                       f'(({h["tool_known"]}) ?? false) ? concat("T", text(machine.tool.value)) : "No data"')
    tool_value['layout'].update(width=80,shrink=0)
    tool_value.update(text_align='end',wrap='none',max_lines=1)
    reported_tool = node('container', children=[label('Reported tool'), tool_value],
                         layout={'direction':'row','align':'center','gap':6,'shrink':0})
    detail_links=[]
    for number in range(4):
        key='tool-'+str(number)
        add(key,'Tool '+str(number),[heading('Tool '+str(number),'Verify the physical tool and follow the approved procedure. Selection may move the machine.','tools'),deepcopy(reported_tool),
            command('Request tool '+str(number),{'kind':'set_tool','tool':number},
                    f'({h["tool_ready"]}) && !(({h["tool_known"]}) && machine.tool.value == {number})'),
            link('Work coordinate systems','coordinate-systems'),label('Tool geometry and wear are maintained on the controller.')],'tools')
        detail=link('Tool '+str(number)+' details',key);detail['visible_when']=f'(len(machine.devices.tool) ?? 0) > {number}'
        detail['text']='T'+str(number)+' details'
        detail['layout'].update(grow=1,basis=72,min_width=56)
        detail_links.append(detail)
    pages['tools'].insert(3,node('container',children=detail_links,
                                 layout={'direction':'row','wrap':True,'gap':6,'shrink':0}))
    # Each process has a genuinely different observation surface during operation.
    runs=[('printer','Print monitor',[('Hotend','at(machine.temperatures, machine.interface_profile.hotend_output).value',' °C'),('Build plate','at(machine.temperatures, machine.interface_profile.bed_output).value',' °C'),('Layer','machine.job.layer.value',''),('Layers','machine.job.layer_count.value','')],'flow'),
          ('cnc','Machining monitor',[('Spindle','machine.spindle.speed.value',' rpm')],'feed'),
          ('laser','Laser monitor',[('Door','machine.door',''),('Laser observation','machine.laser.power.value','')],'speed'),
          ('plotter','Drawing monitor',[('Tool','machine.tool.value','')],'feed'),
          ('lathe','Turning monitor',[('Spindle','machine.spindle.speed.value',' rpm'),('Tool','machine.tool.value','')],'feed')]
    for process,title,values,override in runs:
        key='run-'+process
        cards=[]
        for name,expr,unit in values:
            card=metric(name,expr,unit)
            if name=='Hotend':card['visible_when']='machine.interface_profile.extruder == true'
            if name=='Build plate':card['visible_when']='machine.interface_profile.heated_bed == true'
            if name=='Spindle':card['visible_when']='machine.interface_profile.spindle == true'
            cards.append(card)
        machine_axes={'cnc':'xyz','laser':'xy','plotter':'xy','lathe':'xz'}.get(process,'')
        for axis in [*machine_axes,*('abc' if machine_axes else '')]:
            card=panel([label(axis.upper()),label('—','section','foreground',h['axis_reading'](axis))])
            card['visible_when']=_rotary_configured(axis) or h['axis_available'](axis) or 'true'
            cards.append(card)
        add(key,title,[heading(title,'Fresh controller observations, with separate deliberate running controls.','eye'),
            label('No selected program','section','foreground','text(machine.job.path ?? "No selected program")'),grid([metric('State','machine.job.state'),metric('Progress','machine.job.percent.value',' %')]),grid(cards),
            grid([command('Pause',{'kind':'job_pause'}),command('Resume',{'kind':'job_resume'})]),
            link('Adjust '+('laser scale' if override=='speed' else override),'adjust-'+override),link('Cancel…','cancel-confirm'),link('Recovery guide','job-recovery')],'job')
        if adaptive or process==('printer' if family in ('marlin','smoothie-glcd','prusa') else family):pages['job'].insert(0,link(title,key,feature=process if adaptive else None))
    def host_measurement(caption, reading, unit, suffix):
        card = metric(caption, reading+'.value')
        value = card['children'][1]
        value['bindings']['text'] = h['host_measurement_text'](reading,unit,suffix).replace(
            '"Unavailable"', '"No data"')
        value['style']['text_role'] = 'mono'
        return card
    add('live-inputs','Live inputs',[
        req('Refresh observations','refresh_status'),
        grid([metric(caption, f'machine.{key}', missing="No reading")
              for caption,key in [('Probe','probe'),('Door','door'),('Coolant','coolant'),('Light','light')]]),
    ],'diagnostics')
    add('live-power','Power observations',[
        req('Refresh observations','refresh_status'),
        grid([metric('Power state','machine.power.state', missing="No reading" ),
              host_measurement('Voltage (V)','machine.power.voltage','volt','V'),
              host_measurement('Current (A)','machine.power.current','ampere','A')]),
    ],'diagnostics')
    add('live-network','Network observations',[
        link('Controller connection','connection'),
        label('Network status unavailable','body','foreground',
              'machine.network.connected == true ? "Network connected" : '
              'machine.network.connected == false ? "Network disconnected" : "Network status unavailable"'),
        metric('Host IP','machine.network.ip'),metric('Host Wi-Fi','machine.network.ssid'),
        host_measurement('Host signal (dBm)','machine.network.rssi','dbm','dBm'),
        label('Change Wi-Fi in the host network settings.'),
    ],'diagnostics')
    timing_cards = []
    for label_text, field, unit in (
        ('Elapsed','elapsed_s',' s'), ('Est. left','remaining_s',' s'),
        ('Processed','progress',' bytes'), ('Total','total',' bytes'),
    ):
        reading = 'machine.job.' + field
        card = metric(label_text, reading+'.value', unit)
        validity = f'({reading}.validity ?? "unknown")'
        card['children'][1]['bindings']['text'] = (
            f'{validity} == "stale" ? "Stale" : '
            f'{validity} == "known" && {reading}.value != null '
            f'? {job_quantity(reading+".value",unit)} : "No reading"')
        timing_cards.append(card)
    add('live-job-time','Job timing',[
        grid(timing_cards[:2]),
        grid(timing_cards[2:]),
        req('Refresh observations','refresh_status'),
    ],'job')
    pages['diagnostics'][2:2]=[link('Inputs','live-inputs'),link('Power','live-power'),link('Network','live-network')]
    pages['job'].append(link('Detailed timing','live-job-time'))


def _schematic(kind,node):
    """Small static context illustration; never a measured preview or toolpath."""
    def line(points,color='diagram'):
        return {'kind':'line','points':[{'x':x*0.75,'y':y*0.75} for x,y in points],'color':color,'width':2}
    drawings={
      'printer':[line([(8,52),(8,8),(84,8),(84,52)]),line([(8,24),(84,24)]),line([(46,22),(46,34)],'accent'),line([(20,48),(72,48)],'accent')],
      'cnc':[line([(8,52),(84,52)]),line([(16,50),(16,34),(76,34),(76,50)],'accent'),line([(46,8),(46,30)]),line([(34,8),(58,8)])],
      'laser':[line([(8,50),(8,12),(84,12),(84,50),(8,50)]),line([(46,16),(46,32)],'accent'),line([(20,42),(72,42)])],
      'plotter':[line([(14,8),(78,8),(78,52),(14,52),(14,8)]),line([(8,22),(84,22)]),line([(48,20),(48,36)],'accent')],
      'lathe':[line([(8,18),(24,18),(24,44),(8,44),(8,18)]),line([(24,24),(70,24),(70,38),(24,38)],'accent'),line([(60,50),(60,42),(72,42)]),line([(8,54),(84,54)])],
      'hybrid':[line([(8,12),(40,12),(40,44),(8,44),(8,12)],'accent'),line([(52,12),(84,12),(84,44),(52,44),(52,12)]),line([(40,28),(52,28)])],
      'unknown':[line([(8,12),(84,12),(84,48),(8,48),(8,12)]),line([(32,54),(60,54)])],
    }
    return node('container',children=[node('canvas',draw=drawings[kind],layout={'width':69,'height':45,'shrink':0},a11y={'label':'Static '+kind+' illustration, not a live preview'})],layout={'direction':'column','gap':0,'shrink':0},style={'background':'transparent'})


def _limit_turning_axis(link,axis,family):
    """Keep the turning-specific limits alongside mapped route availability."""
    if family=='lathe' and axis in ('y','a'):
        link['visible_when']='false'
    if family.startswith('universal') and axis=='a':
        other=' || '.join('machine.interface_profile.'+kind+' == true' for kind in ('printer','cnc','laser','plotter'))
        link['visible_when']='(machine.interface_profile.lathe != true || '+other+')'


def playback_delivery_status(helpers):
    _,label,*_=_kit(helpers)
    feedback=label('Playback request','caption')
    feedback['id']='playback_request_feedback'
    # Keep one line above the controls even before the first tap.
    feedback.update(wrap='none',overflow='ellipsis')
    feedback['visible_when']=(
        'machine.job.state == "running" || machine.job.state == "paused" || '
        '(machine.job.state != "complete" && (screen.playback_delivery.delivery ?? "") != "")')
    show_delivery=(
        'machine.job.state != "complete" && (screen.playback_delivery.delivery ?? "") != "" && '
        '!((screen.playback_delivery.action ?? "") == "Pause" && machine.job.state == "paused") && '
        '!((screen.playback_delivery.action ?? "") == "Resume" && machine.job.state == "running")')
    feedback['bindings']={'text':(
        f'({show_delivery}) ? '
        'concat(screen.playback_delivery.action, '
        'screen.playback_delivery.delivery == "pending" ? " request pending." : '
        'screen.playback_delivery.delivery == "not_sent" ? " was not sent." : '
        'screen.playback_delivery.delivery == "acknowledged" ? " acknowledged. Check job state." : '
        '" outcome unknown. Check job state.") : '
        'at(split(machine.machine_state ?? "", ":"), 0) == "Hold" ? '
        '(machine.job.state == "paused" ? "Feed hold · file paused" : machine.job.state == "running" ? "Feed hold · file active" : "Feed hold") : " "')}
    return feedback


def _job_states(family,pages,h):
    """Distinct observed lifecycle states, with no invented acknowledgements."""
    node,label,panel,metric,section,link,grid=_kit(h)
    has_file='(machine.job.path ?? "") != ""'
    current_observation='(machine.timestamp ?? 0) > 0'
    known_job_state='('+current_observation+') && machine.job.state != "unknown" && machine.job.state != null'
    running='machine.job.state == "running"'
    paused='machine.job.state == "paused"'
    observed_job='('+current_observation+') && ('+running+' || '+paused+')'
    measurements=grid([metric('Complete','machine.job.percent.value',' %'),
                       metric('Elapsed','machine.job.elapsed_s.value',' s'),
                       metric('Est. left','machine.job.remaining_s.value',' s')])
    # Give three readings a single row where there is room, wrapping only on narrow panels.
    for card in measurements['children']:
        card['layout'].update(basis=116,min_width=0)
    measurements['visible_when']=running
    observed_controls=[measurements,label('File name not reported','caption','foreground',reported_filename('"File name not reported"'))]
    pause=h['req']('Pause','job_pause')
    pause['id']='operator_pause_observed'
    pause['visible_when']=running+' && at(machine.capabilities, "job.pause") == true'
    observed_controls.append(pause)
    observed=section('Job running','The controller reports an active job.',observed_controls)
    observed['children'][0]['bindings']={'text':paused+' ? "Job paused" : "Job running"'}
    observed['visible_when']='!('+has_file+') && ('+observed_job+')'
    empty=section('No selected job','Choose a machine-side file before reviewing or starting.',[link('Choose file','jobs')])
    empty['visible_when']='('+current_observation+') && !('+has_file+') && machine.job.state == "idle"'
    selected=section('File selected','Selection does not start motion or outputs.',[link('Review before start','job-review')])
    selected['visible_when']='('+current_observation+') && machine.job.state == "selected"'
    def status_panel(title, guidance, actions, *remaining, guidance_binding=None, title_binding=None):
        """Put the first action beside the status where width permits."""
        summary=node('container',children=[label(title,'section','foreground',title_binding),label(guidance,bind=guidance_binding)],
                     layout={'direction':'column','grow':2,'basis':280,'shrink':1,'gap':2})
        for action in actions:
            action['layout'].update(grow=1,basis=180,shrink=1)
        first_row=node('container',children=[summary,*actions],
                       layout={'direction':'row','wrap':True,'align':'center','gap':4,'shrink':0})
        result=panel([first_row,*remaining])
        result['layout']['padding']=4
        return result
    refresh_delivery='(screen.status_refresh_delivery ?? "")'
    refresh_action=h['req']('Refresh observations','refresh_status')
    refresh_action['enabled_when']+=f' && {refresh_delivery} != "pending"'
    refresh_action['a11y']['disabled_reason']='Wait for the current refresh.'
    refresh_guidance=(
        f'{refresh_delivery} == "pending" ? "Checking job state…" : '
        f'{refresh_delivery} == "not_sent" ? "Refresh not sent. Retry when ready." : '
        f'{refresh_delivery} == "uncertain" ? "Refresh incomplete. Check the machine." : '
        f'{refresh_delivery} == "acknowledged" ? "Job state still unconfirmed. Check the machine." : ')
    # A controller can report a transition or suspension without a file path.
    # Preserve the reported state and the refresh/recovery routes in that case.
    missing_path='!('+has_file+') && ('+known_job_state+') && !('+observed_job+') && machine.job.state != "idle" && machine.job.state != "selected"'
    recover=link('Job recovery','job-recovery')
    recover['style'].update(background='raised',border_color='border',border_width=1)
    unknown=status_panel('Job state unknown','Refresh and check the machine.',
                         [refresh_action],recover,
                         guidance_binding=refresh_guidance+'"Refresh and check the machine."',
                         title_binding='(machine.timestamp ?? 0) <= 0 ? "Waiting for job status" : '
                                       'machine.job.state == "unknown" || machine.job.state == null ? "Job status unavailable" : '
                                       'concat("Job: ", machine.job.state, " · no path")')
    unknown['visible_when']='(!('+known_job_state+') || ('+missing_path+')) && machine.job.state != "complete"'
    completed_file=label('Completed file unavailable','caption','foreground',
                         f'{has_file} ? concat("Completed file: ", text(machine.job.path)) : "Completed file unavailable"')
    complete=status_panel('Program complete','Check motion, outputs and safe handling first.',
                              [link('Machine observations','status')],link('Choose next file','jobs'),completed_file)
    complete['visible_when']='machine.job.state == "complete" && ('+current_observation+')'
    completion_unconfirmed=status_panel('Completion unconfirmed','Refresh before trusting job status.',
                                         [deepcopy(refresh_action)],
                                         guidance_binding=refresh_guidance+'"Refresh before trusting job status."')
    completion_unconfirmed['visible_when']='machine.job.state == "complete" && !('+current_observation+')'
    pending=label('Waiting for controller','caption')
    pending['visible_when']='('+current_observation+') && (machine.job.state == "pause_requested" || machine.job.state == "resume_requested")'
    pending['bindings']={'text':(
        'machine.job.state == "pause_requested" ? '
        '"Pause requested. Wait for the controller to report Paused." : '
        '"Resume requested. Wait for the controller to report Running."')}
    for process in ['printer','cnc','laser','plotter','lathe']:
        key='run-'+process
        if key in pages:
            # Specialized observations may still help during idle setup, but
            # do not masquerade as a selected/running job dashboard.
            body=node('container',children=pages[key],layout={'direction':'column','gap':8,'shrink':0})
            body['visible_when']=known_job_state+' && '+has_file+' && machine.job.state != "complete"'
            pages[key]=[deepcopy(pending),deepcopy(complete),deepcopy(completion_unconfirmed),deepcopy(empty),
                        deepcopy(unknown),deepcopy(observed),deepcopy(selected),body]
    body=node('container',children=pages['job'],layout={'direction':'column','gap':8,'shrink':0})
    body['visible_when']=known_job_state+' && '+has_file+' && machine.job.state != "complete"'
    pages['job']=[pending,empty,observed,unknown,selected,complete,completion_unconfirmed,body]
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
    coordinate='machine.work_offset'
    tool='machine.tool'
    tool_observation=('Reported tool',f'({tool}.validity ?? "") == "known" ? text({tool}.value ?? "Unavailable") : "Unavailable"')
    coordinate_observation=('Work system', f'(({h["offset_known"]}) ?? false) ? {h["work_system_name"]} : "Unavailable"')
    reported={
      'cnc':[tool_observation,coordinate_observation],
      'laser':[
        ('Reported door','text(machine.door ?? "Unavailable")'),
        coordinate_observation,
      ],
      'plotter':[coordinate_observation],
      'lathe':[tool_observation,coordinate_observation],
    }
    blocks=[]
    for kind,(title,checks,routes) in reviews.items():
        if not family.startswith('universal') and process!=kind:continue
        observations=[label(name+' · Unavailable','body','foreground',f'concat("{name} · ", {binding})')
                      for name,binding in reported.get(kind,())]
        checklist=[label(" · ".join(name for name,_ in checks),"body","foreground")]
        if kind=='laser':
            block=panel([label(title,'section','foreground'),label('Controller readings','label','foreground'),
                         *observations,*checklist,
                         *[link(name,target) for name,target in routes]])
        else:
            block=section(title,'Check physical setup before starting.',observations+checklist+[link(name,target) for name,target in routes])
        if family.startswith('universal'):
            block['visible_when']='machine.interface_profile.'+kind+' == true'
            block['children'][0]['bindings']={'text':(
                f'(session.last_preparation ?? "") == {preparation_identity(kind)} '
                f'? "{title} · last viewed" : "{title}"')}
        blocks.append(block)
    file_readback=(
        '(screen.start_path ?? "") != "" ? text(screen.start_path) : '
        '(machine.job.path ?? "") != "" ? concat("Reported: ", machine.job.path) : "No file selected"'
    )
    selected_file=section('Selected machine file','Check that this is the intended controller-side program.',[label('No file selected','section','foreground',file_readback),metric('Reported job state','machine.job.state')])
    start_state=label('Check the selected file before starting.','caption')
    start_state['bindings']={'text':(
        'machine.job.state == "starting" ? "Start requested. Waiting for the controller." : '
        'machine.job.state == "running" ? "The controller reports playback. Open Current job." : '
        'machine.job.state == "unknown" ? "Job state is unknown. Refresh and inspect before retrying." : '
        '(screen.start_changed ?? false) ? "Selection changed. Return to files and review again." : '
        '(screen.job_start_delivery ?? "") == "pending" ? "Sending Start request…" : '
        '(screen.job_start_delivery ?? "") == "not_sent" ? "Start was not sent. Check the controller and retry." : '
        '(screen.job_start_delivery ?? "") == "uncertain" ? "Start outcome unknown. Refresh and check the controller before retrying." : '
        '(screen.job_start_delivery ?? "") == "acknowledged" ? "Start acknowledged. Check Current job for reported playback." : '
        '(machine.job.path ?? "") == "" ? "Choose a controller file to review." : '
        '(session.job_path ?? "") == "" ? "Choose the file in Files before starting." : '
        f'!{h["reviewed_job_matches"]} ? "The selected file changed. Choose and review it again." : '
        'machine.job.state != "selected" ? "The controller is not reporting a selected file." : '
        '(at(machine.capabilities, "job.start") ?? false) == true ? "Check setup below before starting." : '
        '"Start is unavailable on this controller."'
    )}
    choose_file=link('Choose another file','jobs')
    choose_file['events']['activate'][0]['if']='parameters.return_to == "new_list"'
    choose_file['events']['activate'].append({'kind':'back','if':'parameters.return_to == "file_list"'})
    empty_selection=f'(machine.job.path ?? "") == "" && (screen.start_path ?? "") == ""'
    choose_first_file=deepcopy(choose_file)
    choose_first_file.update(id='review-choose-first-file',text='Choose file',visible_when=empty_selection)
    choose_first_file['a11y']['label']='Choose file'
    choose_file['visible_when']=f'!({empty_selection})'
    start['id']='review-start'
    start['a11y']['disabled_reason']='Choose a controller file, then verify that the controller reports it selected and supports Start.'
    pages['job-review']=[choose_first_file,selected_file,start_state,*blocks,choose_file,link('Current job','job'),
                         h['req']('Refresh job status','refresh_status'),start]


def adaptive_compact_home(family,h,detailed=False):
    """One adaptive tree for cramped viewports, without six semantic copies."""
    node,label,panel,metric,section,link,grid=_kit(h)
    state=label('Waiting for status','label','accent',_dashboard_status())
    state.update(max_lines=1,overflow='ellipsis')
    state['layout']['width']={'percent':100}
    actions=[link('Tasks','operation-center'),link('Choose file','jobs'),link('Current job','job'),link('Move axes','motion')]
    # Resolve at activation so a discovery update cannot replace the touch target.
    actions[0].update(id='adaptive-tasks',asset='icons/tools.png')
    routes = actions[0]['events']['activate']
    menu = routes.pop()
    for feature,target,_,_ in PREPARATIONS:
        route = link('Tasks',target)['events']['activate'][0]
        route['if'] = only_operation(feature,PREPARATIONS)
        routes.append(route)
    menu['if'] = '!(' + ' || '.join('('+route['if']+')' for route in routes) + ')'
    routes.append(menu)
    actions[2]['style'].update(background='accent',foreground='on_accent')
    for task,icon in zip(actions,['tools','folder','list-details','arrows-move']):
        task['text']={'Choose file':'Files','Current job':'Job','Move axes':'Move'}.get(task['text'],task['text'])
        if detailed:
            task['asset']='icons/'+icon+'.png'
        if task is not actions[2]:task['style'].update(background='raised',foreground='foreground')
    _show_active_job(actions[2])
    children=[state,grid(actions)]
    if detailed:
        values=[]
        for name,expr,unit,condition in [
          ('Hotend','at(machine.temperatures, machine.interface_profile.hotend_output).value',' °C','machine.interface_profile.printer == true && machine.interface_profile.extruder == true'),
          ('Bed','at(machine.temperatures, machine.interface_profile.bed_output).value',' °C','machine.interface_profile.printer == true && machine.interface_profile.heated_bed == true'),
          ('Spindle','machine.spindle.speed.value',' rpm','machine.interface_profile.spindle == true && (machine.interface_profile.cnc == true || machine.interface_profile.lathe == true)'),
          ('Door','machine.door','','machine.interface_profile.laser == true'),
        ]:
            card=_home_reading(link,metric,name,expr,unit);card['visible_when']=condition;values.append(card)
        for axis in ['x','y','z']:
            card=panel([label(axis.upper()),label('—','section','foreground',h['axis_reading'](axis))])
            card['visible_when']=h['axis_available'](axis) or 'true'
            values.append(card)
        children.append(grid(values))
    return children


def override_delivery_status(h):
    delivery = ('(parameters.override == "feed" ? session.override_feed_delivery : '
                'parameters.override == "flow" ? session.override_flow_delivery : session.override_speed_delivery)')
    return request_delivery_status(h, delivery)


def request_delivery_status(h, delivery):
    _, label, _, _, _, _, _ = _kit(h)
    status = label('', 'caption', 'foreground',
        f'{delivery} == "pending" ? "Request pending." : '
        f'{delivery} == "acknowledged" ? "Request accepted. Check readings." : '
        f'{delivery} == "not_sent" ? "Request not sent." : '
        f'{delivery} == "uncertain" ? "Delivery unknown. Check controller before retrying." : ""')
    status['visible_when'] = f'({delivery} ?? "") != ""'
    return status


def output_delivery_status(h):
    node,label,_,_,_,_,_=_kit(h)
    labels=[]
    for state,action in [('output_setpoint_delivery','Setpoint'),('output_zero_delivery','Zero output')]:
        delivery=f'(screen.{state} ?? "")'
        status=label('', 'caption', 'foreground',
            f'{delivery} == "pending" ? "{action} request pending." : '
            f'{delivery} == "acknowledged" ? "{action} request accepted. Check readings." : '
            f'{delivery} == "not_sent" ? "{action} request not sent." : '
            f'{delivery} == "uncertain" ? "{action} delivery unknown. Check the controller before retrying." : ""')
        status['visible_when']=f'{delivery} != ""'
        status['layout'].update(grow=1,basis=0,min_width=0)
        labels.append(status)
    return node('container',children=labels,
                visible_when=' || '.join(label['visible_when'] for label in labels),
                layout={'direction':'row','gap':4,'shrink':0})


def compact_output_delivery_status(feedback, body):
    """Keep urgent delivery feedback fixed while leaving room to reveal controls."""
    setpoint = 'screen.output_setpoint_delivery'
    off = 'screen.output_zero_delivery'
    outcomes = (
        ('uncertain', 'uncertain', 'delivery unknown'),
        ('not_sent', 'not sent', 'request not sent'),
        ('pending', 'pending', 'request pending'),
        ('acknowledged', 'accepted', 'request accepted'),
    )
    matching = f'({setpoint} ?? "") != "" && {setpoint} == {off}'
    uncertain = f'{setpoint} == "uncertain" || {off} == "uncertain"'
    acknowledged = f'{setpoint} == "acknowledged" || {off} == "acknowledged"'
    guidance = deepcopy(feedback['children'][0])
    combined = deepcopy(guidance)
    combined.update(id='output_matching_delivery', text='Both uncertain', visible_when=matching)
    combined['bindings']['text'] = ' : '.join(
        [f'{setpoint} == "{state}" ? "Both {short}"' for state, short, _ in outcomes] + ['""'])

    def priority(delivery):
        return '(' + ' : '.join(
            [f'{delivery} == "{state}" ? {len(outcomes) - index}'
             for index, (state, _, _) in enumerate(outcomes)] + ['0']) + ')'

    set_secondary = f'({setpoint} ?? "") != "" && {priority(setpoint)} < {priority(off)}'
    off_secondary = f'({off} ?? "") != "" && {priority(off)} < {priority(setpoint)}'
    for notice, delivery, lower_priority, label in zip(
        feedback['children'], (setpoint, off), (set_secondary, off_secondary), ('Set', 'Off'),
    ):
        notice['visible_when'] = f'({notice["visible_when"]}) && !({matching}) && !({lower_priority})'
        notice['bindings']['text'] = ' : '.join(
            [f'{delivery} == "{state}" ? "{label} {short}"' for state, short, _ in outcomes]
            + ['""'])
    # In a mixed pair the least urgent known outcome is always the secondary one.
    description = ' : '.join(
        [f'({setpoint} == "{state}" || {off} == "{state}") ? " {message}."'
         for state, _, message in reversed(outcomes[1:])]
        + ['""'])
    instruction = (
        f'({uncertain}) ? "Check controller before retrying." : '
        f'({acknowledged}) ? "Check output readings." : ""')
    different = f'({setpoint} ?? "") != "" && ({off} ?? "") != "" && {setpoint} != {off}'
    details = (
        f'concat(({set_secondary}) ? "Setpoint" : "Off", ({description}), '
        f'(({uncertain}) || ({acknowledged})) ? " " : "", ({instruction}))')
    guidance.update(
        id='output_delivery_guidance', text='Check controller before retrying.',
        visible_when=f'({uncertain}) || ({acknowledged}) || ({different})',
        bindings={'text': f'({different}) ? {details} : ({instruction})'},
    )
    guidance['layout'].update(grow=0,basis='auto')
    body['children'].insert(0,guidance)
    feedback['children'].append(combined)
    feedback['layout'].update(direction='column',gap=0)
    for notice in feedback['children']:
        notice['layout'].update(grow=0,basis='auto')


def compact_heater_presets(body):
    observations, first, second = body['children'][1:4]
    observations['layout'].update(direction='column',wrap=False,gap=2)
    for card, label in zip(observations['children'], ('Measured', 'Target')):
        _, value = card['children']
        reading = value['bindings']['text'].replace('"Unavailable"', '"unavailable"').replace('"Stale"', '"stale"')
        value.update(text=label+': unavailable',wrap='word',text_align='start')
        value['style']['text_role']='caption'
        value['bindings']['text']=f'concat("{label}: ", {reading})'
        card['layout'].update(padding=2,basis='auto',grow=0)
        card['children']=[value]
    first['children'].extend(second['children'])
    first['layout'].update(wrap=True,gap=4)
    for preset in first['children']:
        preset.update(wrap='none',max_lines=1,text_align='center')
        preset['layout'].update(basis=52,min_width=52)
    body['children'].remove(second)


def compact_tool_selection_status(root):
    _, delivery, body, _ = root['children']
    observed, readiness = body['children'][:2]
    observed.update(text='Tool unknown',text_align='center')
    observed['style']['text_role']='caption'
    observed['bindings']['text']=observed['bindings']['text'].replace(
        'Controller reports T','Reported T').replace('Current tool unavailable','Tool unknown')
    readiness['style']['text_role']='caption'
    readiness['bindings']['text']=readiness['bindings']['text'].replace(
        'Check the tool-change area before selecting','Check tool area first.')
    body['children'].remove(observed)
    root['children'].insert(1,observed)

    guidance=deepcopy(delivery)
    guidance.update(id='tool_delivery_guidance',
                    visible_when='session.tool_selection_delivery == "uncertain" || session.tool_selection_delivery == "acknowledged"')
    guidance['bindings']['text']='session.tool_selection_delivery == "uncertain" ? "Check controller before retrying." : "Check the reported tool."'
    body['children'].insert(0,guidance)
    for full, compact in (
        ('Request pending.','Pending'),
        ('Request accepted. Check readings.','Accepted'),
        ('Request not sent.','Not sent'),
        ('Delivery unknown. Check controller before retrying.','Uncertain'),
    ):
        delivery['bindings']['text']=delivery['bindings']['text'].replace(full,compact)
    delivery['text_align']='center'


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
    def numeric_apply_hint():
        fallback='Confirm the edited value, then apply it.'
        return label(fallback,'caption','muted',
                     f'capabilities.input_keyboard ? "Press Enter to confirm, then apply." : "{fallback}"')
    for output,title in [('hotend','Hotend °C'),('bed','Bed °C'),('fan','Fan %'),('spindle','Spindle RPM'),('spindle-normalized','Spindle 0–1')]:
        key='setpoint-'+output
        intro,observed,requested,editor,steps,apply,off,bounds=pages[key]
        draft='session.operator_'+output.replace('-','_')+'_value'
        apply['enabled_when']+=(
            f' && ({draft} == 0 ? (screen.output_zero_delivery ?? "") != "pending" : '
            '(screen.output_setpoint_delivery ?? "") != "pending")'
        )
        off['enabled_when']+=' && (screen.output_zero_delivery ?? "") != "pending"'
        editor['layout'].update(grow=1,basis=0,min_width=0)
        editor.setdefault('style',{}).update(background='raised',border_color='border',border_width=1)
        draft_label=label({'hotend':'Edit °C','bed':'Edit °C','fan':'Edit %'}.get(output,'Edit'),'body','foreground')
        draft_label['layout']['shrink']=0
        draft_row=node('container',children=[draft_label,editor],
                       layout={'direction':'row','align':'center','gap':6,'shrink':0})
        controls=panel([draft_row,steps,numeric_apply_hint(),grid([short_action(apply,'Apply'),short_action(off,'Off')])])
        requested['visible_when']=draft+' != null'
        requested['children'][0]['text']='Saved draft'
        # The heading already supplies the unit. Keep the output identifier
        # only when it distinguishes several devices of the same kind.
        collection={'bed':'heater','spindle-normalized':'spindle'}.get(output,output)
        stem='spindle' if output=='spindle-normalized' else output
        identity=label('Output','caption','foreground',f'concat("Output · ", machine.interface_profile.{stem}_output ?? "unmapped")')
        identity['visible_when']=f'(len(machine.devices.{collection}) ?? 0) > 1'
        if output=='fan':
            requested['children'][1]['bindings']['text']=f'concat(text({draft}), "% · ", text(round({draft} * 255 / 100)), " / 255")'
            apply['bindings']={'text':f'{draft} == null ? "Apply" : concat("Apply ", text({draft}), "%")'}
        elif output in ('hotend','bed'):
            apply['bindings']={'text':f'{draft} == null ? "Apply" : concat("Apply ", text({draft}), " °C")'}
        pages[key]=[observed,controls,requested,description(intro),identity,bounds]
        titles[key]=title
    for target,title in [('feed','Feed %'),('flow','Flow %'),('speed','Laser %')]:
        key='adjust-'+target
        intro,readings,editor,steps,apply,explanation,*routes=pages[key]
        # One stepper line (minus, value, plus), then the reported value beside Apply, then the presets.
        minus,plus=steps['children']
        for step in (minus,plus):
            step['layout'].pop('basis',None)
            step['layout'].update(grow=1,basis=0,min_width=0)
        editor['layout'].update(grow=2,basis=0,min_width=0)
        stepper=h['node']('container',children=[minus,editor,plus],
                          layout={'direction':'row','align':'stretch','gap':8,'shrink':0},
                          style={'background':'transparent'})
        apply=short_action(apply,'Apply')
        apply['layout'].update(grow=2,basis=0,min_width=0)
        readings.update(max_lines=1,overflow='ellipsis')
        readings['text_align']='center'
        now=label('Now','caption','muted');now['text_align']='center'
        reported_cell=h['node']('container',children=[now,readings],
                                layout={'direction':'column','justify':'center','align':'stretch','gap':2,'grow':1,'basis':0,'min_width':0},
                                style={'background':'transparent'})
        presets_link=routes[-1];presets_link['text']='Presets'
        presets_link['layout'].update(grow=2,basis=0,min_width=0)
        presets_link.update(text_align='center')
        editor.setdefault('style',{})['text_role']='title'
        confirm=h['node']('container',children=[reported_cell,presets_link,apply],
                          layout={'direction':'row','align':'stretch','gap':8,'shrink':0},
                          style={'background':'transparent'})
        pages[key]=[stepper,confirm]
        titles[key]=title
        key='presets-'+target
        titles[key]=title+' presets'
    for axis in ['x','y','z','a','b','c']:
        for mode in ['fine','coarse']:
            key='move-'+axis+'-'+mode
            titles[key]=axis.upper()+' '+mode
    for code in ['54','55','56','57','58','59','59.1','59.2','59.3']:
        suffix=code.replace('.','-');name='G'+code;key='coordinate-g'+suffix
        _,active,positions,select,caution,review=pages[key]
        active_system=active['children'][1]['bindings']['text']
        reported=label('Active system: Unavailable','caption','foreground',
                       f'concat("Active system: ", ({active_system}) ?? "Unavailable")')
        explanation=positions['children'].pop(0)
        explanation['style'].update(text_role='body',foreground='foreground')
        pages[key]=[reported,explanation,select,caution,review,positions]
        titles[key]=name
        key='zero-g'+suffix
        intro,active,xy,z,xz,review=pages[key]
        pages[key]=[description(intro),active,xy,z,xz,review]
        titles[key]='Zero '+name
    for number in range(4):
        key='tool-'+str(number)
        intro,reported,request,coordinates,consequence=pages[key]
        pages[key]=[reported,description(intro),request,coordinates,consequence]
    for process,title in [('printer','Print'),('cnc','Machining'),('laser','Laser'),('plotter','Drawing'),('lathe','Turning')]:
        key='run-'+process
        body=pages[key][-1]
        intro,path,state,readings,controls,adjust,cancel,recovery=body['children']
        details=[readings,adjust,cancel] if process=='printer' else [adjust,cancel,readings]
        body['children']=[caption(path),controls,state,*details,description(intro),recovery]
        titles[key]=title+' monitor'
    # Keep lifecycle wrappers and all their conditional visibility intact.
    body=pages['job'][-1]
    items=body['children']
    running=next(item for item in items if item.get('kind')=='container' and item.get('children') and item['children'][0].get('text')=='Running controls')
    context=next(item for item in items if item.get('kind')=='container' and item.get('children') and item['children'][0].get('text')=='Current job')
    context['children']=context['children'][1:]
    caption(context['children'][0])
    running_description=running['children'][1]
    playback=running['children'][2:4]
    for control in playback:
        control['layout'].update(grow=1,basis=0)
    playback_row=node('container',children=playback,layout={'direction':'row','gap':6,'shrink':0})
    running['children']=[playback_row,*running['children'][4:],running_description]
    body['children']=[context,running]+[item for item in items if item is not context and item is not running]
    titles['job']='Job'
    # Keep the selected file and reported state in the first review row.
    review=pages['job-review']
    selected=review[1]
    path,reported=selected['children'][2:]
    caption(path)
    reported['layout'].update(direction='row',gap=6,padding=0)
    for item in reported['children']:item['style']['text_role']='caption'
    selected['children']=[path,reported]
    for block in review[1:]:
        if block.get('kind')=='container' and block.get('children') and block['children'][0].get('text','').endswith('readiness'):
            block['children'][0]['style']['text_role']='caption'
    titles['job-review']='Review job'
