#!/usr/bin/env python3
"""Audit literal screen navigation and asset references in plain interface folders.

With a STAGED argument, audits a card tree written by build_sd_content.py: every
data/screens/src/<folder>/ except shared/ and dot-names is an interface, and
data/screens/src/shared/ is the shared library. Without it, audits the repository
sources the stager would copy (demos/3d-printer as "demo", examples/interface-sets/*,
examples/shared-screens), using the same content rule (content_tree.py).

Each interface's files, plus the shared library as shared/<path>, form the set of
valid targets. Device and utility members are checked in every interface context.
Machine task members are checked in each interface that references them directly
or through another shared member. This checks literal references only, not dynamic
navigation, reachability, asset decoding, rendering or media contents.
"""
import argparse
from collections import defaultdict, deque
import json
import math
from pathlib import Path
import re
import sys

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
from content_tree import (ROOT, SHARED_FOLDER, SHARED_LIBRARY, content_files, FOLDER_NAME,
                          portable_key, check_path_text, reject_local_shared, authoring_only)  # noqa: E402

class ScreenSyntaxError(ValueError):
    def __init__(self, node, message):
        self.problem_mark = node.start_mark
        super().__init__(message)


class DuplicateKey(ScreenSyntaxError):
    def __init__(self, key):
        super().__init__(key, f'Duplicate key {key.value!r} at line {key.start_mark.line + 1}')


def yaml_location(exc, path=None):
    """Expose editor coordinates without serializing a mark's input buffer."""
    mark = getattr(exc, 'problem_mark', None) or getattr(exc, 'context_mark', None)
    if mark is None:
        return {}
    location = {'line': mark.line + 1, 'column': mark.column + 1}
    if path is not None:
        location['path'] = path
    return location


DATE_PREFIX = re.compile(r'[0-9]{4}-[0-9]{2}-[0-9]{2}')
NUMERIC_PREFIX = re.compile(r'[-+]?[0-9.]')
DECIMAL = re.compile(r'-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?')
RESERVED_KEYS = {'__proto__', 'prototype', 'constructor', '<<'}


def screen_scalar(node):
    """Mirror Reader::scalar in native/core/src/content.cpp for implicitly typed values."""
    text = node.value
    if node.style:
        return text
    if text in ('', 'null'):
        return None
    if text in ('true', 'false'):
        return text == 'true'
    if text in ('---', '...', '<<'):
        raise ScreenSyntaxError(node, 'Unsupported YAML construct')
    if NUMERIC_PREFIX.match(text) and not DATE_PREFIX.match(text):
        if not DECIMAL.fullmatch(text):
            raise ScreenSyntaxError(node, 'Invalid decimal representation')
        number = float(text)
        if not math.isfinite(number) or abs(number) > 9007199254740991:
            raise ScreenSyntaxError(node, 'Nonfinite or inexact number')
        if number == 0 and any(c in '123456789' for c in text.lower().partition('e')[0]):
            raise ScreenSyntaxError(node, 'Decimal underflow')
        return int(number) if number.is_integer() else number
    if text.lower() in ('nan', '+nan', '-nan', 'infinity', '+infinity', '-infinity'):
        raise ScreenSyntaxError(node, 'Nonfinite number')
    return text


class ScreenTypes:
    """Keep the restricted scalar rules local to this loader."""

    yaml_implicit_resolvers = {}

    def construct_object(self, node, deep=False):
        if isinstance(node, yaml.ScalarNode):
            if node.tag != self.DEFAULT_SCALAR_TAG:
                raise ScreenSyntaxError(node, 'Unsupported YAML scalar tag')
            return screen_scalar(node)
        return super().construct_object(node, deep=deep)

    def construct_mapping(self, node, deep=False):
        # Native mapping keys are always text, even when the value would be a
        # number or boolean. Keep the node intact for recursive YAML fixtures.
        mapping = {}
        for key, value in node.value:
            if not isinstance(key, yaml.ScalarNode) or not key.value or key.value in RESERVED_KEYS:
                raise ScreenSyntaxError(key, 'Invalid mapping key')
            if key.value in mapping:
                raise DuplicateKey(key)
            mapping[key.value] = self.construct_object(value, deep=deep)
        return mapping


