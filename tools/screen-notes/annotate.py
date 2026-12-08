#!/usr/bin/env python3
"""Write the review notes comment block (description and routes) at the top of every screen.

Idempotent: reruns replace the block. The screen engine ignores comments and the reviewer
leaves the block out of a screen's version hash, so verdicts survive note changes.
"""
import argparse
import json
from pathlib import Path

from graph import BLOCK, END, START, Package, load, package_of, screens

HERE = Path(__file__).resolve().parent
SOURCE_LIMIT = 262144
UNAVAILABLE = 'This screen is outside the current interface'
NAMES = {'cnc': 'CNC', 'laser': 'Laser', 'lathe': 'Lathe', 'marlin': 'Marlin', 'plotter': 'Plotter',
         'printer': 'Printer', 'prusa': 'Prusa', 'smoothie-glcd': 'Smoothie GLCD', 'universal': 'Universal',
         'universal-large': 'Universal Large', 'universal-small': 'Universal Small', '3d-printer': 'Demo printer'}
# Screens the panel opens itself, so no on-screen link leads to them.
AUTOMATIC = {
    'firmware/content/system/': 'Shown by the panel itself while loading a screen; no button leads here.',
    'examples/shared-screens/gestures-v1/': 'Opened by a special press (long, double or repeated press) configured on the device, not by a link on a screen.',
    'examples/component-lab/': 'No route: standalone developer test screen, not part of any interface.',
    'examples/change-triggers/': 'No route: standalone developer test screen, not part of any interface.',
    'examples/flex-wrap/': 'No route: standalone developer test screen, not part of any interface.',
}


def forwarded(path, documents):
    """The screen file a route alias opens, with the alias arguments."""
    alias = (documents[path].get('extensions') or {}).get('smoothie-control:route-alias')
    if not alias:
        return None, {}
    target = alias['target']
    file = ('examples/shared-screens/' + target[len('shared/'):] if target.startswith('shared/')
            else package_of(path) + '/' + target)
    return (file if file in documents else None), alias.get('arguments') or {}


def describe(path, documents, table):
    folder, stem = path.split('/')[-2], path.rsplit('/', 1)[1][:-len('.yaml')]
    file, arguments = forwarded(path, documents)
    if file:
        text = describe(file, documents, table)
        if not arguments:
            return text
        given = ', '.join(f'{key} = {value}' for key, value in arguments.items())
        return (f'Old name that forwards straight to {file.rsplit("/", 1)[-1]} ({given}); '
                f'the routes shown lead to that screen. {text}')
    text = table.get(f'{folder}/{stem}') or table.get(stem)
    if not text:  # a new screen must not break regeneration
        print(json.dumps({'type': 'warning', 'path': path, 'message': 'no description in descriptions.yaml'}))
        return 'No description yet: add one in tools/screen-notes/descriptions.yaml.'
    if UNAVAILABLE in json.dumps(documents[path]['root']):
        text += ' In this interface set it only shows a "not available" notice with a way out.'
    return text


def routes(path, documents, packages):
    root = package_of(path)
    if path.startswith('examples/shared-screens/'):
        route = 'shared/' + path[len('examples/shared-screens/'):]
        found = [(len(way), f'{NAMES.get(name.rsplit("/", 1)[1], name)}: {package.text(way)}', way[-1][0], way)
                 for name, package in packages.items() for way in package.routes(route)
                 if package.file(route) in documents]
        # Shortest first, preferring different arrival screens over the same route in each family.
        chosen, seen = [], set()
        for _, text, _, way in sorted(found, key=lambda item: (item[0], item[1])):
            key = way[-2][1] if len(way) > 1 else None
            if key not in seen:
                seen.add(key)
                chosen.append(text)
        if chosen:
            return chosen[:3]
    else:
        package = packages.get(root)
        if package and package.entry:
            route = path[len(root) + 1:]
            ways = package.routes(route)
            if ways:
                if len(ways[0]) == 1:
                    return [f'{package.title(ways[0][0][1])} is the start screen of this interface.']
                return [package.text(way) for way in ways]
    file, _ = forwarded(path, documents)
    if file and not file.startswith('examples/shared-screens/'):
        return routes(file, documents, packages)
    for prefix, text in AUTOMATIC.items():
        if path.startswith(prefix):
            return [text]
    return ['No route found: no on-screen link in the current interface leads here.']


def block(description, paths):
    lines = [f'# description: {json.dumps(description, ensure_ascii=False)}', '# paths:']
    lines += [f'#   - {json.dumps(path, ensure_ascii=False)}' for path in paths]
    return START + '\n'.join(lines) + '\n' + END


def annotate(project):
    project = Path(project).resolve()
    table = load(HERE / 'descriptions.yaml')
    documents = screens(project)
    roots = sorted({package_of(path) for path in documents if not path.startswith('examples/shared-screens/')})
    packages = {root: Package(project, root, documents) for root in roots}
    packages = {root: package for root, package in packages.items() if package.entry}
    written = unrouted = 0
    for path in documents:
        notes = block(describe(path, documents, table), routes(path, documents, packages))
        unrouted += 'No route' in notes
        file = project / path
        try:
            source = file.read_text()
        except FileNotFoundError:  # removed while annotating
            continue
        updated = notes + BLOCK.sub('', source)
        if len(updated.encode()) > SOURCE_LIMIT:
            raise SystemExit(f'{path} would exceed the {SOURCE_LIMIT} byte screen source limit')
        if updated != source:
            file.write_text(updated)
            written += 1
    print(json.dumps({'type': 'summary', 'screens': len(documents), 'written': written, 'without_route': unrouted}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, default=HERE.parent.parent)
    annotate(parser.parse_args().project)
