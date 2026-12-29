"""Small independent fixtures for the package, layout and panel tools."""
import json
from pathlib import Path
import tempfile
import unittest

from index_panel_research import build_index
from screen_inventory import ComponentCoverage, layout_usage
from screen_packages import validate_manifest
from audit_sd_links import audit


class CardTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.src = self.root / 'data/screens/src'
        self.src.mkdir(parents=True)
        self.family = self.src / 'Mill'

    def package(self, folder):
        folder.mkdir(parents=True)
        (folder / 'package.yaml').write_text('entry_screen: home.yaml')
        (folder / 'home.yaml').write_text('root: {kind: text}')

    def rejected(self, reason, source=False):
        events = list(audit(None if source else self.root, self.root))
        self.assertGreater(events[-1]['errors'], 0)
        self.assertIn(reason, json.dumps(events))

    def test_empty(self):
        self.rejected('No interface directories')

    def test_demo(self):
        (self.root / 'examples/interface-sets').mkdir(parents=True)
        self.rejected('Missing demo', True)

    def test_names(self):
        for name in ['SHARED', 'bad name']:
            self.package(self.src / name)
            self.rejected(name)

    def test_collision(self):
        self.package(self.family)
        self.package(self.src / 'mill')
        self.rejected('duplicate')

    def test_shadow(self):
        self.package(self.family)
        self.package(self.family / 'Shared')
        self.rejected('shadow')

    def test_link(self):
        self.package(self.family)
        (self.root / 'data').rename(self.root / 'other')
        (self.root / 'data').symlink_to('other')
        self.rejected('No data/screens/src')

    def test_hidden(self):
        self.package(self.root / 'demos/3d-printer')
        folder = self.root / 'examples/interface-sets/layout-refinements'
        folder.mkdir(parents=True)
        self.assertEqual(list(audit(root=self.root))[-1]['errors'], 0)
        (folder / 'lost.yml').touch()
        self.rejected('without package.yaml', True)

    def test_entry(self):
        for path in ['package.yaml', 'asset.png', []]:
            with self.assertRaisesRegex(ValueError, 'entry_screen'):
                validate_manifest({'entry_screen': path}, [path])

    def test_asset(self):
        self.package(self.family)
        (self.family / 'icon.png').touch()
        (self.family / 'home.yaml').write_text('kind: navigate\ntarget: icon.png')
        self.rejected('requires a screen')

    def test_paths(self):
        for paths in ['a', ['a', 'a'], ['../a'], [{}], list(map(str, range(385)))]:
            with self.assertRaises(ValueError):
                validate_manifest({'entry_screen': 'a.yaml', 'required_content': paths}, ['a.yaml'])

    def test_alias(self):
        self.package(self.family)
        (self.family / 'home.yaml').write_text(
            'root: {}\nextensions:\n  smoothie-control:route-alias: '
            '{kind: navigate, arguments: {a: b}, target: bad.yaml}')
        (self.family / 'bad.yaml').write_text('root: null')
        self.rejected('Alias destination')

    def test_cycle(self):
        self.package(self.family)
        (self.family / 'home.yaml').write_text('kind: navigate\ntarget: &a [*a]')
        self.rejected('non-literal')


class CoverageTests(unittest.TestCase):
    def test_layouts(self):
        usage = layout_usage({'root': {}, 'variants': [{'root': {}}, {'root': {'kind': 'text'}}]}, {'text'})
        self.assertEqual(usage['text'], ['variant:2'])

    def test_family(self):
        usage = ComponentCoverage()
        for family in ['a', 'b', 'a']:
            usage.include(family, 'shared/x.yaml', {'text': True}, {'text': ['base']})
        self.assertEqual([row['bodies'] for row in usage.details()], [1, 1])
        self.assertEqual(len(usage.bodies['text']), 1)


class PanelTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.data = self.root / 'docs/research/panel-research/data'
        self.data.mkdir(parents=True)
        self.panel = self.data / 'panel.json'
        self.panel.write_text('{"id":"mill","screens":[]}')
        self.output = self.root / 'index.json'

    def test_duplicate(self):
        (self.data / 'b.json').write_bytes(self.panel.read_bytes())
        with self.assertRaisesRegex(ValueError, 'duplicate panel'):
            build_index(self.root, self.output)

    def test_shape(self):
        for field in ['screens', 'transitions']:
            self.panel.write_text(json.dumps({'id': 'a', 'screens': [], field: 'abc'}))
            with self.assertRaisesRegex(ValueError, field):
                build_index(self.root, self.output)

    def test_output(self):
        with self.assertRaisesRegex(ValueError, 'outside'):
            build_index(self.root, self.data / 'out.json')

    def test_basis(self):
        self.assertIsNone(build_index(self.root, self.output)['basis'])
        (self.data.parent / 'comparative-synthesis.md').touch()
        self.assertTrue(build_index(self.root, self.output)['basis'])

    def test_key(self):
        self.panel.write_text('{"id":"a","screens":[1],"screens":[]}')
        with self.assertRaisesRegex(ValueError, 'Duplicate JSON key'):
            build_index(self.root, self.output)


if __name__ == '__main__':
    unittest.main()
