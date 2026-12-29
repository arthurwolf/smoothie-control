"""Read authored packages for the component and Pi action inventories."""
from collections import deque
from dataclasses import dataclass
from pathlib import Path
import sys

import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'firmware/tools'))
from content_tree import (FAMILY_ROOT, SHARED_LIBRARY, bundled_library, content_files,
                          interface_sources, read_content_members, reject_local_shared)
from audit_sd_links import (LOADER, PackageRoutes, authored_children, is_screen_path, references,
                            route_destination, validate_manifest)


@dataclass(frozen=True)
class ScreenPackage:
    manifest: dict
    members: dict
    shared_icons: int
    screens: dict

    @classmethod
    def read(cls, folder, library):
        paths = content_files(folder)
        reject_local_shared(folder, paths)
        if 'package.yaml' not in paths:
            raise ValueError(f'{folder}: missing package.yaml')
        local = read_content_members(folder, paths)
        members = dict(local)
        package = yaml.load(members['package.yaml'], Loader=LOADER)
        required = set(validate_manifest(package, members))
        common = bundled_library(library, local, required)
        members.update(('shared/' + path, data) for path, data in common)
        missing = required.difference(members)
        if missing:
            raise ValueError(f'{folder}: missing {sorted(missing)}')
        icons = sum(path.startswith('icons/') and path.endswith('.png') for path, _ in common)
        screens = {path: data for path, data in members.items() if is_screen_path(path, package)}
        return cls(package, members, icons, screens)

    @property
    def entry(self):
        return self.manifest['entry_screen']

    def resolved_documents(self, family):
        documents = {}
        routes = PackageRoutes()
        for name, data in self.screens.items():
            source = f'{family}/{name}'
            try:
                document = decode_screen(data)
                routes.add(name, True, route_destination(document))
            except (ValueError, yaml.YAMLError, RecursionError) as exc:
                raise ValueError(f'{source}: {exc}') from exc
            self.check_links(source, references(document))
            documents[name] = document
        check_routes(family, routes)
        return documents

    def check_links(self, source, links):
        for kind, target in links:
            if not isinstance(target, str):
                raise ValueError(f'{source}: expected a literal {kind} target')
            if target not in self.members:
                raise ValueError(f'{source}: missing packaged {kind} {target!r}')
            if kind == 'navigation' and target not in self.screens:
                raise ValueError(f'{source}: navigation requires a screen path: {target}')


def decode_screen(data):
    document = yaml.load(data, Loader=LOADER)
    if not isinstance(document, dict) or not isinstance(document.get('root'), dict):
        raise ValueError('Expected a screen with a root mapping')
    return document


def check_routes(family, routes):
    for path, target, problem in routes.errors():
        raise ValueError(f'{family}/{path}: {problem}: {target}')


def literal_target(value, location):
    if not isinstance(value, str) or not value.strip():
        raise ValueError(f"{location}: expected a nonempty literal screen target")
    return value


def shortest_paths(screens, start, targets, *, allowed=None, denied=None):
    """Keep a shortest literal path. An alias replaces its fallback body."""
    literal_target(start, "route start")
    if start not in screens:
        raise ValueError(f"Missing route start: {start}")
    routes = {start: [start]}
    pending = deque([start])
    while pending:
        page = pending.popleft()
        for target in targets(page):
            if allowed is not None and target not in allowed:
                if denied is not None:
                    denied.add((page, target))
                continue
            if target not in routes:
                routes[target] = routes[page] + [target]
                pending.append(target)
    return routes
