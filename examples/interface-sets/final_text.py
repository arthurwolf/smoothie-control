# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Last pass over a finished screen: one wording for reported states and missing readings.

It runs after the layout refinements, which address controls by their generated id and
original label, so changing a label or adding a node here cannot detach a refinement.
"""
from copy import deepcopy
import re

def reported_filename(missing='"Not reported"'):
    """The timing report supplies a name for display, never a command target."""
    return ('(machine.job.path ?? "") != "" ? text(machine.job.path) : '
            '(machine.job.reported_name ?? "") != "" ? '
            'concat((machine.job.elapsed_s.validity ?? "") == "known" ? "Reported · " : "Last report · ", machine.job.reported_name) : '
            f'machine.job.state == "idle" ? "None selected" : {missing}')


NO_VALUE = 'No reading'

_MACHINE_UNKNOWN = ('((machine.machine_state ?? "") == "" || machine.machine_state == "unknown" || '
                    'machine.machine_state == "Unknown")')
MACHINE_STATE = f'({_MACHINE_UNKNOWN} ? "Waiting for status" : text(machine.machine_state))'

# Reported playback states in the operator's words. Anything else counts as not reported.
_JOB_STATES = (
    ('idle', 'Idle'), ('selected', 'File selected'), ('starting', 'Starting'), ('running', 'Running'),
    ('pause_requested', 'Pausing'), ('paused', 'Paused'), ('resume_requested', 'Resuming'),
    ('suspended', 'Suspended'), ('cancelling', 'Cancelling'), ('complete', 'Complete'),
    ('failed', 'Failed'),
)
JOB_STATE = ('(' + ''.join(f'machine.job.state == "{state}" ? "{word}" : ' for state, word in _JOB_STATES)
             + '"Not reported")')

_PATTERNS = (
    (re.compile(r'text\(machine\.machine_state \?\? "[^"]*"\)'), MACHINE_STATE),
    (re.compile(r'text\(machine\.job\.state \?\? "[^"]*"\)'), JOB_STATE),
    (re.compile(r'concat\("Job: ", machine\.job\.state, " · no path"\)'), f'concat("Job · ", {JOB_STATE})'),
    (re.compile(r'concat\("Job · ", machine\.job\.state\)'), f'concat("Job · ", {JOB_STATE})'),
    # A draft nobody has edited is absent, and comparing an absent value has no result at all.
    (re.compile(r'(?<![\w.(])((?:session|screen)\.\w+) (==|!=) null'), r'(\1 ?? null) \2 null'),
)

# Whole literals only. A comparison operand such as `== "unknown"` or `?? "unknown") ==` is never display text.
_LITERALS = {
    'Unavailable': NO_VALUE, 'No data': NO_VALUE, 'unavailable': 'no reading', 'unknown': 'not reported',
    'Unknown': 'Not reported', 'Waiting for state': 'Waiting for status',
}
_LITERAL = re.compile(r'(?P<before>(?:==|!=|validity \?\?) )?"(?P<text>' + '|'.join(_LITERALS) + r')"(?P<after>(?=\)* (?:==|!=)))?')

_SENTENCES = (
    (' outcome unknown. Check job state.', ' not confirmed'),
    (' acknowledged. Check job state.', ' requested · awaiting confirmation'),
    (' request pending.', ' · sending'),
    (' was not sent.', ' not sent'),
    ('Pause requested. Wait for the controller to report Paused.', 'Pause requested · awaiting confirmation'),
    ('Resume requested. Wait for the controller to report Running.', 'Resume requested · awaiting confirmation'),
    ('Refresh not sent. Retry when ready.', 'Refresh not sent'),
    ('Refresh incomplete. Check the machine.', 'No reply to refresh'),
    ('Job state still unconfirmed. Check the machine.', 'Job state still not reported'),
    ('Refresh and check the machine.', 'Job state not reported'),
    ('Refresh before trusting job status.', 'Last report is stale'),
    ('Zero output delivery unknown. Check the controller before retrying.', 'Zero output not confirmed'),
    ('Setpoint delivery unknown. Check the controller before retrying.', 'Setpoint not confirmed'),
    ('Delivery unknown. Check controller before retrying.', 'Delivery not confirmed'),
    ('Check controller before retrying.', 'Not confirmed'),
    (' request accepted. Check readings.', ' request accepted'),
    ('Request accepted. Check readings.', 'Request accepted'),
    (' request not sent.', ' request not sent'),
    ('Request not sent.', 'Request not sent'),
    ('Wait for the connection to settle.', 'Connection changing'),
    ('Connected · waiting for machine state', 'Connected · waiting for status'),
    ('Choose a controller in host connection settings.', 'No controller selected'),
    ('Wait for Idle and a reported Z axis', 'Needs Idle and a Z reading'),
    ('No axes reported. Check controller status.', 'No axes reported'),
    ('Rotary axis. Jog in degree steps.', 'Rotary axis · degrees'),
    ('Reported position appears when this system is active.', 'Not the active system'),
    ('Check the tool-change area before selecting', 'Selection may move the machine'),
    ('Check tool area first.', 'May move machine'),
    ('Controller changed. Draft cleared. Reopen after reconnecting.', 'Controller changed · draft cleared'),
    ('Ready to send. Verify input mode and reconnect after sending.', 'Ready to send'),
    ('Console access unknown. Refresh in Diagnostics.', 'Console access not reported'),
    ('Use in Exact · X, Y or Z', 'Applies to Exact · X, Y, Z'),
    ('A current millimetre reading is required.', 'No position in mm'),
    ('Refresh the axis position.', 'Position is stale'),
    ('Wait for controller status.', 'Waiting for status'),
    ('Choose a controller file to review.', 'No file selected'),
    ('Choose the file in Files before starting.', 'File not chosen here'),
    ('Selection changed. Return to files and review again.', 'Selection changed'),
    ('The selected file changed. Choose and review it again.', 'Selected file changed'),
    ('The controller is not reporting a selected file.', 'Selected file not reported'),
    ('Job state is unknown.', 'Job state not reported'),
    ('Start outcome unknown.', 'Start not confirmed'),
    ('The controller reports playback.', 'Job already running'),
    ('Start is unavailable on this controller.', 'Start unavailable on this controller'),
    ('Configuration read support unknown', 'Configuration support not reported'),
    ('Position data is stale', 'Position is stale'),
    (' reference unknown', ' reference not reported'),
    ('Reference unknown', 'Reference not reported'),
    ('Work system unknown', 'Work system not reported'),
    ('Finish editing to review the command.', 'Press Enter to review'),
    ('Total adjustment unavailable · reported Z may exclude it.', 'Total adjustment · not reported'),
    ('Live Z during playback supported. A 0.01 mm step may leave reported Z unchanged.', 'Available during a job'),
    ('Idle only. A 0.01 mm step may leave reported Z unchanged.', 'Available only when Idle'),
    ('Check clearance before stepping.', 'Ready'),
    ('Requires a current Z reading', 'No current Z reading'),
    ('Check hotend · 170 °C minimum and within 5 °C of target', 'Hotend below 170 °C or not at target'),
    ('Jog unavailable · check control permission and profile', 'Jog not permitted'),
    ('Feed unavailable · requires a configured V2 extruder', 'No extruder configured'),
    ('Check job status before starting another file', 'A job is active'),
    ('Selection uncertain · check controller', 'Selection not confirmed'),
    ('Start acknowledged · check job status', 'Start requested · awaiting confirmation'),
    ('Start uncertain · check the machine', 'Start not confirmed'),
    ('Selection not confirmed · return to files', 'Selection not confirmed'),
    ('Stop outcome unknown. Check the machine.', 'Stop not confirmed · check machine'),
    ('Stop acknowledged. Verify motion and outputs.', 'Stop accepted · check motion and outputs'),
    ('Software Stop unavailable on this connection.', 'Software Stop unavailable'),
    ('Cancellation outcome unknown. Check the controller before retrying.', 'Cancel not confirmed · check machine'),
    ('Cancellation acknowledged. Check machine motion and outputs.', 'Cancel accepted · check motion and outputs'),
    ('File selected. No active job to cancel.', 'No active job'),
    ('Wait for the controller to report Idle', 'Wait for Idle'),
    ('Enter saves the draft · Apply sends it.', 'Draft · not sent'),
    ('Change Wi-Fi in the host network settings.', 'Wi-Fi is set on the host'),
    ('File commands unavailable on this connection.', 'File commands unavailable'),
    ('Console access is disabled for this controller.', 'Console disabled for this controller'),
    ('This control is unavailable for the current machine.', 'Not available on this machine'),
    ('This axis is unavailable in the current setup.', 'Axis not available'),
    ('This guide is unavailable for the current machine.', 'Not available on this machine'),
    ('No supported operations were reported.', 'No operations reported'),
    ('Temporary · not saved to controller storage.', 'Temporary · not saved'),
    ('Enter offset in mm · applies after homing', 'Applies after homing'),
    ('Start requested. Waiting for the controller.', 'Start requested · awaiting confirmation'),
)
# Complete static labels, by kind. Button sizes are measured for the original captions, so these follow the sizing.
LABELS = {('button', 'XY'): 'Enter XY', ('button', 'Reference axes'): 'Reference',
          ('button', 'Work coordinates'): 'Work system'}
_SYSTEM_ADVICE = re.compile(r'This changes the named axes in (G59\.\d) at the current position\. It does not select G59\.\d\.')

REMOVED = frozenset((
    'Draft only. Fixed steps stay unchanged.', 'Zero sets the program datum here.',
    'Network is set in the host.', 'From marks the original position.',
    'The controller reports an active job.', 'Check alarms separately.',
))
# Playback that owns the machine, with the words of the Home job tile.
_ACTIVE_STATES = (('running', 'running'), ('paused', 'paused'), ('suspended', 'suspended'), ('starting', 'starting'),
                  ('pause_requested', 'pausing'), ('resume_requested', 'resuming'), ('cancelling', 'cancelling'))
ACTIVE_JOB = '(' + ' || '.join(f'(machine.job.state ?? "") == "{state}"' for state, _ in _ACTIVE_STATES) + ')'


def job_tile_text(idle):
    """The job tile names the phase, and the percentage when the controller reports one."""
    state = '(machine.job.state ?? "")'
    return (f'{state} == "running" && (machine.job.percent.validity ?? "") == "known" && machine.job.percent.value != null ? '
            'concat("Job · ", text(round(machine.job.percent.value)), "%") : '
            + ''.join(f'{state} == "{name}" ? "Job {word}" : ' for name, word in _ACTIVE_STATES) + f'"{idle}"')


def _sentences(value):
    for long, short in _SENTENCES:
        value = value.replace(long, short)
    return _SYSTEM_ADVICE.sub(r'Changes these \1 axes here.', value)


def state_expression(value):
    """Rewrite one text binding; conditions inside it keep comparing the raw state."""
    for pattern, replacement in _PATTERNS:
        value = pattern.sub(lambda match, text=replacement: match.expand(text) if '\\1' in text else text, value)
    value = _LITERAL.sub(lambda m: m[0] if m['before'] or m['after'] is not None else f'"{_LITERALS[m["text"]]}"', value)
    return _sentences(value)


def _connected_needs_no_advice(node):
    """The line below the link state speaks only while the link is down."""
    binding = node['bindings']['text']
    if '"Check alarms separately."' not in binding:
        return
    node['bindings']['text'] = binding.replace('"Check alarms separately."', '""')
    disconnected = '(capabilities.target_pi ?? false) || (machine.connection_state ?? "disconnected") != "connected"'
    shown = node.get('visible_when')
    node['visible_when'] = f'({shown}) && ({disconnected})' if shown else disconnected


def _one_request_line(node):
    """The delivery line already reports a pause or resume sent from this panel."""
    if node['bindings']['text'].startswith('machine.job.state == "pause_requested" ? "Pause requested'):
        node['visible_when'] = f'({node["visible_when"]}) && (screen.playback_delivery.delivery ?? "") == ""'


def _mapping_when_useful(node):
    """The output name matters when it is missing or when several outputs exist."""
    children = node.get('children', [])
    if len(children) != 2 or children[0].get('text') != 'Output mapping':
        return
    value = children[1]['bindings']['text']
    if node.get('visible_when'):
        return
    if 'parameters.heater' in value:
        # This page serves hotends and beds; its title already names the one it edits.
        output = value.replace('(text((', '(((').replace('"No reading")', '"")')
        children[1]['bindings']['text'] = value.replace('"No reading"', '"Not configured"')
        node['visible_when'] = f'({output}) == ""'
        return
    if 'machine.devices.spindle_slot' in value:
        node['visible_when'] = '(len(machine.devices.spindle) ?? 0) > 1'
        return
    mapped = re.fullmatch(r'text\((.*) \?\? "No reading"\)', value)
    if not mapped:
        return
    children[1]['bindings']['text'] = f'text({mapped[1]} ?? "Not configured")'
    node['visible_when'] = (f'({mapped[1]} ?? "") == "" || (len(machine.devices.hotend) ?? 0) > 1')


def _is_refresh(node):
    intents = [action.get('intent', {}) for action in (node.get('events') or {}).get('activate', [])
               if action.get('kind') == 'machine_request']
    return node.get('kind') == 'button' and any(
        intent.get('kind') == 'refresh_status' or intent.get('query_kind') == 'homing' for intent in intents)


def _walk(node, refreshes):
    _mapping_when_useful(node)
    bindings = node.get('bindings') or {}
    if isinstance(bindings.get('text'), str):
        bindings['text'] = state_expression(bindings['text'])
        _connected_needs_no_advice(node)
        _one_request_line(node)
        if node['kind'] == 'text' and node.get('text') in _LITERALS:
            node['text'] = _LITERALS[node['text']]
    elif _is_refresh(node) and node.get('text'):
        refreshes.append(node)
    if isinstance(node.get('text'), str):
        node['text'] = _sentences(node['text'])
    kept = []
    for child in node.get('children', []):
        bound = (child.get('bindings') or {}).get('text')
        if child.get('kind') == 'text' and not bound and child.get('text') in REMOVED:
            continue
        _walk(child, refreshes)
        kept.append(child)
    if 'children' in node:
        node['children'] = kept


def _refresh_outcome(screen, refreshes):
    """The Refresh control itself says that a check is pending or got no answer."""
    if not refreshes:
        return
    screen.setdefault('state_defaults', {}).setdefault('status_refresh_delivery', '')
    delivery = '(screen.status_refresh_delivery ?? "")'
    for node in refreshes:
        label = node['text'].replace('"', '')
        node.setdefault('a11y', {}).setdefault('label', label)
        node['bindings'] = {**node.get('bindings', {}), 'text': (
            f'{delivery} == "pending" ? "Checking…" : {delivery} == "uncertain" ? "No reply" : '
            f'{delivery} == "not_sent" ? "Not sent" : "{label}"')}


def roots(screen):
    return [variant['root'] for variant in (screen, *screen.get('variants', []))]


def finish_text(screen):
    refreshes = []
    for root in roots(screen):
        _walk(root, refreshes)
    _refresh_outcome(screen, refreshes)


def emphasize_active_job(screen):
    """The job shortcut takes the accent only while a job is active.

    Style cannot follow a condition, so a filled twin replaces the plain tile during playback.
    """
    def visit(node):
        children = []
        for child in node.get('children', []):
            visit(child)
            children.append(child)
            if child.get('kind') != 'button' or '"Job running"' not in (child.get('bindings') or {}).get('text', ''):
                continue
            twin = deepcopy(child)
            twin['id'] = child['id'] + '-active'
            twin.setdefault('style', {}).update(background='accent', foreground='on_accent')
            child.setdefault('style', {}).update(background='raised', foreground='foreground')
            for copy, condition in ((child, f'!{ACTIVE_JOB}'), (twin, ACTIVE_JOB)):
                shown = copy.get('visible_when')
                copy['visible_when'] = f'({shown}) && {condition}' if shown else condition
            children.append(twin)
        if 'children' in node:
            node['children'] = children
    for root in roots(screen):
        visit(root)
