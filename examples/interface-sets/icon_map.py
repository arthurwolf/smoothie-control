# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Default Tabler icon for each destination screen and each kind of command.

A button without an authored icon receives one from here, so that every
navigation row and every command shows what it leads to or does.
"""

import re

# Destination screen (file stem) -> icon. Checked before the keyword rules.
DESTINATION = {
    'home': 'home', 'main': 'layout-grid', 'status': 'activity', 'info': 'info-circle',
    'about': 'info-circle', 'extensions': 'apps', 'custom': 'puzzle', 'advanced': 'adjustments-alt',
    'configuration': 'settings-2', 'control': 'device-gamepad', 'cycles': 'repeat',
    # jobs and files
    'jobs': 'folder', 'job': 'list-details', 'job-center': 'list-details', 'job-review': 'file-check',
    'job-recovery': 'restore', 'cancel-confirm': 'circle-x', 'stop': 'player-stop',
    'file-browser': 'folder-open', 'controller-files': 'device-sd-card', 'local-programs': 'files',
    'mounted-programs': 'usb', 'sd-review': 'device-sd-card',
    'run-cnc': 'eye', 'run-laser': 'eye', 'run-lathe': 'eye',
    'run-plotter': 'eye', 'run-printer': 'eye', 'playback': 'eye',
    'live-job-time': 'clock',
    # motion
    'motion': 'arrows-move', 'jog-axis': 'arrows-move', 'jog-increment': 'ruler-2',
    'motion-step-menu': 'ruler-2', 'fine-motion': 'zoom-in', 'coarse-motion': 'arrows-maximize',
    'move-axis': 'arrows-diagonal', 'absolute-move': 'map-pin', 'homing': 'home-move',
    'axis-info': 'ruler-measure', 'observe-axis': 'eye', 'coordinate-center': 'crosshair',
    'coordinate-systems': 'grid-3x3', 'coordinate-system': 'grid-3x3', 'work-offset': 'target',
    'zero-work-origin': 'focus-centered', 'zero-confirm': 'focus-centered', 'z-offset': 'arrow-bar-to-down',
    'babystep': 'arrows-vertical', 'leveling': 'layers-subtract', 'probe': 'arrow-bar-to-down',
    # tools and outputs
    'fans': 'windmill', 'heaters': 'temperature', 'switches': 'toggle-left', 'spindles': 'rotate-clockwise',
    'tools': 'tools', 'tool-detail': 'tool', 'spindle': 'rotate-clockwise', 'fan': 'windmill',
    'temperature': 'temperature', 'hotend': 'flame', 'bed': 'bed', 'heater-presets': 'temperature-plus',
    'filament': 'stack-2', 'output-editors': 'adjustments-horizontal', 'output-setpoint': 'adjustments',
    'peripherals': 'plug', 'laser-setup': 'bolt', 'laser-focus': 'focus-2', 'laser-material': 'stack-2',
    'media': 'file', 'media-load': 'file-text', 'pen': 'ballpen', 'stock': 'box', 'turning': 'cylinder',
    # overrides and tuning
    'tune': 'adjustments-horizontal', 'feed': 'gauge', 'speed': 'dashboard', 'flow': 'droplet',
    'override-overview': 'gauge', 'override-adjust': 'plus-minus', 'override-presets': 'percentage',
    # preparation
    'prepare': 'checklist', 'preflight-center': 'clipboard-check', 'operation-center': 'category',
    'workspace-guide': 'list-check', 'print-preflight': 'clipboard-check',
    'milling-preflight': 'clipboard-check', 'laser-preflight': 'clipboard-check',
    'drawing-preflight': 'clipboard-check', 'turning-preflight': 'clipboard-check',
    # health, information and connection
    'alarms': 'alert-triangle', 'alarm-review': 'alert-triangle', 'diagnostics': 'stethoscope',
    'health-center': 'heartbeat', 'observation-center': 'eye', 'live-inputs': 'toggle-left',
    'live-power': 'bolt', 'live-network': 'network', 'console': 'terminal-2',
    'connection': 'plug-connected', 'connection-review': 'plug-connected', 'discovery': 'search',
    'settings': 'settings', 'preferences': 'adjustments-alt', 'machine-settings': 'settings-2',
    'wifi': 'wifi', 'wifi-networks': 'wifi', 'ethernet': 'network', 'interfaces': 'layout-grid',
    'display-settings': 'brightness', 'controller-profile': 'cpu', 'raspberry-login': 'key',
}

_DESTINATION_RULES = (
    (r'^jog-', 'arrows-move'), (r'^move-.*fine', 'zoom-in'), (r'^move-', 'arrows-diagonal'),
    (r'^observe-', 'eye'), (r'^coordinate-g', 'grid-3x3'), (r'^zero-g', 'focus-centered'),
    (r'^tool-', 'tool'), (r'^setpoint-(hotend|bed)', 'temperature-plus'), (r'^setpoint-fan', 'windmill'),
    (r'^setpoint-spindle', 'rotate-clockwise'), (r'^adjust-', 'plus-minus'), (r'^presets-', 'percentage'),
    (r'preflight|review', 'clipboard-check'), (r'network', 'network'), (r'job', 'list-details'),
)

# Label keyword -> icon, for links whose destination says less than their label.
_LABEL_RULES = (
    (r'^go$', 'player-play'), (r'^xy$', 'keyboard'), (r'\b(arm|disarm)\b', 'pointer'),
    (r'\bstop\b', 'player-stop'), (r'\bpause\b', 'player-pause'), (r'\b(resume|start|run|print)\b', 'player-play'),
    (r'\bcancel\b', 'x'), (r'\b(refresh|reload|retry|read)\b', 'refresh'), (r'\bhome\b', 'home-move'),
    (r'\bzero\b', 'focus-centered'), (r'\bprobe\b', 'arrow-bar-to-down'),
    (r'\b(connect|reconnect)\b', 'plug-connected'), (r'\bdisconnect\b', 'plug-connected-x'),
    (r'\b(save|apply|confirm|select|use|set|send|ok|accept)\b', 'check'),
    (r'\b(clear|reset|unlock)\b', 'restore'), (r'\b(delete|remove|forget)\b', 'trash'),
    (r'\bexact\b', 'calculator'), (r'\bsteps?\b', 'ruler-2'), (r'\bmap\b', 'map-pin'),
    (r'\b(off|cool)\b', 'snowflake'), (r'\b(heat|preheat)\b', 'flame'), (r'\bfan\b', 'windmill'),
    (r'\b(load|insert)\b', 'arrow-bar-to-down'), (r'\b(unload|eject)\b', 'arrow-bar-to-up'),
    (r'\bupload\b', 'upload'), (r'\bdownload\b', 'download'), (r'\bscan\b', 'scan'),
    (r'\b(file|files|sd)\b', 'folder'), (r'\b(alarm|alarms)\b', 'alert-triangle'),
)

_INTENT = {
    'home': 'home-move', 'stop': 'player-stop', 'job_start': 'player-play', 'job_pause': 'player-pause',
    'job_resume': 'player-play', 'job_cancel': 'x', 'set_work_offset': 'focus-centered',
    'select_coordinate_system': 'grid-3x3', 'select_tool': 'tool', 'refresh_status': 'refresh',
    'list_files': 'refresh', 'select_file': 'file-check', 'probe': 'arrow-bar-to-down',
    'unlock': 'lock-open', 'clear_alarm': 'lock-open', 'connect': 'plug-connected',
    'disconnect': 'plug-connected-x', 'console': 'send',
}


def _from_label(label):
    lowered = label.lower()
    for pattern, icon in _LABEL_RULES:
        if re.search(pattern, lowered):
            return icon
    return None


def navigation_icon(target, label=''):
    """Icon of a button that opens the screen `target` (file stem)."""
    if target in DESTINATION:
        return DESTINATION[target]
    for pattern, icon in _DESTINATION_RULES:
        if re.search(pattern, target):
            return icon
    return _from_label(label) or 'chevron-right'


def action_icon(actions, label=''):
    """Icon of a command button, or None when a bare value (such as a jog step) reads better alone."""
    if re.fullmatch(r'[\s+\-−–±.,:/%°0-9a-zA-Zµ]*\d[\s+\-−–±.,:/%°0-9a-zA-Zµ]*', label) and len(label) <= 14:
        return None
    for action in actions:
        if action.get('kind') == 'machine_request':
            kind = action.get('intent', {}).get('kind')
            if kind in _INTENT:
                return _INTENT[kind]
    return _from_label(label)
