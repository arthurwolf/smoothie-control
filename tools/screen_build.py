#!/usr/bin/env python3
"""Per-size screen build tool (contracts/spec/per-size-screens-v0.1.md, sections 3 and 5).

Expands a screen source tree into the flat, single-size YAML files a package ships, and computes the manifest
`files` inventory entries and the manifest `screens` section for them.

Source tree (a directory, or an in-memory mapping of relative path to text/bytes):

* Every `*.yaml` file outside a fragment directory (default `parts/`) is a source screen. It uses the shipped file
  name grammar `<stem>[.<shape>-<size>].yaml`; the build writes one output file per source screen, under the same
  name, with every `include` entry expanded. The size in the file name is the viewport used to choose fragments.
  The bare `<stem>.yaml` is the fallback: it has no viewport, so only bare fragments (`<fragment>.yaml`) can serve it.
* Fragments are `{nodes: [...]}` documents addressed by `include: "<stem>"` entries inside `children`; their own
  sized variants follow the same grammar. Fragments are never shipped.

Library use: `build(tree)` returns a `BuildResult`. Command line: `python3 tools/screen_build.py --source DIR
--out DIR [--sections FILE]`; every output line is one JSON object with a `type` (`artifact`, `summary`, `error`).
Only the Python standard library and PyYAML are used. Source documents are read with a restricted loader that follows
the content format (no anchors, tags, merge keys or implicit yes/no/on/off, dates or hex numbers).
"""
from __future__ import annotations

import argparse
import hashlib
import json
import posixpath
import re
import sys
from copy import deepcopy
from pathlib import Path
from typing import Any, Callable, Iterable, Mapping

import yaml

MAX_INCLUDE_DEPTH = 4
DEFAULT_FRAGMENT_DIRS = ('parts',)
# Fields whose value is a package path. A value that starts with ./ or ../ inside a fragment is rewritten.
PATH_FIELDS = frozenset({'asset', 'target', 'icon', 'close_icon', 'theme'})
RETIRED_FIELDS = ('variants',)
YAML_MEDIA_TYPE = 'application/yaml'

_NAME = re.compile(r'^(?P<stem>.+?)(?:\.(?P<shape>rect|round)-(?P<size>[1-9][0-9]*(?:x[1-9][0-9]*)?))?\.yaml$')
_SIZED_LOOSE = re.compile(r'\.(?:rect|round)-[^./]*\.yaml$')


class BuildError(Exception):
    """A build failure with a stable, named code."""

    def __init__(self, code: str, message: str, file: str | None = None):
        super().__init__(message)
        self.code = code
        self.message = message
        self.file = file

    def as_record(self) -> dict[str, Any]:
        record: dict[str, Any] = {'type': 'error', 'code': self.code, 'message': self.message}
        if self.file is not None:
            record['file'] = self.file
        return record


# ---------------------------------------------------------------------------------------------------------------
# File name grammar and the selection rule (section 1 and 3)
# ---------------------------------------------------------------------------------------------------------------

def parse_name(path: str) -> dict[str, Any]:
    """Split `dir/stem[.shape-size].yaml` into logical stem, shape and size. Raises invalid_file_name."""
    directory, _, base = path.rpartition('/')
    match = _NAME.match(base)
    if not match or (match['shape'] is None and _SIZED_LOOSE.search(base)):
        raise BuildError('invalid_file_name', 'not a screen file name <stem>[.<shape>-<size>].yaml: ' + path, path)
    shape, raw_size = match['shape'], match['size']
    size: tuple[int, ...] | None = None
    if shape == 'rect':
        if 'x' not in (raw_size or ''):
            raise BuildError('invalid_file_name', 'a rect size is <w>x<h>: ' + path, path)
        size = tuple(int(part) for part in raw_size.split('x'))
    elif shape == 'round':
        if 'x' in raw_size:
            raise BuildError('invalid_file_name', 'a round size is a single diameter: ' + path, path)
        size = (int(raw_size),)
    stem = (directory + '/' if directory else '') + match['stem']
    return {'path': path, 'stem': stem, 'logical': stem + '.yaml', 'shape': shape, 'size': size}


def sized_name(stem: str, shape: str, size: Iterable[int]) -> str:
    return stem + '.' + shape + '-' + 'x'.join(str(part) for part in size) + '.yaml'


