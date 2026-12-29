# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Layout adaptation for the 640 × 172 control panel."""

from copy import deepcopy
import json

def long_bar_rails(root):
    """Move the generated screen chrome while preserving actions and node IDs."""
    rail = deepcopy(root)
    header, *middle, footer = rail['children']
    title = next(child for child in header['children'] if child['kind'] == 'text')
    title.update(text_rotation=-90, wrap='none', max_lines=1, layout={'shrink': 0})
    title['style']['text_role'] = 'micro' if len(title.get('text', '')) > 23 else 'caption'
    for icon in header['children']:
        if icon['kind'] == 'icon':
            icon['layout'].update(width=18, height=18)
    header['layout'] = dict(direction='column', align='center', justify='center', gap=6, padding=6, shrink=0)
    header['style'].update(background='surface', radius=8)

    # Keep task actions with their content. The rail is reserved for navigation
    # and Stop, so a long task label cannot determine the rail width.
    controls = []
    task_actions = []
    for button in footer['children']:
        icon = {'Back': 'arrow-left', 'Stop': 'player-stop', 'Setup': 'settings', 'Settings': 'settings'}.get(button.get('text'))
        if not icon:
            task_actions.append(button)
            continue
        button.update(asset=f'icons/{icon}.png', icon_stack=True, wrap='none', max_lines=1)
        button['layout'] = dict(basis=0, grow=1)
        controls.append(button)
    if task_actions:
        middle.insert(0, dict(kind='container', id='long_bar_tasks', children=task_actions,
                              layout=dict(direction='row', gap=6, shrink=0)))
    if len(middle) == 1 and middle[0].get('layout', {}).get('grow'):
        body = middle[0]
    else:
        body = dict(kind='container', id='long_bar_body', children=middle,
                    layout=dict(direction='column', grow=1, basis=0, min_width=0, gap=4))
    # The rails are siblings of the scroll viewport and stay in the same position.
    body['layout']['overflow'] = 'scroll'
    rail['layout'].pop('overflow', None)
    footer['children'] = controls
    footer['layout'] = dict(direction='column', align='stretch', shrink=0, gap=6)
    rail['children'] = [header, body, footer]
    rail['layout'].update(direction='row', align='stretch', gap=8, padding=8)
    return rail


def long_bar_variants(screen):
    """Retain the original variant priority and conditions at the long-bar size."""
    def matches(v):
        return (v.get('shape', 'rect') == 'rect'
                and v.get('min_width', 0) <= 640 <= v.get('max_width', 640)
                and v.get('min_height', 0) <= 172 <= v.get('max_height', 172))

    candidates = sorted((v for v in screen['variants'] if matches(v)),
                        key=lambda v: -v.get('priority', 0))
    candidates.append({'root': screen['root']})
    variants = []
    priority = max((v.get('priority', 0) for v in screen['variants']), default=0) + len(candidates)
    seen_conditions = set()
    for candidate in candidates:
        condition = candidate.get('when')
        if condition is not None and condition in seen_conditions:
            continue
        seen_conditions.add(condition)
        variant = dict(shape='rect', min_width=640, max_width=640, min_height=172,
                       max_height=172, priority=priority, root=long_bar_rails(candidate['root']))
        if 'when' in candidate:
            variant['when'] = candidate['when']
        variants.append(variant)
        if 'when' not in candidate:
            break
        priority -= 1
    return variants


def compact_screen_json(screen):
    """JSON is accepted by the screen reader and saves indentation bytes."""
    return json.dumps(screen, ensure_ascii=False, separators=(',', ':')) + '\n'
