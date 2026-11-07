"""Author the common device library once; package inventories pin these bytes.

The existing Wi-Fi authoring output supplies the established settings/network
controls. Only its content area is reused: machine-specific chrome is removed.
No files are written on import.
"""
from copy import deepcopy
from pathlib import Path
import json
import yaml

PREFIX = 'shared/device-v1/responsive/'
FAMILIES = ['demo', 'universal', 'printer', 'cnc', 'laser', 'plotter', 'lathe',
            'marlin', 'smoothie-glcd', 'prusa', 'universal-small', 'universal-large']


def encode(value, indent=0):
    """Use the same restricted block YAML subset as the machine authoring tool."""
    pad = ' ' * indent
    if isinstance(value, dict):
        return '\n'.join(pad + str(key) + (':\n' + encode(item, indent + 2)
                        if isinstance(item, (dict, list)) and item
                        else ': ' + json.dumps(item, ensure_ascii=False))
                        for key, item in value.items())
    if isinstance(value, list):
        return '\n'.join(pad + '-\n' + encode(item, indent + 2) for item in value)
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


def neutral_root(title, body, compact=False):
    """Keep device controls and a real stack Back, without machine navigation."""
    height = 28 if compact else 44
    return {'kind': 'container', 'id': 'shared_root',
            'layout': {'direction': 'column', 'width': {'percent': 100},
                       'height': {'percent': 100}, 'padding': 6 if compact else 12, 'gap': 6},
            'style': {'background': 'background'}, 'children': [
                {'kind': 'text', 'id': 'shared_title', 'text': title,
                 'layout': {'height': height, 'shrink': 0},
                 'style': {'foreground': 'foreground', 'text_role': 'section'}},
                body,
                {'kind': 'button', 'id': 'shared_back', 'text': 'Back',
                 'layout': {'height': height, 'shrink': 0},
                 'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'button'},
                 'events': {'activate': [{'kind': 'back'}]}}]}



def rewrite_network_paging(body):
    """Page at most sixteen native host scan entries; sparse results never create empty pages.

    Each original geometry keeps its visible row capacity. Fixed source-index
    buttons preserve sparse lists without a filter function. Rank among nonempty
    SSIDs selects which entries belong to the normalized page after every host-root update.
    """
    children = body.get('children', [])
    slots = [node for node in children if node.get('id', '').startswith('network_slot_')]
    if not slots:
        raise ValueError('Wi-Fi network row capacity missing')
    capacity = len(slots)
    valid = [f'(network.networks.{index}.ssid??"")!=""' for index in range(16)]
    terms = [f'({expression}?1:0)' for expression in valid]
    count = '('+'+'.join(terms)+')'
    pages = f'max(1, floor(({count}+{capacity - 1})/{capacity}))'
    page = f'mod(max(0, floor(screen.page??0)), {pages})'
    rows = []
    for index in range(16):
        row = deepcopy(slots[0])
        row['id'] = f'network_slot_{index}'
        ssid = f'(network.networks.{index}.ssid??"")'
        secure = f'(network.networks.{index}.secure??false)'
        rank = '('+'+'.join(terms[:index])+')' if index else '0'
        row['bindings'] = {'text': f'concat({ssid}, "  ", fmt(network.networks.{index}.rssi??0, 0), " dBm", {secure}?" *":"")'}
        row['visible_when'] = f'({valid[index]})&&floor({rank}/{capacity})=={page}'
        for action in row.get('events', {}).get('activate', []):
            if action.get('key') == 'wifi.ssid':
                action['value_expr'] = ssid
            elif action.get('key') == 'wifi.password':
                action['if'] = f'{secure}==false'
        rows.append(row)
    rewritten = []
    for node in children:
        identifier = node.get('id', '')
        if identifier.startswith('network_slot_'):
            if node is slots[0]:
                rewritten.extend(rows)
            continue
        if identifier == 'networks_more':
            node['events']['activate'][0]['value']['expr'] = f'mod({page}+1, {pages})'
            node['bindings']['text'] = f'concat("More networks ", fmt({page}+1, 0), "/", fmt({pages}, 0), "  (* = password)")'
            node['visible_when'] = f'{count} > {capacity}'
        elif identifier == 'networks_empty':
            node['visible_when'] = f'(network.scanning??false)==false&&{count}==0'
        rewritten.append(node)
    body['children'] = rewritten


def build_library(project):
    """Return logical paths and exact bytes for a geometry-neutral responsive set."""
    files = {}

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

    for name in ('wifi', 'wifi-networks'):
        screen = yaml.safe_load((project / 'demos/3d-printer' / (name + '.yaml')).read_text())
        for item in [screen] + screen.get('variants', []):
            body = find_body(item['root'])
            if body is None:
                raise ValueError('Wi-Fi content region missing')
            if name == 'wifi-networks':
                rewrite_network_paging(body)
            rewrite(body)
            compact = item.get('max_width', 10000) < 320 or item.get('max_height', 10000) <= 200
            item['root'] = neutral_root(screen['title'], body, compact)
        screen['id'] = 'shared-' + name
        files[PREFIX + name + '.yaml'] = (encode(screen) + '\n').encode()

    # Three visible rows page through the host-discovered installation catalogue.
    count = '(settings.interfaces.count ?? 0)'
    pages = f'max(1, floor(({count} + 2) / 3))'
    page = f'mod(max(0, floor(screen.interface_page ?? 0)), {pages})'
    children = [{'kind': 'text', 'id': 'shared_interface_empty', 'text': 'No installed interfaces',
                 'visible_when': f'{count} == 0', 'layout': {'height': 36, 'shrink': 0}}]
    for index in range(64):
        slot = f'settings.interfaces.entries.{index}'
        visible = f'{index} < {count} && floor({index} / 3) == {page}'
        children.append({'kind': 'button', 'id': f'shared_interface_{index}', 'text': 'Interface',
                         'visible_when': visible,
                         'bindings': {'text': f'{slot}.title ?? ""'},
                         'layout': {'height': 36, 'shrink': 0},
                         'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'button'},
                         'events': {'activate': [{'kind': 'set_setting', 'key': 'interface.select',
                                                  'value_expr': f'{slot}.id ?? ""'}]}})
        children.append({'kind': 'text', 'id': f'shared_interface_description_{index}',
                         'text': '', 'visible_when': visible,
                         'bindings': {'text': f'{slot}.description ?? ""'}, 'wrap': 'word',
                         'layout': {'height': 'auto', 'shrink': 0},
                         'style': {'foreground': 'muted', 'text_role': 'caption'}})
    children.append({'kind': 'button', 'id': 'shared_interface_more', 'text': 'More interfaces',
                     'visible_when': f'{count} > 3', 'layout': {'height': 32, 'shrink': 0},
                     'events': {'activate': [{'kind': 'set_state', 'scope': 'screen',
                                              'key': 'interface_page', 'value': {'expr': f'mod({page} + 1, {pages})'}}]}})
    body = {'kind': 'container', 'id': 'shared_interfaces', 'children': children,
            'layout': {'direction': 'column', 'grow': 1, 'overflow': 'scroll', 'gap': 4}}
    screen = {'schema_version': '0.1', 'id': 'shared-interfaces', 'title': 'Choose interface',
              'root': neutral_root('Interfaces', body, True)}
    files[PREFIX + 'interfaces.yaml'] = (encode(screen) + '\n').encode()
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
    print(json.dumps({'type': 'result', 'library': 'device-v1', 'geometry': 'responsive'}))


if __name__ == '__main__':
    main()
