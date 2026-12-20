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
# Each interface's own Stop page: these pages belong to every interface, the machine library only to those that declare it.
STOP_PAGE = 'stop.yaml'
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


def name_motion_above(node):
    """The switch label has one short line on narrow panels, so its subject stands above it."""
    children = node.get('children', [])
    for index, child in enumerate(children):
        if child.get('id') == 'reduce_display_motion':
            child['label'] = 'Reduced'
            children.insert(index, {'kind': 'text', 'id': 'display_motion_name', 'text': 'Motion',
                                    'layout': {'height': 'auto', 'shrink': 0},
                                    'style': {'text_role': 'caption', 'foreground': 'muted', 'background': 'transparent'}})
            return
        name_motion_above(child)


def panel_footer(back):
    """Back on the left and Stop on the right, as on every machine page."""
    back['layout'].update(grow=1, basis=0)
    stop = {'kind': 'button', 'id': back['id'].replace('back', 'stop'), 'text': 'Stop', 'asset': PREFIX + 'icons/player-stop.png',
            'layout': dict(back['layout']),
            'style': {'background': 'danger_surface', 'foreground': 'error', 'text_role': back['style']['text_role'], 'radius': 8},
            'events': {'activate': [{'kind': 'navigate', 'target': STOP_PAGE, 'mode': 'push'}]}}
    back['style']['radius'] = 8
    return {'kind': 'container', 'id': back['id'].replace('back', 'footer'), 'children': [back, stop],
            'layout': {'direction': 'row', 'gap': 6, 'shrink': 0, 'height': back['layout']['height']},
            'style': {'background': 'transparent'}}


def bar_root(title, body):
    """Wide, short displays: Back and Stop stand at the right edge, where the machine pages keep them on that panel."""
    root = neutral_root(title, body, True)
    heading, body, footer = root['children']
    heading['layout']['height'] = 20
    footer['layout'] = {'direction': 'column', 'gap': 6, 'shrink': 0, 'width': 72}
    for button in footer['children']:
        # One size for the pair: page fitting leaves out the lower one because it ends at the bottom edge.
        button.update(icon_stack=True, layout={'grow': 1, 'basis': 0, 'shrink': 0}, extensions={'smoothie:button-fit': 'fixed'})
        button['style']['text_role'] = 'button'
    root['layout'].update(direction='row', padding=8)
    root['children'] = [{'kind': 'container', 'id': 'shared_main', 'children': [heading, body],
                         'layout': {'direction': 'column', 'grow': 1, 'basis': 0, 'min_width': 0, 'gap': 4,
                                    'height': {'percent': 100}}},
                        footer]
    return root


BAR = {'priority': 47, 'shape': 'rect', 'min_width': 480, 'max_height': 200}


def neutral_root(title, body, compact=False, brief_title=False, footer=None):
    """Keep device controls, a real stack Back and Stop, without other machine navigation."""
    height = 28 if compact else 44
    short_titles = {'Input capabilities': 'Inputs', 'Wi-Fi networks': 'Networks',
                    'Screen storage': 'Storage', 'Display and sound': 'Display'}
    heading = short_titles.get(title, title) if compact or brief_title else title
    # The visible word "Panel" tells these settings apart from the machine's own; small displays keep the name only.
    heading = 'Networks' if title == 'Wi-Fi networks' else heading if compact or brief_title else 'Panel · ' + title
    brief = {'short_text': short_titles.get(title, title)} if heading.startswith('Panel') else {}
    return {'kind': 'container', 'id': 'shared_root',
            'layout': {'direction': 'column', 'width': {'percent': 100},
                       'height': {'percent': 100}, 'padding': 6 if compact else 12, 'gap': 6},
            'style': {'background': 'background'}, 'children': [
                {'kind': 'text', 'id': 'shared_title', 'text': heading, **brief, 'text_align': 'center',
                 'a11y': {'label': 'Panel settings · ' + title}, 'max_lines': 1, 'overflow': 'ellipsis',
                 'layout': {'height': height, 'shrink': 0},
                 'style': {'background': 'transparent', 'foreground': 'foreground', 'text_role': 'tiny_title' if compact else 'section'}},
                body,
                panel_footer({'kind': 'button', 'id': 'shared_back', 'text': 'Back',
                 'asset': PREFIX + 'icons/arrow-left.png',
                 'layout': {'height': footer or height, 'shrink': 0},
                 'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'tiny_button' if compact or brief_title else 'button'},
                 'events': {'activate': [{'kind': 'back'}]}})]}


