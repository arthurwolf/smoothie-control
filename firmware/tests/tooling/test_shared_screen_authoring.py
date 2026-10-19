"""Common device screens have no machine-specific navigation dependencies."""
import importlib.util
import unittest
from pathlib import Path
import yaml

ROOT = Path(__file__).resolve().parents[3]


class SharedScreenAuthoring(unittest.TestCase):
    def test_micro_height_wifi_reserves_room_for_its_controls(self):
        spec = importlib.util.spec_from_file_location('shared_author', ROOT / 'examples/shared-screens/author.py')
        author = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(author)
        for path, data in author.build_library(ROOT).items():
            if not path.endswith(('wifi.yaml', 'wifi-networks.yaml')):
                continue
            screen = yaml.safe_load(data)
            tiny = next(variant for variant in screen['variants'] if variant.get('max_height') == 200)
            self.assertEqual(tiny['root']['children'][0]['layout']['height'], 28, path)
            self.assertEqual(tiny['root']['children'][-1]['layout']['height'], 28, path)

    def test_all_eleven_machine_packages_reference_common_device_flows(self):
        import json
        catalogue = json.loads((ROOT / 'examples/interface-sets/catalogue.json').read_text())
        self.assertEqual(len(catalogue['interfaces']), 11)
        for family in catalogue['interfaces']:
            package = ROOT / 'examples/interface-sets' / family['id']
            manifest = yaml.safe_load((package / 'package.yaml').read_text())
            inventory = {entry['path'] for entry in manifest['files']}
            for name in ('wifi.yaml', 'wifi-networks.yaml', 'interfaces.yaml'):
                self.assertIn('shared/device-v1/responsive/' + name, inventory, family['id'])
            settings = yaml.safe_load((package / 'settings.yaml').read_text())
            targets = set()
            def visit(value):
                if isinstance(value, dict):
                    if value.get('kind') == 'navigate':
                        targets.add(value['target'])
                    for child in value.values():
                        visit(child)
                elif isinstance(value, list):
                    for child in value:
                        visit(child)
            visit(settings)
            self.assertIn('shared/device-v1/responsive/wifi.yaml', targets, family['id'])
            self.assertIn('shared/device-v1/responsive/interfaces.yaml', targets, family['id'])

    def test_common_wifi_returns_to_caller_and_owns_its_dependencies(self):
        spec = importlib.util.spec_from_file_location('shared_author', ROOT / 'examples/shared-screens/author.py')
        author = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(author)
        files = author.build_library(ROOT)
        prefix = 'shared/device-v1/responsive/'
        screens = {path: yaml.safe_load(data) for path, data in files.items() if path.endswith('.yaml')}
        self.assertIn(prefix + 'wifi.yaml', screens)
        self.assertIn(prefix + 'wifi-networks.yaml', screens)
        self.assertIn(prefix + 'interfaces.yaml', screens)
        self.assertEqual(screens[prefix + 'interfaces.yaml']['root']['children'][0]['text'], 'Interfaces')
        for path, screen in screens.items():
            actions = []
            def visit(value):
                if isinstance(value, dict):
                    if value.get('kind') == 'navigate':
                        self.assertIn(value['target'], screens)
                    if value.get('kind') == 'back':
                        actions.append(value)
                    if isinstance(value.get('asset'), str):
                        self.assertIn(value['asset'], files)
                    for child in value.values():
                        visit(child)
                elif isinstance(value, list):
                    for child in value:
                        visit(child)
            visit(screen)
            self.assertTrue(actions, path)


if __name__ == '__main__':
    unittest.main()
