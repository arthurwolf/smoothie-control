"""Audit saved first-party YAML. Never create or rewrite a screen."""
import argparse
from collections import defaultdict
from dataclasses import dataclass, field
import json
import sys

import yaml

from inventory_counts import check_documents
from screen_packages import (FAMILY_ROOT, ROOT, SHARED_LIBRARY, PackageRoutes, ScreenPackage,
                             check_routes, content_files, decode_screen, interface_sources,
                             references, route_destination, shortest_paths)


def layout_nodes(root, selector):
    """Visit each authored node once per layout, even with recursive YAML anchors."""
    pending, visited = [(root, selector)], set()
    while pending:
        node, path = pending.pop()
        if not isinstance(node, dict):
            raise ValueError(f'{path}: expected a control mapping')
        if id(node) in visited:
            continue
        visited.add(id(node))
        yield node, path
        children = node.get('children', [])
        if not isinstance(children, list):
            raise ValueError(f'{path}.children: expected a list')
        for index in reversed(range(len(children))):
            pending.append((children[index], f'{path}.children[{index}]'))


def component_sites(screen, registry):
    variants = screen.get('variants', [])
    if not isinstance(variants, list):
        raise ValueError('Expected a variants list')
    for index, layout in enumerate([screen, *variants]):
        label = f'variant:{index}' if index else 'base'
        selector = f'variants[{index - 1}].root' if index else 'root'
        if not isinstance(layout, dict):
            raise ValueError(f'{label}: expected a layout mapping')
        for node, path in layout_nodes(layout.get('root'), selector):
            kind = node.get('kind')
            if isinstance(kind, str) and kind in registry:
                identifier = node.get('id')
                if identifier is not None and not isinstance(identifier, str):
                    raise ValueError(f'{path}.id: expected a string')
                yield kind, label, path, identifier


def collect_usage(screen, registry, locate):
    sites = []
    locations = defaultdict(list)
    for kind, label, path, identifier in component_sites(screen, registry):
        labels = locations[kind]
        if not labels or labels[-1] != label:
            labels.append(label)
        if kind == locate:
            sites.append(dict(layout=label, selector=path, node_id=identifier))
    return locations, sites


def layout_usage(screen, registry):
    locations, _ = collect_usage(screen, registry, None)
    return locations


def screen_kinds(screen, registry):
    return {kind: 'base' in places for kind, places in layout_usage(screen, registry).items()}


@dataclass
class SourceUsage:
    has_base: bool
    layouts: tuple
    families: set = field(default_factory=set)


class ComponentCoverage:
    """One physical source per kind, independent of how many packages bundle it."""

    def __init__(self):
        self.bodies = defaultdict(dict)

    def include(self, family, source, components, locations=None):
        for kind, has_base in components.items():
            layouts = tuple(locations[kind]) if locations is not None else ()
            usage = self.bodies[kind].setdefault(source, SourceUsage(has_base, layouts))
            if usage.has_base != has_base or usage.layouts != layouts:
                raise ValueError(f'{source}: conflicting layouts for {kind}')
            usage.families.add(family)

    def details(self):
        grouped = defaultdict(dict)
        for kind, sources in self.bodies.items():
            for source, usage in sources.items():
                for family in usage.families:
                    grouped[family, kind][source] = list(usage.layouts)
        for (family, kind), sources in sorted(grouped.items()):
            yield dict(type='component_family', family=family, kind=kind, bodies=len(sources),
                       layouts=dict(sorted(sources.items())))

    def rows(self, registry):
        for kind in sorted(registry):
            sources = self.bodies.get(kind, {})
            families = {family for usage in sources.values() for family in usage.families}
            yield dict(type='component', kind=kind, bodies=len(sources),
                       families=sorted(families), sources=sorted(sources),
                       variant_only=sorted(path for path, usage in sources.items() if not usage.has_base))

    def matches(self, kind, parsed):
        for source, usage in sorted(self.bodies.get(kind, {}).items()):
            file = (SHARED_LIBRARY / source.removeprefix('shared/') if source.startswith('shared/')
                    else FAMILY_ROOT / source)
            for site in parsed[source].sites:
                yield dict(type='component_site', kind=kind, source=source,
                           file=file.relative_to(ROOT).as_posix(), families=sorted(usage.families), **site)


@dataclass(frozen=True)
class ScreenFacts:
    data: bytes
    alias: str | None
    links: list
    locations: dict
    sites: list

    def destinations(self):
        if self.alias is not None:
            return [self.alias]
        return sorted({target for kind, target in self.links if kind == 'navigation'})

    @classmethod
    def parse(cls, data, registry, locate):
        screen = decode_screen(data)
        locations, sites = collect_usage(screen, registry, locate)
        return cls(data, route_destination(screen), list(references(screen)), locations, sites)