def _area(candidate: Mapping[str, Any]) -> int:
    size = candidate['size']
    return size[0] * size[1] if candidate['shape'] == 'rect' else size[0] * size[0]


def select(candidates: Iterable[Mapping[str, Any]], viewport: Mapping[str, Any]) -> str | None:
    """Spec section 3. Candidates are manifest entries ({path, shape, size} or {path, fallback: true}) in manifest
    order; the viewport is {shape, width, height}. Returns the chosen path, or None for `missing_file`."""
    entries = list(candidates)
    shape, width, height = viewport['shape'], viewport['width'], viewport['height']
    same = [entry for entry in entries if not entry.get('fallback') and entry['shape'] == shape]
    if not same:
        return next((entry['path'] for entry in entries if entry.get('fallback')), None)
    if shape == 'rect':
        fits = [entry for entry in same if entry['size'][0] <= width and entry['size'][1] <= height]
        ratio = width / height
        aspect = lambda entry: abs(entry['size'][0] / entry['size'][1] - ratio)
    else:
        diameter = min(width, height)
        fits = [entry for entry in same if entry['size'][0] <= diameter]
        aspect = lambda entry: 0.0
    if fits:
        best = max(_area(entry) for entry in fits)
        tied = [entry for entry in fits if _area(entry) == best]
    else:
        best = min(_area(entry) for entry in same)
        tied = [entry for entry in same if _area(entry) == best]
    chosen = tied[0]
    for entry in tied[1:]:
        if aspect(entry) < aspect(chosen):
            chosen = entry
    return chosen['path']


def target_viewport(shape: str | None, size: tuple[int, ...] | None) -> dict[str, Any] | None:
    """The viewport a source file of the given size builds for; None for the bare fallback (no viewport)."""
    if shape is None:
        return None
    if shape == 'rect':
        return {'shape': 'rect', 'width': size[0], 'height': size[1]}
    return {'shape': 'round', 'width': size[0], 'height': size[0]}


# ---------------------------------------------------------------------------------------------------------------
# Restricted YAML reading
# ---------------------------------------------------------------------------------------------------------------

class _RestrictedLoader(yaml.SafeLoader):
    """SafeLoader limited to the content-format subset: no anchors, aliases or tags; only lowercase true/false/null;
    decimal numbers only; duplicate keys rejected; yes/no/on/off and date-like scalars stay strings."""

    def compose_node(self, parent, index):
        if self.check_event(yaml.events.AliasEvent):
            raise yaml.YAMLError('aliases are not allowed')
        event = self.peek_event()
        if event.anchor is not None:
            raise yaml.YAMLError('anchors are not allowed')
        if getattr(event, 'tag', None) is not None:
            raise yaml.YAMLError('tags are not allowed')
        return super().compose_node(parent, index)

    def construct_mapping(self, node, deep=False):
        seen = set()
        for key_node, _ in node.value:
            key = self.construct_object(key_node, deep=True)
            if not isinstance(key, str) or key == '':
                raise yaml.YAMLError('map keys must be non-empty strings')
            if key == '<<':
                raise yaml.YAMLError('merge keys are not allowed')
            if key in seen:
                raise yaml.YAMLError('duplicate key ' + key)
            seen.add(key)
        return super().construct_mapping(node, deep)


def _install_restricted_resolvers() -> None:
    resolvers: dict[str, list] = {}
    def add(tag, pattern, first):
        for char in first:
            resolvers.setdefault(char, []).append((tag, re.compile(pattern)))
    add('tag:yaml.org,2002:bool', r'^(?:true|false)$', 'tf')
    add('tag:yaml.org,2002:null', r'^null$', 'n')
    add('tag:yaml.org,2002:int', r'^-?(?:0|[1-9][0-9]*)$', '-0123456789')
    add('tag:yaml.org,2002:float', r'^-?(?:0|[1-9][0-9]*)(?:\.[0-9]+(?:[eE][-+]?[0-9]+)?|[eE][-+]?[0-9]+)$', '-0123456789')
    _RestrictedLoader.yaml_implicit_resolvers = resolvers


_install_restricted_resolvers()


def load_restricted(text: str | bytes, file: str | None = None) -> Any:
    try:
        return yaml.load(text, Loader=_RestrictedLoader)
    except yaml.YAMLError as error:
        raise BuildError('invalid_yaml', str(error).splitlines()[0] if str(error) else 'invalid YAML', file) from error


