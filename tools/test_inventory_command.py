"""Read-only inventory command using a disposable package tree."""
from contextlib import redirect_stdout
from io import StringIO
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import screen_inventory as cli


class InventoryCommand(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        families = root / 'examples/interface-sets'
        library = root / 'examples/shared-screens'
        overrides = patch.multiple(cli, ROOT=root, FAMILY_ROOT=families, SHARED_LIBRARY=library)
        overrides.start()
        self.addCleanup(overrides.stop)
        self.registry = root / 'contracts/components/registry.json'
        self.registry.parent.mkdir(parents=True)
        self.registry.write_text('{"components":{"button":{},"text":{},"alert":{}}}')
        self.policy = library / 'source/library.json'
        self.policy.parent.mkdir(parents=True)
        self.policy.write_text('{"common":["device/"],"declared":[],"runtime_icons":[],"icons":"icons/"}')
        (library / 'device').mkdir()
        (library / 'device/details.yaml').write_text('root: {kind: text, id: name}')
        for folder in (root / 'demos/3d-printer', families / 'mill'):
            folder.mkdir(parents=True)
            (folder / 'package.yaml').write_text('entry_screen: home.yaml')
            (folder / 'home.yaml').write_text(
                'root: {kind: button, action: {kind: navigate, target: shared/device/details.yaml}}')
        self.manifest = families / 'mill/package.yaml'
        self.catalogue = families / 'catalogue.json'
        self.catalogue.write_text('{"interfaces":[{"id":"mill","screen_count":1}]}')
        self.page = families / 'README.md'
        self.page.write_text('| `mill` | 1 | Example |\nInventory includes **1 family screens**, '
                             '**0 forwarding files** and **1 shared screens**.\n')

    def invoke(self, *args):
        stream = StringIO()
        with redirect_stdout(stream):
            code = cli.main(list(args))
        return code, [json.loads(line) for line in stream.getvalue().splitlines()]

    def error(self, expected, *args):
        code, rows = self.invoke(*args)
        self.assertEqual(code, 1)
        self.assertEqual([row['type'] for row in rows], ['error'])
        self.assertIn(expected, rows[0]['error'])

    def test_package_to_location(self):
        code, rows = self.invoke('--locate', 'text', '--components', '--details')
        self.assertEqual(code, 0)
        self.assertEqual(rows[0]['family'], 'mill')
        self.assertEqual(rows[1]['file'], 'examples/shared-screens/device/details.yaml')
        self.assertEqual(rows[1]['entry_paths'], {'mill': ['home.yaml', 'shared/device/details.yaml']})
        self.assertEqual(rows[-1]['matched_sites'], 1)
        self.assertEqual(rows[-1]['unused'], ['alert'])

    def test_unused_and_unknown(self):
        code, rows = self.invoke('--locate', 'alert')
        self.assertEqual(code, 0)
        self.assertEqual(rows[-1]['matched_sites'], 0)
        self.error('Unknown component kind', '--locate', 'missing')

    def test_stale_totals_have_no_success_output(self):
        self.catalogue.write_text('{"interfaces":[{"id":"mill","screen_count":5}]}')
        original = self.catalogue.read_bytes()
        self.error('Stale counts', '--components', '--details')
        self.assertEqual(self.catalogue.read_bytes(), original)

    def test_invalid_registry(self):
        self.registry.write_text('{"components":[]}')
        self.error('registry.json')

    def test_invalid_library(self):
        self.policy.write_text('{"common":null}')
        self.error('library.json')

    def test_invalid_package(self):
        self.manifest.write_text('entry_screen: missing.yaml')
        self.error('mill/package.yaml')


if __name__ == '__main__':
    unittest.main()
