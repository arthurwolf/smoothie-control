"""Final presentation pass for generated interface screens.

It runs once on every root of a finished screen, after all behaviour is in
place, and never touches events, bindings, identifiers or conditions. It only
decides how things look:

* plain text, icons and grouping containers never paint a background of their
  own (the engine would otherwise fill them with the theme surface colour);
* a button that opens another screen is a real button with an icon;
* command buttons get a default icon from what they do;
* rows and buttons share the free height of their page instead of leaving a
  blank band under a short stack.
"""

import os
from icon_map import action_icon, navigation_icon

USED_ICONS = set()

# Kinds that must not receive the engine's default surface fill.
_PLAIN = {'text', 'icon', 'value', 'image', 'container', 'progress', 'canvas'}


def _walk(node):
    yield node
    for child in node.get('children', []):
        yield from _walk(child)


def _actions(node):
    return [action for actions in node.get('events', {}).values() for action in actions]


def _navigation(node):
    """Return the navigation target stem, 'back', or None for a command button."""
    for action in _actions(node):
        if action.get('kind') == 'back':
            return 'back'
        if action.get('kind') == 'navigate' and isinstance(action.get('target'), str):
            return action['target'].split('/')[-1].removesuffix('.yaml')
    return None


def layout_class(variant):
    """Name the display class a variant root is authored for."""
    if variant is None:
        return 'roomy'
    if variant.get('shape') == 'round':
        return 'round_large' if variant.get('min_width', 0) >= 320 else 'round'
    if variant.get('min_width') == 640 and variant.get('max_height') == 172:
        return 'long'
    if variant.get('min_width', 0) >= 700:
        return 'workspace'
    if variant.get('priority') == 20 or variant.get('max_height', 999) <= 179:
        return 'micro'
    if variant.get('max_width', 9999) <= 319:
        return 'compact'
    if variant.get('max_height', 999) <= 240:
        return 'short'
    return 'roomy'


def _use(node, icon):
    node['asset'] = 'icons/' + icon + '.png'
    USED_ICONS.add(icon)


_GENERIC_ICONS = {'tools', 'folder', 'settings', 'layout-grid'}


def _style_button(node, klass, in_footer):
    style = node.setdefault('style', {})
    target = _navigation(node)
    label = node.get('text', '')
    # A round footer sits on the shortest chord: its two words must stay on one line.
    # The compact root also serves the 240 px round display, whose footer chord has no room for a symbol and a long label.
    long_compact = in_footer and klass == 'compact' and len(str(node.get('text', ''))) >= 8
    with_icon = not node.get('icon_stack') and not (in_footer and klass in ('round', 'micro')) and not long_compact
    if (in_footer and klass == 'round') or long_compact:
        # No room for a stacked icon above the word on a 240 px circle.
        node.pop('icon_stack', None)
        node.pop('asset', None)
    if _level[0] == 'full' and klass not in ('roomy', 'workspace') and 'wrap' not in node and 'max_lines' not in node:
        node.update(wrap='none', max_lines=1, overflow='ellipsis')
    if target is not None and target != 'stop':
        if style.get('background') == 'transparent':
            # A link is a button: give it a body, an icon and a start-aligned label.
            style.update(background='surface', foreground='foreground')
            style.setdefault('radius', 8)
            if not in_footer:
                node.setdefault('text_align', 'start')
        if with_icon and 'asset' not in node:
            _use(node, 'arrow-left' if target == 'back' else navigation_icon(target, label))
        elif with_icon and target != 'back' and node.get('asset', '').removeprefix('icons/').removesuffix('.png') in _GENERIC_ICONS:
            # The same generic symbol on several destinations tells the user nothing: prefer the destination's own.
            specific = navigation_icon(target, label)
            if specific != 'chevron-right':
                _use(node, specific)
    elif with_icon and klass != 'micro' and 'asset' not in node:
        icon = 'player-stop' if target == 'stop' else action_icon(_actions(node), label)
        if icon:
            _use(node, icon)
    if 'asset' in node:
        USED_ICONS.add(node['asset'].removeprefix('icons/').removesuffix('.png'))