# ---------------------------------------------------------------------------------------------------------------
# Deterministic restricted-YAML output
# ---------------------------------------------------------------------------------------------------------------

_KEY = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')
FLOW_LIMIT = 420


def _scalar(value: Any) -> str:
    return json.dumps(value, ensure_ascii=False)


def _key(key: str) -> str:
    return key if _KEY.match(key) else _scalar(key)


def _flow(value: Any) -> str | None:
    if isinstance(value, dict):
        parts = []
        for key, item in value.items():
            inner = _flow(item)
            if inner is None or not _KEY.match(key):
                return None
            parts.append(key + ': ' + inner)
        return '{' + ', '.join(parts) + '}'
    if isinstance(value, list):
        parts = [_flow(item) for item in value]
        return None if None in parts else '[' + ', '.join(parts) + ']'
    return _scalar(value)


def dump_lines(value: Any, indent: int = 0, compact: bool = False) -> list[str]:
    """Block-style restricted YAML. compact=True writes every small subtree as a flow map or sequence; the decoded
    document is identical. Empty containers are always written as {} and []."""
    pad = ' ' * indent
    out: list[str] = []

    def inline(prefix: str, item: Any) -> str | None:
        if not compact:
            return None
        text = _flow(item)
        return pad + prefix + text if text is not None and len(pad) + len(prefix) + len(text) <= FLOW_LIMIT else None

    if isinstance(value, dict):
        for key, item in value.items():
            if isinstance(item, (dict, list)) and item:
                line = inline(_key(key) + ': ', item)
                if line is not None:
                    out.append(line)
                    continue
                out.append(pad + _key(key) + ':')
                out.extend(dump_lines(item, indent + 2, compact))
            elif isinstance(item, (dict, list)):
                out.append(pad + _key(key) + ': ' + ('{}' if isinstance(item, dict) else '[]'))
            else:
                out.append(pad + _key(key) + ': ' + _scalar(item))
    else:
        for item in value:
            if isinstance(item, (dict, list)):
                line = inline('- ', item) if item else None
                if line is not None:
                    out.append(line)
                    continue
                if not item:
                    out.append(pad + '- ' + ('{}' if isinstance(item, dict) else '[]'))
                    continue
                out.append(pad + '-')
                out.extend(dump_lines(item, indent + 2, compact))
            else:
                out.append(pad + '- ' + _scalar(item))
    return out


def dump_yaml(value: Any, compact: bool = False, header: str | None = None) -> bytes:
    lines = ([header] if header else []) + dump_lines(value, 0, compact)
    return ('\n'.join(lines) + '\n').encode('utf-8')


# ---------------------------------------------------------------------------------------------------------------
# Source tree
# ---------------------------------------------------------------------------------------------------------------

class SourceTree:
    """Relative POSIX path -> bytes. Built from a directory or a mapping."""

    def __init__(self, files: Mapping[str, str | bytes]):
        self.files: dict[str, bytes] = {}
        for path, data in files.items():
            self.files[self._check_path(path)] = data.encode('utf-8') if isinstance(data, str) else bytes(data)

    @staticmethod
    def _check_path(path: str) -> str:
        parts = path.split('/')
        if not path or path.startswith('/') or '\\' in path or any(part in ('', '.', '..') for part in parts):
            raise BuildError('path_escape', 'source path is not a normalized relative path: ' + repr(path), path)
        return path

    @classmethod
    def from_dir(cls, directory: Path | str) -> 'SourceTree':
        root = Path(directory)
        return cls({p.relative_to(root).as_posix(): p.read_bytes() for p in sorted(root.rglob('*.yaml')) if p.is_file()})


def _is_fragment(path: str, fragment_dirs: tuple[str, ...]) -> bool:
    return path.split('/')[0] in fragment_dirs and '/' in path


class BuildResult:
    def __init__(self, files: dict[str, bytes], inventory: list[dict], screens: list[dict]):
        self.files, self.inventory, self.screens = files, inventory, screens

    def sections(self) -> dict[str, Any]:
        """The manifest `files` entries for the built screen files and the manifest `screens` sequence."""
        return {'files': self.inventory, 'screens': self.screens}


# ---------------------------------------------------------------------------------------------------------------
# Include expansion
# ---------------------------------------------------------------------------------------------------------------