# The libyaml loader parses the multi-megabyte first-party trees far faster when installed.
class ScreenLoader(ScreenTypes, getattr(yaml, 'CSafeLoader', yaml.SafeLoader)):
    pass


LOADER = ScreenLoader
MACHINE_LIBRARY = 'shared/machine-v1/'
ALIAS = 'smoothie-control:route-alias'
PARAMETER_NAME = re.compile(r'[A-Za-z_][A-Za-z_0-9]{0,63}')


def validate_alias_arguments(arguments):
    """Apply the literal subset of decode_actions accepted by screen_route_alias."""
    if len(arguments) > 16:
        raise ValueError('Screen route alias exceeds 16 arguments')
    for name, value in arguments.items():
        if not isinstance(name, str) or not PARAMETER_NAME.fullmatch(name):
            raise ValueError(f'Invalid screen route alias argument name: {name!r}')
        if not isinstance(value, str) or not 1 <= len(value.encode('utf-8')) <= 64:
            raise ValueError(f'Alias argument {name!r} requires a literal string of 1 to 64 UTF-8 bytes')


def route_destination(document):
    """Mirror the structural rules of screen_route_alias in content_decode.cpp."""
    extensions = document.get('extensions', {}) if isinstance(document, dict) else {}
    if not isinstance(extensions, dict) or ALIAS not in extensions:
        return None
    action = extensions[ALIAS]
    if (not isinstance(document.get('root'), dict) or not isinstance(action, dict)
            or set(action) != {'kind', 'target', 'arguments'}
            or action['kind'] != 'navigate' or not isinstance(action['target'], str)
            or not isinstance(action['arguments'], dict) or document.get('parameters', {}) != {}
            or (not action['arguments'] and not action['target'].startswith('shared/'))):
        raise ValueError('Invalid screen route alias')
    check_path_text(action['target'])
    validate_alias_arguments(action['arguments'])
    return action['target']


class PackageRoutes:
    """Resolve redirects only after all of this caller's screens are known."""

    def __init__(self):
        self.screens = set()
        self.redirects = {}

    def add(self, path, has_root, destination):
        if has_root:
            self.screens.add(path)
        if destination is not None:
            self.redirects[path] = destination

    def errors(self):
        for path, target in self.redirects.items():
            if target in self.redirects:
                yield path, target, 'Chained screen route alias'
            elif target not in self.screens:
                yield path, target, 'Alias destination is not a packaged screen'


def authored_children(value):
    """Navigation arguments carry values for another screen."""
    if isinstance(value, list):
        yield from enumerate(value)
        return
    navigation = value.get("kind") == "navigate"
    for key, child in value.items():
        if navigation and key == "arguments":
            continue
        yield key, child


def references(document):
    """Walk YAML containers once, including documents with recursive aliases."""
    if isinstance(document, dict):
        for field in ('theme', 'frame', 'extends'):
            if field in document and not (field == 'frame' and document[field] == 'none'):
                yield field, document[field]
    pending = [document]
    seen = set()
    while pending:
        node = pending.pop()
        if not isinstance(node, (dict, list)) or id(node) in seen:
            continue
        seen.add(id(node))
        if isinstance(node, dict):
            if node.get('kind') == 'navigate':
                yield 'navigation', node.get('target')
            if 'asset' in node:
                yield 'asset', node['asset']
        pending.extend(child for _, child in authored_children(node))


def is_screen_path(path, package):
    return (isinstance(path, str) and path.endswith(('.yaml', '.yml'))
            and path not in ('package.yaml', 'interface.yaml', package.get('theme'), package.get('frame')))


