"""Shipped packages use per-size screen files (contracts/spec/per-size-screens-v0.1.md), never screen variants."""
import hashlib
import json
import sys
import unittest
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT))
from tools import screen_build as SB  # noqa: E402

LIMITS = {'max_package_files': 1048576, 'max_package_bytes': 67108864, 'max_document_bytes': 262144}
LOADER = getattr(yaml, 'CSafeLoader', yaml.SafeLoader)
FAMILIES = ['universal', 'printer', 'cnc', 'plotter', 'laser', 'lathe', 'marlin', 'smoothie-glcd', 'prusa', 'universal-small', 'universal-large']
# Smallest viewport of every region the retired interface-set predicates distinguished, and the file each must select.
BOUNDARIES = [((128, 64), 'rect-128x64'), ((1000, 100), 'rect-128x64'), ((320, 159), 'rect-128x64'),
              ((240, 320), 'rect-128x160'), ((319, 400), 'rect-128x160'), ((128, 160), 'rect-128x160'),
              ((320, 160), 'rect-320x160'), ((320, 240), 'rect-320x160'), ((480, 320), 'rect-320x160'), ((699, 400), 'rect-320x160')]
WIDE_BOUNDARIES = [((700, 160), 'rect-700x160'), ((800, 480), 'rect-700x160'), ((1024, 600), 'rect-700x160')]


def manifest_of(folder):
    return yaml.load((folder / 'package.yaml').read_bytes(), Loader=LOADER)


