# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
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
        _observation_components(root, key, variant, family)
        if key == 'job' and (variant is screen or family == 'universal-large'):
            if (variant is screen and family not in ('universal-large', 'universal-small')
                    and 'smoothie-control:route-alias' not in screen.get('extensions', {})):
                # The combined countdown pushes Cancel below the fold on square panels.
                short = deepcopy(root)
                _playback_toolbar(short, compact=True)
                _reported_elapsed_clock(short)
                screen['variants'].append(dict(shape='rect', min_width=320, min_height=241,
                                               max_height=399, priority=1, root=short))
            _playback_toolbar(root, compact=family == 'universal-small')
            _reported_elapsed_clock(root)
        if key == 'run-printer':
            _monitor_readings(root, clock=variant is screen and family != 'universal-small')
        if key in ('run-printer', 'run-laser', 'run-plotter', 'run-lathe', 'run-cnc'):
            _monitor_controls(root, variant)
        if key == 'preferences':
            _exact_preset(root, variant)
        if key == 'settings' and variant.get('min_width', 0) >= 700:
            _settings_sections(root, sidebar=family == 'universal-large')
        if key == 'jog-axis' and variant.get('min_width') == 640 and variant.get('max_height') == 172:
            _inline_jog_distance(root)
        if key == 'jobs':
            _folder_controls(root)
        if key == 'absolute-move':
            _target_labels(root)
            if variant is screen and family != 'universal-large':
                _wrap_map_controls(root)
        if key == 'spindle':
            _spindle_rows(root, variant)
        if key == 'console':
            _console_review(root)
        if key in _DEVICE_LISTS:
            _device_list_status(root, key, variant, compact=(
                variant is screen and key in ('fans', 'switches') and family != 'universal-large'))
        if key == 'heaters' and variant.get('max_height', 9999) > 240:
            _heater_cards(root)
        if key in ('coordinate-system', 'zero-work-origin') or key.startswith(('coordinate-g59-', 'zero-g59-')):
            _work_system_readback(root, variant)
            if key.startswith('zero-') and family != 'universal-large':
                _origin_context(root, variant, turning=family == 'lathe')
        if key in ('override-adjust', 'output-setpoint'):
            _draft_ranges(root, variant, key)
        if key == 'output-setpoint' and family != 'universal-large':
            _compact_setpoint(root)
        if variant.get('shape') == 'round' and variant.get('min_width', 0) >= 320:
            _round_monitor_progress(root)
        if key == 'run-laser':
            _laser_level(root, variant, family == 'universal-large')
        if key == 'home' and family in ('laser', 'universal', 'universal-small'):
            _home_door(root, variant, family)
        if key in ('home', 'job-review', 'run-laser', 'laser-material', 'alarms'):
            _door_indicator(root, home=key == 'home')
        if family == 'universal-large':
            _workspace_status(root)
        if key in ('run-printer', 'run-laser', 'run-plotter', 'run-lathe', 'run-cnc'):
            # The unnamed job branch must leave room for the filename warning and Pause.
            if family == 'universal-large':
                _job_countdown(root, playback=True, monitor=True)
                _reported_elapsed_clock(root)
            elif variant is screen:
                tall = deepcopy(root)
                if _job_countdown(tall, playback=True, monitor=True):
                    _reported_elapsed_clock(tall)
                    screen['variants'].append(dict(priority=1, shape='rect', min_width=320,
                                                   min_height=320, root=tall))


def _workspace_status(root):
    """Keep the navigation links fixed as a time estimate arrives or expires."""
    for rail in _walk(root):
        items = rail.get('children', [])
        if len(items) != 7 or not all(item['kind'] == 'menu_link' for item in items[3:]):
            continue
        state, file, progress = items[:3]
        if [item['children'][0].get('text') for item in items[:3]] != ['State', 'File', 'Progress (%)']:
            continue
        rail['layout']['gap'] = 1
        for reading in (state, file):
            reading['layout']['padding'] = dict(left=6, right=6, top=0, bottom=0)
            reading['children'][0]['layout']['basis'] = 40
        # Measure long paths at the final width, including paths without spaces.
        width = rail['layout']['width'] - 12 - file['layout']['gap'] - 40
        file['children'][1].update(wrap='char', layout=dict(shrink=0, width=width, height='auto'))
        label, value, bar = progress['children']
        progress['layout'].update(direction='column', grow=1, basis=0, gap=2, padding=2, justify='center')
        bar['layout']['width'] = 80
        for text in (label, value):
            text['layout'].pop('basis', None)
            text['layout'].pop('grow', None)
            text['text_align'] = 'center'
        countdown = dict(kind='time_remaining', id='rail_countdown', label='Time left', size='small',
                         visible_when=_known_durations(), layout=dict(width=148, shrink=0, padding=2))
        items[2] = dict(kind='container', id='rail_times', children=[progress, countdown],
                        layout=dict(direction='row', height=68, gap=6, align='stretch', shrink=0,
                                    padding=dict(top=0, bottom=0, left=2, right=4)))
        items.insert(3, dict(id='workspace_divider', kind='divider', size='small',
                             layout=dict(height=1, shrink=0)))
        return