class _Expander:
    def __init__(self, tree: SourceTree, fragment_dirs: tuple[str, ...]):
        self.tree = tree
        self.fragment_dirs = fragment_dirs
        self.candidates: dict[str, list[dict]] = {}
        self._documents: dict[str, Any] = {}
        for path in sorted(tree.files):
            if _is_fragment(path, fragment_dirs):
                info = parse_name(path)
                entry: dict[str, Any] = {'path': path}
                if info['shape'] is None:
                    entry['fallback'] = True
                else:
                    entry.update(shape=info['shape'], size=list(info['size']))
                self.candidates.setdefault(info['stem'], []).append(entry)

    def fragment_nodes(self, path: str) -> list:
        if path not in self._documents:
            document = load_restricted(self.tree.files[path], path)
            if not isinstance(document, dict) or set(document) != {'nodes'} or not isinstance(document['nodes'], list):
                raise BuildError('invalid_document', 'a fragment is {nodes: [...]} and nothing else', path)
            self._documents[path] = document['nodes']
        return deepcopy(self._documents[path])

    def choose(self, stem: str, viewport: dict[str, Any] | None, origin: str) -> str:
        entries = self.candidates.get(stem)
        if not entries:
            raise BuildError('fragment_missing', 'no fragment ' + stem + '.yaml (or sized variant) for include in ' + origin, origin)
        if viewport is None:
            chosen = next((entry['path'] for entry in entries if entry.get('fallback')), None)
        else:
            chosen = select(entries, viewport)
        if chosen is None:
            code = 'fallback_fragment_missing' if viewport is None else 'fragment_missing'
            raise BuildError(code, 'fragment ' + stem + ' has no file for this target (' + origin + ')', origin)
        return chosen

    def expand_list(self, nodes: list, viewport, depth: int, stack: tuple[str, ...], origin: str) -> list:
        result: list = []
        for entry in nodes:
            if isinstance(entry, dict) and 'include' in entry:
                result.extend(self.include(entry, viewport, depth + 1, stack, origin))
                continue
            if isinstance(entry, dict) and isinstance(entry.get('children'), list):
                entry['children'] = self.expand_list(entry['children'], viewport, depth, stack, origin)
            result.append(entry)
        return result

    def include(self, entry: dict, viewport, depth: int, stack: tuple[str, ...], origin: str) -> list:
        extra = sorted(set(entry) - {'include'})
        if extra:
            raise BuildError('unknown_include_field', 'unknown field in include entry: ' + ', '.join(extra), origin)
        stem = entry['include']
        if not isinstance(stem, str) or not stem:
            raise BuildError('invalid_include', 'include must be a non-empty string', origin)
        if stem.startswith('/') or '\\' in stem or any(part in ('', '.', '..') for part in stem.split('/')) or stem.endswith('.yaml'):
            raise BuildError('path_escape', 'include stem must be a normalized relative stem without .yaml: ' + repr(stem), origin)
        if depth > MAX_INCLUDE_DEPTH:
            raise BuildError('include_depth', 'includes nest deeper than %d (at %s)' % (MAX_INCLUDE_DEPTH, stem), origin)
        path = self.choose(stem, viewport, origin)
        if path in stack:
            raise BuildError('include_cycle', 'include cycle: ' + ' -> '.join(stack + (path,)), origin)
        nodes = self.fragment_nodes(path)
        _rewrite_paths(nodes, posixpath.dirname(path), path)
        return self.expand_list(nodes, viewport, depth, stack + (path,), path)


def _rewrite_paths(value: Any, directory: str, file: str) -> None:
    if isinstance(value, dict):
        for key, item in value.items():
            if key in PATH_FIELDS and isinstance(item, str) and (item.startswith('./') or item.startswith('../')):
                resolved = posixpath.normpath(posixpath.join(directory, item)) if directory else posixpath.normpath(item)
                if resolved == '..' or resolved.startswith('../') or resolved.startswith('/'):
                    raise BuildError('path_escape', 'path %r leaves the source root' % item, file)
                value[key] = resolved
            else:
                _rewrite_paths(item, directory, file)
    elif isinstance(value, list):
        for item in value:
            _rewrite_paths(item, directory, file)


def _check_unique_ids(document: dict, file: str) -> None:
    seen: set[str] = set()
    def visit(node: Any) -> None:
        if not isinstance(node, dict):
            return
        identifier = node.get('id')
        if isinstance(identifier, str):
            if identifier in seen:
                raise BuildError('duplicate_id', 'node id %r appears twice in the expanded tree' % identifier, file)
            seen.add(identifier)
        children = node.get('children')
        if isinstance(children, list):
            for child in children:
                visit(child)
    visit(document.get('root'))


