"""Author the common device library once; screens reference it by `shared/...` path.

The library is staged once as data/screens/src/shared/ on the SD card. Package
manifests no longer list or hash these files (plan U9).

The existing Wi-Fi authoring output supplies the established settings/network
controls. Only its content area is reused: machine-specific chrome is removed.
No files are written on import.
"""
from copy import deepcopy
from pathlib import Path
import json
import yaml
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from yaml_scalars import folded_lines, scalar_lines
from short_display import apply_short_display
from button_sizes import apply_button_sizes

PREFIX = 'shared/device-v1/responsive/'
FAMILIES = ['demo', 'universal', 'printer', 'cnc', 'laser', 'plotter', 'lathe',
            'marlin', 'smoothie-glcd', 'prusa', 'universal-small', 'universal-large']


def encode(value, indent=0):
    """Use the same restricted block YAML subset as the machine authoring tool; long text becomes a folded `>-` block."""
    if indent == 0 and isinstance(value, dict) and "root" in value:
        apply_button_sizes(value)
    pad = ' ' * indent
    if isinstance(value, dict):
        lines = []
        for key, item in value.items():
            if isinstance(item, (dict, list)) and item:
                lines.append(pad + str(key) + ':\n' + encode(item, indent + 2))
            else:
                lines.extend(scalar_lines(pad + str(key) + ': ', item, indent + 2))
        return '\n'.join(lines)
    if isinstance(value, list):
        lines = []
        for item in value:
            if folded_lines(item, indent + 2) is not None:
                lines.extend(scalar_lines(pad + '- ', item, indent + 2))
            else:
                lines.append(pad + '-\n' + encode(item, indent + 2))
        return '\n'.join(lines)
    return pad + json.dumps(value, ensure_ascii=False)


def find_body(node):
    """Find the established content region even when a wide sidebar wraps it."""
    if node.get('id') == 'n4':
        return deepcopy(node)
    for child in node.get('children', []):
        result = find_body(child)
        if result is not None:
            return result
    return None


def fit_narrow_wifi_controls(node):
    """Wrap paired controls before they become unreadable on tall, narrow panels."""
    if node.get('id') in {'wifi_entry_row', 'wifi_action_row',
                           'wifi_connection_row', 'wifi_test_row'}:
        node['layout']['wrap'] = True
        for child in node['children']:
            child['layout']['min_width'] = 120
    for child in node.get('children', []):
        fit_narrow_wifi_controls(child)


def neutral_root(title, body, compact=False):
    """Keep device controls and a real stack Back, without machine navigation."""
    height = 28 if compact else 44
    return {'kind': 'container', 'id': 'shared_root',
            'layout': {'direction': 'column', 'width': {'percent': 100},
                       'height': {'percent': 100}, 'padding': 6 if compact else 12, 'gap': 6},
            'style': {'background': 'background'}, 'children': [
                {'kind': 'text', 'id': 'shared_title', 'text': title, 'text_align': 'center',
                 'layout': {'height': height, 'shrink': 0},
                 'style': {'background': 'transparent', 'foreground': 'foreground', 'text_role': 'tiny_title' if compact else 'section'}},
                body,
                {'kind': 'button', 'id': 'shared_back', 'text': 'Back',
                 'layout': {'height': height, 'shrink': 0},
                 'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'button'},
                 'events': {'activate': [{'kind': 'back'}]}}]}

def input_capabilities_screen():
    title = 'Input capabilities'
    methods = [('keyboard', 'Keyboard'), ('touch', 'Touchscreen'), ('pointer', 'Mouse or trackpad'),
               ('buttons', 'Physical buttons'), ('encoder', 'Rotary encoder'),
               ('joystick', 'Joystick'), ('gamepad', 'Gamepad')]
    children = []
    for method, label in methods:
        key = f'inputs.{method}'
        mode = f'(settings.{key} ?? "auto")'
        caption = f'{mode} == "available" ? "Available" : {mode} == "unavailable" ? "Unavailable" : "Auto"'
        next_mode = f'{mode} == "auto" ? "available" : {mode} == "available" ? "unavailable" : "auto"'
        children.append({'kind': 'button', 'id': f'input_{method}', 'text': f'{label}: Auto', 'wrap': 'word',
                         'layout': {'height': 'auto', 'min_height': 44, 'shrink': 0},
                         'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'button'},
                         'bindings': {'text': f'concat("{label}: ", {caption})'},
                         'events': {'activate': [{'kind': 'set_setting', 'key': key, 'value_expr': next_mode}]}})
    body = {'kind': 'container', 'id': 'input_list',
            'layout': {'direction': 'column', 'height': 0, 'grow': 1, 'min_height': 0,
                       'gap': 6, 'overflow': 'scroll'}, 'children': children}
    screen = {'schema_version': '0.1', 'id': 'shared-input-capabilities', 'title': title,
              'root': neutral_root(title, body),
              'variants': [{'priority': 20, 'max_width': 319, 'root': neutral_root(title, deepcopy(body), True)},
                           {'priority': 45, 'shape': 'round', 'max_height': 359,
                            'root': neutral_root(title, deepcopy(body), True)}]}
    apply_short_display(screen, icons=PREFIX + 'icons/', machine_status=False)
    return screen



