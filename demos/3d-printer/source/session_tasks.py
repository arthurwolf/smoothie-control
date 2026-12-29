# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Keep simulated print and bed checks independent of transient status messages."""
import re
from copy import deepcopy

CORNERS = ('Rear left', 'Rear right', 'Front left', 'Front right')
# Source state(s), destination and feedback for authoring-only transitions.
TRANSITIONS = {
    'start': (('idle',), 'running', 'running'),
    'pause': (('running',), 'paused', 'paused'),
    'resume': (('paused',), 'running', 'running'),
    'finish': (('running',), 'idle', 'complete'),
    'stop': (('running', 'paused'), 'idle', 'cancelled'),
}
PRINT_STATE = '(session.demo_print ?? "idle")'
CHOSEN_FILE = '(session.chosen_filename ?? "Calibration cube")'
CHOSEN_DURATION = '(session.chosen_duration ?? "20 min")'
IDLE_STATUS = 'session.status ?? "No job"'


def corner_key(label):
    return 'checked_' + label.lower().replace(' ', '_')


def print_destinations(control):
    for state, target, label, icon in [('paused','paused','Paused','player-pause'),
                                       ('running','printing','Printing','printer')]:
        link = deepcopy(control)
        link.update(id=control['id']+'_'+state, text=label, visible_when=f'{PRINT_STATE} == "{state}"')
        if 'enabled_when' in link:
            link['enabled_when'] = link['visible_when']
        link['events']['activate'] = [{'kind':'navigate','target':target+'.yaml','mode':'replace'}]
        if 'a11y' in link:
            link['a11y']['label'] = 'Return to '+state+' print'
        for prop in ('asset','icon'):
            if prop in link:
                link[prop] = 'icons/'+icon+'.png'
        yield link
    control['visible_when'] = f'{PRINT_STATE} == "idle"'
    yield control


def session_tasks(name, parent):
    children = parent.get('children', [])
    if not children:
        return
    by_label = {item.get('text'):item for item in children}
    if name == 'leveling' and all(label in by_label for label in CORNERS):
        ordered = iter(by_label[label] for label in CORNERS)
        children = [next(ordered) if item.get('text') in CORNERS else item for item in children]
    result = []
    for item in children:
        session_tasks(name, item)
        label = item.get('text')
        start = None
        actions = item.get('events', {}).get('activate', [])
        if name == 'complete' and label in ('Back','Return to status') and 'Home' in by_label:
            continue
        if name == 'complete' and label == 'Return to status':
            continue
        if actions and actions[-1].get('target') == 'files.yaml' and label == 'Print':
            result.extend(print_destinations(item))
            continue
        for index, event in enumerate(actions):
            if event.get('kind') == 'print_transition':
                transition = event['event']
                allowed, destination, feedback = TRANSITIONS[transition]
                condition = ' || '.join(f'{PRINT_STATE} == "{state}"' for state in allowed)
                if 'enabled_when' in item:
                    condition = f'({item["enabled_when"]}) && ({condition})'
                item['enabled_when'] = condition
                actions[index:index+1] = [
                    dict(kind='set_state', scope='session', key='demo_print', value=destination),
                    dict(kind='set_state', scope='session', key='status', value='Simulated print '+feedback),
                ]
                if transition == 'start':
                    # The chosen file becomes the current print only here, so browsing never renames a paused one.
                    actions[index:index] = [dict(kind='set_state',scope='session',key=key,value={'expr':source})
                                            for key, source in (('filename',CHOSEN_FILE),('duration',CHOSEN_DURATION))]
                    start = item
                break
            if event.get('key') == 'progress' and event.get('value') == 50:
                item['enabled_when'] = f'{PRINT_STATE} == "running" && (session.progress ?? 0) < 50'
        if item.get('bindings', {}).get('text') == IDLE_STATUS:
            item['bindings']['text'] = (f'{PRINT_STATE} == "paused" ? concat(text(session.filename ?? "Print"), " paused · ", '
                                        f'text(session.progress ?? 0), " %") : '
                                        f'{PRINT_STATE} == "running" ? concat(text(session.filename ?? "Print"), " · ", '
                                        f'text(session.progress ?? 0), " %") : {IDLE_STATUS}')
        if name == 'leveling' and label in CORNERS:
            item['bindings'] = {'text':f'(session.{corner_key(label)} ?? false) ? "{label} ✓" : "{label}"'}
            item.pop('a11y',None)
        if name == 'level-point' and item.get('id') == 'leveling_confirmation':
            checked = []
            for corner in CORNERS:
                key = corner_key(corner)
                selected = f'(session.corner ?? "Front left") == "{corner}"'
                checked.append(f'({selected} && (session.{key} ?? false))')
                actions.append(dict(kind='set_state',scope='session',key=key,
                                    value={'expr':f'{selected} || (session.{key} ?? false)'}))
            item['bindings']['text'] = '('+' || '.join(checked)+') ? "Corner checked" : "Check corner"'
        if name == 'mesh' and item.get('id') == 'leveling_confirmation':
            complete = ' && '.join(f'(session.{corner_key(corner)} ?? false)' for corner in CORNERS)
            count = ' + '.join(f'((session.{corner_key(corner)} ?? false) ? 1 : 0)' for corner in CORNERS)
            item['enabled_when'] = f'({complete}) && !(screen.confirmed ?? false)'
            item['a11y']['disabled_reason'] = 'Check all four bed corners before accepting the practice mesh.'
            item['bindings']['text'] = (f'({complete}) ? (screen.confirmed ? "Mesh accepted" : "Accept demo mesh")'
                                        f' : concat(text({count}), " of 4 corners checked")')
        if name == 'files':
            for event in actions:
                if event.get('key') in ('filename','duration'):
                    event['key'] = 'chosen_'+event['key']
        if name in ('file-details','print-confirm') and 'text' in item.get('bindings',{}):
            chosen = item['bindings']['text']
            for source, target in ((r'session\.filename \?\? "[^"]*"',CHOSEN_FILE),(r'session\.duration \?\? "[^"]*"',CHOSEN_DURATION)):
                chosen = re.sub(source,target,chosen)
            if name == 'print-confirm' and chosen != item['bindings']['text']:
                chosen = f'{PRINT_STATE} == "idle" ? {chosen} : concat(text(session.filename ?? "Print"), " is ", {PRINT_STATE})'
            item['bindings']['text'] = chosen
        if name == 'mesh' and label and label.strip().startswith(('+0.02','−0.02')):
            item['text'] = ('Rear ' if label.startswith('+') else 'Front ')+label
        if label == 'View mesh':
            item['text'] = 'Example mesh'
        if start is not None:
            result.extend(print_destinations(start))
            continue
        result.append(item)
    parent['children'] = result
