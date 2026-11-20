#!/usr/bin/env python3
"""Audit literal screen navigation and asset references in plain interface folders.

With a STAGED argument, audits a card tree written by build_sd_content.py: every
data/screens/src/<folder>/ except shared/ and dot-names is an interface, and
data/screens/src/shared/ is the shared library. Without it, audits the repository
sources the stager would copy (demos/3d-printer as "demo", examples/interface-sets/*,
examples/shared-screens), using the same content rule (content_tree.py).

Each interface's files, plus the shared library as shared/<path>, form the set of
valid targets. Every YAML file of the interface and of the shared library is checked
in that interface's context. This checks literal references only, not dynamic
navigation, reachability, asset decoding, rendering or media contents.
"""
import argparse
import json
from pathlib import Path
import sys

import yaml

sys.path.insert(0, str(Path(__file__).resolve().parent))
from content_tree import ROOT, SHARED_FOLDER, SHARED_LIBRARY, content_files  # noqa: E402

# The libyaml loader parses the multi-megabyte first-party trees far faster when installed.
LOADER = getattr(yaml, 'CSafeLoader', yaml.SafeLoader)


def references(document):
    """Walk YAML containers once, including documents with recursive aliases."""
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
            pending.extend(node.values())
        else:
            pending.extend(node)


def discover(staged, root):
    """Yield (family, folder, error) for every interface, plus the shared library folder last.

    Staged mode lists data/screens/src/* (dot-names and shared/ excluded); source mode
    lists demos/3d-printer as "demo" and every examples/interface-sets/* directory.
    A linked directory is reported per family instead of aborting the whole audit.
    """
    if staged is None:
        candidates = [('demo', root / 'demos/3d-printer')]
        candidates += [(folder.name, folder) for folder in sorted((root / 'examples/interface-sets').iterdir())]
        shared = root / SHARED_LIBRARY.relative_to(ROOT)
    else:
        screens = staged / 'data/screens/src'
        if screens.is_symlink() or not screens.is_dir():
            raise ValueError(f'No data/screens/src folder in {staged}')
        candidates = [(folder.name, folder) for folder in sorted(screens.iterdir())
                      if not folder.name.startswith('.') and folder.name != SHARED_FOLDER]
        shared = screens / SHARED_FOLDER
    for family, folder in candidates:
        if folder.is_symlink():
            yield family, folder, 'linked interface directory'
        elif folder.is_dir():
            yield family, folder, None
    yield SHARED_FOLDER, shared, None


def audit(staged=None, root=ROOT):
    errors = 0
    parsed = {}
    interfaces = {}
    try:
        found = list(discover(staged, root))
        _, shared_root, _ = found.pop()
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
    shared_yaml = [('shared/' + path, shared_root / path) for path in shared if path.endswith(('.yaml', '.yml'))]
    for family, folder in interfaces.items():
        try:
            local = content_files(folder)
            if 'package.yaml' not in local:
                raise ValueError('interface directory without package.yaml')
            manifest = yaml.load((folder / 'package.yaml').read_bytes(), Loader=LOADER)
            if not isinstance(manifest, dict):
                raise ValueError('package.yaml must be a mapping')
            if 'files' in manifest:
                raise ValueError('package.yaml lists files; it is metadata only (plan U9)')
            if manifest.get('entry_screen') not in local:
                raise ValueError(f'entry_screen missing: {manifest.get("entry_screen")!r}')
        except (OSError, ValueError, yaml.YAMLError) as exc:
            errors += 1
            yield {'type': 'error', 'family': family, 'operation': 'manifest', 'error': str(exc)}
            continue
        members = set(local) | {'shared/' + path for path in shared}
        checked = 0
        for path, filename in [(path, folder / path) for path in local if path.endswith(('.yaml', '.yml'))] + shared_yaml:
            try:
                if filename not in parsed:
                    parsed[filename] = list(references(yaml.load(filename.read_bytes(), Loader=LOADER)))
                checked += 1
                for kind, target in parsed[filename]:
                    if not isinstance(target, str) or target not in members:
                        errors += 1
                        yield {'type': 'error', 'family': family, 'path': path,
                               'kind': kind, 'target': target,
                               'error': 'non-literal target' if not isinstance(target, str) else 'target absent from interface folder'}
            except (OSError, ValueError, TypeError, yaml.YAMLError, RecursionError) as exc:
                errors += 1
                yield {'type': 'error', 'family': family, 'path': path, 'operation': 'parse', 'error': str(exc)}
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
