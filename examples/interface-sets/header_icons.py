# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Restore title icons after the responsive screen chrome is assembled."""

from copy import deepcopy


def header_icon_additions(screen):
    """Return each missing header icon paired with its existing title row."""
    roots = [screen['root'], *(variant['root'] for variant in screen.get('variants', []))]
    headers = [root['children'][0] for root in roots if root.get('children')]
    template = next((child for header in headers for child in header.get('children', [])
                     if child['kind'] == 'icon'), None)
    if template is None:
        template = {'kind': 'icon', 'asset': 'icons/folder.png',
                    'style': {'foreground': 'accent', 'background': 'transparent'}}
    for index, root in enumerate(roots):
        if not root.get('children'):
            continue
        header = root['children'][0]
        children = header.get('children', [])
        if len(children) != 1 or children[0]['kind'] != 'text':
            continue
        orientation = header.get('layout', {}).get('direction')
        if orientation not in ('row', 'column'):
            continue
        icon = deepcopy(template)
        icon.pop('bindings', None)
        icon.pop('a11y', None)
        icon['id'] = header['id'] + '-title-icon'
        height = header['layout'].get('height')
        size = min(12, height) if isinstance(height, int) else 12
        icon['layout'] = {'width': size, 'height': size, 'shrink': 0}
        yield index, header, icon


def restore_header_icons(screen):
    for _, header, icon in header_icon_additions(screen):
        header['children'].insert(0, icon)