def _home_door(root, variant, family):
    """Keep the enclosure reading in the status area without displacing the machine state."""
    compact = family != 'laser' and (variant.get('max_width') == 319 or variant.get('max_height') == 159)
    if compact:
        reading = dict(kind='text', id='home_door', text='Door', text_align='center',
                       bindings={'text': 'concat("Door ", text(machine.door))'},
                       layout={'shrink': 0}, style={'foreground': 'foreground', 'background': 'transparent'})
        gate = ('machine.interface_profile.laser == true && '
                '((machine.door ?? "") == "open" || (machine.door ?? "") == "closed")')
    else:
        row = next((node for node in _walk(root) if len(node.get('children', [])) == 1
                    and any(item.get('text') == 'Door' for item in node['children'][0].get('children', []))), None)
        if not row:
            return
        tile = row['children'][0]
        reading = tile['children'][1]
        reading['bindings']['text'] = 'concat("Door ", text(machine.door ?? "No reading"))'
        reading['text_align'] = 'center'
        reading['layout'] = {'shrink': 0}
        grid = next(node for node in _walk(root) if row in node.get('children', []))
        grid['children'].remove(row)
        # A long state and the door value cannot share the narrow top chord.
        caption = next(node for node in _walk(root) if node.get('text') == 'MACHINE STATE')
        reading['style']['text_role'] = caption['style']['text_role']
        caption.clear()
        caption.update(reading)
        return
    state = next(node for node in _walk(root) if 'machine.machine_state' in node.get('bindings', {}).get('text', ''))
    label = state.copy()
    label['layout'] = {'grow': 1, 'basis': 0, 'min_width': 0}
    reading['style']['text_role'] = label['style']['text_role']
    door = dict(kind='container', id='home_enclosure', layout={'shrink': 0},
                style={'background': 'transparent'}, children=[reading])
    door['visible_when'] = gate
    state.clear()
    state.update(kind='container', id='home_state', style={'background': 'transparent'},
                 layout={'direction': 'row', 'align': 'center', 'gap': 4, 'shrink': 0}, children=[label, door])


def _door_indicator(root, *, home):
    """Mark reported door openings without implying an interlock or a safe state."""
    for node in list(_walk(root)):
        if node['kind'] != 'text' or 'machine.door' not in node.get('bindings', {}).get('text', ''):
            continue
        reading = node.copy()
        identity = reading['id']
        lamp = dict(kind='status_led', id=identity + '_door_light', size='small', tone='warning',
                    a11y=dict(label='Door open'), bindings={'on': '(machine.door ?? "") == "open"'},
                    visible_when='(machine.door ?? "") == "open" || (machine.door ?? "") == "closed"')
        layout = dict(direction='row', gap=4, align='center', shrink=0)
        if reading.get('text_align') == 'center':
            layout['justify'] = 'center'
        else:
            reading['layout'].update(grow=1, basis=0, min_width=0)
        node.clear()
        node.update(kind='container', id=identity + '_door_state', layout=layout, children=[lamp, reading])
        if home and reading['bindings']['text'].startswith('concat("Door "'):
            node['style'] = {'background': 'transparent'}


def _laser_level(root, variant, workspace):
    """The laser observation is a percentage, separate from the adjustable scale."""
    valid = ('(machine.laser.power.validity ?? "") == "known" && '
             '(machine.laser.power.unit ?? "") == "percent" && '
             '(machine.laser.power.value ?? -1) >= 0 && machine.laser.power.value <= 100')
    for tile in _walk(root):
        children = tile.get('children', [])
        if len(children) != 2 or children[0].get('text') != 'Laser observation':
            continue
        caption, reading = children
        caption['text'] = 'Laser power' if workspace else 'Power'
        reading['bindings']['text'] = (
            f'{valid} ? concat(text(machine.laser.power.value), " %") : '
            '(machine.laser.power.validity ?? "") == "stale" ? "Stale" : "No reading"')
        level = dict(id='laser_level', size='small', show_value=False, visible_when=valid,
                     a11y=dict(label='Laser power in percent'), bindings=dict(value='machine.laser.power.value ?? 0'))
        if workspace:
            tile['layout'].update(direction='row', align='center', gap=4)
            tile['children'] = [
                dict(kind='gauge', layout=dict(width=32, height=32, shrink=0), **level),
                dict(kind='container', id='laser_reading', children=children, layout=dict(min_width=0, grow=1)),
            ]
        elif variant.get('max_height', 9999) > 240:
            children.append(dict(kind='meter', **level))
        return


def _round_monitor_progress(root):
    """Keep the exact percentage beside the ring in two-column monitor tiles."""
    for tile in _walk(root):
        children = tile.get('children', [])
        if len(children) != 3 or tile.get('layout', {}).get('basis') != {'percent': 45}:
            continue
        caption, reading, bar = children
        if bar['kind'] != 'progress' or bar.get('bindings', {}).get('value') != 'machine.job.percent.value ?? 0':
            continue
        valid = f'({bar["visible_when"]}) && (machine.job.percent.unit ?? "") == "percent"'
        reading['bindings']['text'] = (f'{valid} ? concat(text(machine.job.percent.value), " %") : '
                                       '(machine.job.percent.validity ?? "") == "stale" ? "Stale" : "No reading"')
        tile['layout'].update(direction='row', align='center', gap=4)
        tile['children'] = [
            dict(kind='progress_circular', id=bar['id'], size='small', show_label=False,
                 bindings=bar['bindings'], visible_when=valid, a11y=bar['a11y'],
                 layout=dict(width=32, height=32, shrink=0)),
            dict(kind='container', id=bar['id'] + '_reading', layout=dict(grow=1, min_width=0),
                 children=[caption, reading]),
        ]


def _wrap_map_controls(root):
    """A fixed 220 px arming control hid position and target on the portrait bar."""
    for row in _walk(root):
        children = row.get('children', [])
        if [item.get('a11y', {}).get('label') for item in children] == [
                'Arm or disarm one tap to move', 'Edit target coordinates']:
            # Universal Small keeps both actions above the map. Let them wrap independently.
            row['layout'] = dict(direction='row', gap=4, shrink=0, wrap=True)
            for item, width in zip(children, (134, 98)):
                item['layout'].update(basis=width, height=40, grow=1)
                item['style']['text_role'] = 'caption'
            return
        if len(children) != 2 or children[1].get('a11y', {}).get('label') != 'Arm or disarm one tap to move':
            continue
        readings, arm = children
        row['layout']['wrap'] = True
        readings['layout']['basis'] = 150
        for reading in readings['children']:
            reading.pop('max_lines', None)
            reading.pop('overflow', None)
        arm['layout'].pop('width', None)
        arm['layout'].update(basis=158, grow=1)
        arm['style']['text_role'] = 'caption'
        break
    else:
        return
    for action in root['children'][-1].get('children', []):
        basis = {'Enter XY': 94, 'Go': 64}.get(action.get('text'))
        if basis:
            action['layout']['basis'] = basis
            action['style']['text_role'] = 'caption'