class PerSizePackages(unittest.TestCase):
    def check_manifest(self, folder):
        manifest_bytes = (folder / 'package.yaml').stat().st_size
        self.assertLess(manifest_bytes, LIMITS['max_package_bytes'], folder.name + ' package.yaml is part of the package: it must fit max_package_bytes')
        manifest = manifest_of(folder)
        inventory = {entry['path']: entry for entry in manifest['files']}
        self.assertLessEqual(len(inventory), LIMITS['max_package_files'], folder.name)
        self.assertLessEqual(sum(entry['byte_length'] for entry in inventory.values()), LIMITS['max_package_bytes'], folder.name)
        logicals = set()
        for screen in manifest['screens']:
            self.assertNotIn(screen['logical'], logicals, 'duplicate logical ' + screen['logical'])
            logicals.add(screen['logical'])
            stem = screen['logical'][:-len('.yaml')]
            seen = set()
            fallbacks = 0
            for item in screen['files']:
                self.assertIn(item['path'], inventory, item['path'])
                if item.get('fallback'):
                    fallbacks += 1
                    self.assertEqual(item['path'], screen['logical'])
                    continue
                self.assertEqual(item['path'], SB.sized_name(stem, item['shape'], item['size']))
                self.assertNotIn((item['shape'], tuple(item['size'])), seen)
                seen.add((item['shape'], tuple(item['size'])))
            self.assertLessEqual(fallbacks, 1, screen['logical'])
        self.assertIn(manifest['entry_screen'], logicals)
        return manifest, inventory

    def test_every_interface_set_ships_sized_files_and_no_variants(self):
        for family in FAMILIES:
            folder = ROOT / 'examples/interface-sets' / family
            manifest, inventory = self.check_manifest(folder)
            sized_paths = [item['path'] for screen in manifest['screens'] for item in screen['files'] if not item.get('fallback')]
            self.assertGreater(len(sized_paths), 0, family)
            for path, entry in inventory.items():
                if not path.endswith('.yaml') or path in ('interface.yaml', 'theme.yaml') or path.startswith('shared/'):  # shared members are staged once, outside the package folder
                    continue
                data = (folder / path).read_bytes()
                self.assertEqual(entry['byte_length'], len(data), path)
                self.assertEqual(entry['sha256'], hashlib.sha256(data).hexdigest(), path)
                self.assertLessEqual(len(data), LIMITS['max_document_bytes'], family + '/' + path)
                self.assertNotIn(b'\nvariants:', data, family + '/' + path)
                self.assertNotIn(b'\n  when:', data, family + '/' + path)

    def test_boundary_viewports_select_the_region_the_retired_predicates_selected(self):
        for family in FAMILIES:
            manifest = manifest_of(ROOT / 'examples/interface-sets' / family)
            cases = BOUNDARIES + (WIDE_BOUNDARIES if family == 'universal-large' else [])
            # The workspace family splits the 320..699 band from the 700-wide workspace root.
            for screen in manifest['screens']:
                if screen['logical'] not in ('home.yaml', 'settings.yaml', 'jobs.yaml') or screen['logical'].startswith('shared/'):
                    continue
                stem = screen['logical'][:-len('.yaml')]
                for (width, height), suffix in cases:
                    chosen = SB.select(screen['files'], {'shape': 'rect', 'width': width, 'height': height})
                    self.assertEqual(chosen, stem + '.' + suffix + '.yaml', '%s %s %dx%d' % (family, stem, width, height))
                # Round displays use the bare fallback file.
                self.assertEqual(SB.select(screen['files'], {'shape': 'round', 'width': 240, 'height': 240}), screen['logical'])

    def test_workspace_home_stays_within_document_limits(self):
        folder = ROOT / 'examples/interface-sets/universal-large'
        raw = (folder / 'home.rect-700x160.yaml').read_bytes()
        self.assertLess(len(raw), LIMITS['max_document_bytes'])
        document = yaml.load(raw, Loader=LOADER)

        def count(node):
            return 1 + sum(count(child) for child in node.get('children', []))
        self.assertLessEqual(count(document['root']), 1024)
        ids = []

        def walk(node):
            ids.append(node['id'])
            for child in node.get('children', []):
                walk(child)
        walk(document['root'])
        self.assertEqual(len(ids), len(set(ids)))
        # Seven mutually exclusive roots: the unknown-profile dashboard and six machine dashboards.
        frame = document['root']
        self.assertEqual(frame['id'], 'frame')
        self.assertEqual([child['id'] for child in frame['children']][0], 'alternatives')
        self.assertEqual(len(frame['children'][0]['children']), 7)
        self.assertEqual(len(frame['children']), 2, 'conditional dashboards plus one unguarded footer')

    def test_entry_and_settings_screens_keep_an_unguarded_route_in_every_size(self):
        """Mirror of native/core interface_route_button: the catalogue drops an interface that fails it."""
        def guarded(node):
            return any(node.get(key) for key in ('visible_when', 'enabled_when')) or any(key in node.get('bindings', {}) for key in ('visible', 'enabled'))

        def has_route(node, target):
            if guarded(node):
                return False
            if node.get('kind') == 'button':
                actions = node.get('events', {}).get('activate', [])
                if len(actions) == 1 and actions[0].get('kind') == 'navigate' and not actions[0].get('condition') and actions[0].get('target') == target:
                    return True
            return any(has_route(child, target) for child in node.get('children', []))
        for family in FAMILIES:
            folder = ROOT / 'examples/interface-sets' / family
            manifest = manifest_of(folder)
            screens = {entry['logical']: entry for entry in manifest['screens']}
            for logical, target in ((manifest['entry_screen'], 'settings.yaml'), ('settings.yaml', 'shared/device-v1/responsive/interfaces.yaml')):
                for item in screens[logical]['files']:
                    document = yaml.load((folder / item['path']).read_bytes(), Loader=LOADER)
                    self.assertTrue(has_route(document['root'], target), family + '/' + item['path'] + ' lacks an unguarded route to ' + target)

    def test_unavailable_pages_keep_both_alternatives_in_one_file(self):
        folder = ROOT / 'examples/interface-sets/universal'
        document = yaml.load((folder / 'bed.rect-320x160.yaml').read_bytes(), Loader=LOADER)
        roots = document['root']['children']
        self.assertEqual(len(roots), 2)
        self.assertEqual(roots[0]['visible_when'], 'machine.interface_profile.heated_bed == true')
        self.assertEqual(roots[1]['visible_when'], '!((machine.interface_profile.heated_bed == true) ?? false)')
        self.assertIn('Not installed for this machine.', json.dumps(roots[1]))

    def test_demo_package_covers_every_screen_at_every_shipped_size(self):
        folder = ROOT / 'demos/3d-printer'
        manifest, inventory = self.check_manifest(folder)
        screens = {screen['logical']: screen['files'] for screen in manifest['screens']}
        self.assertEqual(len([name for name in screens if not name.startswith('shared/')]), 34)
        for name, files in screens.items():
            if name.startswith('shared/'):
                continue
            sizes = {(item['shape'], tuple(item['size'])) for item in files if not item.get('fallback')}
            self.assertIn(('rect', (480, 320)), sizes, name)
            self.assertIn(('round', (240,)), sizes, name)
            self.assertTrue(any(item.get('fallback') for item in files), name)
        wifi = screens['wifi.yaml']
        self.assertEqual(SB.select(wifi, {'shape': 'rect', 'width': 800, 'height': 480}), 'wifi.rect-800x480.yaml')
        self.assertEqual(SB.select(wifi, {'shape': 'rect', 'width': 3000, 'height': 1200}), 'wifi.rect-1100x420.yaml')
        self.assertEqual(SB.select(wifi, {'shape': 'round', 'width': 466, 'height': 466}), 'wifi.round-466.yaml')
        home = screens['home.yaml']
        self.assertEqual(SB.select(home, {'shape': 'rect', 'width': 3000, 'height': 1200}), 'home.rect-3000x1200.yaml')
        self.assertEqual(SB.select(home, {'shape': 'rect', 'width': 320, 'height': 200}), 'home.rect-320x200.yaml')


if __name__ == '__main__':
    unittest.main()
