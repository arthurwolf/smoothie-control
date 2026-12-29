# Historical screen authoring only. Do not run or import. Edit the saved YAML and its size variants directly.
"""Author shared machine tasks at the final family-screen boundary."""

from copy import deepcopy

PILOT_CONSUMERS = frozenset({'cnc', 'laser'})
PILOT_DESTINATIONS = {
    'preferences': 'shared/machine-v1/preferences',
    'jobs': 'shared/machine-v1/jobs/file-browser',
}
INFORMATION_CONSUMERS = frozenset({
    'cnc', 'laser', 'lathe', 'marlin', 'plotter', 'printer', 'prusa', 'smoothie-glcd', 'universal',
})
INFORMATION_DESTINATIONS = {
    key: 'shared/machine-v1/information/' + key
    for key in ('live-inputs', 'live-job-time', 'live-power')
}
UTILITY_DESTINATIONS = {
    'alarms': 'shared/machine-v1/diagnostics/alarms',
    'axis-info': 'shared/machine-v1/motion/axis-info',
    'console': 'shared/machine-v1/connection/console',
    'coordinate-systems': 'shared/machine-v1/motion/coordinate-systems',
    'discovery': 'shared/machine-v1/connection/discovery',
    'live-network': 'shared/machine-v1/information/live-network',
    'output-editors': 'shared/machine-v1/outputs/output-editors',
    'tools': 'shared/machine-v1/motion/tools',
}
MACHINE_WORKFLOW_DESTINATIONS = {
    'connection-review': 'shared/machine-v1/connection/review',
    'diagnostics': 'shared/machine-v1/diagnostics/overview',
    'extensions': 'shared/machine-v1/extensions',
    'health-center': 'shared/machine-v1/diagnostics/health',
    'job-center': 'shared/machine-v1/jobs/workflow',
    'job-recovery': 'shared/machine-v1/jobs/recovery',
    'machine-settings': 'shared/machine-v1/machine-settings',
    'observation-center': 'shared/machine-v1/information/overview',
    'work-offset': 'shared/machine-v1/motion/work-offset',
}
PI_FILE_CONSUMERS = PILOT_CONSUMERS | {'printer'}

# Screens that every listed set generates identically except for the document id (plan Task 10, found by
# tools/screen-trace/census.py). Family menus (`home`, `settings`) stay local. A key listed twice has two groups.
_PRINTERS = frozenset({'marlin', 'printer', 'prusa', 'smoothie-glcd'})
_ALL_BUT_LATHE_CNC = INFORMATION_CONSUMERS
IDENTICAL_GROUPS = [
    ('absolute-move', INFORMATION_CONSUMERS), ('cancel-confirm', INFORMATION_CONSUMERS), ('probe', INFORMATION_CONSUMERS),
    ('stop', INFORMATION_CONSUMERS), ('homing', INFORMATION_CONSUMERS - {'lathe'}), ('status', INFORMATION_CONSUMERS - {'lathe'}),
    ('zero-confirm', INFORMATION_CONSUMERS - {'lathe'}),
    ('connection', frozenset({'cnc', 'laser', 'printer'})), ('connection-alt', frozenset({'lathe', 'marlin', 'plotter', 'prusa', 'smoothie-glcd', 'universal'})),
    ('coordinate-center', frozenset({'cnc', 'marlin', 'printer', 'prusa'})), ('coordinate-center-alt', frozenset({'laser', 'plotter'})),
    ('motion', frozenset({'laser', 'plotter'})), ('motion-alt', _PRINTERS),
    ('spindle', frozenset({'cnc', 'laser', 'lathe', 'plotter'})), ('spindle-alt', _PRINTERS | {'universal'}),
    ('temperature', frozenset({'cnc', 'laser', 'lathe', 'plotter'})), ('temperature-alt', _PRINTERS | {'universal'}),
    ('tune', frozenset({'cnc', 'lathe', 'plotter'})), ('tune-alt', _PRINTERS),
    ('z-offset', frozenset({'cnc', 'lathe'})), ('z-offset-alt', _PRINTERS),
    ('babystep', _PRINTERS), ('filament', _PRINTERS), ('leveling', _PRINTERS), ('peripherals', _PRINTERS), ('prepare', _PRINTERS),
    ('workspace-guide', _PRINTERS),
    ('job', frozenset({'marlin', 'prusa', 'smoothie-glcd'})), ('job-review', frozenset({'marlin', 'prusa', 'smoothie-glcd'})),
    ('print-preflight', frozenset({'marlin', 'prusa', 'smoothie-glcd'})),
]

# Parameterized screens. Old paths relocate with the caller's arguments. Each set of consumers
# authors one identical body; interfaces left out of a set keep their own version.
EXTRUDER_CONSUMERS = frozenset({'marlin', 'printer', 'prusa', 'smoothie-glcd'})
NINE = INFORMATION_CONSUMERS
LINEAR_CONSUMERS = NINE - {'lathe'}


