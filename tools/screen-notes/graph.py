"""Screen inventory and navigation graph, as the screen reviewer sees them."""
from dataclasses import dataclass
import json
from pathlib import Path
import re
import yaml

SCREEN_ROOTS = ('examples', 'demos', 'firmware/content/system')
START, END = '# --- screen notes ---\n', '# --- end screen notes ---\n'
BLOCK = re.compile(re.escape(START) + r'(?:#.*\n)*?' + re.escape(END))


def load(path):
    return yaml.load(path.read_text(), Loader=yaml.CSafeLoader)


UNAVAILABLE = 'This screen is outside the current interface'


@dataclass
class Screen:
    """Only keep the fields used for notes and routes after decoding each file."""
    title: str
    alias: dict
    unavailable: bool
    links: tuple[tuple[str, str], ...]


def screens(project):
    """Every YAML screen document below the reviewer's roots, keyed by relative path."""
    found = {}
    for root in SCREEN_ROOTS:
        for file in sorted((project / root).rglob('*.yaml')):
            relative = file.relative_to(project).as_posix()
            if relative.startswith('demos/c6-compact/'):
                continue
            try:
                document = load(file)
            except FileNotFoundError:  # removed while scanning
                continue
            if isinstance(document, dict) and document.get('id') and isinstance(document.get('root'), dict):
                alias = (document.get('extensions') or {}).get('smoothie-control:route-alias')
                found[relative] = Screen(
                    str(document.get('title') or document['id']),
                    alias or {},
                    UNAVAILABLE in json.dumps(document['root']),
                    tuple(screen_links(document)),
                )
    return found


def package_of(path):
    parts = path.split('/')
    return '/'.join(parts[:3 if parts[1] == 'interface-sets' or parts[0] == 'firmware' else 2])


def alias_of(document):
    alias = document.alias
    if isinstance(alias, dict) and alias.get('kind') == 'navigate':
        return alias.get('target')


def label_of(node):
    accessibility = node.get('a11y')
    for value in (node.get('text'), node.get('label'), accessibility.get('label') if isinstance(accessibility, dict) else None, node.get('title')):
        if isinstance(value, str) and value.strip():
            return ' '.join(value.split())


def links(value, label=None, event=None):
    """Yield (control label, target) for every navigate action below value."""
    if isinstance(value, list):
        for item in value:
            if isinstance(item, (dict, list)):
                yield from links(item, label, event)
    elif isinstance(value, dict):
        if value.get('kind') == 'navigate' and isinstance(value.get('target'), str):
            yield label or (event + ' gesture' if event else 'automatic'), value['target']
            return
        label = label_of(value) or label
        for key, item in value.items():
            if not isinstance(item, (dict, list)):
                continue
            inside = key if event == '' else event
            if key in ('events', 'gestures'):
                inside = ''
            yield from links(item, label, inside)


def screen_links(document):
    for key, value in document.items():
        if key in ('root', 'variants', 'events', 'gestures'):
            yield from links({key: value})


class Package:
    """Shortest routes from a package's entry screen."""

    def __init__(self, project, root, documents):
        self.project, self.root, self.documents = project, root, documents
        manifest = project / root / 'package.yaml'
        self.entry = load(manifest).get('entry_screen', 'home.yaml') if manifest.exists() else None
        self.incoming, self.best = {}, {}
        if self.entry:
            self._walk()

    def file(self, route):
        if route.startswith('shared/'):
            return 'examples/shared-screens/' + route[len('shared/'):]
        return self.root + '/' + route

    def canonical(self, route):
        document = self.documents.get(self.file(route))
        target = document and alias_of(document)
        return target if target and self.file(target) in self.documents else route

    def title(self, route):
        document = self.documents[self.file(route)]
        return document.title

    def _walk(self):
        start = self.canonical(self.entry)
        self.best = {start: [(None, start)]}
        queue = [start]
        for route in queue:
            for label, target in self.documents[self.file(route)].links:
                if self.file(target) not in self.documents:
                    continue
                target = self.canonical(target)
                if target == route:
                    continue
                self.incoming.setdefault(target, {}).setdefault(route, label)
                if target not in self.best:
                    self.best[target] = self.best[route] + [(label, target)]
                    queue.append(target)

    def routes(self, route, limit=3):
        """Up to limit routes, each arriving from a different screen."""
        route = self.canonical(route)
        if self.entry and route == self.canonical(self.entry):
            return [[(None, route)]]
        found = []
        for source, label in self.incoming.get(route, {}).items():
            path = self.best[source]
            if all(step != route for _, step in path):
                found.append(path + [(label, route)])
        return sorted(found, key=len)[:limit]

    def text(self, path):
        parts = [self.title(path[0][1])]
        parts += [f'[{label}] {self.title(route)}' for label, route in path[1:]]
        return ' > '.join(parts)
