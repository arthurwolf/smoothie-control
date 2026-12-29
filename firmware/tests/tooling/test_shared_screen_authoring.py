"""Common device screens have no machine-specific navigation dependencies."""
import unittest
from pathlib import Path
import yaml

ROOT = Path(__file__).resolve().parents[3]


def load_document(data):
    return yaml.load(data, Loader=getattr(yaml, 'CSafeLoader', yaml.SafeLoader))


def shared_files():
    library = ROOT / 'examples/shared-screens'
    return {'shared/' + path.relative_to(library).as_posix(): path.read_bytes()
            for path in library.rglob('*') if path.is_file()
            and path.relative_to(library).parts[0] in ('device-v1', 'gestures-v1', 'icons')}


class SharedScreenAuthoring(unittest.TestCase):
    def test_screen_storage_entry_and_recheck_require_host_support(self):
        prefix = ROOT / 'examples/shared-screens/device-v1/responsive'
        chooser = load_document((prefix / 'interfaces.yaml').read_text())
        storage = load_document((prefix / 'storage.yaml').read_text())
        def control(root, identifier):
            pending = [root]
            matches = []
            while pending:
                node = pending.pop()
                if node.get('id') == identifier:
                    matches.append(node)
                pending.extend(node.get('children', []))
            self.assertEqual(len(matches), 1, identifier)
            return matches[0]

        entry = control(chooser['root'], 'shared_interface_storage')
        gate = 'settings.storage_recheck_available ?? false'
        pi = 'capabilities.target_pi ?? false'
        self.assertEqual(entry['visible_when'], f'({gate}) || ({pi})')
        self.assertEqual(entry['events']['activate'], [
            {'kind': 'navigate', 'target': 'shared/device-v1/responsive/storage.yaml', 'mode': 'push'},
        ])
        self.assertEqual(len(storage['variants']), 4)
        enabled = f'({pi}) ? (!(live.screen_check_busy ?? false) && !(live.pi_pack.busy ?? false)) : ({gate})'
        for index, layout in enumerate([storage, *storage['variants']]):
            with self.subTest(layout=index):
                data = control(layout['root'], 'pi_data_storage')
                self.assertEqual(data['visible_when'], pi)
                self.assertEqual(data['events']['activate'], [
                    {'kind': 'navigate', 'target': 'shared/device-v1/responsive/pi-data-storage.yaml', 'mode': 'push'},
                ])
                recheck = control(layout['root'], 'shared_storage_recheck')
                self.assertEqual(recheck['enabled_when'], enabled)
                self.assertEqual(recheck['events']['activate'], [
                    {'kind': 'set_setting', 'key': 'storage.recheck', 'value': True},
                ])

    def test_micro_height_wifi_reserves_room_for_its_controls(self):
        for path, data in shared_files().items():
            if not path.endswith(('wifi.yaml', 'wifi-networks.yaml')):
                continue
            screen = load_document(data)
            tiny = next(variant for variant in screen['variants'] if variant.get('max_height') == 200)
            self.assertEqual(tiny['root']['children'][0]['layout']['height'], 28, path)
            self.assertEqual(tiny['root']['children'][-1]['layout']['height'], 28, path)

    def test_all_eleven_machine_packages_reference_common_device_flows(self):
        import json
        catalogue = json.loads((ROOT / 'examples/interface-sets/catalogue.json').read_text())
        self.assertEqual(len(catalogue['interfaces']), 11)
        self.assertEqual(catalogue['default_preserved'], 'demos/3d-printer')
        folders = ROOT / 'examples/interface-sets'
        self.assertCountEqual([row['id'] for row in catalogue['interfaces']],
                              [path.parent.name for path in folders.glob('*/package.yaml')])
        for family in catalogue['interfaces']:
            package = ROOT / 'examples/interface-sets' / family['id']
            manifest = load_document((package / 'package.yaml').read_text())
            self.assertEqual(family['path'], f"{family['id']}/package.yaml")
            self.assertEqual(family['entry_screen'], manifest['entry_screen'], family['id'])
            self.assertTrue((package / manifest['entry_screen']).is_file(), family['id'])
            # package.yaml is metadata only (plan U9); shared/... resolves to the one library.
            self.assertNotIn('files', manifest, family['id'])
            for name in ('wifi.yaml', 'wifi-networks.yaml', 'interfaces.yaml'):
                self.assertTrue((ROOT / 'examples/shared-screens/device-v1/responsive' / name).is_file(), name)
            settings = load_document((package / 'settings.yaml').read_text())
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
        files = shared_files()
        prefix = 'shared/device-v1/responsive/'
        screens = {path: load_document(data) for path, data in files.items() if path.endswith('.yaml')}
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
                            self.assertTrue(value["target"] in screens, f"{path} → {value['target']}")
                    if value.get('kind') == 'back':
                        actions.append(value)
                    # The reorder overlay leaves through its own Cancel operation instead of a stack Back.
                    if value.get('kind') == 'gesture' and value.get('action') == {'kind': 'reorder', 'operation': 'cancel'}:
                        actions.append(value)
                    if isinstance(value.get('asset'), str):
                        self.assertTrue(value["asset"] in files, f"{path} → {value['asset']}")
                    for child in value.values():
                        visit(child)
                elif isinstance(value, list):
                    for child in value:
                        visit(child)
            visit(screen)
            if path == prefix + 'pi-recovery-setup.yaml':
                # The Linux host restores a suspended runtime instead of popping a page.
                self.assertEqual(screen['id'], 'pi_recovery_setup')
                exits = [node for node in screen['root']['children']
                         if node.get('kind') == 'button' and node.get('id') == 'pi_setup_exit']
                self.assertEqual(len(exits), 1)
                self.assertEqual(exits[0]['events']['activate'], [
                    {'kind': 'set_setting', 'key': 'pi_recovery.exit', 'value': True}
                ])
            else:
                self.assertTrue(actions, path)


class InterfaceInstallationContract(unittest.TestCase):
    def test_every_authored_installation_has_metadata_and_settings_path(self):
        folders=[ROOT/'demos/3d-printer']+sorted(path for path in (ROOT/'examples/interface-sets').iterdir() if (path/'package.yaml').is_file())
        self.assertEqual(len(folders),12)
        for folder in folders:
            identifier='demo' if folder.name=='3d-printer' else folder.name
            data=(folder/'interface.yaml').read_bytes()
            metadata=load_document(data)
            self.assertEqual(metadata['id'],identifier)
            self.assertTrue(metadata['title'])
            self.assertTrue(metadata['description'])
            manifest=load_document((folder/'package.yaml').read_text())
            # Metadata only (plan U9): the folder is the inventory, nothing is hash-pinned.
            self.assertNotIn('files',manifest)
            self.assertEqual(manifest['entry_screen'],'home.yaml')
            settings=load_document((folder/'settings.yaml').read_text())
            def targets(value):
                if isinstance(value,dict):
                    if value.get('kind')=='navigate':yield value.get('target')
                    for child in value.values():yield from targets(child)
                elif isinstance(value,list):
                    for child in value:yield from targets(child)
            for variant in [settings]+settings.get('variants',[]):
                self.assertIn('shared/device-v1/responsive/interfaces.yaml',set(targets(variant['root'])),identifier)


if __name__ == '__main__':
    unittest.main()