def _parameter_tasks():
    tasks = [
        ('jog-axis', 'motion/jog-axis', (NINE - {'lathe'}) | {'universal-large'}),
        ('move-axis', 'motion/move-axis', LINEAR_CONSUMERS),
        ('zero-work-origin', 'motion/zero-work-origin', LINEAR_CONSUMERS),
        ('coordinate-system', 'motion/coordinate-system', LINEAR_CONSUMERS),
        ('motion-step-menu', 'motion/motion-step-menu', LINEAR_CONSUMERS - {'universal'}),
        ('tool-detail', 'motion/tool-detail', NINE),
        ('observe-axis', 'information/observe-axis', LINEAR_CONSUMERS),
        ('fan', 'outputs/fan', NINE),
    ]
    for key in ('output-setpoint', 'heater-presets'):
        tasks.append((key, f'outputs/with-extruder/{key}', EXTRUDER_CONSUMERS | {'universal'}))
        tasks.append((key, f'outputs/without-extruder/{key}', NINE - EXTRUDER_CONSUMERS - {'universal'}))
    for key in ('override-adjust', 'override-overview', 'override-presets'):
        tasks.append((key, f'overrides/with-extruder/{key}', EXTRUDER_CONSUMERS))
        tasks.append((key, f'overrides/without-extruder/{key}', frozenset({'cnc', 'lathe', 'plotter'})))
    return [(key, 'shared/machine-v1/' + path, consumers) for key, path, consumers in tasks]


def retarget_navigation(document, destinations):
    """Keep local callbacks and change only declared migration destinations."""
    pending = [document]
    while pending:
        value = pending.pop()
        if isinstance(value, dict):
            target = value.get('target')
            if value.get('kind') == 'navigate' and isinstance(target, str) and target in destinations:
                value['target'] = destinations[target]
            pending.extend(value.values())
        elif isinstance(value, list):
            pending.extend(value)


class SharedTaskPilot:
    """Collect and compare each migrated body before emitting its shared source."""

    def __init__(self, *, information=False, preferences=False, utilities=False, processes=False, workflows=False,
                 parameterized=False):
        tasks = {key: (target, PILOT_CONSUMERS) for key, target in PILOT_DESTINATIONS.items()}
        if information:
            tasks.update({key: (target, INFORMATION_CONSUMERS) for key, target in INFORMATION_DESTINATIONS.items()})
        if preferences:
            tasks['preferences'] = (PILOT_DESTINATIONS['preferences'], INFORMATION_CONSUMERS)
        if utilities:
            tasks.update({key: (target, INFORMATION_CONSUMERS) for key, target in UTILITY_DESTINATIONS.items()})
            axis_target, consumers = tasks['axis-info']
            tasks['axis-info'] = (axis_target, consumers - {'lathe', 'universal'})
        if processes:
            tasks['jobs'] = (PILOT_DESTINATIONS['jobs'], PI_FILE_CONSUMERS)
            tasks['run-printer'] = ('shared/machine-v1/printing/playback', {'marlin', 'prusa', 'smoothie-glcd'})
        if workflows:
            tasks.update({key: (target, INFORMATION_CONSUMERS) for key, target in MACHINE_WORKFLOW_DESTINATIONS.items()})
        self.tasks = [(key, target, consumers) for key, (target, consumers) in tasks.items()]
        # Local file name is the key without the `-alt` suffix of a second group.
        self.tasks.extend((name.removesuffix('-alt'), 'shared/machine-v1/common/' + name, consumers) for name, consumers in IDENTICAL_GROUPS)
        if processes:
            self.tasks.append(('jobs', 'shared/machine-v1/jobs/controller-files', INFORMATION_CONSUMERS - PI_FILE_CONSUMERS))
        if parameterized:
            self.tasks.extend(_parameter_tasks())
        self.bodies = {}
        self.consumers = {target: set() for _, target, _ in self.tasks}
        self.family_routes = {
            family: {key: target for key, target, consumers in self.tasks if family in consumers}
            for family in set().union(*(consumers for _, _, consumers in self.tasks))
        }
        self.shared_consumers = {target: consumers for _, target, consumers in self.tasks}

    def relocate(self, family, key, screen, make_alias):
        """Return the candidate family document and collect its canonical body."""
        available = self.family_routes.get(family, {})
        destination = available.get(key)
        consumers = self.shared_consumers[destination] if destination else (family,)
        # A shared body must preserve a local callback if its consumers use different destinations.
        destinations = {
            f'{old}.yaml': f'{new}.yaml' for old, new in available.items()
            if all(self.family_routes.get(consumer, {}).get(old) == new for consumer in consumers)
        }
        retarget_navigation(screen, destinations)
        if not destination:
            return screen
        canonical = deepcopy(screen)
        canonical['id'] = destination.removeprefix('shared/').replace('/', '-')
        if self.bodies.setdefault(destination, canonical) != canonical:
            raise ValueError(f'{family}/{key} differs from the canonical pilot body')
        self.consumers[destination].add(family)
        return make_alias(screen['id'], screen['title'], destination, {})

    def definitions(self):
        """Return one definition per destination after every consumer was seen."""
        for _, destination, expected in self.tasks:
            if self.consumers[destination] != expected:
                raise ValueError(f'Incomplete shared task consumers for {destination}')
        return self.bodies.items()

    def requirements(self, family, local=None):
        """Derive activation prerequisites from all canonical roots and variants.

        `local` names the screens the family generated; a shared body's link to a local screen the family does not
        have (a hidden control of another machine type) is not a prerequisite."""
        required = set()
        for destination, screen in self.bodies.items():
            if family not in self.consumers[destination]:
                continue
            required.add(destination + '.yaml')
            pending = [screen]
            while pending:
                node = pending.pop()
                if isinstance(node, dict):
                    if node.get('kind') == 'navigate' and not (local is not None and node['target'].endswith('.yaml')
                                                               and not node['target'].startswith('shared/') and node['target'] not in local):
                        required.add(node['target'])
                    if 'asset' in node:
                        asset = node['asset']
                        required.add('shared/' + asset if asset.startswith('icons/') else asset)
                    pending.extend(node.values())
                elif isinstance(node, list):
                    pending.extend(node)
            for field in ('theme', 'frame'):
                if field in screen and screen[field] != 'none':
                    required.add(screen[field])
        return sorted(required)
