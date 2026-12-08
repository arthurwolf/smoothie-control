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

    def __init__(self, *, information=False, preferences=False, utilities=False, processes=False, workflows=False):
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
        if processes:
            self.tasks.append(('jobs', 'shared/machine-v1/jobs/controller-files', INFORMATION_CONSUMERS - PI_FILE_CONSUMERS))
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
        if screen.get('parameters'):
            raise ValueError(f'Cannot relocate the parameterized pilot screen {family}/{key}')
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

    def requirements(self, family):
        """Derive activation prerequisites from all canonical roots and variants."""
        required = set()
        for destination, screen in self.bodies.items():
            if family not in self.consumers[destination]:
                continue
            required.add(destination + '.yaml')
            pending = [screen]
            while pending:
                node = pending.pop()
                if isinstance(node, dict):
                    if node.get('kind') == 'navigate':
                        required.add(node['target'])
                    if 'asset' in node:
                        required.add(node['asset'])
                    pending.extend(node.values())
                elif isinstance(node, list):
                    pending.extend(node)
            for field in ('theme', 'frame'):
                if field in screen and screen[field] != 'none':
                    required.add(screen[field])
        return sorted(required)