def _target_labels(root):
    """Keep the live map visible while identifying both exact coordinate fields."""
    for row in _walk(root):
        fields = row.get('children', [])
        if [item.get('id') for item in fields] != ['absolute_entry_x', 'absolute_entry_y']:
            continue
        row['layout'].update(align='center', gap=3)
        row['children'] = []
        for axis, field in zip('XY', fields):
            row['children'].extend([dict(kind='label', id=field['id'] + '_axis', text=axis,
                                         role='label', layout={'shrink': 0}), field])
        row['children'].append(dict(kind='label', id='target_mm', text='mm', role='caption', layout={'shrink': 0}))
        return


def _spindle_rows(root, variant):
    """Keep each command's own pending guard and put equal presets side by side."""
    narrow = variant.get('max_width', 9999) < 320
    short = variant.get('max_height', 9999) < 160
    two_rows = short or (variant.get('min_width', 0) >= 640 and variant.get('max_height', 9999) <= 172)
    for group in _walk(root):
        children = group.get('children', [])
        buttons = [child for child in children if child['kind'] == 'button' and
                   any(action.get('intent', {}).get('kind') == 'set_output'
                       for action in child.get('events', {}).get('activate', []))]
        if len(buttons) != 11:
            continue
        start = children.index(buttons[0])
        assert children[start:start + 11] == buttons
        intents = [button['events']['activate'][0]['intent'] for button in buttons]
        output = intents[0]['output_id']['expr']
        unit = f'(at(machine.device, {output} ?? "").unit ?? machine.interface_profile.spindle_unit)'
        mapped = f'({output} ?? "") != ""'
        rows = [dict(kind='empty_state', id='spindle_unavailable', size='small', layout={'shrink': 0},
                     visible_when=f'!({mapped}) || (({unit} ?? "") != "rpm" && ({unit} ?? "") != "normalized")',
                     bindings={'title': f'{mapped} ? "Spindle unit unavailable" : "Spindle not configured"'})]
        for index, (button, intent) in enumerate(zip(buttons, intents)):
            assert intent['output_id']['expr'] == output
            if intent['unit'] == 'normalized':
                button.setdefault('a11y', {})['label'] = button['text']
                button['text'] = 'Off · 0%' if not intent['value'] else f'{round(intent["value"] * 100)}%'
            visible = f'{mapped} && {unit} == "{intent["unit"]}"'
            if narrow or (index == 0 and not two_rows):
                button['visible_when'] = visible
                rows.append(button)
                continue
            # Five RPM choices and six percentages must never share a row.
            if two_rows:
                first = 0 if intent['unit'] == 'rpm' else 5
                if (index - first) % 3:
                    continue
                end = min(index + 3, 5 if first == 0 else len(buttons))
            else:
                if not index % 2:
                    continue
                end = index + 2
            assert all(item['unit'] == intent['unit'] for item in intents[index:end])
            presets = buttons[index:end]
            for child in presets:
                child['layout'].update(basis=0, grow=1, min_width=0)
            rows.append(dict(kind='stack', id=f'spindle_presets_{index}', direction='row', gap='small',
                             align='stretch', visible_when=visible, children=presets,
                             layout=dict(shrink=0, grow=1, basis=30 if short else 46,
                                         min_height=30 if short else 44, max_height=30 if short else 96)))
        children[start:start + len(buttons)] = rows
        return


def _inline_jog_distance(root):
    """Keep the preset visible below the exact editor on the long bar."""
    for group in _walk(root):
        children = group.get('children', [])
        if len(children) != 2 or children[0]['kind'] != 'text':
            continue
        caption, row = children
        if not row.get('id', '').startswith('precise_delta_') or not row['id'].endswith('_row'):
            continue
        group.pop('style', None)
        group.update(kind='stack', direction='row', align='stretch', gap='small',
                     layout=dict(grow=3, basis=40, min_height=40, shrink=0))
        caption['layout'] = dict(width=112, shrink=0)
        row['layout'].update(basis=0, min_width=0)


def _settings_sections(root, *, sidebar):
    """Keep one scrolling region. With a permanent rail, stack the groups."""
    for area in _walk(root):
        links = area.get('children', [])
        if area.get('layout', {}).get('overflow') != 'scroll' or not links:
            continue
        headings = ('Connection and health', 'Panel and network', 'Service and reference')
        links = [link for link in links if link.get('text') not in headings]
        if not links or not any(node.get('text') == 'Health' for node in _walk(links[0])):
            continue
        split = next((i for i, link in enumerate(links)
                      if any(node.get('text') == 'All tasks' for node in _walk(link))), None)
        if not split:
            continue
        for link in links:
            if link.get('layout', {}).get('direction') == 'row':
                link['layout'] = dict(direction='row', gap=5, height=48, shrink=0)
            elif link['kind'] == 'button':
                link['layout'] = dict(height=48, shrink=0)
            for button in _walk(link):
                if button['kind'] != 'button':
                    continue
                button['layout']['height'] = 48
                button['style'].update(background='surface_variant', text_role='button')
                # The saved font measurements were made with full-width rows.
                for key in ('smoothie:font-size', 'smoothie:icon-size'):
                    button.get('extensions', {}).pop(key, None)
                if not button.get('extensions'):
                    button.pop('extensions', None)
        groups = [('panel_links', 'Panel and connection', links[:split]),
                  ('machine_links', 'Machine and tools', links[split:])]
        sizing = dict(shrink=0) if sidebar else dict(grow=1, basis=0, min_width=0)
        # A section adds a visibility binding even without a collapse button.
        # Settings must always expose the interface selector, including on wide panels.
        columns = []
        for name, title, items in groups:
            heading = dict(kind='text', id=name + '.title', text=title,
                           style=dict(text_role='section', foreground='foreground'))
            columns.append(dict(kind='container', id=name, a11y=dict(role='group', label=title),
                                layout=dict(direction='column', align='stretch', gap=4, **sizing),
                                children=[heading, *items]))
        row = dict(kind='container', id='settings_groups', children=columns,
                   layout=dict(direction='column' if sidebar else 'row', gap=10, shrink=0))
        area.update(kind='scroll_area', fade=False, children=[row],
                    a11y={'label': 'Settings and information'})
        return


