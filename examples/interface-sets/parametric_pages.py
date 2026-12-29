# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Factor repeated operator pages while preserving literal command and input metadata."""

from copy import deepcopy
from itertools import product
import json

from parametric_nodes import and_condition, any_condition, arguments_condition, merge_body, select_value


AXES = ('x', 'y', 'z', 'a', 'b', 'c')
JOG_AXES = AXES
MODES = ('fine', 'coarse')
SYSTEMS = tuple(f'G{index}' for index in range(54, 60))
OVERRIDES = ('feed', 'flow', 'speed')
OUTPUTS = ('hotend', 'bed', 'fan', 'spindle', 'spindle-normalized')

# Order also supplies the explicit default for each parameter.
TEMPLATES = (
    ('tool-detail', 'Tool', {'tool': ('0', '1', '2', '3')}, 'tool-{tool}'),
    ('coordinate-system', 'Work coordinates', {'system': SYSTEMS}, 'coordinate-{system}'),
    ('zero-work-origin', 'Zero work origin', {'system': SYSTEMS}, 'zero-{system}'),
    ('jog-axis', 'Jog axis', {'axis': JOG_AXES}, 'jog-{axis}'),
    ('move-axis', 'Move axis', {'axis': AXES, 'mode': MODES}, 'move-{axis}-{mode}'),
    ('motion-step-menu', 'Positioning', {'mode': MODES}, '{mode}-motion'),
    ('override-overview', 'Override controls', {'override': OVERRIDES}, '{override}'),
    ('override-adjust', 'Override adjustment', {'override': OVERRIDES}, 'adjust-{override}'),
    ('override-presets', 'Override presets', {'override': OVERRIDES}, 'presets-{override}'),
    ('output-setpoint', 'Output setpoint', {'output': OUTPUTS}, 'setpoint-{output}'),
    ('heater-presets', 'Heater presets', {'heater': ('hotend', 'bed')}, '{heater}'),
)


def _rewrite_routes(nodes, routes, availability, origin):
    """Preserve old route admission before replacing path identity with arguments."""
    for node in nodes:
        for actions in node.get('events', {}).values():
            for action in actions:
                path = action.get('target', '')
                if action.get('kind') != 'navigate' or not path.endswith('.yaml') or path[:-5] not in routes:
                    continue
                legacy = path[:-5]
                target, values = routes[legacy]
                condition = availability(legacy)
                if condition and condition != node.get('visible_when'):
                    node['visible_when'] = and_condition(node.get('visible_when'), condition)
                action['target'] = target + '.yaml'
                action['arguments'] = {**action.get('arguments', {}), **{
                    name: {'expr': 'parameters.' + name} if origin.get(name) == value else value
                    for name, value in values.items()
                }}
        _rewrite_routes(node.get('children', ()), routes, availability, origin)


def add_parametric_pages(pages, titles, availability):
    """Add shared pages and return their declarations and legacy route mapping."""
    routes = {f'observe-{axis}': ('observe-axis', {'axis': axis}) for axis in AXES}
    families = {}
    for name, title, domains, pattern in TEMPLATES:
        variants = []
        for values in product(*domains.values()):
            arguments = dict(zip(domains, values))
            legacy = pattern.format(**arguments).lower()
            routes[legacy] = (name, arguments)
            variants.append((legacy, arguments))
        families[name] = (title, domains, variants)
    metadata = {}
    for name, (title, domains, variants) in families.items():
        body = []
        headings = []
        conditions = []
        needs_availability = False
        for legacy, arguments in variants:
            condition = arguments_condition(arguments)
            nodes = deepcopy(pages[legacy])
            _rewrite_routes(nodes, routes, availability, arguments)
            body.append((condition, nodes))
            headings.append((condition, json.dumps(titles[legacy], ensure_ascii=False)))
            allowed = availability(legacy)
            needs_availability |= bool(allowed)
            conditions.append(and_condition(allowed, condition))
        titles[name] = title
        pages[name] = merge_body(body)
        metadata[name] = (
            {key: {'values': list(values), 'default': values[0]} for key, values in domains.items()},
            select_value(headings),
            any_condition(conditions) if needs_availability else None,
        )
    return metadata, routes
