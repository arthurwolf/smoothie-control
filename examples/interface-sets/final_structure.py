"""Last structural pass over a finished screen: what stays in view and which control leads.

It runs after the layout refinements and the button sizing, which address nodes by generated id,
so moving or adding a node here cannot detach either of them.
"""
from copy import deepcopy
import re

from final_pages import finish_pages
from final_text import ACTIVE_JOB, LABELS, job_tile_text

_NO_Y = ('machine.interface_profile.lathe == true && !((machine.interface_profile.printer ?? false) || '
         '(machine.interface_profile.cnc ?? false) || (machine.interface_profile.laser ?? false) || '
         '(machine.interface_profile.plotter ?? false))')
_EXTRA_AXES = ('A position', 'B position', 'C position')


def _walk(node):
    yield node
    for child in node.get('children', []):
        yield from _walk(child)


def _both(first, second):
    return f'({first}) && ({second})' if first else second


def _opens(node, page):
    """True for a button that navigates to one page."""
    return node.get('kind') == 'button' and any(
        action.get('kind') == 'navigate' and str(action.get('target', '')).rsplit('/', 1)[-1] == page + '.yaml'
        for action in (node.get('events') or {}).get('activate', []))


def _turning_has_no_xy(root):
    """A turning machine moves in X and Z: no XY map, and the two axes carry their usual names."""
    for node in _walk(root):
        if _opens(node, 'absolute-move'):
            node['visible_when'] = _both(node.get('visible_when'), f'!(({_NO_Y}) ?? false)')
        for label, name in (('Jog X', 'X · Radial'), ('Jog Z', 'Z · Longitudinal')):
            if node.get('kind') == 'button' and node.get('text') == label and not (node.get('bindings') or {}).get('text'):
                node['bindings'] = {**(node.get('bindings') or {}),
                                    'text': f'(({_NO_Y}) ?? false) ? "{name}" : "{label}"'}


def _radial_steps(root):
    """The slot of the XY wheel holds the steps of X on a machine without Y."""
    for slot in _walk(root):
        children = slot.get('children', [])
        if len(children) != 2 or not any(node.get('id') == 'motion_xy_wheel' for node in _walk(children[0])):
            continue
        steps = {'kind': 'axis_jog_steps', 'id': 'motion_x_steps', 'label': 'X', 'feed_rate': 300,
                 'bindings': {'axis': '(machine.configured_axes.X ?? "x")'}, 'layout': {'shrink': 0, 'basis': 132, 'min_height': 96},
                 'visible_when': f'({_NO_Y}) ?? false', 'a11y': {'label': 'X jog steps'}}
        title = deepcopy(children[1])
        title.update(id='motion_x_title', text='X · Radial', visible_when=f'({_NO_Y}) ?? false', text_align='center')
        title.pop('bindings', None)
        children[1]['visible_when'] = _both(children[1].get('visible_when'), f'!(({_NO_Y}) ?? false)')
        slot['children'] = [children[0], title, steps, children[1]]


def _lead_with_distance(root):
    """Exact entry: value and action share the main row. Steps fill the page. Links stay one row high."""
    for node in _walk(root):
        children = node.get('children', [])
        if len(children) == 3 and children[1].get('kind') == 'number_input' and children[2].get('text') == 'Move by distance':
            heading, editor, move = children
            row = {'kind': 'container', 'id': editor['id'] + '_row', 'children': [editor, move],
                   'layout': {'direction': 'row', 'align': 'stretch', 'gap': 6, 'grow': 1, 'basis': 40,
                              'min_height': 40, 'max_height': 160, 'shrink': 0},
                   'style': {'background': 'transparent'}}
            for control in (editor, move):
                control['layout'] = {'grow': 1, 'basis': 0, 'min_width': 0, 'shrink': 0}
            move['text'] = 'Move'
            move['a11y'] = {**(move.get('a11y') or {}), 'label': 'Move by distance'}
            move.update(text_align='center')
            node['children'] = [heading, row]
            node['layout'].update(grow=3)
            node['layout'].pop('height', None)
        link = _opens(node, 'homing') or _opens(node, 'preferences') or node.get('text') == 'Draft preset'
        if link or node.get('id') == 'jog-shortcuts':
            layout = node['layout']
            if isinstance(layout.get('max_height'), (int, float)):
                layout['max_height'] = max(56, layout.get('min_height', 0))