def _console_review(root):
    """Keep the exact committed line next to Send, separate from the editable buffer."""
    for group in _walk(root):
        children = group.get('children', [])
        for index, control in enumerate(children):
            actions = control.get('events', {}).get('activate', [])
            if not any(a.get('intent', {}).get('kind') == 'console_command' for a in actions):
                continue
            children.insert(index, dict(kind='code', id='review_line', variant='block',
                visible_when=control['enabled_when'], layout={'shrink': 0},
                bindings={'text': 'screen.console_text ?? ""'}, a11y={'label': 'Command to send'}))
            return


def _compact_setpoint(root):
    """Keep the decoded document under 256 KiB without dropping any output or variant."""
    for node in _walk(root):
        layout = node.get('layout', {})
        if layout.get('height') == 'auto':
            del layout['height']
        if layout.get('min_width') == 0:
            del layout['min_width']
        # Preserve whitespace inside literal strings.
        for key in ('visible_when', 'enabled_when'):
            if key in node:
                node[key] = re.sub(r'''"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'| (&&|\|\||==|!=|\?\?) ''',
                                   lambda m: m[1] or m[0], node[key])


_DEVICE_LISTS = frozenset(('fans', 'heaters', 'spindles', 'switches'))


def _heater_cards(root):
    """Repeat the measured button and reported target for the same device."""
    target = 'at(machine.targets, $item.id)'
    text = (f'({target}.validity ?? "") == "stale" ? "Target stale" : '
            f'({target}.validity ?? "") != "known" || ({target}.value ?? null) == null ? "No target reading" : '
            f'({target}.unit ?? "") != "celsius" ? "Target unit mismatch" : '
            f'concat("Target ", text({target}.value), " °C")')
    for row in list(_walk(root)):
        if row.get('id') not in ('hotend_open', 'heater_open'):
            continue
        button = row.copy()
        repeat = button.pop('repeat')
        gate = button.pop('visible_when', None)
        device = button['id'].removesuffix('_open')
        reading = dict(kind='text', id=device + '_target', text='Target', bindings=dict(text=text),
                       text_align='center', wrap='word', style=dict(text_role='caption', foreground='foreground'))
        row.clear()
        row.update(kind='card', id=device + '_card', padding='small', repeat=repeat,
                   layout=dict(shrink=0), children=[button, reading])
        if gate:
            row['visible_when'] = gate


def _device_list_status(root, key, variant, *, compact):
    """Mirror the actual repeat sources and profile gates for this layout."""
    title = f'No {key} available'
    rows = [n for n in _walk(root) if n.get('repeat', {}).get('items', '').startswith('machine.devices.')]
    if not rows:
        return
    available = []
    for row in rows:
        present = f'(len({row["repeat"]["items"]}) ?? 0) > 0'
        if row.get('visible_when'):
            present += f' && (({row["visible_when"]}) ?? false)'
        available.append(f'({present})')
    message = {'id': 'device_list_status', 'kind': 'empty_state', 'size': 'small',
               'layout': {'padding': 6, 'shrink': 0},
               'visible_when': '!(' + ' || '.join(available) + ')',
               'bindings': {'title': '(machine.interface_profile.status ?? "") == "loading" ? "Reading configuration…" : '
                             '(machine.interface_profile.status ?? "") == "error" ? "Cannot read configuration" : '
                             f'(machine.interface_profile.status ?? "") == "ready" ? "{title}" : "Configuration unavailable"'}}
    if compact:
        # This root also serves 144 px panels. Keep the empty repeat from
        # allocating a second gap above a wrapped configuration message.
        message['layout']['padding'] = 0
        group = next(n for n in _walk(root) if any(child is rows[0] for child in n.get('children', [])))
        group['children'].append(message)
        return
    if variant.get('max_height', 9999) > 240:
        message['size'] = 'medium'
    group = next(n for n in _walk(root) if any(child is rows[0] for child in n.get('children', [])))
    parent = next(n for n in _walk(root) if any(child is group for child in n.get('children', [])))
    parent['children'].append(message)


def _folder_controls(root):
    """Keep filename search separate from exact path entry and file selection."""
    for field in _walk(root):
        if field.get('id') == 'file_prefix' and field['kind'] == 'text_input':
            limit = field['max_length']
            field.clear()
            field.update(kind='search_input', id='file_prefix', bind='file_prefix',
                         label='Filename starts with', placeholder='Prefix', max_length=limit,
                         icon='shared/icons/search.png', variant='filled', size='small')
        elif field.get('id') == 'job-list-actions':
            height = max(child['layout']['height'] for child in field['children'])
            if height < 36:
                continue
            field.update(kind='toolbar', variant='text', size='small',
                         a11y={'label': 'Folder actions'}, layout={'padding': 0, 'height': height})
            field.pop('style', None)
            for child in field['children']:
                child['layout'].update(min_width=0, padding=2)
        elif field.get('text') == 'No files' and 'job_list_delivery' in field.get('bindings', {}).get('text', ''):
            title = field['bindings']['text']
            identity, visible = field['id'], field['visible_when']
            field.clear()
            field.update(kind='empty_state', id=identity, bindings={'title': title},
                         visible_when=visible, size='small')


