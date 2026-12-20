"""Common device screens have no machine-specific navigation dependencies."""
import importlib.util
import unittest
from pathlib import Path
import yaml

ROOT = Path(__file__).resolve().parents[3]


class SharedScreenAuthoring(unittest.TestCase):
    def test_screen_storage_entry_and_recheck_require_host_support(self):
        prefix = ROOT / 'examples/shared-screens/device-v1/responsive'
        chooser = yaml.safe_load((prefix / 'interfaces.yaml').read_text())
        storage = yaml.safe_load((prefix / 'storage.yaml').read_text())
        entry = next(node for node in chooser['root']['children'][1]['children']
                     if node['id'] == 'shared_interface_storage')
        gate = 'settings.storage_recheck_available ?? false'
        self.assertEqual(entry['visible_when'], gate)
        self.assertEqual(entry['events']['activate'], [
            {'kind': 'navigate', 'target': 'shared/device-v1/responsive/storage.yaml', 'mode': 'push'},
        ])
        recheck = next(node for node in storage['root']['children'][1]['children'] if node['id'] == 'shared_storage_recheck')
        self.assertEqual(recheck['enabled_when'], gate)
        self.assertEqual(recheck['events']['activate'], [
            {'kind': 'set_setting', 'key': 'storage.recheck', 'value': True},
        ])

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
            # package.yaml is metadata only (plan U9); shared/... resolves to the one library.
            self.assertNotIn('files', manifest, family['id'])
            for name in ('wifi.yaml', 'wifi-networks.yaml', 'interfaces.yaml'):
                self.assertTrue((ROOT / 'examples/shared-screens/device-v1/responsive' / name).is_file(), name)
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
                        # Stop is the one page outside the library: every interface has its own stop.yaml.
                        if value['target'] == 'stop.yaml':
                            packages = [*ROOT.glob('examples/interface-sets/*/package.yaml'), ROOT / 'demos/3d-printer/package.yaml']
                            for package in packages:
                                self.assertTrue((package.parent / 'stop.yaml').is_file(), package.parent.name)
                        else:
                            self.assertIn(value['target'], screens)
                    if value.get('kind') == 'back':
                        actions.append(value)
                    # The reorder overlay leaves through its own Cancel operation instead of a stack Back.
                    if value.get('kind') == 'gesture' and value.get('action') == {'kind': 'reorder', 'operation': 'cancel'}:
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

class InterfaceInstallationContract(unittest.TestCase):
    def test_every_authored_installation_has_metadata_and_settings_path(self):
        folders=[ROOT/'demos/3d-printer']+sorted(path for path in (ROOT/'examples/interface-sets').iterdir() if (path/'package.yaml').is_file())
        self.assertEqual(len(folders),12)
        for folder in folders:
            identifier='demo' if folder.name=='3d-printer' else folder.name
            data=(folder/'interface.yaml').read_bytes()
            metadata=yaml.safe_load(data)
            self.assertEqual(metadata['id'],identifier)
            self.assertTrue(metadata['title'])
            self.assertTrue(metadata['description'])
            manifest=yaml.safe_load((folder/'package.yaml').read_text())
            # Metadata only (plan U9): the folder is the inventory, nothing is hash-pinned.
            self.assertNotIn('files',manifest)
            self.assertEqual(manifest['entry_screen'],'home.yaml')
            settings=yaml.safe_load((folder/'settings.yaml').read_text())
            def targets(value):
                if isinstance(value,dict):
                    if value.get('kind')=='navigate':yield value.get('target')
                    for child in value.values():yield from targets(child)
                elif isinstance(value,list):
                    for child in value:yield from targets(child)
            for variant in [settings]+settings.get('variants',[]):
                self.assertIn('shared/device-v1/responsive/interfaces.yaml',set(targets(variant['root'])),identifier)