class ScreenInventory:
    """Share parsed facts while validating links separately for every caller."""

    def __init__(self, registry, *, locate=None):
        if locate is not None and locate not in registry:
            raise ValueError(f'Unknown component kind: {locate}')
        self.registry = registry
        self.locate = locate
        self.parsed = {}
        self.coverage = ComponentCoverage()
        self.shared = set()
        self.aliases = set()
        self.packages = {}
        self.entry_paths = defaultdict(dict)

    def facts(self, key, data):
        if key not in self.parsed:
            try:
                self.parsed[key] = ScreenFacts.parse(data, self.registry, self.locate)
            except (ValueError, yaml.YAMLError, RecursionError) as exc:
                raise ValueError(f'{key}: {exc}') from exc
        facts = self.parsed[key]
        if facts.data != data:
            raise ValueError(f'{key}: shared file changed during inventory')
        return facts

    def include(self, family, package):
        routes = PackageRoutes()
        pages = {}
        edges = {}
        for path, data in package.screens.items():
            key = path if path.startswith('shared/') else family + '/' + path
            facts = self.facts(key, data)
            routes.add(path, True, facts.alias)
            package.check_links(f'{family}/{path}', facts.links)
            pages[key] = (path, facts)
            if self.locate is not None:
                edges[path] = facts.destinations()
        check_routes(family, routes)
        if family == 'demo':
            return
        bodies = redirects = 0
        paths = (shortest_paths(package.screens, package.entry, edges.__getitem__)
                 if self.locate is not None else {})
        for key, (path, facts) in pages.items():
            if facts.alias is not None:
                self.aliases.add(key)
                redirects += 1
                continue
            if facts.sites:
                self.entry_paths[key][family] = paths.get(path)
            components = {kind: 'base' in labels for kind, labels in facts.locations.items()}
            self.coverage.include(family, key, components, facts.locations)
            if key.startswith('shared/'):
                self.shared.add(key)
            else:
                bodies += 1
        self.packages[family] = dict(type='result', family=family, bodies=bodies,
                                     aliases=redirects, bundled_members=len(package.members),
                                     shared_icons=package.shared_icons)

    def totals(self):
        counts = {name: row['bodies'] for name, row in self.packages.items()}
        return counts, len(self.aliases), len(self.shared)

    def rows(self, *, show_components=False, details=False):
        for name in sorted(self.packages):
            yield self.packages[name]
        search = {}
        if self.locate is not None:
            matches = 0
            for site in self.coverage.matches(self.locate, self.parsed):
                matches += 1
                routes = self.entry_paths[site['source']]
                yield dict(site, entry_paths={family: routes[family] for family in site['families']})
            search = dict(located_kind=self.locate, matched_sites=matches)
        if show_components:
            yield from self.coverage.rows(self.registry)
        if details:
            yield from self.coverage.details()
        counts, aliases, shared = self.totals()
        kinds = self.coverage.bodies
        yield dict(type='summary', local=sum(counts.values()), aliases=aliases, shared=shared,
                   components=len(kinds), registered=len(self.registry),
                   unused=sorted(set(self.registry).difference(kinds)), **search)


def metadata(path):
    try:
        document = json.loads(path.read_bytes())
        if not isinstance(document, dict):
            raise ValueError('Expected an object')
        return document
    except (ValueError, RecursionError) as exc:
        raise ValueError(f'{path}: {exc}') from exc


def component_registry():
    path = ROOT / 'contracts/components/registry.json'
    registry = metadata(path).get('components')
    if not isinstance(registry, dict) or not registry:
        raise ValueError(f'{path}: expected a nonempty components object')
    return registry


def check_library():
    path = SHARED_LIBRARY / 'source/library.json'
    policy = metadata(path)
    for field in ('common', 'declared', 'runtime_icons'):
        values = policy.get(field)
        if not isinstance(values, list) or not all(isinstance(v, str) and v for v in values):
            raise ValueError(f'{path}: expected a list of names in {field}')
    icons = policy.get('icons')
    if not isinstance(icons, str) or not icons:
        raise ValueError(f'{path}: missing icons prefix')
    allowed = (*policy['common'], *policy['declared'], icons)
    for name in content_files(SHARED_LIBRARY):
        if not name.startswith(allowed):
            raise ValueError(f'Classify new shared content in source/library.json: {name}')


def inventory(*, show_components=False, details=False, locate=None, update_counts=None):
    registry = component_registry()
    report = ScreenInventory(registry, locate=locate)
    check_library()
    for family, folder in interface_sources(ROOT).items():
        try:
            package = ScreenPackage.read(folder, SHARED_LIBRARY)
        except (OSError, ValueError, yaml.YAMLError, RecursionError) as exc:
            raise ValueError(f'{family}/package.yaml: {exc}') from exc
        report.include(family, package)
    icons = SHARED_LIBRARY / 'icons'
    for icon in icons.glob('*.png'):
        if icon.read_bytes() != (ROOT / 'assets/icons/tabler/png' / icon.name).read_bytes():
            raise ValueError(f'Icon differs from its licensed source: {icon.name}')
    totals = report.totals()
    if update_counts is not None:
        check_documents(*totals, update_counts, root=FAMILY_ROOT)
    for row in report.rows(show_components=show_components, details=details):
        print(json.dumps(row))
    return totals


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--update-counts', action='store_true', help='Update only catalogue and README counts')
    parser.add_argument('--components', action='store_true',
                        help='List each registered kind, source bodies, variant-only uses and consuming families')
    parser.add_argument('--details', action='store_true', help='Show sources and one-based layout variants per family and component')
    parser.add_argument('--locate', metavar='KIND', help='Show node IDs, selectors and literal entry paths, ignoring runtime conditions and gestures')
    args = parser.parse_args(argv)
    try:
        inventory(show_components=args.components, details=args.details, locate=args.locate,
                  update_counts=args.update_counts)
    except (OSError, ValueError, yaml.YAMLError, RecursionError) as exc:
        print(json.dumps(dict(type='error', error=str(exc))))
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