def build_library(project):
    """Return logical paths and exact bytes for a geometry-neutral responsive set."""
    files = {}
    files[PREFIX + 'input-capabilities.yaml'] = (encode(input_capabilities_screen()) + '\n').encode()

    def rewrite(value):
        if isinstance(value, dict):
            if value.get('kind') == 'navigate':
                target = value['target']
                if target not in ('wifi.yaml', 'wifi-networks.yaml'):
                    raise ValueError('Unexpected machine-specific Wi-Fi target: ' + target)
                if target == 'wifi.yaml':
                    value['kind'] = 'back'
                    value.pop('target')
                    value.pop('mode', None)
                else:
                    value['target'] = PREFIX + target
                    value['mode'] = 'push'
            if isinstance(value.get('asset'), str):
                asset = value['asset']
                if not asset.startswith('icons/') or '/' in asset[6:]:
                    raise ValueError('Unexpected Wi-Fi asset: ' + asset)
                files[PREFIX + asset] = (project / 'demos/3d-printer' / asset).read_bytes()
                value['asset'] = PREFIX + asset
            for child in value.values():
                rewrite(child)
        elif isinstance(value, list):
            for child in value:
                rewrite(child)

    for name in ('wifi', 'wifi-networks', 'display-settings'):
        screen = yaml.safe_load((project / 'demos/3d-printer' / (name + '.yaml')).read_text())
        short_round_body = None
        for item in [screen] + screen.get('variants', []):
            body = find_body(item['root'])
            if body is None:
                raise ValueError(name + ' content region missing')
            rewrite(body)
            if name == 'wifi' and item.get('priority') == 20:
                fit_narrow_wifi_controls(body)
            if name in ('wifi', 'display-settings') and item.get('priority') == 45:
                short_round_body = deepcopy(body)
            compact = (item.get('max_width', 10000) < 320 or item.get('max_height', 10000) <= 200
                       or (item.get('shape') == 'round' and item.get('max_height', 10000) <= 359))
            item['root'] = neutral_root(screen['title'], body, compact)
        if short_round_body is not None:
            screen['variants'].append({'priority': 46, 'shape': 'round', 'max_height': 200,
                                       'root': neutral_root(screen['title'], short_round_body, True)})
        screen['id'] = 'shared-' + name
        apply_short_display(screen, icons=PREFIX + "icons/", machine_status=False)
        files[PREFIX + name + '.yaml'] = (encode(screen) + '\n').encode()

    # All admitted installations share one continuously scrollable list.
    count = '(settings.interfaces.count ?? 0)'
    active = '(settings.interfaces.active ?? "")'
    error = '(settings.interfaces.error ?? "")'
    children = [{'kind': 'text', 'id': 'shared_interface_error', 'text': '',
                 'visible_when': f'{error} != ""',
                 'bindings': {'text': f'concat("Switch failed: ", {error})'},
                 'wrap': 'word', 'layout': {'height': 'auto', 'shrink': 0}},
                {'kind': 'text', 'id': 'shared_interface_empty', 'text': 'No installed interfaces',
                 'visible_when': f'{count} == 0', 'layout': {'height': 36, 'shrink': 0}},
                {'kind': 'button', 'id': 'shared_interface_storage', 'text': 'Screen storage',
                 'visible_when': 'settings.storage_recheck_available ?? false',
                 'layout': {'height': 36, 'shrink': 0},
                 'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'button'},
                 'a11y': {'label': 'Screen storage'},
                 'events': {'activate': [{'kind': 'navigate', 'target': PREFIX + 'storage.yaml',
                                          'mode': 'push'}]}}]
    for index in range(64):
        slot = f'settings.interfaces.entries.{index}'
        visible = f'{index} < {count} && ({slot}.id ?? "") != ""'
        name = f'(({slot}.title ?? "") == "" ? {slot}.id : {slot}.title)'
        children.append({'kind': 'button', 'id': f'shared_interface_{index}', 'text': 'Interface',
                         'visible_when': visible,
                         'bindings': {'text': f'{slot}.id == {active} ? concat("Active: ", {name}) : {name}'},
                         'wrap': 'word', 'layout': {'height': 'auto', 'min_height': 36, 'shrink': 0},
                         'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'button'},
                         'events': {'activate': [{'kind': 'set_setting', 'key': 'interface.select',
                                                  'value_expr': f'{slot}.id ?? ""'}]}})
        children.append({'kind': 'text', 'id': f'shared_interface_description_{index}',
                         'text': '', 'visible_when': f'{visible} && ({slot}.description ?? "") != ""',
                         'bindings': {'text': f'{slot}.description ?? ""'}, 'wrap': 'word',
                         'layout': {'height': 'auto', 'shrink': 0},
                         'style': {'foreground': 'muted', 'text_role': 'caption'}})
        children.append({'kind': 'text', 'id': f'shared_interface_installation_{index}',
                         'text': '', 'visible_when': visible,
                         'bindings': {'text': f'{slot}.id ?? ""'}, 'wrap': 'char',
                         'layout': {'height': 'auto', 'shrink': 0},
                         'a11y': {'label': 'Installation folder'},
                         'style': {'foreground': 'muted', 'text_role': 'caption'}})
    body = {'kind': 'container', 'id': 'shared_interfaces', 'children': children,
            'layout': {'direction': 'column', 'grow': 1, 'overflow': 'scroll', 'gap': 4}}
    screen = {'schema_version': '0.1', 'id': 'shared-interfaces', 'title': 'Choose interface',
              'root': neutral_root('Interfaces', body, True)}
    apply_short_display(screen, icons=PREFIX + "icons/", machine_status=False)
    files[PREFIX + 'interfaces.yaml'] = (encode(screen) + '\n').encode()
    # Compiled screens (plan Task 4.6): the device checks every screen against its compiled pack in the background.
    # A copy that preserved file timestamps can hide an edit from the quick check; this command forgets which screens
    # were checked and hashes every source now ("storage.recheck" is a command key, never stored).
    body = {'kind': 'container', 'id': 'shared_storage', 'layout': {'direction': 'column', 'grow': 1, 'overflow': 'scroll', 'gap': 8},
            'children': [
                {'kind': 'text', 'id': 'shared_storage_unavailable', 'wrap': 'word',
                 'text': 'Screen recheck is unavailable on this device.',
                 'visible_when': '!(settings.storage_recheck_available ?? false)',
                 'layout': {'height': 'auto', 'shrink': 0},
                 'style': {'foreground': 'muted', 'text_role': 'caption'}},
                {'kind': 'button', 'id': 'shared_storage_recheck', 'text': 'Recheck all screens',
                 'enabled_when': 'settings.storage_recheck_available ?? false',
                 'layout': {'height': 44, 'shrink': 0},
                 'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'button'},
                 'a11y': {'label': 'Recheck all screens'},
                 'events': {'activate': [{'kind': 'set_setting', 'key': 'storage.recheck', 'value': True}]}}]}
    screen = {'schema_version': '0.1', 'id': 'shared-storage', 'title': 'Screen storage',
              'root': neutral_root('Screen storage', body, True)}
    apply_short_display(screen, icons=PREFIX + "icons/", machine_status=False)
    files[PREFIX + 'storage.yaml'] = (encode(screen) + '\n').encode()
    for icon in ('arrow-left', 'home', 'player-stop'):
        asset = f'icons/{icon}.png'
        files[PREFIX + asset] = (project / 'demos/3d-printer' / asset).read_bytes()
    files[PREFIX + 'icons/LICENSE.txt'] = (project / 'demos/3d-printer/icons/LICENSE.txt').read_bytes()
    # Utility presentation is authored directly, rather than regenerated by this script.
    for name in ('context', 'favorites', 'gesture-help', 'item-help', 'brightness', 'machine-controls', 'reorder', 'settings', 'favorite-settings'):
        files['shared/gestures-v1/' + name + '.yaml'] = (project / 'examples/shared-screens/gestures-v1' / (name + '.yaml')).read_bytes()
    return files


def main():
    """Write exactly the authored library members beneath this shared location."""
    project = Path(__file__).resolve().parents[2]
    for path, data in build_library(project).items():
        target = Path(__file__).resolve().parent / path.removeprefix('shared/')
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
    # Restore the review notes (description and routes) on the rewritten screens.
    import subprocess
    import sys
    subprocess.run([sys.executable, str(project / 'tools/screen-notes/annotate.py')], check=True)
    print(json.dumps({'type': 'result', 'library': 'device-v1', 'geometry': 'responsive'}))


if __name__ == '__main__':
    main()
