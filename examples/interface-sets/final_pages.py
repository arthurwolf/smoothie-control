# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Repairs that belong to one page or one kind of reading, applied to the finished screen.

Like final_structure, this runs after refinements and button sizing, so it may rename, move or add nodes.
Every reading names what is missing instead of failing to "Unknown", and a page that cannot act says why.
"""
from copy import deepcopy
import re

from controller_files import bind_file_rows
from final_text import ACTIVE_JOB, JOB_STATE, reported_filename

_OBSERVED = '(machine.timestamp ?? 0) > 0'
_NO_STATUS = ('((machine.machine_state ?? "") == "" || machine.machine_state == "unknown" || '
              'machine.machine_state == "Unknown")')
_JOB_UNKNOWN = '((machine.job.state ?? "unknown") == "unknown")'
# The controller answers "not playing" without naming a state; an Idle machine then has no job to show.
_NO_JOB = (f'({_OBSERVED} && ((machine.job.state ?? "") == "idle" || '
           f'({_JOB_UNKNOWN} && (machine.machine_state ?? "") == "Idle")))')
_HAS_FILE = '(machine.job.path ?? "") != ""'
_JOB_PAGES = frozenset(('job', 'run-printer', 'run-cnc', 'run-laser', 'run-plotter', 'run-lathe'))


def _walk(node):
    yield node
    for child in node.get('children', []):
        yield from _walk(child)


def _bound(node):
    return (node.get('bindings') or {}).get('text') or ''


def _both(first, second):
    return f'({first}) && ({second})' if first else second


def _find(root, text, kind=None):
    for node in _walk(root):
        if node.get('text') == text and (kind is None or node['kind'] == kind):
            return node
    return None


def _parent(root, child):
    return next((node for node in _walk(root) if any(item is child for item in node.get('children', []))), None)


def _drop(root, child):
    parent = _parent(root, child)
    if parent:
        parent['children'] = [item for item in parent['children'] if item is not child]


def _body(root):
    """The growing or scrolling part between the header and the Back row."""
    holders = [item for item in root.get('children', []) if item.get('children')]
    for item in holders:
        layout = item.get('layout') or {}
        if layout.get('overflow') == 'scroll' or (layout.get('grow') == 1 and layout.get('direction') != 'row'):
            return item
    return max(holders, key=lambda item: len(item['children'])) if holders else None


def _text(node_id, text, binding=None, shown=None, role='body', foreground='foreground'):
    node = {'kind': 'text', 'id': node_id, 'text': text, 'wrap': 'word', 'layout': {'height': 'auto', 'shrink': 0},
            'style': {'text_role': role, 'foreground': foreground, 'background': 'transparent'}}
    if binding:
        node['bindings'] = {'text': binding}
    if shown:
        node['visible_when'] = shown
    return node


_GUARDED = re.compile(r'(?<![\w.])((?:machine|session|live)(?:\.\w+)+\.(?:validity|unit|value)|machine\.network\.connected|machine\.probe|'
                      r'machine\.capabilities\.\w+|at\(machine\.capabilities, "[^"]+"\)|'
                      r'at\(machine\.job_listing\.selectable, screen\.inspected_path\))'
                      r' (==|!=) (null|true|false|"|[0-9])')


def _guard_absent_readings(node):
    """Comparing an absent field has no result at all, which paints "Unknown": give it a value first."""
    text = _bound(node)
    if text:
        guarded = _GUARDED.sub(lambda m: f'({m[1]} ?? {chr(34) * 2 if m[3] == chr(34) else "null"}) {m[2]} {m[3]}', text)
        if guarded != text:
            node['bindings']['text'] = guarded


def _name_missing(root):
    for node in _walk(root):
        text = _bound(node)
        if text:
            node['bindings']['text'] = re.sub(r'(\?\?|:) "(?:—|\\u2014)"', r'\1 "No reading"', text)


def _round_titles(root):
    """A round header holds about eighteen letters on one line."""
    header = root['children'][0]
    short = (('Manual movement', 'Movement'), ('Temperature controls', 'Temperature'), (' % presets', ' presets'),
             ('Status stale', 'Stale'), ('Jog not permitted', 'Locked'), ('Motion and coordinates', 'Motion'),
             ('Network observations', 'Network'), ('Power observations', 'Power'), ('Machine diagnostics', 'Diagnostics'),
             ('Tools and coordinates', 'Tools'), ('Probe and reference', 'Probe'), ('Connection overview', 'Overview'))
    for node in header.get('children', []):
        for long, brief in short:
            if node.get('text') and long in node['text']:
                node['text'] = node['text'].replace(long, brief)
            if long in _bound(node):
                node['bindings']['text'] = node['bindings']['text'].replace(long, brief)


_ZERO_REVIEW = re.compile(r'^Review (G5\d(?:\.\d)?) zero request$')
_ZERO_PAIR = re.compile(r'^Zero (G5\d(?:\.\d)?) X / ([YZ])$')


def _work_origin_words(root, no_y):
    """Every route to a work origin uses one title, one sentence and one pair of axis names."""
    for node in _walk(root):
        text = node.get('text') or ''
        review, pair = _ZERO_REVIEW.match(text), _ZERO_PAIR.match(text)
        if node['kind'] == 'button' and review:
            node['text'] = f'Set {review[1]} origin…'
        if node['kind'] == 'button' and pair:
            node['text'] = f'Zero {pair[1]} X and {pair[2]}'
        if node['kind'] == 'button' and no_y != 'true' and re.match(r'^Zero G5\S+ X and Z$', node.get('text') or ''):
            node['visible_when'] = _both(node.get('visible_when'), f'({no_y}) ?? false')
        if text == 'Reported active system':
            node['text'] = 'Active system'
        for word in ('X', 'Y', 'Z'):
            if text == word + ' work':
                node['text'] = word + ' position'
        for holder in (node, node.get('bindings') or {}):
            if isinstance(holder.get('text'), str) and node['kind'] in ('text', 'icon'):
                value = re.sub(r'Changes these (G5\d(?:\.\d)?) axes here\.', r'Sets the chosen \1 axes to zero here.', holder['text'])
                holder['text'] = re.sub(r'(^|")Zero (G5\d(?:\.\d)?)("|$)', r'\1Set \2 origin\3', value)


_ACTIVE_SYSTEM = ('((machine.work_offset.validity ?? "") == "known" ? (machine.work_offset.value ?? 0) : 0)')


def _mark_active_system(root):
    for node in _walk(root):
        match = re.fullmatch(r'G5(\d)(?:\.(\d))?', node.get('text') or '')
        if node['kind'] == 'button' and match and not _bound(node):
            index = int(match[1]) - 3 + int(match[2] or 0)
            node['bindings'] = {**(node.get('bindings') or {}),
                                'text': f'{_ACTIVE_SYSTEM} == {index} ? "{node["text"]} · active" : "{node["text"]}"'}


def _playback_slot(root):
    """Keep the request in its slot until playback, independently of feed hold, changes."""
    for node in _walk(root):
        actions = node.get('events', {}).get('activate', [])
        for action in actions:
            kind = action.get('intent', {}).get('kind')
            if kind not in ('job_pause', 'job_resume'):
                continue
            states = ('running', 'pause_requested') if kind == 'job_pause' else ('paused', 'resume_requested')
            visible = ' || '.join(f'machine.job.state == "{state}"' for state in states)
            previous = node.get('visible_when')
            node['visible_when'] = f'({previous}) && ({visible})' if previous else visible
            # A transition can change the label but must not move nearby controls.
            node['style']['text_role'] = 'button'
            node['layout'].update(grow=1, basis=0, min_width=0)
        children = node.get('children', [])
        cancel = next((child for child in children if child.get('text') == 'Cancel job…'), None)
        if cancel and any(child.get('text') == 'Tune' for child in children):
            children.remove(cancel)
            children.append(cancel)


def _job_page(root):
    """One panel for a job in progress, with or without a reported file; an idle machine says so."""
    for node in _walk(root):
        children = node.get('children', [])
        words = [child.get('text') for child in children]
        if words[:2] == ['No selected job', 'Choose file']:
            node['visible_when'] = f'!({_HAS_FILE}) && {_NO_JOB}'
            children[0]['text'] = 'No job running'
    unknown = _find(root, 'Job state unknown')
    if unknown:
        unknown['bindings']['text'] = (
            f'!({_OBSERVED}) ? "Waiting for job status" : {_JOB_UNKNOWN} && (machine.machine_state ?? "") == "Run" ? '
            f'"Machine running · file not confirmed" : {_JOB_UNKNOWN} ? "Job status unavailable" : concat("Job · ", {JOB_STATE})')
        column = _parent(root, unknown)
        panel = _parent(root, _parent(root, column))
        # A reconnect may retain the previous job state before its first observation.
        panel['visible_when'] = f'({panel["visible_when"]}) && !{_NO_JOB} && !(({_OBSERVED}) && {ACTIVE_JOB})'
        # The line below only adds the outcome of a refresh; the title has already named the state.
        guidance = column['children'][1]
        guidance['visible_when'] = '(screen.status_refresh_delivery ?? "") != ""'
    heading = _find(root, 'Job running', 'text')
    observed = _parent(root, heading) if heading else None
    controls = _find(root, 'Tune running job', 'button')
    if observed and controls and observed is not root:
        panel = _parent(root, controls)
        body = _parent(root, panel)
        _drop(root, observed)
        body['visible_when'] = f'({_OBSERVED}) && {ACTIVE_JOB} || ({body["visible_when"]})'
        readings = next((item for item in body['children']
                         if [(child.get('children') or [{}])[0].get('text') for child in item.get('children', [])][:2] == ['Complete', 'Elapsed']), None)
        if readings:
            # Three times compare best side by side, right under the file they belong to.
            body['children'].remove(readings)
            body['children'].insert(1, readings)
            readings['layout'].update(wrap=False, grow=1)
            for card in readings['children']:
                card['layout'].update(basis=0, grow=1, justify='center')
        for item in body['children']:
            if _bound(item['children'][0] if item.get('children') else {}) == 'text(machine.job.path ?? "No selected job")':
                item['children'][0]['bindings']['text'] = reported_filename(
                    '(machine.job.state ?? "") == "paused" ? "File name not reported · resume unavailable" : "File name not reported"')
        controls['text'] = 'Tune'


_SHORT_TITLES = {
    'Settings and information': 'Settings', 'Installed peripherals': 'Peripherals', 'Motion and coordinates': 'Motion',
    'Override adjustment': 'Override', 'Stock and workholding': 'Stock', 'Milling preparation': 'Milling prep',
    'Turning preparation': 'Turning prep', 'Drawing preparation': 'Drawing prep', 'Bed and calibration': 'Bed',
    'Temperature controls': 'Temperature', 'Connection overview': 'Overview', 'Readings and controls': 'Readings',
    'Machine diagnostics': 'Diagnostics', 'Inspect work systems': 'Work systems', 'Network observations': 'Network',
    'Preparation library': 'Preparation', 'Tools and coordinates': 'Tools', 'Probe and reference': 'Probe',
    'Power observations': 'Power', 'Interface preferences': 'Preferences', 'Select work system': 'Work system',
    'Mapped output controls': 'Outputs'}


def _rail_titles(root):
    """The side rail of a wide strip shows the short name instead of cutting the title."""
    for node in _walk((root.get('children') or [root])[0]):
        if node.get('kind') == 'text' and node.get('text') in _SHORT_TITLES:
            if node.get('text_rotation'):
                node['text'] = _SHORT_TITLES[node['text']]
            else:
                node['short_text'] = _SHORT_TITLES[node['text']]


def _groups_hold_their_rows(root):
    """A group of card rows is never shorter than its rows, otherwise the last card is cut."""
    for node in _walk(root):
        layout, rows = node.get('layout') or {}, node.get('children', [])
        if len(rows) < 2 or layout.get('direction') == 'row' or layout.get('overflow') == 'scroll' or not isinstance(layout.get('min_height'), (int, float)):
            continue
        heights = [(row.get('layout') or {}).get('min_height') for row in rows]
        # Rows that stand in for each other are never all present.
        if not all(isinstance(height, (int, float)) and row['layout'].get('direction') == 'row' and 'visible_when' not in row for height, row in zip(heights, rows)):
            continue
        padding = layout.get('padding', 0)
        padding = padding.get('top', 0) + padding.get('bottom', 0) if isinstance(padding, dict) else 2 * padding
        needed = sum(heights) + (len(rows) - 1) * layout.get('gap', 0) + padding
        for field in ('min_height', 'max_height', 'basis'):
            if isinstance(layout.get(field), (int, float)) and layout[field] < needed:
                layout[field] = needed


def _short_button_names(root):
    """Two buttons share a row of a 256 pixel display, which holds about fourteen letters in each."""
    for row in _walk(root):
        buttons = [child for child in row.get('children', []) if child['kind'] == 'button']
        if (row.get('layout') or {}).get('direction') != 'row' or len(buttons) < 2:
            continue
        for button in buttons:
            name = button.get('text')
            if name in _SHORT_TITLES and len(name) > 14 and not _bound(button):
                button['text'] = _SHORT_TITLES[name]
                button.setdefault('a11y', {}).setdefault('label', name)


_CARD_CAPTIONS = {
    'Reported target': 'Target', 'Machine position': 'Machine', 'Work position': 'Work', 'Displayed position': 'Shown',
    'Reference': 'Ref.', 'Power state': 'Power', 'Voltage (V)': 'Volts', 'Door observation': 'Door',
    'Laser observation': 'Laser', 'Host signal (dBm)': 'dBm', 'Reported cooling': 'Cooling', 'Reported tool': 'Tool',
    'Draft percentage': 'Draft', 'Reported job state': 'Job', 'Job state': 'Job', 'Machine status': 'Machine',
    'Configuration source': 'Config', 'Network address': 'Network', 'Host IP': 'IP', 'Host Wi-Fi': 'Wi-Fi',
}


def _one_line_cards(root):
    """A caption above its value does not fit the 26 pixel cards of a short display: both share one line."""
    for row in _walk(root):
        layout, cards = row.get('layout') or {}, row.get('children', [])
        height = layout.get('min_height')
        if layout.get('direction') != 'row' or not cards or not isinstance(height, (int, float)) or height > 28:
            continue
        if not all(card['kind'] == 'container' and (card.get('layout') or {}).get('direction') != 'row'
                   and [child['kind'] for child in card.get('children', [])] == ['text', 'text'] for card in cards):
            continue
        for card in cards:
            card['layout'].update(direction='row', align='center', justify='center', gap=4)
            caption, value = card['children']
            if caption.get('text') in _CARD_CAPTIONS:
                caption.update(text=_CARD_CAPTIONS[caption['text']], a11y={'label': caption['text']})
            # "No reading" is cut beside a caption; Home already marks a missing reading with a dash.
            if _bound(value):
                value['bindings']['text'] = _bound(value).replace('"No reading"', '"—"')


def _file_in_title(root):
    """Where the review scrolls, its fixed title keeps the chosen file in view beside Start."""
    for node in _walk(root):
        if node['kind'] == 'text' and node.get('text') == 'Review job' and 'text_rotation' not in str(node):
            node['bindings'] = {**node.get('bindings', {}), 'text': (
                '(screen.start_path ?? "") != "" ? text(screen.start_path) : "Review job"')}
            node.update(wrap='none', max_lines=1)
            return


def _reported_times(root):
    """Three cards on a narrow display have no room for "No reading": a time that is missing leaves its place."""
    for node in _walk(root):
        children = node.get('children', [])
        label = children[0].get('text') if children else None
        field = {'Complete': 'percent', 'Elapsed': 'elapsed_s', 'Est. left': 'remaining_s', 'Estimated left': 'remaining_s'}.get(label)
        if field and len(children) == 2:
            # "12:34" fits a card that cuts "12m 34s".
            value = children[1]
            if _bound(value):
                value['bindings']['text'] = _bound(value).replace(', "m ", ', ', ":", ').replace(', "s")', ')')
            node['visible_when'] = _both(node.get('visible_when'), f'(machine.job.{field}.validity ?? "unknown") == "known" && machine.job.{field}.value != null')


def _connection_rows(root):
    """Two rows of two: check and detect, then the two places that explain a problem."""
    overview, alarms = _find(root, 'Link review', 'button'), _find(root, 'Alarms', 'button')
    if not overview or not alarms:
        return
    overview['text'] = 'Overview'
    overview['a11y'] = {**(overview.get('a11y') or {}), 'label': 'Connection overview'}
    row = _parent(root, overview)
    body = _parent(root, row)
    _drop(root, alarms)
    alarms['layout'] = deepcopy(overview['layout'])
    alarms['style'] = deepcopy(overview['style'])
    if len(row['children']) == 2:
        first = next(item for item in body['children'] if item.get('children') and len(item['children']) == 1
                     and item['children'][0]['kind'] == 'button')
        first['children'].append(alarms)
        alarms['layout'].update(grow=1, basis=0)
        return
    second = deepcopy({key: value for key, value in row.items() if key != 'children'})
    second.update(id=row['id'] + '-details', children=[overview, alarms])
    row['children'] = [item for item in row['children'] if item is not overview]
    body['children'].insert(body['children'].index(row) + 1, second)


_AGE = ('!((machine.timestamp ?? 0) > 0) ? "No response yet" : time.ms - machine.timestamp < 1500 ? "Last response · now" : '
        'concat("Last response · ", text(floor((time.ms - machine.timestamp) / 1000)), " s ago")')


def _connection_overview(root):
    title = _find(root, 'Connection review') or _find(root, 'Link review')
    if title:
        title['text'] = 'Connection overview'
    back = _find(root, 'Connection', 'button')
    if back:
        _drop(root, back)
    body = _body(root)
    if body is None:
        return
    body['children'].insert(1, _text('connection-last-response', 'No response yet', _AGE, role='caption'))


def _cancel_reason(root):
    """Without a job there is nothing to keep or cancel."""
    idle = f'!{ACTIVE_JOB} && (screen.job_cancel_delivery ?? "") == ""'
    unnamed = f'{ACTIVE_JOB} && !({_HAS_FILE}) && (screen.cancel_path ?? "") == "" && (screen.job_cancel_delivery ?? "") == ""'
    for node in _walk(root):
        text = _bound(node)
        if 'screen.cancel_changed' in text and 'concat("Reported job: "' in text:
            node['bindings']['text'] = (f'{idle} ? "No active job to cancel" : {unnamed} && (machine.job.reported_name ?? "") != "" ? "Cancel unavailable · file identity unverified" : {unnamed} ? "Cancel needs the job file name · not reported" : {text}')
        elif node.get('text') == 'Job path unavailable':
            node['visible_when'] = _both(node.get('visible_when'), f'{_HAS_FILE} || (screen.cancel_path ?? "") != "" || (machine.job.reported_name ?? "") != "" || (session.job_path ?? "") != ""')
        elif node.get('text') == 'Ends the job.':
            node['visible_when'] = _both(node.get('visible_when'), f'{ACTIVE_JOB} && {_HAS_FILE}')


def _detect_first(root, compact):
    """Until the machine is identified this page can offer only part of the setup: name that and lead to detection."""
    waiting = '(machine.interface_profile.status ?? "unknown") != "ready"'
    body = _body(root)
    if body is None:
        return
    height = 28 if compact else 46
    body['children'][:0] = [
        _text('prepare-machine-unknown', 'Machine type not detected', shown=waiting, role='caption' if compact else 'body'),
        {'kind': 'button', 'id': 'prepare-detect', 'text': 'Detect machine', 'asset': 'shared/icons/search.png',
         'text_align': 'center', 'visible_when': waiting,
         'layout': {'basis': height, 'min_height': height, 'max_height': height * 2, 'grow': 1, 'shrink': 0},
         'style': {'text_role': 'caption' if compact else 'section', 'background': 'raised', 'foreground': 'foreground', 'radius': 8},
         'events': {'activate': [{'kind': 'navigate', 'target': 'discovery.yaml', 'mode': 'push'}]}}]


def _babystep_lines(root):
    """The reading and the reason appear once each."""
    for node in _walk(root):
        text = _bound(node)
        if 'concat("Reported Z: "' in text:
            node['visible_when'] = _both(node.get('visible_when'), '(machine.axis_slots.Z.axis.validity ?? "") == "known"')
        if '"Live Z unsupported"' in text:
            node['bindings']['text'] = text.replace('"Live Z unsupported" :', f'"Live Z unsupported" : {_NO_STATUS} ? "Waiting for status" :').replace(
                '"Live Z unavailable in this state"',
                '((at(machine.capabilities, "babystep.during_job") ?? false) ? "Not available in this state" : "Available only when Idle")')
        if node.get('text') == 'Live Z scope':
            node['visible_when'] = _both(node.get('visible_when'), '(at(machine.capabilities, "babystep.during_job") ?? false)')
    _babystep_space(root)


_STEP_IN_READING = 'Steps may not show here'


def _babystep_space(root):
    """Both readings a step could move stand above the controls, and the controls take the remaining height."""
    reading = next((node for node in _walk(root) if 'concat("Reported Z: "' in _bound(node)), None)
    if reading is None:
        return
    total = _find(root, 'Total adjustment · not reported', 'text')
    minus = next(node for node in _walk(root) if node['kind'] == 'button' and '−0.01' in (node.get('text') or ''))
    controls, body = _parent(root, minus), _parent(root, reading)
    for node in body['children']:
        if node['kind'] == 'text':
            node['text_align'] = 'center'
    if reading['style'].get('text_role') not in ('section', 'medium_section'):
        # Small displays keep one line per fact; tall ones give the spare height to the two steps.
        if controls['layout'].get('direction') == 'column':
            controls['layout']['max_height'] = 420
        elif (controls['layout'].get('max_height') or 0) == 92:
            controls['layout']['max_height'] = 150
        body['children'].insert(body['children'].index(controls) + 1,
                                {**_text('reported-z-step', _STEP_IN_READING, None, reading['visible_when'], 'caption'), 'text_align': 'center'})
        return
    large = reading['style']['text_role'] == 'medium_section'
    value, label = ('metric', 'medium_caption') if large else ('compact_title', 'caption')

    def tile(identifier, name, shown, note=None):
        children = [_text(identifier + '-name', name, None, None, label), shown] + ([note] if note else [])
        for child in children:
            child['text_align'] = 'center'
        return {'kind': 'container', 'id': identifier, 'children': children,
                'layout': {'grow': 1, 'basis': 0, 'min_width': 0, 'gap': 4, 'padding': 8, 'justify': 'center'},
                'style': {'background': 'surface', 'radius': 8}}

    known = reading.pop('visible_when')
    reading['bindings']['text'] = reading['bindings']['text'].replace('"Reported Z: ", ', '').replace('"Reported Z unavailable"', '"Unavailable"')
    reading['text'] = 'Unavailable'
    reading['style']['text_role'] = total['style']['text_role'] = value
    total['text'] = 'Not reported'
    body['children'].remove(total)
    place = body['children'].index(reading)
    body['children'][place] = {
        'kind': 'container', 'id': 'live-z-readings',
        'children': [tile('reported-z', 'Reported Z', reading, _text('reported-z-step', _STEP_IN_READING, None, known, label)),
                     tile('total-adjustment', 'Total adjustment', total)],
        'layout': {'direction': 'row', 'gap': 8, 'grow': 1, 'basis': 110 if large else 92, 'min_height': 110 if large else 92,
                   'max_height': 220, 'shrink': 0},
        'style': {'background': 'transparent'}}
    controls['layout'].update(grow=2, max_height=360)


_OVERRIDE_BLOCKED = ('!((machine.capabilities.override ?? false) && (at(machine.capabilities, parameters.override == "feed" ? "override.feed" : '
                     'parameters.override == "flow" ? "override.flow" : "override.speed") ?? false))')


def _override_reason(root):
    body = _body(root)
    if body is None or _find(root, 'Waiting for the machine profile.'):
        return
    body['children'].insert(0, _text('override-blocked', 'Not available on this controller', None,
                                     f'({_OVERRIDE_BLOCKED}) ?? true', 'caption'))


def _override_pair(root):
    """The reported and the proposed percentage stand side by side above the editor."""
    _override_reason(root)
    now = _find(root, 'Now', 'text')
    if not now:
        return
    tile = _parent(root, now)
    value = re.sub(r'\?\? "—"|: "(?:—|No reading)"', ': "no reading"', _bound(tile['children'][1]))
    row = _parent(root, tile)
    _drop(root, tile)
    # The field shows 100 before anything is chosen; Apply waits for a choice, so the line says so.
    proposed = ('parameters.override == "feed" ? (session.operator_feed_percent ?? -1) : parameters.override == "flow" ? '
                '(session.operator_flow_percent ?? -1) : (session.operator_speed_percent ?? -1)')
    body = _parent(root, row)
    line = _text('override-now-next', 'Now · no reading', f'concat("Now · ", ({value}), ({proposed}) < 0 ? "    Choose a value" : concat("    Next · ", text({proposed}), " %"))',
                 role=tile['children'][1]['style'].get('text_role', 'body'))
    line.update(text_align='center', max_lines=2)
    line['style']['text_role'] = 'body' if line['style']['text_role'] == 'mono' else line['style']['text_role']
    editor = next((item for item in body['children'] if any(c['kind'] == 'number_input' for c in _walk(item))), body['children'][0])
    body['children'].insert(body['children'].index(editor), line)


def _heater_readings(root):
    """The list answers "how hot" before a heater is opened."""
    for node in _walk(root):
        if node.get('id') in ('hotend_open', 'heater_open') and _bound(node) == '$item.label':
            reading = 'at(machine.temperatures, $item.id)'
            node['bindings']['text'] = (
                f'concat($item.label, " · ", ({reading}.validity ?? "") == "stale" ? "stale" : '
                f'({reading}.validity ?? "") != "known" || ({reading}.value ?? null) == null ? "no reading" : '
                f'({reading}.unit ?? "") != "celsius" ? "wrong unit" : concat(text(round({reading}.value)), " °C"))')


def _fan_words(root):
    for node in _walk(root):
        if node.get('id') == 'unmapped_outputs':
            node['bindings']['text'] = ('machine.devices.unmapped_count == 1 ? "1 output not configured" : '
                                        'concat(text(machine.devices.unmapped_count), " outputs not configured")')


def _watch_grows(root):
    """Job state and progress take the main area of the info screen; the two shortcuts stay one row high."""
    grid = next((node for node in _walk(root) if [(tile.get('children') or [{}])[0].get('text')
                 for row in node.get('children', []) if str(row.get('id', '')).startswith('prow')
                 for tile in row.get('children', [])][:2] == ['Job state', 'Progress']), None)
    if not grid:
        return
    for item in (grid, grid['children'][0]):
        item['layout'].pop('max_height', None)
        item['layout']['grow'] = 3
    for tile in grid['children'][0]['children']:
        tile['layout']['justify'] = 'center'
        if tile['children'][1]['style'].get('text_role') in ('mono', 'body'):
            tile['children'][1]['style']['text_role'] = 'section'


def _round_heater_tiles(root):
    """Name and temperature need the whole chord."""
    for node in _walk(root):
        if node['kind'] == 'button' and ('hotend_output' in _bound(node) or 'bed_output' in _bound(node)):
            node.pop('asset', None)
            node.pop('icon_stack', None)
            node['text_align'] = 'center'


def _short_heater_names(root):
    for node in _walk(root):
        if node['kind'] == 'button' and 'bed_output' in _bound(node):
            node['bindings']['text'] = _bound(node).replace('Build plate', 'Bed').replace('Heated bed', 'Bed')


def _work_position_prefix(root):
    for node in _walk(root):
        if _bound(node).startswith('concat("Work position · "'):
            node['bindings']['text'] = _bound(node).replace('concat("Work position · "', 'concat("Work "', 1)


def _moving_positions(root):
    """During motion the unit is unconfirmed by design: show the number without one rather than nothing."""
    pattern = re.compile(r'^(at\(at\(machine\.(?:machine|work)_axes, .+?\), )"validity"\) == "known" && .* : "No reading"$', re.S)
    for node in _walk(root):
        match = pattern.match(_bound(node))
        if match:
            field = match[1]
            node['bindings']['text'] = _bound(node)[:-len('"No reading"')] + (
                f'(({field}"unit") ?? "") == "controller_length" && ({field}"value") ?? null) != null ? text({field}"value")) : "No reading")')


_REFERENCE_WORDS = {'"Homed"': '"Referenced"', '"Not homed"': '"Not referenced"'}


def _even_siblings(root):
    """Plain destinations stacked in one column share the available height, the label size and the alignment."""
    for node in _walk(root):
        if (node.get('layout') or {}).get('direction') == 'row':
            continue
        links = [child for child in node.get('children', []) if child['kind'] == 'button' and
                 any(action.get('kind') == 'navigate' for action in (child.get('events') or {}).get('activate', []))
                 and 'basis' in child.get('layout', {})]
        if len(links) < 3 or len(links) * 2 <= len(node['children']):
            continue
        tallest = max(link['layout'].get('max_height', 0) for link in links)
        for link in links:
            if tallest and all('max_height' in item['layout'] for item in links):
                link['layout']['max_height'] = tallest
            if len({item.get('text_align') for item in links}) > 1:
                link['text_align'] = 'center'


def _single_column(root):
    """Two labels do not fit side by side on a 172 pixel strip."""
    for grid in _walk(root):
        for row in grid.get('children', []):
            if str(row.get('id', '')).startswith('prow') and (row.get('layout') or {}).get('direction') == 'row' and all(
                    child['kind'] == 'button' for child in row.get('children', [])) and len(row['children']) > 1:
                row['layout']['direction'] = 'column'


def _preset_buttons(root):
    """Presets carry their unit and share one height; the title no longer needs to state it."""
    for node in _walk(root):
        presets = [child for child in node.get('children', []) if child['kind'] == 'button' and
                   re.fullmatch(r'\d+', child.get('text') or '')]
        if presets:
            heights = [child['layout'].get('height') for child in presets]
            common = max(set(heights), key=heights.count)
            for child in presets:
                child['text'] += '%'
                if common is not None:
                    child['layout']['height'] = common
    for node in _walk(root):
        if _bound(node):
            node['bindings']['text'] = _bound(node).replace(' % presets', ' presets')


_LINE = {'tiny_button': 11, 'caption': 16, 'body': 20, 'section': 24}


def _readable_cards(root):
    """A scrolling page gives a card of stacked readings the height its lines need."""
    def visit(node, scrolls):
        layout = node.get('layout') or {}
        scrolls = scrolls or layout.get('overflow') == 'scroll'
        needed = 0
        if scrolls and layout.get('direction') == 'row':
            for card in node.get('children', []):
                lines = card.get('children', [])
                if card['kind'] != 'container' or (card.get('layout') or {}).get('direction') == 'row' or len(lines) < 2 \
                        or not all(line['kind'] == 'text' for line in lines):
                    continue
                padding = card['layout'].get('padding', 0)
                edges = padding.get('top', 0) + padding.get('bottom', 0) if isinstance(padding, dict) else 2 * padding
                needed = max(needed, edges + card['layout'].get('gap', 0) * (len(lines) - 1) +
                             sum(_LINE.get((line.get('style') or {}).get('text_role'), 0) for line in lines))
        for child in node.get('children', []):
            needed_below = visit(child, scrolls)
            if needed_below and layout.get('direction') != 'row' and len(node['children']) == 1:
                needed = needed_below
        if needed and 'height' not in layout and 'min_height' in layout and layout['min_height'] < needed:
            layout['min_height'] = needed
            if isinstance(layout.get('basis'), (int, float)) and layout['basis'] < needed:
                layout['basis'] = needed
            if layout.get('max_height', needed) < needed:
                layout['max_height'] = needed
        return needed
    visit(root, False)


def _state_once(root):
    """The review line below already says that the job state is missing, and why Start waits."""
    for node in _walk(root):
        if node.get('text') == 'File selected · verify setup.' and _bound(node):
            node['bindings']['text'] = (f'(machine.job.state ?? "") == "selected" && (machine.machine_state ?? "") != "Idle" ? '
                                        f'((machine.machine_state ?? "") == "" ? "Machine state unknown · start unavailable" : "Start needs an idle machine") : {_bound(node)}')
        children = node.get('children', [])
        if children and children[0].get('text') == 'Reported job state':
            node['visible_when'] = _both(node.get('visible_when'), f'!{_JOB_UNKNOWN}')


_CAPABILITY = re.compile(r'machine\.capabilities(?:\.|, ")([\w.]+)')
_LOCKABLE = {'job.pause': 'Job control', 'job.resume': 'Job control', 'job.cancel': 'Job control', 'set_output': 'Output control',
             'tool': 'Tool change', 'work_offset': 'Work system change'}


def _locked_reason(root):
    """A page that disables its controls for lack of permission says so once, beside the first of them."""
    nodes = list(_walk(root))
    explained = {name for node in nodes if node['kind'] in ('text', 'icon')
                 for name in _CAPABILITY.findall(_bound(node) + ' ' + str(node.get('visible_when') or ''))}
    parents = {id(child): node for node in nodes for child in node.get('children', [])}
    said = set()
    for node in nodes:
        if node['kind'] != 'button':
            continue
        for name in _CAPABILITY.findall(str(node.get('enabled_when') or '') + str((node.get('bindings') or {}).get('enabled') or '')):
            words = _LOCKABLE.get(name)
            if not words or name in explained or words in said:
                continue
            said.add(words)
            child, parent = node, parents[id(node)]
            while (parent.get('layout') or {}).get('direction') == 'row' and id(parent) in parents:
                child, parent = parent, parents[id(parent)]
            field = f'machine.capabilities.{name}' if '.' not in name else f'at(machine.capabilities, "{name}")'
            parent['children'].insert(next(i for i, item in enumerate(parent['children']) if item is child), _text(
                'locked-' + name.replace('.', '-').replace('_', '-'), words + ' not permitted',
                shown=f'(machine.timestamp ?? 0) > 0 && ({field} ?? false) != true', foreground='muted'))


def _step_buttons(root):
    """The four exact steps are one row of equal buttons."""
    steps = {'0.01', '0.1', '1', '10'}
    for node in _walk(root):
        choices = [child for child in node.get('children', []) if child.get('kind') == 'button' and child.get('text') in steps]
        if {child['text'] for child in choices} != steps:
            continue
        node['layout'].update(direction='row', wrap=False, align='stretch')
        tallest = max(child['layout'].get('min_height') or child['layout'].get('height') or 0
                      for child in choices if isinstance(child['layout'].get('min_height', 0), (int, float)))
        for child in choices:
            child['layout'] = {'grow': 1, 'basis': 0, 'min_width': 0, 'height': tallest or 44, 'shrink': 0}


def _file_browser(root, variant):
    """Keep tools outside the scrolling entries. Wide roots retain the list during review."""
    browser = next((item for item in _walk(root) if item.get('id') == 'file_browser'), None)
    if not browser:
        return
    short = variant.get('max_height', 9999) <= 240
    narrow = variant.get('max_width', 9999) < 480 or variant.get('shape') == 'round'
    split = variant.get('min_width', 0) >= 760
    parts = {item['id']:item for item in browser['children']}
    tools, status = parts['job-list-actions'], parts['file_path_line']
    review, region, candidate = parts['file_review'], parts['file_rows'], parts['file_candidate']
    entries = next(item for item in region['children'] if item.get('id') == 'controller_files')
    recent = next(item for item in region['children'] if item.get('id') == 'file_recent_empty')
    width = 13 if narrow or (short and variant.get('min_width',0)<320) else 38 if short else 36
    height = 40 if short else 48 if narrow else 56
    bind_file_rows(entries, recent, width, height)
    if short or narrow:
        for action in tools['children']:
            action['layout'].update(height=32 if short else 38, min_width=0, padding=1)
            action['style']['text_role']='caption'
            action.pop('asset', None)
        tools['children'][0]['text']='Reload'
    viewing = candidate['visible_when']
    searching = '(screen.enter_path ?? false)'
    entries['visible_when'] = f'({entries["visible_when"]}) && !{searching}'
    if not split:
        entries['visible_when'] += f' && !({viewing})'
    candidate['visible_when'] = f'({viewing}) && !{searching}'
    if split:
        candidate['layout'].update(width={'percent':35},overflow='scroll')
        hint = _text('file_hint','Choose a file to review')
        has_rows = f"(len({entries['bindings']['items']}) ?? 0) > 0"
        hint.update(visible_when=f"({entries['visible_when']}) && !({viewing}) && {has_rows}",
                    layout={'width':{'percent':35},'height':'auto'})
        workspace = {'kind':'container','id':'file_workspace','layout':{'direction':'row','grow':1,'basis':0,'min_height':0,'gap':8},
                     'children':[region,candidate,hint]}
    else:
        candidate['layout'].update(grow=1,basis=0,min_height=0,overflow='scroll')
        region['visible_when']=f'!({viewing}) || {searching}'
        workspace = region
    if short or narrow:
        review['layout'].update(height=34)
        review['style']['text_role']='caption'
        # Keep selection reachable even when a wrapped path fills the viewport.
        choose = next(item for item in candidate['children'] if item.get('id') == 'file_choose')
        candidate['children'].remove(choose)
        choose['visible_when'] = f'({candidate["visible_when"]}) && ({choose["visible_when"]})'
        choose['layout'].update(grow=1,basis=0,min_width=0,height=32 if short else 38,padding=1)
        choose['style']['text_role']='caption'
        choose.pop('asset', None)
        choose['a11y']={'label':'Select file'}
        choose['text']='Select'
        for action in tools['children']:
            if action.get('id') != 'file_find':
                action['visible_when'] = f'({action.get("visible_when","true")}) && !({viewing})'
        tools['children'].append(choose)
    tools['children'].append(review)
    if 'local-programs-link' in parts:
        link = parts['local-programs-link']
        link['layout'].update(shrink=0)
        region['children'].insert(1,link)
    status.update(max_lines=1,overflow='ellipsis')
    browser['children']=[tools,status,workspace]
    if not split:
        browser['children'].append(candidate)
    # Share the title line with the path. The short rail rotates its own title.
    header=root['children'][0]
    if not (short and variant.get('min_width',0)>=480) and any(n.get('text')=='Files' for n in header.get('children',[])):
        header['children'].append(status)
        status['layout'].update(min_width=0,shrink=1)
        browser['children'].remove(status)
    region['layout'].update(padding=0)
    for action in candidate['children']:
        if action['kind']=='button':
            action['layout'].update(height=36 if short or narrow else max(40, action['layout']['height']))
            if short or narrow:
                action['style']['text_role']='caption'
    if short or narrow:
        candidate['layout'].update(gap=3)
    browser['layout'].update(grow=1,basis=0,min_height=0)
    # The outer content area must have a definite extent for the independent list.
    parent=_parent(root,browser)
    if parent:
        parent['layout'].pop('overflow',None)
        parent['layout'].update(min_height=0,grow=1,basis=0)

def _one_settings_link(root):
    """A home page that already has a Settings tile needs no second Settings button beside Stop."""
    def target(node):
        actions = (node.get('events') or {}).get('activate', [])
        return actions[0].get('target') if actions and actions[0].get('kind') == 'navigate' else None
    links = [node for node in _walk(root) if node['kind'] == 'button' and str(node.get('text')) == 'Settings' and target(node)]
    if len(links) == 2 and target(links[0]) == target(links[1]) and not any(link.get('visible_when') for link in links):
        _drop(root, links[1])


_NO_READING_PAGES = frozenset(('status', 'live-network', 'live-power', 'probe', 'connection-review', 'diagnostics',
                               'coordinate-system', 'observation-center', 'override-overview', 'override-adjust'))


_LIMITS = frozenset(('Registration not configured', 'Pen lift not configured', 'Turning cycles unavailable',
                     'Autofocus and framing unavailable', 'Test fire unavailable'))


def _limits_first(root):
    """What the machine cannot do is read before the buttons, not as a footnote below them."""
    for parent in list(_walk(root)):
        children = parent.get('children', [])
        if (parent.get('layout') or {}).get('direction') == 'row':
            continue
        limits = [item for item in children if str(item.get('text')).rstrip('.') in _LIMITS]
        first = next((index for index, item in enumerate(children)
                      if any(node['kind'] == 'button' for node in _walk(item))), None)
        if limits and first is not None and any(children.index(item) > first for item in limits):
            above = [item for item in children[:first] if not any(item is limit for limit in limits)]
            below = [item for item in children[first:] if not any(item is limit for limit in limits)]
            parent['children'] = above + limits + below


def finish_pages(screen, key, no_y):
    variants = (screen, *screen.get('variants', []))
    for variant in variants:
        root = variant['root']
        compact = variant.get('max_width', 9999) < 480 or variant.get('max_height', 9999) <= 240
        for node in _walk(root):
            _guard_absent_readings(node)
            for old, new in _REFERENCE_WORDS.items():
                if old in _bound(node):
                    node['bindings']['text'] = _bound(node).replace(old, new)
            if '"No extruder configured"' in _bound(node):
                node['bindings']['text'] = _bound(node).replace(
                    '"No extruder configured"',
                    '(machine.interface_profile.extruder == true ? "Feed not supported by this controller" : "No extruder configured")')
        _work_origin_words(root, no_y)
        _even_siblings(root)
        _limits_first(root)
        _rail_titles(root)
        if key in _NO_READING_PAGES:
            _name_missing(root)
        if key == 'coordinate-systems':
            _mark_active_system(root)
        if key in _JOB_PAGES:
            _job_page(root)
            _playback_slot(root)
            # The unrestricted root also serves the 360 pixel round display.
            if variant is screen or variant.get('max_width', 9999) < 480 or variant.get('shape') == 'round':
                _reported_times(root)
        if key == 'connection':
            _connection_rows(root)
        if key == 'connection-review':
            _connection_overview(root)
        if key == 'cancel-confirm':
            _cancel_reason(root)
        if key == 'prepare' or key.endswith('-preflight'):
            _detect_first(root, compact)
        if key == 'babystep':
            _babystep_lines(root)
        if key == 'override-adjust':
            _override_pair(root)
        if key in ('override-overview', 'override-presets'):
            _override_reason(root)
        if key == 'override-presets':
            _preset_buttons(root)
        if key == 'job-review':
            _state_once(root)
            if compact or variant is screen or variant.get('shape') == 'round':
                _file_in_title(root)
        if key == 'heaters':
            _heater_readings(root)
        if key == 'fans':
            _fan_words(root)
        if key in ('axis-info', 'observe-axis'):
            _moving_positions(root)
        if key == 'preferences':
            _step_buttons(root)
        _file_browser(root, variant)
        if key == 'home':
            _one_settings_link(root)
            _short_heater_names(root)
            if variant.get('max_height', 9999) > 300 and variant.get('shape') != 'round' and 'max_width' not in variant:
                _watch_grows(root)
            if variant.get('shape') == 'round' or variant.get('max_width', 9999) < 320:
                _round_heater_tiles(root)
        if variant.get('shape') == 'round':
            _work_position_prefix(root)
            _round_titles(root)
        if variant.get('max_width', 9999) < 320 and variant.get('shape') != 'round':
            _single_column(root)
        _readable_cards(root)
        if variant.get('max_height', 9999) <= 179:
            _one_line_cards(root)
            _short_button_names(root)
        _groups_hold_their_rows(root)
        _locked_reason(root)