def _pack_readouts(root):
    """Axes most machines lack no longer push the door or the spindle below the fold."""
    for grid in _walk(root):
        rows = grid.get('children', [])
        if not rows or not all(str(row.get('id', '')).startswith('prow') for row in rows):
            continue
        tiles = [tile for row in rows for tile in row.get('children', [])]
        captions = [(tile.get('children') or [{}])[0].get('text') for tile in tiles]
        if 'X position' not in captions:
            continue
        columns = max(len(row['children']) for row in rows)
        common = [tile for tile, caption in zip(tiles, captions) if caption not in _EXTRA_AXES]
        extra = [tile for tile, caption in zip(tiles, captions) if caption in _EXTRA_AXES]
        packed = [group[start:start + columns] for group in (common, extra) for start in range(0, len(group), columns)]
        rebuilt = []
        for index, group in enumerate(packed):
            row = deepcopy({key: value for key, value in rows[0].items() if key not in ('children', 'visible_when')})
            row.update(id=rows[index]['id'] if index < len(rows) else f'{rows[0]["id"]}-{index}', children=group)
            gates = [tile.get('visible_when') for tile in group]
            if all(gates):
                row['visible_when'] = ' || '.join(f'({gate})' for gate in gates)
            rebuilt.append(row)
        grid['children'] = rebuilt
        # Only visible rows take height; the spare height belongs to the destinations above.
        for field in ('basis', 'min_height', 'max_height', 'grow'):
            grid['layout'].pop(field, None)


def _job_replaces_file(root):
    """Choosing a file is not possible during a job, so that tile leads back to the job."""
    for node in _walk(root):
        children = node.get('children', [])
        for index, child in enumerate(children):
            if child.get('kind') != 'button' or child.get('text') != 'Choose file':
                continue
            job = deepcopy(child)
            job.update(id=child['id'] + '-job', text='Job', asset='shared/icons/list-details.png')
            job['bindings'] = {**(job.get('bindings') or {}), 'text': job_tile_text('Job')}
            job['events'] = {'activate': [{'kind': 'navigate', 'target': 'job.yaml', 'mode': 'push'}]}
            job['a11y'] = {**(job.get('a11y') or {}), 'label': 'Current job'}
            job['visible_when'] = _both(child.get('visible_when'), ACTIVE_JOB)
            child['visible_when'] = _both(child.get('visible_when'), f'!({ACTIVE_JOB})')
            children.insert(index + 1, job)
            break


def _readable_watch_tiles(root):
    """On the 256 x 144 screen a tile needs two text lines; the two buttons give the height up."""
    for node in _walk(root):
        if node.get('id') == 'watch-actions':
            node['layout'].update(basis=22, min_height=22)
            for button in node['children']:
                button['layout']['height'] = 22
        captions = [(tile.get('children') or [{}])[0].get('text') for tile in node.get('children', [])]
        if captions[:2] == ['Job state', 'Progress']:
            for tile in node['children']:
                tile['layout']['padding'] = {'top': 0, 'right': 6, 'bottom': 0, 'left': 6}
            node['layout'].update(basis=30, min_height=30, max_height=36)
        if captions == [None] and [child.get('id', '')[:4] for child in node.get('children', [])] == ['prow']:
            node['layout'].update(basis=30, min_height=30, max_height=36)


_ROLE_SIZES = ('tiny_button', 'caption', 'body', 'compact_title', 'button')
_PIXELS, _ICON = 'smoothie:font-size', 'smoothie:icon-size'


def _one_label_size(root):
    """Neighbouring menu tiles share one label size: the size that also fits the longest label."""
    for grid in _walk(root):
        rows = [row for row in grid.get('children', []) if str(row.get('id', '')).startswith('prow')]
        tiles = [tile for row in rows for tile in row.get('children', []) if tile.get('kind') == 'button']
        measured = [tile for tile in tiles if _PIXELS in (tile.get('extensions') or {})]
        if measured and len({tile['extensions'][_PIXELS] for tile in measured} | {len(measured), len(tiles)}) > 1:
            least = min(measured, key=lambda tile: tile['extensions'][_PIXELS])
            if len(measured) * 2 >= len(tiles):
                for tile in tiles:
                    extensions = tile.setdefault('extensions', {})
                    extensions.update({key: least['extensions'][key] for key in (_PIXELS, _ICON) if key in least['extensions']})
                    tile['style']['text_role'] = least['style']['text_role']
                continue
        roles = {(tile.get('style') or {}).get('text_role') for tile in tiles}
        if len(roles) > 1 and roles <= set(_ROLE_SIZES):
            smallest = min(roles, key=_ROLE_SIZES.index)
            for tile in tiles:
                tile['style']['text_role'] = smallest