def input_capabilities_screen():
    title = 'Input capabilities'
    methods = [('keyboard', 'Keyboard'), ('touch', 'Touchscreen'), ('pointer', 'Mouse or trackpad'),
               ('buttons', 'Physical buttons'), ('encoder', 'Rotary encoder'),
               ('joystick', 'Joystick'), ('gamepad', 'Gamepad')]
    children = []
    for method, label in methods:
        key = f'inputs.{method}'
        mode = f'(settings.{key} ?? "auto")'
        effective = f'(capabilities.input_{method} ?? false)'
        status = (f'{mode} == "auto" ? ({effective} ? "Auto · detected" : "Auto · not detected") : '
                  f'{mode} == "available" ? "Forced on" : "Forced off"')
        status_id = f'input_{method}_status'
        # Focus reveal can include a sibling heading when the pair fits.
        choices = [{'kind':'text','id':status_id,'text':label,'wrap':'word',
                    'bindings':{'text':f'concat("{label} · ", {status})'},
                    'layout':{'height':'auto','basis':{'percent':100},'shrink':0}}]
        for value, caption in [('auto','Auto'), ('available','On'), ('unavailable','Off')]:
            choices.append({'kind':'button', 'text':caption,
                            'id':f'input_{method}' if value=='auto' else f'input_{method}_{value}',
                            'a11y':{'label':label+' · '+caption},
                            'extensions':{'smoothie-control:focus-context':status_id},
                            'enabled_when':f'{mode} != "{value}"',
                            'layout':{'height':40,'grow':1,'basis':0,'min_width':40},
                            'style':{'background':'raised','foreground':'foreground','text_role':'button'},
                            'events':{'activate':[{'kind':'set_setting','key':key,'value':value}]}})
        children.append({'kind':'container','id':f'input_{method}_choices','children':choices,
                         'layout':{'direction':'row','wrap':True,'gap':4,'shrink':0}})
    body = {'kind': 'container', 'id': 'input_list',
            'layout': {'direction': 'column', 'height': 0, 'grow': 1, 'min_height': 0,
                       'gap': 6, 'overflow': 'scroll'}, 'children': children}
    screen = {'schema_version': '0.1', 'id': 'shared-input-capabilities', 'title': title,
              'root': neutral_root(title, body),
              'variants': [{'priority': 20, 'max_width': 319, 'root': neutral_root(title, deepcopy(body), True)},
                           {'priority': 44, 'shape': 'round', 'max_height': 479,
                            'root': neutral_root(title, deepcopy(body), brief_title=True)},
                           {'priority': 45, 'shape': 'round', 'max_height': 359,
                            'root': neutral_root(title, deepcopy(body), True)},
                           {**BAR, 'root': bar_root(title, deepcopy(body))}]}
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

    titles = {'display-settings': 'Display and sound'}
    for name in ('wifi', 'wifi-networks', 'display-settings'):
        screen = yaml.safe_load((project / 'demos/3d-printer' / (name + '.yaml')).read_text())
        # Device preferences also ship in live interfaces. Keep the demo playback flag local.
        screen.get('extensions', {}).pop('smoothie-control:simulated-print', None)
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
            item['root'] = neutral_root(titles.get(name, screen['title']), body, compact, item.get('shape') == 'round')
        if short_round_body is not None:
            screen['variants'].append({'priority': 46, 'shape': 'round', 'max_height': 200,
                                       'root': neutral_root(titles.get(name, screen['title']), short_round_body, True)})
        narrow = next((item for item in screen['variants'] if item.get('priority') == 20), None)
        if narrow is not None and name != 'wifi-networks':
            slim = deepcopy(find_body(narrow['root']) or narrow['root']['children'][1])
            name_motion_above(slim)
            screen['variants'].append({'priority': 21, 'max_width': 319,
                                       'root': neutral_root(titles.get(name, screen['title']), slim, True)})
        short = next((item for item in screen['variants'] if item.get('priority') == 40), None)
        if short is not None:
            screen['variants'].append({**BAR, 'root': bar_root(titles.get(name, screen['title']), deepcopy(find_body(short['root']) or short['root']['children'][1]))})
        screen['id'] = 'shared-' + name
        apply_short_display(screen, icons=PREFIX + "icons/", machine_status=False)
        files[PREFIX + name + '.yaml'] = (encode(screen) + '\n').encode()

    # All admitted installations share one continuously scrollable list.
    count = '(settings.interfaces.count ?? 0)'
    active = '(settings.interfaces.active ?? "")'
    error = '(settings.interfaces.error ?? "")'
    loading = '(settings.interfaces.loading ?? "")'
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
                         'text': '', 'visible_when': f'{visible} && ({slot}.description ?? "") != "" && {slot}.description != {name}',
                         'bindings': {'text': f'{slot}.description ?? ""'}, 'wrap': 'word',
                         'layout': {'height': 'auto', 'shrink': 0},
                         'style': {'foreground': 'muted', 'text_role': 'caption'}})
        # The folder matters only to tell two copies of one interface apart; the list sorts them next to each other.
        others = [f'settings.interfaces.entries.{other}' for other in (index - 1, index + 1) if 0 <= other < 64]
        same = ' || '.join(f'(({slot}.title ?? "") != "" && ({other}.title ?? "") == {slot}.title)' for other in others)
        children.append({'kind': 'text', 'id': f'shared_interface_installation_{index}',
                         'text': '', 'visible_when': f'{visible} && ({same})',
                         'bindings': {'text': f'{slot}.id ?? ""'}, 'wrap': 'char',
                         'layout': {'height': 'auto', 'shrink': 0},
                         'a11y': {'label': 'Installation folder'},
                         'style': {'foreground': 'muted', 'text_role': 'caption'}})
    body = {'kind': 'container', 'id': 'shared_interfaces', 'children': children,
            'enabled_when': f'{loading} == ""',
            'layout': {'direction': 'column', 'grow': 1, 'overflow': 'scroll', 'gap': 4}}
    screen = {'schema_version': '0.1', 'id': 'shared-interfaces', 'title': 'Choose interface',
              'root': neutral_root('Interfaces', body, True, footer=36)}
    # Keep the active installation or pending choice in the fixed title while scrolling.
    # The title names the interface, not its folder; only the first entries are searched to keep the expression short.
    pending = loading
    for index in reversed(range(12)):
        slot = f'settings.interfaces.entries.{index}'
        pending = f'(({slot}.id ?? "") == {loading} && ({slot}.title ?? "") != "" ? {slot}.title : {pending})'
    screen['root']['children'][0].update(max_lines=1,overflow='ellipsis',bindings={'text':(
        f'{loading} != "" ? concat("Loading ", {pending}, "…") : '
        '"Interfaces"')})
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
              'root': neutral_root('Screen storage', body),
              'variants': [{'priority': 20, 'max_width': 319, 'root': neutral_root('Screen storage', deepcopy(body), True)},
                           {'priority': 40, 'max_height': 200, 'root': neutral_root('Screen storage', deepcopy(body), True)},
                           {'priority': 45, 'shape': 'round', 'max_height': 479, 'root': neutral_root('Screen storage', deepcopy(body), True)},
                           {**BAR, 'root': bar_root('Screen storage', deepcopy(body))}]}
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