def _plain_backgrounds(root):
    for node in _walk(root):
        if node.get('kind', 'container') in _PLAIN and 'component' not in node:
            style = node.setdefault('style', {})
            style.setdefault('background', 'transparent')
        if node.get('kind') == 'icon' and 'asset' in node:
            USED_ICONS.add(node['asset'].removeprefix('icons/').removesuffix('.png'))


def _is_button_row(node):
    children = node.get('children', [])
    return (node.get('kind') == 'container' and children
            and node.get('layout', {}).get('direction') == 'row'
            and not node.get('layout', {}).get('wrap')
            and all(child.get('kind') == 'button' for child in children))


def _is_control_row(node):
    """A line of controls that is not only buttons: a stepper around a value, a reading beside its command."""
    children = node.get('children', [])
    kinds = [child.get('kind', 'container') for child in children]
    return (node.get('kind', 'container') == 'container' and 'button' in kinds
            and node.get('layout', {}).get('direction') == 'row'
            and not node.get('layout', {}).get('wrap')
            and all(kind in ('button', 'number_input', 'container') for kind in kinds)
            and any(kind != 'button' for kind in kinds)
            # A single command beside a reading keeps its own height.
            and ('number_input' in kinds or kinds.count('button') >= 2))


# Height a control keeps when the page is full, and the most it may take when the page has room.
_HEIGHTS = {'workspace': (64, 104), 'roomy': (46, 96), 'short': (34, 52), 'compact': (30, 60),
            'round_large': (32, 46),
            'round': (28, 40), 'long': (30, 44), 'micro': (22, 30)}

# Text roles a class never goes below (the shared roots were authored for the smallest of their sizes).
_ROLE_FLOOR = {'roomy': {'tiny_button': 'label', 'micro': 'caption', 'tiny_title': 'compact_title'},
               'workspace': {'medium_tiny_button': 'medium_label', 'medium_micro': 'medium_caption',
                             'medium_tiny_title': 'medium_compact_title'},
               'short': {'micro': 'caption'}, 'long': {'micro': 'caption'},
               'round_large': {'micro': 'caption'}, 'micro': {'micro': 'tiny_button'}}

# Columns of a pure menu, by number of entries: (entries above which, columns), largest first.
_MENU_COLUMNS = {'workspace': ((8, 3), (3, 2)), 'roomy': ((5, 2),), 'short': ((2, 2),), 'compact': ((5, 2),),
                 'long': ((4, 3), (2, 2)), 'micro': ((3, 2),), 'round': (), 'round_large': ()}


def _any_visible(nodes):
    """Condition under which at least one of the nodes shows, or None when one always shows."""
    conditions = []
    for node in nodes:
        if 'visible_when' not in node:
            return None
        if node['visible_when'] not in conditions:
            conditions.append(node['visible_when'])
    return ' || '.join('(' + condition + ')' for condition in conditions)


_serial = [0]


def _row(children, gap):
    _serial[0] += 1
    row = {'kind': 'container', 'id': 'prow' + str(_serial[0]), 'children': children, 'style': {'background': 'transparent'},
           'layout': {'direction': 'row', 'align': 'stretch', 'gap': gap}}
    visible = _any_visible(children)
    if visible:
        row['visible_when'] = visible
    for child in children:
        child.setdefault('layout', {}).pop('height', None)
        child['layout'].update(grow=1, basis=0, min_width=0)
    return row


def _slots(children):
    """Group the hidden alternatives of one control (same label, different conditions) as one place in a row.

    A screen merged from several parameter values holds one copy of each button per value; only one shows.
    """
    slots = []
    for child in children:
        last = slots[-1] if slots else None
        if (last and 'visible_when' in child and 'visible_when' in last[-1] and child.get('text') is not None
                and child.get('text') == last[-1].get('text') and child.get('kind') == last[-1].get('kind')
                and child['visible_when'] != last[-1]['visible_when']):
            last.append(child)
        else:
            slots.append([child])
    return slots


def _chunks(children, columns):
    slots = _slots(children)
    return [[child for slot in slots[start:start + columns] for child in slot]
            for start in range(0, len(slots), columns)]