def validate_manifest(package, local):
    if not isinstance(package, dict):
        raise ValueError('package.yaml must be a mapping')
    if 'files' in package:
        raise ValueError('package.yaml lists files; it is metadata only (plan U9)')
    entry = package.get('entry_screen')
    if not is_screen_path(entry, package) or entry not in local:
        detail = repr(entry) if isinstance(entry, str) else type(entry).__name__
        raise ValueError(f'entry_screen missing or invalid: {detail}')
    required = package.get('required_content', [])
    if not isinstance(required, list):
        raise ValueError(f'required_content must be a list, got {type(required).__name__}')
    if len(required) > 384:
        raise ValueError(f'required_content must list at most 384 paths, got {len(required)}')
    positions = {}
    for position, path in enumerate(required, 1):
        if not isinstance(path, str):
            raise ValueError(f'required_content item {position}: expected a path, got {type(path).__name__}')
        try:
            check_path_text(path)
        except ValueError as exc:
            raise ValueError(f'required_content item {position}: {exc}') from exc
        if path in positions:
            raise ValueError(f'Duplicate required_content path {path!r} at items {positions[path]} and {position}')
        positions[path] = position
    return required


def discover(staged, root):
    """Yield (family, folder, error) for every interface, plus the shared library folder last.

    Staged mode lists data/screens/src/* (dot-names and shared/ excluded); source mode
    lists demos/3d-printer as "demo" and every examples/interface-sets/* directory.
    A linked directory is reported per family instead of aborting the whole audit.
    """
    if staged is None:
        candidates = [('demo', root / 'demos/3d-printer')]
        candidates += [(folder.name, folder) for folder in sorted((root / 'examples/interface-sets').iterdir())
                       if folder.is_symlink() or not authoring_only(folder)]
        shared = root / SHARED_LIBRARY.relative_to(ROOT)
    else:
        screens = staged / 'data/screens/src'
        if any(p.is_symlink() for p in (staged, screens.parent.parent, screens.parent, screens)) or not screens.is_dir():
            raise ValueError(f'No data/screens/src folder in {staged}')
        candidates = [(folder.name, folder) for folder in sorted(screens.iterdir())
                      if not folder.name.startswith('.') and folder.name != SHARED_FOLDER]
        shared = screens / SHARED_FOLDER
    if shared.is_symlink():
        raise ValueError(f'Linked shared folder: {shared}')
    names = {SHARED_FOLDER}
    for family, folder in candidates:
        if folder.is_symlink():
            yield family, folder, 'linked interface directory'
        elif folder.is_dir():
            key = portable_key(family)
            if not FOLDER_NAME.fullmatch(family) or key in names:
                yield family, folder, 'Invalid, reserved or duplicate interface folder name'
            else:
                names.add(key)
                yield family, folder, None
        elif staged is None and folder == root / 'demos/3d-printer':
            yield family, folder, 'Missing demo directory'
    yield SHARED_FOLDER, shared, None


