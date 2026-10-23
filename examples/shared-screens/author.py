"""Author the common device library once; package inventories pin these bytes.

The demo's per-size Wi-Fi files supply the established settings/network controls. Only their
content area is reused: machine-specific chrome is removed. Each size class of the demo becomes
one flat shared file (`wifi.rect-480x320.yaml`, ...) plus the manifest `screens` entries that
tell a host which file to pick (contracts/spec/per-size-screens-v0.1.md). The shared Back button
is a build-time fragment resolved per size by tools/screen_build.py. No files are written on import.
"""
from copy import deepcopy
from pathlib import Path
import json
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools import screen_build as SB  # noqa: E402

PREFIX = 'shared/device-v1/responsive/'
FAMILIES = ['demo', 'universal', 'printer', 'cnc', 'laser', 'plotter', 'lathe',
            'marlin', 'smoothie-glcd', 'prusa', 'universal-small', 'universal-large']


def find_body(node):
    """Find the established content region even when a wide sidebar wraps it."""
    if node.get('id') == 'n4':
        return deepcopy(node)
    for child in node.get('children', []):
        result = find_body(child)
        if result is not None:
            return result
    return None


def shared_back(compact=False):
    """The shared Back button: 28 px on the tiny panel, 44 px elsewhere."""
    height = 28 if compact else 44
    return {'kind': 'button', 'id': 'shared_back', 'text': 'Back',
            'layout': {'height': height, 'shrink': 0},
            'style': {'background': 'raised', 'foreground': 'foreground', 'text_role': 'button'},
            'events': {'activate': [{'kind': 'back'}]}}


def neutral_root(title, body, compact=False, back=None):
    """Keep device controls and a real stack Back, without machine navigation.

    `back` is the node placed last; the library passes a build-time include entry instead of the node."""
    height = 28 if compact else 44
    return {'kind': 'container', 'id': 'shared_root',
            'layout': {'direction': 'column', 'width': {'percent': 100},
                       'height': {'percent': 100}, 'padding': 6 if compact else 12, 'gap': 6},
            'style': {'background': 'background'}, 'children': [
                {'kind': 'text', 'id': 'shared_title', 'text': title,
                 'layout': {'height': height, 'shrink': 0},
                 'style': {'foreground': 'foreground', 'text_role': 'section'}},
                body,
                back if back is not None else shared_back(compact)]}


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


def size_suffix(shape, size):
    return '' if shape is None else '.' + shape + '-' + 'x'.join(str(part) for part in size)


def demo_size_files(project, name):
    """The demo's per-size files of one screen: [(shape, size, parsed document)] in selection-neutral order."""
    found = []
    for path in sorted((project / 'demos/3d-printer').glob('*.yaml')):
        try:
            info = SB.parse_name(path.name)
        except SB.BuildError:
            continue
        if info['logical'] == name + '.yaml':
            found.append((info['shape'], info['size'], SB.load_restricted(path.read_bytes(), path.name)))
    if not found:
        raise ValueError('demo screen ' + name + ' has no files; run demos/3d-printer/source/author.py first')
    return found


def build_library(project):
    """Return (files, screens): logical/concrete paths with exact bytes, and the manifest `screens` entries."""
    files = {}
    source = {}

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

    demo = {name: demo_size_files(project, name) for name in ('wifi', 'wifi-networks')}
    sizes = [(shape, size) for shape, size, _ in demo['wifi']]
    rounds = sorted(size for shape, size in sizes if shape == 'round')
    for shape, size in sizes:
        # round-240 fits every larger round viewport, so one round fragment serves all round files.
        anchor = ('round', rounds[0]) if shape == 'round' else (shape, size)
        compact = (shape, size) == ('rect', (320, 200))
        source['parts/shared_back' + size_suffix(*anchor) + '.yaml'] = SB.dump_yaml({'nodes': [shared_back(compact)]}).decode()
    for name, items in demo.items():
        if [(shape, size) for shape, size, _ in items] != sizes:
            raise ValueError('demo Wi-Fi screens do not ship the same size classes')
        for shape, size, screen in items:
            body = find_body(screen['root'])
            if body is None:
                raise ValueError('Wi-Fi content region missing')
            if name == 'wifi-networks':
                rewrite_network_paging(body)
            rewrite(body)
            compact = (shape, size) == ('rect', (320, 200))
            screen['root'] = neutral_root(screen['title'], body, compact, {'include': 'parts/shared_back'})
            screen['id'] = 'shared-' + name
            screen.pop('variants', None)
            source[name + size_suffix(shape, size) + '.yaml'] = SB.dump_yaml(screen).decode()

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
              'root': neutral_root('Interfaces', body, True, {'include': 'parts/shared_back_compact'})}
    source['interfaces.yaml'] = SB.dump_yaml(screen).decode()
    source['parts/shared_back_compact.yaml'] = SB.dump_yaml({'nodes': [shared_back(True)]}).decode()
    built = SB.build(source)
    for path, data in built.files.items():
        files[PREFIX + path] = data
    files[PREFIX + 'icons/LICENSE.txt'] = (project / 'demos/3d-printer/icons/LICENSE.txt').read_bytes()
    screens = [{'logical': PREFIX + entry['logical'],
                'files': [dict(item, path=PREFIX + item['path']) for item in entry['files']]} for entry in built.screens]
    return files, screens


def main():
    """Write exactly the authored library members beneath this shared location."""
    project = Path(__file__).resolve().parents[2]
    files, _ = build_library(project)
    library = Path(__file__).resolve().parent / PREFIX.removeprefix('shared/')
    expected = {Path(__file__).resolve().parent / path.removeprefix('shared/') for path in files}
    for stale in sorted(library.glob('*.yaml')):
        if stale not in expected:
            stale.unlink()  # screen files of an earlier size-class set
    for path, data in files.items():
        target = Path(__file__).resolve().parent / path.removeprefix('shared/')
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
    print(json.dumps({'type': 'result', 'library': 'device-v1', 'geometry': 'responsive'}))


if __name__ == '__main__':
    main()