def _menu_columns(content, klass):
    """Arrange a page that is only a list of buttons in columns when it has many entries."""
    children = content.get('children', [])
    if not children or any(child.get('kind') != 'button' or child.get('layout', {}).get('position') == 'absolute'
                           for child in children):
        return
    columns = next((count for above, count in _MENU_COLUMNS[klass] if len(_slots(children)) > above), 1)
    if columns == 1:
        return
    low = _HEIGHTS[klass][0]
    gap = content.get('layout', {}).get('gap', 4)
    rows = []
    for group in _chunks(children, columns):
        row = _row(group, gap)
        row['layout'].update(height=low, shrink=0)
        rows.append(row)
    content['children'] = rows


def _wrap_rows(node, klass):
    """Turn a wrapping grid of buttons into rows, so the rows can share free height.

    A row whose buttons are all conditional hides with them; a lone visible button takes the whole row.
    """
    layout = node.get('layout', {})
    children = node.get('children', [])
    if not (node.get('kind') == 'container' and layout.get('wrap') and layout.get('direction') == 'row'
            and len(children) > 1 and all(c.get('kind') == 'button' for c in children)):
        return False
    bases = {(c.get('layout', {}).get('basis') or {}).get('percent')
             if isinstance(c.get('layout', {}).get('basis'), dict) else None for c in children}
    if len(bases) != 1 or None in bases:
        return False
    columns = max(1, int(100 // next(iter(bases))))
    if columns == 1:
        return False
    gap = layout.get('gap', 4)
    heights = [c.get('layout', {}).get('height') for c in children]
    heights = [h for h in heights if isinstance(h, (int, float))]
    low = min(_HEIGHTS[klass][0], max(heights)) if heights else _HEIGHTS[klass][0]
    rows = []
    for group in _chunks(children, columns):
        row = _row(group, gap)
        row['layout'].update(height=low, shrink=0)
        rows.append(row)
    node['children'] = rows
    node['layout'] = {key: value for key, value in layout.items() if key not in ('wrap', 'align', 'justify')}
    node['layout'].update(direction='column', gap=gap)
    return True


# Live-value tiles (a caption above a value) per row, and whether the class shows them in the low form.
_READOUT_COLUMNS = {'workspace': 4, 'roomy': 3, 'short': 4, 'long': 4, 'compact': 2, 'micro': 2, 'round': 2,
                    'round_large': 2}
_READOUT_BASIS = {2: 45, 3: 30, 4: 22}
_READOUT_ROLE = {'short': 'body', 'long': 'body', 'compact': 'body', 'round': 'body', 'round_large': 'body'}


def _is_readout(node):
    children = node.get('children', [])
    return (node.get('kind') == 'container' and len(children) == 2 and 'actions' not in node
            and node.get('layout', {}).get('direction') == 'column'
            and all(child.get('kind') == 'text' for child in children))


_roomy_serves_round = [False]

# Height a row of live-value tiles keeps, and the most it takes when the page has room.
_READOUT_HEIGHTS = {'workspace': (86, 150), 'roomy': (60, 130), 'short': (40, 52), 'long': (40, 48),
                    'compact': (34, 72), 'micro': (26, 32), 'round': (34, 44), 'round_large': (34, 56)}


def _readouts(root, klass, content=None):
    """Lay live-value tiles out as a dense, even grid sized for the display.

    A grid placed directly in the page column becomes rows that share the page's free height.
    """
    split = (content is not None and content.get('layout', {}).get('direction') == 'row'
             and not content['layout'].get('wrap'))
    columns_wide = _READOUT_COLUMNS[klass] - (1 if split and _READOUT_COLUMNS[klass] > 2 else 0)
    if klass == 'roomy' and _roomy_serves_round[0]:
        columns_wide = 2  # this root also shows on a 360 px circle, whose safe square holds two tiles per row
    panes = [content] if content is not None and not split else (content or {}).get('children', []) if split else []
    for grid in _walk(root):
        layout = grid.get('layout', {})
        tiles = grid.get('children', [])
        if not (grid.get('kind') == 'container' and layout.get('wrap') and layout.get('direction') == 'row'
                and len(tiles) >= 2 and all(_is_readout(tile) for tile in tiles)):
            continue
        columns = min(columns_wide, len(tiles))
        low = klass not in ('roomy', 'workspace')
        for tile in tiles:
            tile_layout = tile['layout']
            tile_layout.update(grow=1, basis={'percent': _READOUT_BASIS[columns]}, min_width=0)
            caption, value = tile['children']
            for line in (caption, value):
                line.update(wrap='none', max_lines=1, overflow='ellipsis')
            if low:
                tile_layout.update(padding={'top': 2, 'right': 6, 'bottom': 2, 'left': 6}, gap=0)
                role = value.get('style', {}).get('text_role')
                if klass in _READOUT_ROLE and role in ('section', 'mono', 'metric', 'title'):
                    value['style']['text_role'] = _READOUT_ROLE[klass]
        gap = min(layout.get('gap', 4), 4) if low else layout.get('gap', 4)
        layout['gap'] = gap
        if not any(grid is child for pane in panes for child in pane.get('children', [])):
            continue
        row_low, row_high = _READOUT_HEIGHTS[klass]
        if _fill[0]:
            row_high = row_low + 8  # a dashboard gives its free height to the destination tiles
        rows = []
        for start in range(0, len(tiles), columns):
            row = _row(tiles[start:start + columns], gap)
            for tile in row['children']:
                tile['layout']['justify'] = 'center'
            _grow(row['layout'], row_low, row_high)
            rows.append(row)
        gaps = (len(rows) - 1) * gap
        grid['children'] = rows
        grid['layout'] = {key: value for key, value in layout.items() if key not in ('wrap', 'align', 'justify', 'height')}
        grid['layout'].update(direction='column', gap=gap, grow=len(rows), shrink=0, basis=len(rows) * row_low + gaps,
                              min_height=len(rows) * row_low + gaps, max_height=len(rows) * row_high + gaps)


def _even_button_rows(root):
    """Buttons side by side align their labels the same way."""
    for row in _walk(root):
        if _is_button_row(row) and len({button.get('text_align') for button in row['children']}) > 1:
            for button in row['children']:
                button.pop('text_align', None)


def _grow(layout, low, high):
    layout.pop('height', None)
    layout.update(basis=low, min_height=low, max_height=high, grow=1, shrink=0)


_fill = [False]


def _share_height(content, klass):
    """Let the controls of a scrolling column share its free height."""
    layout = content.get('layout', {})
    if layout.get('direction', 'column') != 'column' or layout.get('wrap'):
        return
    low, high = _HEIGHTS[klass]
    placed = [child for child in content.get('children', [])
              if child.get('layout', {}).get('position') != 'absolute']
    if placed and len(placed) <= 4 and all(
            child.get('kind') == 'button' or _is_button_row(child) for child in placed):
        high = 2000  # a short menu shares the whole page instead of leaving it blank
    if _fill[0]:
        if any(child.get('kind', 'container') == 'container' and child.get('children')
               for child in content.get('children', [])):
            high = 2000  # a dashboard gives all its free height to its tiles
        else:
            # A state line with one command (an unavailable page) sits in the middle at normal size.
            layout['justify'] = 'center'
    for child in content.get('children', []):
        child_layout = child.setdefault('layout', {})
        if child_layout.get('position') == 'absolute' or child_layout.get('grow'):
            continue
        height = child_layout.get('height')
        if child.get('kind') == 'button':
            if isinstance(height, (int, float)):
                _grow(child_layout, min(height, low), max(high, height))
        elif _is_button_row(child) or _is_control_row(child):
            heights = [c.get('layout', {}).get('height') for c in child['children']]
            heights = [h for h in heights if isinstance(h, (int, float))]
            tallest = max(heights + ([height] if isinstance(height, (int, float)) else []), default=None)
            if tallest is not None:
                _grow(child_layout, min(tallest, low), max(high, tallest))
                child_layout['align'] = 'stretch'
                for button in child['children']:
                    button.setdefault('layout', {}).pop('height', None)
        elif _wrap_rows(child, klass):
            rows = child['children']
            child_layout = child['layout']  # _wrap_rows replaced the layout mapping
            row_low = rows[0]['layout']['height']
            for row in rows:
                _grow(row['layout'], row_low, high)
            child_layout.pop('height', None)
            gaps = (len(rows) - 1) * child_layout.get('gap', 4)
            child_layout.update(grow=len(rows), shrink=0, basis=len(rows) * row_low + gaps,
                                min_height=len(rows) * row_low + gaps, max_height=len(rows) * high + gaps)


def _body(root):
    """Return (header, scrolling content, footer) when the root has the standard page shape."""
    children = root.get('children', [])
    if len(children) < 3:
        return None, None, None
    footer = children[-1]
    content = next((child for child in children[1:-1]
                    if child.get('kind') == 'container' and child.get('layout', {}).get('grow')), None)
    if content is not None and content.get('id') == 'long_bar_body':
        # The long-bar wrapper holds status lines and the page's own scrolling column.
        inner = [child for child in content.get('children', [])
                 if child.get('kind') == 'container' and child.get('layout', {}).get('grow')]
        if len(inner) == 1:
            content = inner[0]
    return children[0], content, footer


# Display-size twin of the default root for large rectangular panels.
WORKSPACE = {'shape': 'rect', 'min_width': 700, 'min_height': 400}
_SCALE = 1.4
_SCALED_NUMBERS = ('width', 'height', 'basis', 'min_width', 'min_height', 'max_width', 'max_height', 'gap',
                   'top', 'right', 'bottom', 'left')
_BASE_ROLES = ('body', 'title', 'label', 'mono', 'metric', 'section', 'caption', 'compact_title', 'button',
               'tiny_title', 'tiny_button', 'micro')


def _scaled(value):
    return round(value * _SCALE) if isinstance(value, (int, float)) and not isinstance(value, bool) else value


def _scale_root(root):
    """Enlarge sizes, spacing and text of a copied root for a large panel."""
    for node in _walk(root):
        layout = node.get('layout', {})
        for key in _SCALED_NUMBERS:
            if key in layout:
                layout[key] = _scaled(layout[key])
        for key in ('padding', 'margin'):
            if isinstance(layout.get(key), dict):
                layout[key] = {side: _scaled(value) for side, value in layout[key].items()}
            elif key in layout:
                layout[key] = _scaled(layout[key])
        style = node.get('style', {})
        if 'radius' in style:
            style['radius'] = _scaled(style['radius'])
        role = style.get('text_role')
        if role in _BASE_ROLES:
            style['text_role'] = 'medium_' + role
        elif role is None and node.get('kind') in ('text', 'button', 'value', 'number_input', 'text_input', 'list'):
            node.setdefault('style', {})['text_role'] = 'medium_body' if node['kind'] != 'button' else 'medium_button'
    return root


def add_workspace_twins(screen, budget):
    """Give every roomy root a larger twin for big panels while the document stays within `budget` JSON bytes."""
    import json
    from copy import deepcopy
    if any(variant.get('min_width', 0) >= 700 for variant in screen.get('variants', [])):
        return []
    variants = screen.setdefault('variants', [])
    lowest = min((variant.get('priority', 0) for variant in variants), default=0)
    twins = []
    position = 0
    while position < len(variants):
        variant = variants[position]
        if layout_class(variant) == 'roomy' and 'min_width' not in variant and 'min_height' not in variant:
            twin = {**{key: value for key, value in variant.items() if key != 'root'}, **WORKSPACE,
                    'root': _scale_root(deepcopy(variant['root']))}
            variants.insert(position, twin)
            twins.append(twin)
            position += 1
        position += 1
    twin = {**WORKSPACE, 'priority': lowest - 1, 'root': _scale_root(deepcopy(screen['root']))}
    # First in the list: the generator may drop trailing long-bar variants of an over-budget document.
    variants.insert(0, twin)
    twins.append(twin)
    if len(json.dumps(screen, ensure_ascii=False, separators=(',', ':')).encode()) > budget:
        for twin in twins:
            variants.remove(twin)
        return []
    return twins


ROUND_LARGE = {'shape': 'round', 'min_width': 320}

# Wide, low panels (480x220): the engine builds their side rail from whichever root fits them.
SHORT = {'shape': 'rect', 'min_width': 400, 'min_height': 180, 'max_height': 240}


def _tighten(root):
    """Spacing of a root authored for a tall panel, reduced for a low one."""
    for node in _walk(root):
        layout = node.get('layout', {})
        if isinstance(layout.get('gap'), (int, float)):
            layout['gap'] = min(layout['gap'], 4)
        padding = layout.get('padding')
        if isinstance(padding, (int, float)):
            layout['padding'] = min(padding, 4)
        elif isinstance(padding, dict):
            layout['padding'] = {side: min(value, 6 if side in ('left', 'right') else 3) for side, value in padding.items()}
    return root


def add_short_twins(screen, budget):
    """Give the default root a tighter twin for wide, low panels while the document stays within `budget`."""
    import json
    from copy import deepcopy
    variants = screen.setdefault('variants', [])
    if 'root' not in screen or any(layout_class(variant) == 'short' for variant in variants):
        return []
    lowest = min((variant.get('priority', 0) for variant in variants), default=0)
    twin = {**SHORT, 'priority': lowest - 1, 'root': _tighten(deepcopy(screen['root']))}
    variants.insert(0, twin)
    # One small root: allowed further than the scaled twins, but never near the source or decode limits.
    if (len(json.dumps(screen, ensure_ascii=False, separators=(',', ':')).encode()) > budget * 1.7
            or document_cost(screen) > DECODE_BUDGET - 40000):
        variants.remove(twin)
        return []
    return [twin]


def _fits(variant, width, height, shape):
    return (variant.get('shape', shape) == shape
            and variant.get('min_width', 0) <= width <= variant.get('max_width', width)
            and variant.get('min_height', 0) <= height <= variant.get('max_height', height))


def add_round_twins(screen, budget):
    """Serve large round panels from the narrow roots: their safe square is as wide as a narrow panel."""
    import json
    from copy import deepcopy
    variants = screen.setdefault('variants', [])
    if any(variant.get('shape') == 'round' and _fits(variant, 360, 360, 'round') for variant in variants):
        return []
    twins = []
    position = 0
    while position < len(variants):
        variant = variants[position]
        if layout_class(variant) == 'compact' and variant.get('shape') != 'round' and _fits(variant, 300, 300, 'rect'):
            twin = {**{key: value for key, value in variant.items() if key not in ('root', 'max_width')},
                    **ROUND_LARGE, 'root': deepcopy(variant['root'])}
            variants.insert(position, twin)
            twins.append(twin)
            position += 1
        position += 1
    if not twins or len(json.dumps(screen, ensure_ascii=False, separators=(',', ':')).encode()) > budget:
        for twin in twins:
            variants.remove(twin)
        return []
    return twins


def _roles(root, klass):
    floor = _ROLE_FLOOR.get(klass)
    if not floor:
        return
    for node in _walk(root):
        role = node.get('style', {}).get('text_role')
        if role in floor:
            node['style']['text_role'] = floor[role]


def _header(header, klass):
    """One-line title that never wraps into the body, with room at both ends."""
    if header.get('kind') != 'container':
        return
    titles = [child for child in header.get('children', []) if child.get('kind') == 'text']
    if len(titles) != 1 or header.get('layout', {}).get('direction') != 'row':
        return
    title = titles[0]
    if klass in ('round', 'compact') and len(str(title.get('text', ''))) > 8 and (
            'bindings' not in title or 'concat(' in str(title['bindings'].get('text', ''))):
        # The top of a small circle (240 px uses the compact layout) is too narrow for a symbol beside a long title.
        header['children'] = [child for child in header['children'] if child.get('kind') != 'icon']
    if klass == 'roomy' and title.get('style', {}).get('text_role') == 'title':
        title['style']['text_role'] = 'section'
    if klass == 'workspace' and title.get('style', {}).get('text_role') == 'medium_title':
        title['style']['text_role'] = 'medium_section'
    if klass in ('roomy', 'compact', 'short', 'workspace'):
        padding = header['layout'].get('padding')
        if padding in (None, 0):
            header['layout']['padding'] = {'top': 0, 'right': 8, 'bottom': 0, 'left': 8}


# The engine charges every key, string and number of a document against its
# 262,144-byte decode budget (json_walk in native/core/src/content.cpp).
DECODE_BUDGET = 262144
_DECODE_MARGIN = 6000
_level = ['full']


def document_cost(value):
    """Decode-budget charge of a document, mirroring the engine's json_walk."""
    if isinstance(value, bool) or value is None:
        return 8
    if isinstance(value, (int, float)):
        return 16
    if isinstance(value, str):
        return 2 + len(value.encode())
    if isinstance(value, list):
        return 2 + sum(document_cost(item) for item in value)
    return 2 + sum(len(key.encode()) + 2 + document_cost(item) for key, item in value.items())


def polish_root(root, klass):
    _serial[0] = 0
    _plain_backgrounds(root)
    header, content, footer = _body(root)
    footer_ids = {id(node) for node in _walk(footer)} if footer else set()
    for node in _walk(root):
        if node.get('kind') == 'button':
            _style_button(node, klass, id(node) in footer_ids)
    _roles(root, klass)
    if header is not None:
        _header(header, klass)
    if content is not None and _level[0] != 'bare':
        _menu_columns(content, klass)
        _share_height(content, klass)
        _readouts(root, klass, content)
        _even_button_rows(root)
        if content.get('layout', {}).get('direction') == 'row' and not content['layout'].get('wrap'):
            # Split page (sidebar beside the task pane): each scrolling pane shares its own free height.
            for pane in content.get('children', []):
                if pane.get('kind') == 'container' and pane.get('layout', {}).get('overflow') == 'scroll':
                    _share_height(pane, klass)
        if _fill[0] and klass in ('roomy', 'workspace', 'round_large'):
            for grid in _walk(content):
                # A row of stacked tiles needs room for the symbol above the label.
                rows = [row for row in grid.get('children', []) if str(row.get('id', '')).startswith('prow')
                        and all(child.get('kind') == 'button' for child in row.get('children', []))]
                if rows and all(row['layout'].get('grow') for row in rows):
                    for row in rows:
                        row['layout'].update(basis=max(row['layout'].get('basis', 0), 56), min_height=max(row['layout'].get('min_height', 0), 56))
                    total = sum(row['layout']['min_height'] for row in rows) + (len(rows) - 1) * grid['layout'].get('gap', 4)
                    if grid['layout'].get('min_height', 0) < total and 'min_height' in grid['layout']:
                        grid['layout'].update(basis=total, min_height=total)
            for node in _walk(content):
                if node.get('kind') == 'button' and 'asset' in node and node.get('layout', {}).get('grow'):
                    node['icon_stack'] = True
                    if klass == 'workspace' and not node.get('style', {}).get('text_role', '').startswith('medium'):
                        node.setdefault('style', {})['text_role'] = 'section'  # a large tile reads at a distance


def _polish(screen, budget):
    if _level[0] == 'full':
        add_workspace_twins(screen, budget)
        add_round_twins(screen, budget)
        add_short_twins(screen, budget)
    _roomy_serves_round[0] = not any(layout_class(variant) == 'round_large' for variant in screen.get('variants', []))
    if 'root' in screen:
        polish_root(screen['root'], 'roomy')
    for variant in screen.get('variants', []):
        polish_root(variant['root'], layout_class(variant))


def polish_screen(screen, budget=108000, dashboard=False, prune=None):
    """Apply the presentation rules to the default root and to every variant root.

    A document close to the engine's decode budget gets a leaner version of the
    pass, so the pass can never make a screen undecodable.
    """
    import json
    import sys
    from copy import deepcopy
    if 'smoothie-control:route-alias' in screen.get('extensions', {}):
        return screen
    if os.environ.get('SC_PRESENTATION') == 'off':  # verification: compare behaviour with and without the pass
        return screen
    original = deepcopy(screen)
    limit = DECODE_BUDGET - _DECODE_MARGIN
    _fill[0] = dashboard
    for level in ('full', 'lean', 'bare'):
        _level[0] = level
        candidate = deepcopy(original)
        _polish(candidate, budget)
        # The budget is measured on what ships: the size-named sets drop the variants their displays cannot select.
        if document_cost(prune(deepcopy(candidate)) if prune else candidate) <= limit:
            break
    else:
        candidate = original
        level = 'none'
    _level[0] = 'full'
    _fill[0] = False
    if level != 'full':
        print(json.dumps({'type': 'warning', 'screen': screen.get('id') or screen.get('title'),
                          'presentation': level, 'reason': 'document near the decode budget'}), file=sys.stderr)
    screen.clear()
    screen.update(candidate)
    return screen