def _exact_preset(root, variant):
    """Keep the focused distance in place when the session preset changes."""
    if variant.get('max_height', 9999) <= 240 or variant.get('max_width', 9999) < 320:
        return
    for parent in _walk(root):
        fields = parent.get('children', [])
        if len(fields) != 4 or fields[1].get('text') != 'Applies to Exact · X, Y, Z':
            continue
        actions = [action for button in fields[2]['children']
                   for action in button['events']['activate']]
        distances = [a['value'] for a in actions if a.get('key') == 'jog_step']
        assert distances == [0.01, 0.1, 1, 10] and len(actions) == len(distances)
        choices = [dict(key=str(value), text=str(value)) for value in distances]
        selected = 'session.jog_step'
        for value in reversed(distances):
            selected = f'screen.exact_choice == "{value}" ? {value} : ({selected})'
        control = dict(kind='segmented_control', id='preset_distance', label='Exact preset (mm)',
                       items=choices, bind='exact_choice', variant='filled',
                       size='large' if variant.get('min_width', 0) >= 700 else 'medium',
                       bindings={'value': 'text(session.jog_step ?? 0.1)'},
                       events={'change': [dict(kind='set_state', scope='session', key='jog_step',
                                               value={'expr': selected})]})
        value = fields[0]['children'][1]
        value['text_align'] = 'center'
        value['bindings']['text'] = 'concat(text(session.jog_step ?? 0.1), " mm")'
        fields[:3] = [dict(kind='fieldset', id='exact_preset', legend='Exact preset · X, Y, Z',
                           gap='small', variant='filled', layout={'shrink': 0},
                           children=[value, control])]
        return


def _origin_context(root, variant, *, turning):
    """Keep Positions separate from the axis choices and preserve their minimum height."""
    for area in _walk(root):
        if area.get('layout', {}).get('overflow') != 'scroll':
            continue
        items = area.get('children', [])
        if len(items) < 2 or not any(c.get('kind') == 'key_value' and c.get('label') == 'Active system'
                                     for c in items[1].get('children', [])):
            continue
        if variant.get('min_width', 0) >= 700:
            items[0]['layout'].update(grow=1.9, basis=0, min_width=0)
            items[1]['layout'].update(grow=1, basis=0, min_width=0)
            items[:2] = [dict(kind='stack', id='origin_context', direction='row', gap='small',
                              align='center', layout={'shrink': 0}, children=items[:2])]
            choices = items[2:-1]
            if (len(choices) == 3 and items[-1].get('text') == 'Positions'
                    and all(c['kind'] == 'button' and c.get('visible_when') for c in choices)):
                # Only visible choices share the width. Keep each command's own guard.
                sizing = choices[0]['layout'].copy()
                for choice in choices:
                    choice['layout'] = dict(grow=1, basis=0, min_width=0)
                items[2:-1] = [dict(kind='stack', id='zero_choices', direction='row',
                                    gap='small', align='stretch', layout=sizing, children=choices)]
        elif turning and (len(items) > 7 or 'variants' in variant):
            area['layout']['gap'] = 4 if len(items) > 7 else 3
            items[1]['layout']['padding'] = dict(top=3, bottom=3, left=8, right=8)
        return


def _work_system_readback(root, variant):
    """Distinguish the controller's current frame from the frame being inspected."""
    compact = variant.get('max_height', 9999) <= 240 or variant.get('max_width', 9999) < 320
    wide = variant.get('min_width', 0) >= 700
    for node in _walk(root):
        if node.get('text') == 'Not the active system' and node['kind'] == 'text':
            node['bindings'] = {'text': '((machine.work_offset.validity ?? "") == "known" && '
                                'machine.work_offset.value >= 1 && machine.work_offset.value <= 9 && '
                                'trunc(machine.work_offset.value) == machine.work_offset.value) ? '
                                '"Not the active system" : "Active system unknown"'}
        if compact:
            continue
        fields = node.get('children', [])
        if wide and any(f.get('text') == 'Not the active system' for f in fields):
            # Leave room for both the permission warning and the position row at 800 × 480.
            node['layout']['gap'] = min(6, node['layout'].get('gap', 6))
        if (node['kind'] == 'container' and len(fields) == 2 and fields[0].get('text') == 'Active system'
                and 'machine.work_offset' in fields[1].get('bindings', {}).get('text', '')):
            node['children'] = [dict(kind='key_value', id=fields[1]['id'], label='Active system',
                                     tone='accent', bindings={'value': fields[1]['bindings']['text']})]
        if node['kind'] != 'text':
            continue
        if node.get('id') == 'locked-work-offset':
            node.pop('style', None)
            node.pop('wrap', None)
            # The alert binds visibility to its dismissal state. Merge the permission check there.
            node['bindings'] = {'visible': node.pop('visible_when')}
            node.update(kind='alert', id='locked_work_offset', tone='warning', size='medium' if wide else 'small')
        elif node.get('text') == 'Not the active system':
            node.pop('text')
            node.pop('style', None)
            node.pop('wrap', None)
            node.update(kind='tag', tone='neutral', size='medium', variant='outlined',
                        layout={'shrink': 0, 'justify': 'center'})