def audit(staged=None, root=ROOT):
    errors = 0
    parsed = {}
    interfaces = {}
    try:
        found = list(discover(staged, root))
        _, shared_root, _ = found.pop()
        if not found:
            raise ValueError('No interface directories found')
        shared = content_files(shared_root) if shared_root.exists() else []
    except (OSError, ValueError) as exc:
        yield {'type': 'error', 'operation': 'discover', 'error': str(exc)}
        yield {'type': 'summary', 'families': 0, 'unique_yaml_files': 0, 'errors': 1,
               'scope': 'literal references only'}
        return
    for family, folder, problem in found:
        if problem:
            errors += 1
            yield {'type': 'error', 'family': family, 'operation': 'discover', 'error': problem}
        else:
            interfaces[family] = folder
    shared_yaml = {'shared/' + path: shared_root / path for path in shared if path.endswith(('.yaml', '.yml'))}
    global_shared = [path for path in shared_yaml if not path.startswith(MACHINE_LIBRARY)]
    for family, folder in interfaces.items():
        try:
            local = content_files(folder)
            reject_local_shared(folder, local)
            if 'package.yaml' not in local:
                raise ValueError('interface directory without package.yaml')
            manifest = yaml.load((folder / 'package.yaml').read_bytes(), Loader=LOADER)
            required = validate_manifest(manifest, local)
        except (OSError, ValueError, yaml.YAMLError, RecursionError) as exc:
            errors += 1
            message = 'Excessive nesting in package.yaml' if isinstance(exc, RecursionError) else str(exc)
            yield {'type': 'error', 'family': family, 'operation': 'manifest', 'error': message,
                   **yaml_location(exc, 'package.yaml')}
            continue
        members = set(local) | {'shared/' + path for path in shared}
        missing_items = {path: position for position, path in enumerate(required, 1) if path not in members}
        if missing_items:
            errors += 1
            yield {'type': 'error', 'family': family, 'operation': 'manifest',
                   'error': 'required_content contains an invalid or missing path',
                   'missing': list(missing_items), 'positions': missing_items}
        yaml_files = {path: folder / path for path in local if path.endswith(('.yaml', '.yml'))} | shared_yaml
        pending = deque(path for path in yaml_files if path not in shared_yaml)
        pending.extend(global_shared)
        pending.extend(path for path in required if path in shared_yaml)
        routes = PackageRoutes()
        visited = set()
        required_by = defaultdict(set)
        checked = 0
        while pending:
            path = pending.popleft()
            if path in visited:
                continue
            visited.add(path)
            filename = yaml_files[path]
            is_machine_task = path.startswith(MACHINE_LIBRARY)
            try:
                if filename not in parsed:
                    document = yaml.load(filename.read_bytes(), Loader=LOADER)
                    parsed[filename] = (list(references(document)), isinstance(document, dict)
                                        and isinstance(document.get('root'), dict), route_destination(document))
                links, has_root, destination = parsed[filename]
                routes.add(path, has_root and is_screen_path(path, manifest), destination)
                checked += 1
                for kind, target in links:
                    if isinstance(target, str) and (is_machine_task or
                            (target in shared_yaml and target.startswith(MACHINE_LIBRARY))):
                        required_by[target].add(path)
                    # PackageRoutes checks this destination after resolving shared pages.
                    # Other navigation in the fallback layout still needs normal checks.
                    if kind == 'navigation' and destination is not None and target == destination:
                        if destination in shared_yaml:
                            pending.append(destination)
                        continue
                    if not isinstance(target, str) or target not in members:
                        errors += 1
                        yield {'type': 'error', 'family': family, 'path': path,
                               'kind': kind, 'target': target if isinstance(target, str) else type(target).__name__,
                               'error': 'non-literal target' if not isinstance(target, str) else 'target absent from interface folder'}
                    elif kind == 'navigation' and not is_screen_path(target, manifest):
                        errors += 1
                        yield {'type': 'error', 'family': family, 'path': path, 'kind': kind,
                               'target': target, 'error': 'Navigation requires a screen path'}
                    elif target in shared_yaml:
                        pending.append(target)
            except (OSError, ValueError, TypeError, yaml.YAMLError, RecursionError) as exc:
                errors += 1
                yield {'type': 'error', 'family': family, 'path': path, 'operation': 'parse',
                       'error': str(exc), **yaml_location(exc)}
        for path, target, error in routes.errors():
            errors += 1
            yield {'type': 'error', 'family': family, 'path': path,
                   'kind': 'route-alias', 'target': target, 'error': error}
        if required_by:
            missing = sorted(required_by.keys() - set(required))
            if missing:
                errors += 1
                yield {'type': 'error', 'family': family, 'operation': 'manifest',
                       'error': 'required_content omits machine task dependencies', 'missing': missing,
                       'referenced_by': {key: sorted(required_by[key]) for key in missing}}
        yield {'type': 'result', 'family': family, 'yaml_members': checked}
    yield {'type': 'summary', 'families': len(interfaces), 'unique_yaml_files': len(parsed), 'errors': errors,
           'scope': 'literal references only; dynamic navigation, reachability and rendering are not checked'}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('staged', nargs='?', type=Path, help='staged card root (contains data/screens/src); default: repository sources')
    parser.add_argument('--root', type=Path, default=ROOT, help='repository root for the source audit')
    args = parser.parse_args()
    errors = 0
    for event in audit(args.staged, args.root):
        print(json.dumps(event, ensure_ascii=True, default=repr))
        if event['type'] == 'summary':
            errors = event['errors']
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
