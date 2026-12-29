# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Share compatible authored nodes across a finite set of screen versions."""

from collections import defaultdict
from copy import deepcopy
import json


def arguments_condition(arguments):
    return ' && '.join(f'parameters.{name} == {json.dumps(value)}' for name, value in arguments.items())


def any_condition(conditions):
    return ' || '.join(f'({condition})' for condition in conditions)


def and_condition(original, extra):
    return f'({original}) && ({extra})' if original else extra


def select_value(branches):
    """Return a binding value for each alternative, with the last as the finite-domain fallback."""
    return ''.join(f'({condition}) ? ({value}) : ' for condition, value in branches[:-1]) + f'({branches[-1][1]})'


def _groups(items):
    groups = defaultdict(list)
    for condition, data in items:
        groups[json.dumps(data, ensure_ascii=False, sort_keys=True)].append((condition, data))
    return list(groups.values())


def guard_node(original, condition):
    node = deepcopy(original)
    node['visible_when'] = and_condition(node.get('visible_when'), condition)
    return node


def _guard_nodes(alternatives):
    return [guard_node(group[0][1], any_condition(condition for condition, _ in group))
            for group in _groups(alternatives)]


def merge_body(alternatives):
    if len({len(nodes) for _, nodes in alternatives}) != 1:
        return [guard_node(node, condition) for condition, nodes in alternatives for node in nodes]
    result = []
    for index in range(len(alternatives[0][1])):
        result.extend(_merge_node([(condition, nodes[index]) for condition, nodes in alternatives]))
    return result


def _merge_node(alternatives):
    first = deepcopy(alternatives[0][1])
    if all(node == first for _, node in alternatives):
        return [first]
    # Keep controller actions, accessibility, widget limits and explicit IDs together.
    # Conditional branches only repeat a node when those authored fields differ.
    variable = {'children', 'text', 'bindings'}
    fixed = {key: value for key, value in first.items() if key not in variable}
    if any({key: value for key, value in node.items() if key not in variable} != fixed
           for _, node in alternatives):
        return _guard_nodes(alternatives)
    if all('children' in node for _, node in alternatives):
        first['children'] = merge_body([(condition, node['children']) for condition, node in alternatives])
    elif any('children' in node for _, node in alternatives):
        return _guard_nodes(alternatives)
    if first.get('kind') != 'text' or not all('text' in node for _, node in alternatives):
        if any({key: node.get(key) for key in ('text', 'bindings')} !=
               {key: first.get(key) for key in ('text', 'bindings')} for _, node in alternatives):
            return _guard_nodes(alternatives)
        return [first]
    if any(set(node.get('bindings', {})) - {'text'} for _, node in alternatives):
        return _guard_nodes(alternatives)
    expressions = [(condition, node.get('bindings', {}).get('text') or json.dumps(node['text'], ensure_ascii=False))
                   for condition, node in alternatives]
    if len({expression for _, expression in expressions}) > 1:
        first['bindings'] = {'text': select_value(expressions)}
    return [first]


def route_alias(screen_id, title, destination, arguments):
    """Keep direct legacy paths resolvable without duplicating the destination tree."""
    return {
        'schema_version': '0.1',
        'id': screen_id,
        'title': title,
        'root': {
            'id': 'route-alias-fallback',
            'kind': 'text',
            'text': 'Update Smoothie Control to open this screen.',
        },
        'extensions': {
            'smoothie-control:route-alias': {
                'kind': 'navigate',
                'target': destination + '.yaml',
                'arguments': arguments,
            },
        },
    }
