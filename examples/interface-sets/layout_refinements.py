# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Task-specific presentation choices applied after size filtering and node numbering.

Each file groups visually equivalent edits by task. Match the size selector,
screen identity and original node kind and label so a reordered tree cannot
silently give an unrelated control the previous control's presentation.
"""
from functools import lru_cache
import json
from pathlib import Path

DIRECT = {'icon_stack', 'text_align'}
LAYOUT = {'align', 'basis', 'direction', 'gap', 'grow', 'height', 'justify',
          'max_height', 'min_height', 'min_width', 'padding', 'wrap'}


@lru_cache(maxsize=None)
def _rules(task):
    path = Path(__file__).with_name('layout-refinements') / (task + '.json')
    return json.loads(path.read_text())['layouts'] if path.is_file() else []


def _nodes(root):
    yield root
    for child in root.get('children', []):
        yield from _nodes(child)


def _raise_maximum(layout):
    """A refined minimum wins over the maximum computed before it; the engine rejects the reverse."""
    for low, high in (('min_width', 'max_width'), ('min_height', 'max_height')):
        if all(isinstance(layout.get(field), (int, float)) for field in (low, high)):
            layout[high] = max(layout[high], layout[low])


def refine_layout(screen, task):
    """Apply local refinements without changing the controls or their actions."""
    for rule in _rules(task):
        if screen['id'] not in rule['screens']:
            continue
        for variant in [{'root': screen['root']}, *screen.get('variants', [])]:
            selector = {k: v for k, v in variant.items() if k != 'root'}
            if selector not in rule['selectors']:
                continue
            nodes = {node.get('id'): node for node in _nodes(variant['root'])}
            for identifier, kind, label, fields in rule['controls']:
                node = nodes.get(identifier)
                if not node or node['kind'] != kind or node.get('text') != label:
                    continue
                for field, value in fields.items():
                    if field in DIRECT:
                        node[field] = value
                    elif field in LAYOUT:
                        node.setdefault('layout', {})[field] = value
                    elif field == 'text_role':
                        node.setdefault('style', {})[field] = value
                    else:
                        raise ValueError(f'Unsupported layout refinement {field} in {task}')
                _raise_maximum(node.get('layout', {}))


def align_workspace_rail(root):
    """Keep the same rail when a task uses a larger type scale than its siblings."""
    for split in root.get('children', []):
        panes = split.get('children', [])
        if len(panes) != 3 or split.get('layout', {}).get('direction') != 'row':
            continue
        rail = panes[0]
        children = rail.get('children', [])
        if len(children) < 4 or children[3]['kind'] != 'menu_link':
            continue
        if not all(len(tile.get('children', [])) == 2 for tile in children[:3]):
            continue
        root['layout'].update(padding=8, gap=3)
        header = root['children'][0]
        header['layout'].update(min_height=34, gap=6)
        for node in header.get('children', []):
            if node['kind'] == 'icon':
                node['layout'].update(width=24, height=24)
            elif node['kind'] == 'text':
                node['style']['text_role'] = 'compact_title'
        split['layout']['gap'] = 14
        rail['layout'].update(width=260, gap=6)
        for tile in children[:3]:
            tile['layout'].update(direction='row', align='center', padding=6, gap=6)
            label, value = tile['children']
            label['style']['text_role'] = 'caption'
            label['layout'].update(grow=0, basis=78)
            value['style']['text_role'] = 'body'
            value['layout'].update(grow=1, basis=0)
            for node in (label, value):
                node['text_align'] = 'start'
        return rail['id']