_READING_CARDS = {
    'live-job-time': {'Elapsed', 'Est. left', 'Processed', 'Total'},
    'live-power': {'Power state', 'Voltage (V)', 'Current (A)'},
    'live-inputs': {'Probe', 'Door', 'Coolant', 'Light'},
}


def _health_shortcuts(root):
    """Share one row for the three short links above the longer diagnostic labels."""
    for area in _walk(root):
        items = area.get('children', [])
        if len(items) < 3 or items[2].get('text') != 'Files':
            continue
        row = items[1]
        names = [item.get('text') for item in row.get('children', [])]
        if names not in (['Alarms', 'Link'], ['Alarms', 'Connection']):
            continue
        if names[1] == 'Connection':
            connection = row['children'][1]
            connection['a11y'] = {**connection.get('a11y', {}), 'label': 'Connection'}
            connection['text'] = 'Link'
            # Move the footer onto a wider chord without shortening its buttons.
            root['layout']['padding'] = dict(top=8, bottom=15, left=0, right=0)
            area['layout']['gap'] = 3
            items[0]['layout'].update(gap=2, padding=dict(top=2, bottom=2, left=8, right=8))
        row['children'].append(items.pop(2))
        row.pop('style', None)
        row.update(kind='toolbar', variant='text', size='small', a11y={'label': 'Health checks'},
                   layout={'height': 36, 'padding': 0})
        for button in row['children']:
            button['layout'].update(grow=1, basis=0, min_width=0, height=36, min_height=36, padding=2)
        row['children'][0]['layout']['grow'] = 1.18
        return


def _alarm_notice(root, summary):
    """Only the short count fits a tag. Preserve unrestricted controller messages."""
    active = ('(len(machine.alarm_messages) ?? -1) > 0 || '
              'substr(lower(machine.machine_state ?? ""), 0, 5) == "alarm"')
    for parent in _walk(root):
        for index, field in enumerate(parent.get('children', [])):
            if field.get('text') != 'Alarm status unavailable':
                continue
            report = field['bindings']['text']
            # Keep two report lines visible beside the sidebar and the last
            # diagnostics link inside the round viewport.
            parent['layout']['padding'] = {'top': 4, 'bottom': 4, 'left': 8, 'right': 8}
            if not summary:
                # Preserve the paragraph breaks in the full reading dialog.
                field['bindings']['text'] = report.replace(r'"\n\n"', r'"\n"')
                return
            field['visible_when'] = f'!({active})'
            parent['children'].insert(index, dict(
                kind='tag', id='alarm_notice', tone='error', variant='outlined',
                layout={'shrink': 0, 'justify': 'center'},
                bindings={'text': report, 'visible': active}))
            return


def _temperature_digits(node, key, label, value):
    """Keep the original message for mapping errors, stale samples and extra precision."""
    collection = 'temperatures' if label == 'Measured' else 'targets'
    expression = value['bindings']['text']
    if f'at(machine.{collection},' not in expression:
        return
    profile = 'machine.interface_profile'
    if key == 'heater-presets':
        def field(suffix):
            return f'(parameters.heater == "hotend" ? {profile}.hotend_{suffix} : {profile}.bed_{suffix})'
    else:
        stem = 'hotend' if 'hotend_output' in expression else 'bed'
        def field(suffix):
            return f'{profile}.{stem}_{suffix}'
    sensor = field('output')
    sample = f'at(machine.{collection}, {sensor})'
    valid = (f'(({sensor} ?? "") != "" && {field("unit")} == "celsius" && '
             f'{sample}.validity == "known" && {sample}.unit == "celsius" && {sample}.value != null && '
             f'round({sample}.value * 10) / 10 == {sample}.value) ?? false')
    value['visible_when'] = f'!({valid})'
    node['children'].append(dict(kind='temperature_view', id=value['id'] + '_temperature',
        source='custom', decimals=1, size='medium', unit='celsius', visible_when=valid,
        bindings={'value': f'{sample}.value'}, a11y={'label': label + ' temperature'}))


def _power_digits(node, value, label):
    """Keep the original message and precision when a two-place display would mislead."""
    field, unit, symbol = ('voltage', 'volt', 'V') if label == 'Voltage (V)' else ('current', 'ampere', 'A')
    source = f'machine.power.{field}'
    show = (f'(({source}.validity ?? "") == "known" && ({source}.unit ?? "") == "{unit}" && '
            f'{source}.value != null && round({source}.value * 100) / 100 == {source}.value) ?? false')
    value['visible_when'] = f'!({show})'
    node['children'].append(dict(kind='stat', id='supply_' + field, align='center',
        unit=symbol, decimals=2, visible_when=show, a11y={'label': label},
        bindings={'value': source + '.value'}))


def _signal_bars(node):
    """Use only the host radio observation. A missing sample says nothing about signal quality."""
    show = ('(machine.network.connected ?? false) && (machine.network.ssid ?? "") != "" && '
            '(machine.network.rssi.validity ?? "") == "known" && (machine.network.rssi.unit ?? "") == "dbm" && '
            '(machine.network.rssi.value ?? null) != null')
    node['children'][0]['visible_when'] = f'!({show})'
    node['children'].append(dict(kind='wifi_status', id='host_signal', label='Host signal',
        size='small', visible_when=show, layout={'grow': 1},
        style={'border_width': 0, 'background': 'transparent'},
        bindings={'ssid': '""', 'rssi': 'machine.network.rssi.value'}))


