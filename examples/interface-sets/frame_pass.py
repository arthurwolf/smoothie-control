# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Move each interface set's repeated page header and footer into one shared frame file.

Run by generate.py after every screen of a set is built and before any is written. A screen takes part when every
size variant has the same shape: [header, one content node, footer]. The header holds an optional icon and the title text,
which move to the screen's `title` and `icon` (read in the frame as page.title and page.icon). Header, footer and the outer
layout of each size class become one frame variant. A screen whose header or footer is not the set's common one for its size
class keeps its own copy and says `frame: none` with the reason.
"""
import collections
import copy
import json

FRAME_FILE = 'frame.yaml'
CONDITION_KEYS = ('shape', 'min_width', 'max_width', 'min_height', 'max_height', 'density')


def _strip_ids(node):
    if isinstance(node, dict):
        return {key: _strip_ids(value) for key, value in node.items() if key != 'id'}
    if isinstance(node, list):
        return [_strip_ids(value) for value in node]
    return node


def _units(screen):
    """(condition key, priority, root, variant dict or None) for the base root and every variant."""
    yield None, None, screen['root'], None
    for variant in screen.get('variants') or []:
        yield tuple(variant.get(key) for key in CONDITION_KEYS), variant.get('priority', 0), variant['root'], variant


def _split(root, title):
    """Return the parts of one root, or the reason it is not standard-shaped."""
    children = root.get('children') or []
    if root.get('kind') != 'container' or len(children) != 3:
        return None, 'root is not header, one content node and footer'
    header, content, footer = children
    if header.get('kind') != 'container' or footer.get('kind') != 'container':
        return None, 'header or footer is not a container'
    header_children = header.get('children') or []
    heading = header_children[-1] if header_children else None
    if not heading or heading.get('kind') != 'text':
        return None, 'header has no title text'
    icon = header_children[0] if len(header_children) == 2 else None
    if len(header_children) not in (1, 2) or (icon is not None and icon.get('kind') != 'icon'):
        return None, 'header has an unusual child list'
    bound = (heading.get('bindings') or {}).get('text')
    if bound is None and heading.get('text') != title:
        return None, 'title text differs from the screen title in this size class'
    if bound is not None and set(heading.get('bindings') or {}) != {'text'}:
        return None, 'heading has other bindings'
    if icon is not None and (icon.get('bindings') or {}).get('text') is None and not icon.get('asset'):
        return None, 'icon has no asset'
    if icon is not None and set(icon.get('bindings') or {}) - {'text'}:
        return None, 'icon has other bindings'
    return dict(root=root, header=header, heading=heading, icon=icon, content=content, footer=footer, bound=bound), None


def _skeleton(parts):
    header = _strip_ids(parts['header'])
    heading = header['children'][-1]
    heading.pop('text', None)
    heading.pop('a11y', None)
    heading.pop('bindings', None)
    if parts['icon'] is not None:
        icon = header['children'][0]
        for key in ('asset', 'a11y', 'bindings'):
            icon.pop(key, None)
    outer = {key: value for key, value in _strip_ids(parts['root']).items() if key != 'children'}
    return json.dumps([outer, header, _strip_ids(parts['footer'])], sort_keys=True)


def _page_value(parts, title):
    """The screen-level title bind and icon the units agree on, or a reason."""
    icon = parts['icon']
    return (parts['bound'], icon.get('asset') if icon is not None else None)


def apply(family, screens):
    """screens: key -> screen dict, mutated in place. Returns (frame dict or None, {key: reason for frame: none})."""
    analysis = {}
    reasons = {}
    for key, screen in screens.items():
        title = screen.get('title')
        units = []
        reason = None
        if not title:
            reason = 'screen has no title'
        else:
            for condition, priority, root, variant in _units(screen):
                if variant is not None and (variant.get('when') or variant.get('density') is not None):
                    reason = 'size variant is conditional on the machine profile or density'
                    break
                parts, why = _split(root, title)
                if parts is None:
                    reason = why
                    break
                units.append((condition, priority, parts))
        if reason is None:
            titles = {parts['bound'] for _, _, parts in units}
            icons = {parts['icon'].get('asset') for _, _, parts in units if parts['icon'] is not None and parts['icon'].get('asset')}
            if len(titles) > 1:
                reason = 'title expression differs between size classes'
            elif len(icons) > 1:
                reason = 'icon differs between size classes'
        if reason is not None:
            reasons[key] = reason
            continue
        analysis[key] = units

    # The common header and footer of each size class, over every standard-shaped screen.
    votes = collections.defaultdict(collections.Counter)
    sample = {}
    priorities = collections.defaultdict(collections.Counter)
    for units in analysis.values():
        for condition, priority, parts in units:
            signature = _skeleton(parts)
            votes[condition][signature] += 1
            sample.setdefault((condition, signature), parts)
            priorities[condition][priority] += 1
    common = {condition: counter.most_common(1)[0][0] for condition, counter in votes.items()}

    migrating = {}
    for key, units in analysis.items():
        mismatch = [condition for condition, _, parts in units if _skeleton(parts) != common[condition]]
        if mismatch:
            reasons[key] = 'header or footer differs from the set\'s common one for a size class'
        else:
            migrating[key] = units
    if not migrating:
        return None, {key: 'no screen shares a common header and footer' for key in screens}

    def frame_root(parts, with_icon):
        header = copy.deepcopy(parts['header'])
        header['id'] = 'frame_header'
        children = []
        if parts['icon'] is not None:
            icon = copy.deepcopy(parts['icon'])
            icon.pop('asset', None)
            icon.pop('a11y', None)
            icon['id'] = 'frame_icon'
            icon['bindings'] = {'asset': 'page.icon', 'text': 'page.title'}
            children.append(icon)
        heading = copy.deepcopy(parts['heading'])
        heading.pop('text', None)
        heading.pop('a11y', None)
        heading['id'] = 'frame_title'
        heading['bindings'] = {'text': 'page.title'}
        children.append(heading)
        header['children'] = children
        footer = _renumber(copy.deepcopy(parts['footer']), 'frame_footer')
        outlet = {'kind': 'container', 'id': 'frame_outlet', 'outlet': True}
        root = {key: value for key, value in copy.deepcopy(parts['root']).items() if key != 'children'}
        root['id'] = 'frame_root'
        root['children'] = [header, outlet, footer]
        return root

    frame = {'schema_version': '0.1', 'id': family + '-frame', 'title': 'Page frame'}
    base_parts = sample[(None, common[None])] if None in common else None
    if base_parts is None:
        return None, {key: 'no screen has a base-size layout' for key in screens}
    frame['root'] = frame_root(base_parts, True)
    variants = []
    for condition in sorted((c for c in common if c is not None), key=lambda c: tuple('' if v is None else str(v) for v in c)):
        parts = sample[(condition, common[condition])]
        variant = {key: value for key, value in zip(CONDITION_KEYS, condition) if value is not None}
        variant['priority'] = priorities[condition].most_common(1)[0][0]
        variant['root'] = frame_root(parts, True)
        variants.append(variant)
    if variants:
        frame['variants'] = variants

    # A frame is kept only when it is smaller than the header and footer copies it replaces.
    def size(value):
        return len(json.dumps(value, separators=(',', ':')))
    removed = sum(size(parts['header']) + size(parts['footer']) for units in migrating.values() for _, _, parts in units)
    if size(frame) >= removed:
        return None, {key: 'a frame would be larger than the %d screens it serves' % len(migrating) for key in screens}

    for key, units in migrating.items():
        screen = screens[key]
        parts0 = units[0][2]
        bound = parts0['bound']
        icon_asset = next((parts['icon'].get('asset') for _, _, parts in units if parts['icon'] is not None and parts['icon'].get('asset')), None)
        for condition, _, parts in units:
            if condition is None:
                screen['root'] = parts['content']
        for variant, (_, _, parts) in zip(screen.get('variants') or [], units[1:]):
            variant['root'] = parts['content']
        if bound is not None:
            screen['title_bind'] = bound
        if icon_asset:
            screen['icon'] = icon_asset
    return frame, {key: reasons[key] for key in reasons}


def _renumber(node, prefix, counter=None):
    counter = counter if counter is not None else [0]
    counter[0] += 1
    node['id'] = prefix if counter[0] == 1 else f'{prefix}_{counter[0]}'
    for child in node.get('children') or []:
        _renumber(child, prefix, counter)
    return node