def finish_structure(screen, key, family):
    for variant in (screen, *screen.get('variants', [])):
        root = variant['root']
        for node in _walk(root):
            if not (node.get('bindings') or {}).get('text'):
                node.update({'text': LABELS[node['kind'], node['text']]} if (node.get('kind'), node.get('text')) in LABELS else {})
        _turning_has_no_xy(root)
        _one_label_size(root)
        if key == 'motion':
            _radial_steps(root)
        if key == 'jog-axis':
            _lead_with_distance(root)
        if key == 'home':
            _pack_readouts(root)
            _job_replaces_file(root)
            if variant.get('max_height') == 159:
                _readable_watch_tiles(root)
    # Choosing the lathe interface declares the machine, even when its configuration does not.
    finish_pages(screen, key, 'true' if family == 'lathe' else _NO_Y)
    for variant in (screen, *screen.get('variants', [])):
        root = variant['root']
        _job_progress(root)
        if key in ('override-adjust', 'output-setpoint'):
            _draft_ranges(root, variant, key)


_RANGE_LABELS = {
    'operator_feed_percent': 'Feed %',
    'operator_flow_percent': 'Flow %',
    'operator_speed_percent': 'Speed %',
    'operator_fan_value': 'Fan %',
    'operator_spindle_value': 'Spindle RPM',
    'operator_spindle_normalized_value': 'Spindle 0–1',
}


def _draft_ranges(root, variant, page):
    """Provide coarse adjustment alongside exact entry. Only Apply can submit the draft."""
    # A track pushes Apply below the visible area on short setpoint pages.
    height = variant.get('max_height', 10000)
    if height < 160 or (page == 'output-setpoint' and height <= 240):
        return
    short = height <= 240
    for group in _walk(root):
        children = group.get('children', [])
        for index, row in enumerate(children):
            ranges = []
            for field in row.get('children', []):
                key = field.get('id')
                if field['kind'] != 'number_input' or key not in _RANGE_LABELS:
                    continue
                # Preserve the typed value and the increment buttons as the non-drag path.
                binding = 'range_' + key
                slider = {name: field[name] for name in ('min', 'max', 'step', 'bindings', 'visible_when')}
                slider.update(kind='slider', id=binding, bind=binding, label=_RANGE_LABELS[key],
                              variant='tonal', size='small', show_label=False, show_value=False,
                              layout={'height': 28 if short else 40, 'shrink': 0},
                              events={'change': [{'kind': 'set_state', 'scope': 'session', 'key': key,
                                                  'value': {'expr': 'screen.' + binding}}]})
                ranges.append(slider)
            if ranges:
                children[index + 1:index + 1] = ranges
                break


def _job_progress(root):
    """Keep the text readout. Unknown telemetry must not appear as zero completion."""
    for group in _walk(root):
        children = group.get('children', [])
        if len(children) != 2 or children[1]['kind'] != 'text':
            continue
        value = children[1]
        if 'machine.job.percent.value' not in value.get('bindings', {}).get('text', ''):
            continue
        layout = {'height': 6, 'shrink': 0}
        if group.get('layout', {}).get('direction') == 'row':
            layout.update(width=40)
        else:
            # Keep the existing tile height next to elapsed and remaining times.
            box = group['layout']
            padding = box.get('padding', 0)
            if isinstance(padding, (float, int)):
                padding = dict.fromkeys(('top', 'bottom', 'left', 'right'), padding)
            gap = box.get('gap', 0)
            space = padding.get('top', 0) + padding.get('bottom', 0) + gap
            if space < 3:
                continue
            layout['height'] = min(6, max(3, space // 2))
            new_gap = min(gap // 2, (space - layout['height']) // 2)
            inset = (space - layout['height'] - 2 * new_gap) / 2
            box.update(gap=new_gap, padding={**padding, 'top': inset, 'bottom': inset})
        children.append({
            'id': value['id'] + '-progress', 'kind': 'progress', 'min': 0, 'max': 100, 'value': 0,
            'bindings': {'value': 'machine.job.percent.value ?? 0'},
            'visible_when': '(machine.job.percent.validity ?? "") == "known" && machine.job.percent.value != null'
                            ' && machine.job.percent.value >= 0 && machine.job.percent.value <= 100',
            'layout': layout, 'style': {'background': 'raised', 'foreground': 'accent', 'radius': 3},
            'a11y': {'label': 'Job progress'},
        })
