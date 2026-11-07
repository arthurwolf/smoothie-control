"""Refresh only gesture-library records in first-party manifests.

The source YAML remains authoritative. This does not regenerate any screen or
rewrite unrelated manifest fields. Run --check after editing a utility screen.
"""
import argparse
import hashlib
import json
import os
import tempfile
from pathlib import Path
import re

NAMES = ('context', 'favorites', 'gesture-help', 'item-help', 'brightness', 'machine-controls', 'reorder', 'settings', 'favorite-settings')
PREFIX = 'shared/gestures-v1/'


def library(project):
    """Inventory all explicitly supported ordinary authored utility screens."""
    return {PREFIX + name + '.yaml': (project / 'examples/shared-screens/gestures-v1' / (name + '.yaml')).read_bytes() for name in NAMES}


def update_manifest(original, files):
    """Replace owned records, preserving every unrelated byte and field."""
    marker = re.search(r'^files:\s*\r?\n', original, re.M)
    if not marker:
        raise ValueError('Missing ordinary files inventory')
    newline = '\r\n' if '\r\n' in original else '\n'
    records = ''.join(newline.join(('  -', '    path: ' + json.dumps(path), '    byte_length: ' + str(len(data)), '    sha256: ' + json.dumps(hashlib.sha256(data).hexdigest()), '    media_type: "application/yaml"', '')) for path, data in sorted(files.items()))
    # Every first-party generator uses this five-line record format. Refuse an
    # unfamiliar shape rather than broadening an edit to user-owned content.
    pattern = re.compile(r'^  -\r?\n    path: "shared/gestures-v1/[^"\r\n]+"\r?\n    byte_length: [0-9]+\r?\n    sha256: "[0-9a-f]{64}"\r?\n    media_type: "application/yaml"\r?\n', re.M)
    cleaned = pattern.sub('', original)
    if re.search(r'^    path: "shared/gestures-v1/', cleaned, re.M):
        raise ValueError('Unfamiliar gesture inventory record; preserve it for manual reconciliation')
    offset = re.search(r'^files:\s*\r?\n', cleaned, re.M).end()
    return cleaned[:offset] + records + cleaned[offset:]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    project = Path(__file__).resolve().parents[2]
    files = library(project)
    manifests = [project / 'demos/3d-printer/package.yaml', *sorted((project / 'examples/interface-sets').glob('*/package.yaml'))]
    changed = 0
    for path in manifests:
        original = path.read_bytes()
        updated = update_manifest(original.decode(), files).encode()
        if updated == original:
            continue
        changed += 1
        if not args.check:
            # Detect intervening edits before touching an authoritative inventory.
            if path.read_bytes() != original:
                raise RuntimeError('Concurrent manifest edit: ' + str(path))
            with tempfile.NamedTemporaryFile(dir=path.parent, prefix='.gesture-inventory-', delete=False) as output:
                temporary = Path(output.name)
                try:
                    output.write(updated)
                    output.flush()
                    os.fsync(output.fileno())
                    if path.read_bytes() != original:
                        raise RuntimeError('Concurrent manifest edit: ' + str(path))
                    os.chmod(temporary, path.stat().st_mode)
                    os.replace(temporary, path)
                    directory = os.open(path.parent, os.O_DIRECTORY)
                    try:
                        os.fsync(directory)
                    finally:
                        os.close(directory)
                finally:
                    if temporary.exists():
                        temporary.unlink()
    print(json.dumps({'type': 'result', 'manifests': len(manifests), 'screens_per_manifest': len(files), 'changed': changed, 'check': args.check}))
    raise SystemExit(1 if args.check and changed else 0)


if __name__ == '__main__':
    main()
