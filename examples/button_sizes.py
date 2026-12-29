# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Measured button sizes for authored layouts. Keep these out of runtime code."""
from functools import lru_cache
import json
from pathlib import Path


@lru_cache(maxsize=1)
def _sizes():
    return json.loads(Path(__file__).with_suffix('.json').read_text())


def controls(root):
    """Descend through containers, ignoring actions and parameter expressions."""
    yield root
    for child in root.get('children', []):
        yield from controls(child)


def apply_button_sizes(screen, key=None):
    """Guard each authored size by layout, identity and original caption."""
    sizes = _sizes().get(key or screen["id"])
    if not sizes:
        return
    for index, variant in enumerate([{'root': screen['root']}, *screen.get('variants', [])]):
        record = sizes.get(str(index))
        if not record or record[0] != {k: v for k, v in variant.items() if k != 'root'}:
            continue
        nodes = {n.get('id'): n for n in controls(variant['root'])}
        for key, kind, caption, old_role, role, pixels, icon in record[1]:
            node = nodes.get(key)
            if not node or node['kind'] != kind or node.get('text') != caption:
                continue
            if node.get('style', {}).get('text_role') != old_role:
                continue
            ext = node.get('extensions', {})
            if any(name in ext for name in ('smoothie:font-size', 'smoothie:icon-size', 'smoothie:button-fit')):
                continue
            if role:
                node.setdefault('style', {})['text_role'] = role
            if pixels:
                node.setdefault('extensions', {})['smoothie:font-size'] = pixels
                if icon:
                    node['extensions']['smoothie:icon-size'] = icon