def _diagnostic_links(root, *, short):
    """Keep all three links visible on short panels and pair readings on wide ones."""
    groups = [
        ('diagnostic_links', ['Inputs', 'Power', 'Network']),
        ('host_readings', ['Host SD card', 'Network address']),
        ('machine_readings', ['Probe', 'Voltage (V)']),
        ('diagnostic_actions', ['Axis observations', 'Detect machine']),
    ]
    for group in _walk(root):
        if group.get('layout', {}).get('overflow') != 'scroll':
            continue
        children = group.get('children', [])
        for name, labels in (groups[:1] if short else groups):
            for start in range(len(children) - len(labels) + 1):
                links = children[start:start + len(labels)]
                if [link.get('text') or next((n.get('label') for n in link.get('children', [])
                                              if n['kind'] == 'key_value'), None) for link in links] != labels:
                    continue
                layout = dict(shrink=0)
                if short:
                    layout.update(basis=24, min_height=24, max_height=30, grow=1)
                elif links[0]['kind'] == 'button':
                    layout.update(basis=64, min_height=64, max_height=104, grow=1)
                for link in links:
                    link['layout'].update(grow=1, basis=0, min_width=0)
                children[start:start + len(labels)] = [dict(kind='stack', id=name, direction='row',
                    gap='small', align='stretch', layout=layout, children=links)]
                break


def _observation_components(root, key, variant, family):
    """Keep live expressions intact. Short rails have space for only a single text line."""
    compact = variant.get('max_height', 9999) <= 240 or variant.get('max_width', 9999) < 320
    if compact and key != 'diagnostics':
        return
    wide = variant.get('min_width', 0) >= 700
    workspace = family == 'universal-large' and variant.get('max_width', 9999) >= 700
    if key in ('health-center', 'alarms'):
        _alarm_notice(root, key == 'health-center')
    if key == 'health-center' and variant.get('shape') == 'round' and variant.get('min_width', 0) >= 320:
        _health_shortcuts(root)
    for node in _walk(root):
        if node['kind'] == 'text':
            caption = node.get('text')
            reading = node.get('bindings', {}).get('text', '')
            if key == 'live-network' and 'machine.network.connected' in reading:
                # The controller transport and the host network are independent links.
                node_id = node['id']
                node.clear()
                node.update(kind='network_status', id=node_id, label='Host network',
                            layout={'shrink': 0}, bindings={'link':
                            '(machine.network.connected ?? null) == true ? "connected" : '
                            '(machine.network.connected ?? null) == false ? "disconnected" : "unknown"'})
            elif caption == 'Selection may move the machine.' and not reading and 'visible_when' not in node:
                node_id = node['id']
                node.clear()
                node.update(kind='alert', id=node_id, tone='warning', size='small',
                            text=caption, layout={'shrink': 0})
            continue
        fields = node.get('children', [])
        if node['kind'] != 'container' or len(fields) != 2 or any(f['kind'] != 'text' for f in fields):
            continue
        name, value = fields
        if any('visible_when' in f for f in fields) or name.get('bindings') or not value.get('bindings', {}).get('text'):
            continue
        label = name.get('text')
        if compact and label != 'SD present':
            continue
        if key in ('heater-presets', 'output-setpoint') and label in ('Measured', 'Reported target'):
            _temperature_digits(node, key, label, value)
        if key == 'diagnostics' and label in ('SD present', 'Probe', 'Network address', 'Voltage (V)'):
            reading = value['bindings']['text']
            if label == 'SD present':
                label = 'Host SD card'
                reading = ('(machine.sd_present ?? null) == null ? "No reading" : '
                           'machine.sd_present == true ? "Present" : "Absent"')
            node['children'] = [dict(kind='key_value', id=value['id'], label=label,
                layout_mode='stacked' if not wide and label == 'Network address' else 'inline',
                bindings={'value': reading})]
        elif key == 'live-network' and label in ('Host IP', 'Host Wi-Fi', 'Host signal (dBm)') and (wide or workspace):
            node['children'] = [dict(kind='key_value', id=value['id'], label=label, mono=label!='Host Wi-Fi',
                                     layout={'grow': 1}, bindings={'value': value['bindings']['text']})]
            if label == 'Host signal (dBm)':
                _signal_bars(node)
        elif workspace and key == 'live-power' and label in ('Voltage (V)', 'Current (A)'):
            _power_digits(node, value, label)
        elif wide and label in _READING_CARDS.get(key, ()):
            if key == 'live-inputs':
                # Keep the centered caption in the body instead of adding a large card header.
                node.update(kind='card', variant='filled', padding='small', a11y={'label': label})
                node['style'].update(border_width=0, border_color='transparent')
                continue
            # Keep the original value node, including validity, formatting and wrapping.
            node.pop('style', None)
            node.update(kind='card', title=label, padding='small', children=[value])
            if key == 'live-power' and label in ('Voltage (V)', 'Current (A)'):
                _power_digits(node, value, label)
    if key == 'diagnostics' and (wide or variant.get('max_height') == 159):
        _diagnostic_links(root, short=not wide)
    if wide and key == 'live-job-time':
        _job_countdown(root)


def _playback_toolbar(root, *, compact):
    """Share one row with Tune, keeping the cancellation decision separate."""
    for group in _walk(root):
        controls = group.get('children', [])
        if len(controls) != 4 or controls[2].get('text') != 'Tune':
            continue
        row = controls[1]
        if not any(item.get('id') == 'operator_pause' for item in row.get('children', [])):
            continue
        tune = controls.pop(2)
        if compact:
            group['layout']['gap'] = 4
        tune.pop('text_align', None)
        row.pop('style', None)
        row.update(kind='toolbar', variant='text', size='small',
                   a11y={'label': 'Playback and tuning'}, layout={'height': 48, 'padding': 0})
        row['children'].append(tune)
        for button in row['children']:
            button['layout'].update(grow=1, basis=0, min_width=0, height=48, min_height=48, padding=2)
        if not compact:
            _job_countdown(root, playback=True)
        return