# ---------------------------------------------------------------------------------------------------------------
# Build
# ---------------------------------------------------------------------------------------------------------------

def _sort_key(entry: Mapping[str, Any]):
    if entry.get('fallback'):
        return (2, 0, 0, 0)
    return (0 if entry['shape'] == 'rect' else 1, _area(entry), entry['size'][0], 0)


def build(source: SourceTree | Mapping[str, str | bytes], *, compact: bool | Callable[[str], bool] = False,
          fragment_dirs: tuple[str, ...] = DEFAULT_FRAGMENT_DIRS, header: str | None = None) -> BuildResult:
    """Expand every source screen. `compact` (bool, or a function of the logical path) selects the compact flow
    output style. `header` is an optional first comment line for every output file."""
    tree = source if isinstance(source, SourceTree) else SourceTree(source)
    expander = _Expander(tree, fragment_dirs)
    files: dict[str, bytes] = {}
    grouped: dict[str, list[dict]] = {}
    for path in sorted(tree.files):
        if _is_fragment(path, fragment_dirs):
            continue
        info = parse_name(path)
        document = load_restricted(tree.files[path], path)
        if not isinstance(document, dict) or not isinstance(document.get('root'), dict):
            raise BuildError('invalid_document', 'a screen document is a map with a root node', path)
        retired = [name for name in RETIRED_FIELDS if name in document]
        if retired:
            raise BuildError('retired_field', 'retired field(s) %s: ship one file per size instead' % ', '.join(retired), path)
        document['root'] = _expand_root(expander, document['root'], target_viewport(info['shape'], info['size']), path)
        _check_unique_ids(document, path)
        use_compact = compact(info['logical']) if callable(compact) else compact
        files[path] = dump_yaml(document, use_compact, header)
        entry: dict[str, Any] = {'path': path}
        if info['shape'] is None:
            entry['fallback'] = True
        else:
            entry.update(shape=info['shape'], size=list(info['size']))
        grouped.setdefault(info['logical'], []).append(entry)
    screens = [{'logical': logical, 'files': sorted(entries, key=_sort_key)} for logical, entries in sorted(grouped.items())]
    inventory = [{'path': path, 'byte_length': len(data), 'sha256': hashlib.sha256(data).hexdigest(), 'media_type': YAML_MEDIA_TYPE}
                 for path, data in sorted(files.items())]
    return BuildResult(files, inventory, screens)


def _expand_root(expander: _Expander, root: dict, viewport, file: str) -> dict:
    if 'include' in root:
        raise BuildError('invalid_include', 'the root node cannot be an include entry', file)
    wrapper = expander.expand_list([root], viewport, 0, (), file)
    return wrapper[0]


# ---------------------------------------------------------------------------------------------------------------
# Command line
# ---------------------------------------------------------------------------------------------------------------

def _emit(record: dict[str, Any]) -> None:
    sys.stdout.write(json.dumps(record, ensure_ascii=False) + '\n')


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description='Expand a per-size screen source tree into flat package files.')
    parser.add_argument('--source', required=True, help='source tree directory')
    parser.add_argument('--out', required=True, help='output directory (created; only built files are written)')
    parser.add_argument('--sections', help='write {"files": [...], "screens": [...]} (manifest sections) to this JSON file')
    parser.add_argument('--compact', action='store_true', help='compact flow-style YAML output')
    parser.add_argument('--fragment-dir', action='append', help='top-level fragment directory (default: parts)')
    args = parser.parse_args(argv)
    try:
        result = build(SourceTree.from_dir(args.source), compact=args.compact,
                       fragment_dirs=tuple(args.fragment_dir or DEFAULT_FRAGMENT_DIRS))
    except BuildError as error:
        _emit(error.as_record())
        return 1
    out = Path(args.out)
    for path, data in sorted(result.files.items()):
        target = out / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
    for entry in result.inventory:
        _emit({'type': 'artifact', **entry})
    if args.sections:
        Path(args.sections).write_text(json.dumps(result.sections(), indent=1) + '\n')
    _emit({'type': 'summary', 'screens': len(result.screens), 'files': len(result.files),
           'bytes': sum(len(data) for data in result.files.values())})
    return 0


if __name__ == '__main__':
    sys.exit(main())