def _reported_elapsed_clock(root):
    """Display the controller's elapsed time without advancing it on the panel."""
    for tile in _walk(root):
        children = tile.get('children', [])
        if len(children) != 2 or children[0].get('text') != 'Elapsed':
            continue
        value = children[1]
        expression = value.get('bindings', {}).get('text', '')
        if value['kind'] != 'text' or 'machine.job.elapsed_s.value' not in expression:
            continue
        valid = ('(machine.job.elapsed_s.unit ?? "") == "second" && '
                 '(machine.job.elapsed_s.value ?? -1) >= 0')
        tile['visible_when'] = _both(tile.get('visible_when'), valid)
        # Keep the original row height beside Complete and the remaining estimate.
        tile['layout'].update(gap=1, padding=dict(top=2, bottom=2, left=8, right=8))
        children[1] = dict(kind='clock', id=value['id'], label='Elapsed', size='small',
                           mode='text', bindings={'time': expression}, layout={'shrink': 0})
        return


def _known_durations():
    known = ' && '.join(
        f'(machine.job.{field}.validity ?? "") == "known" && '
        f'(machine.job.{field}.unit ?? "") == "second" && (machine.job.{field}.value ?? -1) >= 0'
        for field in ('remaining_s', 'elapsed_s'))
    return f'(machine.job.state ?? "") == "running" && {known}'


def _layer_text(field):
    source = 'machine.job.' + field
    return (f'({source}.validity ?? "") == "stale" ? "Stale" : '
            f'({source}.validity ?? "") == "known" && ({source}.unit ?? "") == "layer" && '
            f'({source}.value ?? -1) >= 0 ? text({source}.value) : "?"')


def _monitor_controls(root, variant):
    """Keep process adjustment beside Pause or Resume, with Cancel separate."""
    if variant.get('max_width', 9999) < 320:
        return  # Portrait bars need the full line for the adjustment label.
    for group in _walk(root):
        siblings = group.get('children', [])
        adjust = next((item for item in siblings if item.get('text') in
                       ('Adjust flow', 'Adjust feed', 'Adjust laser scale')), None)
        if not adjust:
            continue
        row = next((item for item in siblings if any(
            child.get('id') == 'operator_pause' for child in item.get('children', []))), None)
        if not row:
            continue
        siblings.remove(adjust)
        row['children'].append(adjust)
        short = variant.get('max_height', 9999) <= 240
        group['layout']['gap'] = 2 if variant.get('max_height') == 159 else 4
        if variant.get('shape') == 'round' and adjust['text'] == 'Adjust flow':
            # The extra layer reading must leave the entire Cancel target on the 320 px chord.
            group['layout']['gap'] = 3
        for button in row['children']:
            button['layout'].update(grow=1, basis=0, min_width=0)
        if short:
            return  # The toolbar minimum would push progress off the display.
        height = max(button['layout']['height'] for button in row['children'])
        row.pop('style', None)
        row.update(kind='toolbar', variant='text', size='small',
                   a11y={'label': 'Playback and tuning'}, layout={'height': height, 'padding': 0})
        for button in row['children']:
            button['layout'].update(height=height, min_height=height, padding=2)
        if adjust['text'] == 'Adjust laser scale':
            adjust['layout']['grow'] = 1.5
        return


def _monitor_readings(root, *, clock):
    """Keep the live process readings together and the clock beside progress."""
    for row in _walk(root):
        children = row.get('children', [])
        labels = [(item.get('children') or [{}])[0].get('text') for item in children]
        if labels == ['Hotend', 'Build plate', 'Layer', 'Layers']:
            for tile, output in zip(children, ('hotend_output', 'bed_output')):
                reading = f'at(machine.temperatures, machine.interface_profile.{output})'
                value = tile['children'][1]['bindings']
                value['text'] = (f'({reading}.validity ?? "") == "stale" ? "Stale" : '
                                 f'({reading}.validity ?? "") != "known" || ({reading}.unit ?? "") != "celsius" '
                                 f'? "No reading" : ({value["text"]})')
            layout = children[2]['layout']
            mode = 'stacked'
            if layout.get('basis') == {'percent': 45}:
                row['layout'].pop('basis', None)
                layout['basis'] = {'percent': 100}
                mode = 'inline'
            current, total = _layer_text('layer'), _layer_text('layer_count')
            children[2:] = [dict(kind='key_value', id='print_layer', label='Layer',
                                 layout_mode=mode, layout=layout, style=children[2]['style'],
                                 bindings={'value': f'concat(({current}), " / ", ({total}))'})]
        elif clock and labels == ['State', 'Progress']:
            for child in children:
                child['layout']['basis'] = {'percent': 30}
            children.append(dict(kind='time_remaining', id='process_countdown', label='Time left', size='small',
                                 visible_when=_known_durations(), layout={'grow': 1, 'basis': 148, 'shrink': 0}))


def _job_countdown(root, playback=False, *, monitor=False):
    """Use a single clock only when both snapshot times can be trusted."""
    show = _known_durations()
    for row in _walk(root):
        children = row.get('children', [])
        if playback:
            if len(children) != 3 or not all(item.get('children') for item in children):
                continue
            labels = [item['children'][0].get('text') for item in children]
            if labels != ['Complete', 'Elapsed', 'Est. left']:
                continue
            pair = children[1:]
        elif [item.get('title') for item in children] == ['Elapsed', 'Est. left'] and all(
                item['kind'] == 'card' and 'visible_when' not in item for item in children):
            pair = children
        else:
            continue
        for item in pair:
            item['visible_when'] = _both(item.get('visible_when'), f'!({show})')
        countdown = dict(kind='time_remaining', id='job_countdown', label='Estimated time left',
                         visible_when=show, layout={'grow': 1, 'basis': 0, 'justify': 'center'})
        if monitor:
            countdown.update(size='small', label='Time left')
            countdown['layout']['basis'] = 148
        children.append(countdown)
        return True
    return False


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
