"""Synthetic source fixtures for the read-only component inventory."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from screen_inventory import ComponentCoverage, ScreenFacts, ScreenInventory, collect_usage, screen_kinds
from screen_packages import ScreenPackage


class ComponentInventory(unittest.TestCase):
    def test_action_and_option_metadata_are_not_controls(self):
        screen = {'root': {'kind': 'button', 'events': {'activate': [{'kind': 'alert'}]},
                           'items': [{'kind': 'text'}]}}
        self.assertEqual(screen_kinds(screen, {'button', 'alert', 'text'}), {'button': True})

    def test_variants_do_not_multiply_bodies_or_hide_base_usage(self):
        base = {'kind': 'button'}
        variant = {'root': {'kind': 'container', 'children': [base, {'kind': 'text'}]}}
        screen = {'root': base, 'variants': [variant, variant]}
        self.assertEqual(screen_kinds(screen, {'button', 'text'}), {'button': True, 'text': False})

    def test_shared_body_counts_once_for_two_consumers_and_preserves_unused(self):
        usage = ComponentCoverage()
        for family in ['printer', 'cnc', 'cnc']:
            usage.include(family, 'shared/status.yaml', {'alert': False})
        used, unused = list(usage.rows({'text', 'alert'}))
        self.assertEqual(used, dict(type='component', kind='alert', bodies=1, families=['cnc', 'printer'],
                                    sources=['shared/status.yaml'], variant_only=['shared/status.yaml']))
        self.assertEqual(unused['bodies'], 0)
        self.assertEqual(unused['families'], [])
        self.assertEqual(set(usage.bodies), {'alert'})

    def test_recursive_children_cannot_loop(self):
        node = {'kind': 'container'}
        node['children'] = [node, {'kind': 'button'}]
        self.assertEqual(screen_kinds({'root': node}, {'button'}), {'button': True})


class ComponentLocations(unittest.TestCase):
    def test_sites_keep_repeated_controls_and_ignore_events(self):
        screen = {
            'root': {'kind': 'container', 'children': [
                {'kind': 'button', 'id': 'left', 'action': {'kind': 'button'}},
                {'kind': 'button', 'id': 'right'},
            ]},
            'variants': [{'root': {'kind': 'text'}}, {'root': {'kind': 'button'}}],
        }
        layouts, sites = collect_usage(screen, {'button', 'text'}, 'button')
        self.assertEqual(layouts, {'button': ['base', 'variant:2'], 'text': ['variant:1']})
        self.assertEqual(sites, [
            dict(layout='base', selector='root.children[0]', node_id='left'),
            dict(layout='base', selector='root.children[1]', node_id='right'),
            dict(layout='variant:2', selector='variants[1].root', node_id=None),
        ])

    def test_shared_location_lists_all_consumers_once(self):
        source = 'shared/status.yaml'
        facts = ScreenFacts.parse(b'root: {kind: text, id: status}', {'text'}, 'text')
        coverage = ComponentCoverage()
        for family in ['printer', 'cnc', 'printer']:
            coverage.include(family, source, {'text': True}, facts.locations)
        self.assertEqual(list(coverage.matches('text', {source: facts})), [
            dict(type='component_site', source=source, file='examples/shared-screens/status.yaml',
                 kind='text', families=['cnc', 'printer'],
                 layout='base', selector='root', node_id='status')])
        self.assertEqual(list(coverage.matches('button', {})), [])

    def test_same_object_in_distinct_layouts(self):
        node = {'kind': 'button'}
        node['children'] = [node]
        screen = {'root': node, 'variants': [{'root': node}]}
        _, sites = collect_usage(screen, {'button'}, 'button')
        self.assertEqual([s['selector'] for s in sites], ['root', 'variants[0].root'])

    def test_bad_children_identify_the_layout(self):
        for children in [None, {}, 42, [False]]:
            screen = {'root': {}, 'variants': [{'root': {'children': children}}]}
            with self.subTest(children=children), self.assertRaisesRegex(ValueError, r'variants\[0\].root.children'):
                screen_kinds(screen, {'text'})

    def test_conflicting_shared_usage(self):
        coverage = ComponentCoverage()
        coverage.include('cnc', 'shared/home.yaml', {'button': True}, {'button': ['base']})
        with self.assertRaisesRegex(ValueError, 'conflicting layouts'):
            coverage.include('mill', 'shared/home.yaml', {'button': False}, {'button': ['variant:1']})


class InventoryProjection(unittest.TestCase):
    @staticmethod
    def package(**extra):
        screens = {
            'home.yaml': b'root: {kind: button, id: start}',
            'shared/alias.yaml': (
                b'root: {kind: button, id: fallback}\nextensions:\n  smoothie-control:route-alias: '
                b'{kind: navigate, target: shared/status.yaml, arguments: {}}'),
            'shared/status.yaml': b'root: {kind: text, id: status}',
            **extra,
        }
        return ScreenPackage({'entry_screen': 'home.yaml'}, screens, 0, screens)

    def test_shared_redirects_do_not_depend_on_first_caller(self):
        def scan(families):
            inventory = ScreenInventory({'button', 'text'}, locate='button')
            for family in families:
                inventory.include(family, self.package())
            return list(inventory.rows(show_components=True, details=True))

        rows = scan(['demo', 'mill', 'printer'])
        self.assertEqual(rows, scan(['printer', 'mill', 'demo']))
        self.assertEqual([row['aliases'] for row in rows if row['type'] == 'result'], [1, 1])
        self.assertEqual(rows[-1]['aliases'], 1)
        self.assertEqual(rows[-1]['shared'], 1)
        self.assertEqual(rows[-1]['local'], 2)
        self.assertEqual(rows[-1]['matched_sites'], 2)
        self.assertEqual([row['file'] for row in rows if row['type'] == 'component_site'],
                         ['examples/interface-sets/mill/home.yaml', 'examples/interface-sets/printer/home.yaml'])
        self.assertEqual([row['node_id'] for row in rows if row['type'] == 'component_site'],
                         ['start', 'start'])

    def test_entry_paths_are_specific_to_the_consuming_family(self):
        inventory = ScreenInventory({'text'}, locate='text')
        linked = self.package(**{
            'home.yaml': b'root: {kind: button, action: {kind: navigate, target: shared/alias.yaml}}'})
        inventory.include('mill', linked)
        inventory.include('printer', self.package())
        sites = [row for row in inventory.rows() if row['type'] == 'component_site']
        self.assertEqual(len(sites), 1)
        self.assertEqual(sites[0]['entry_paths'], {
            'mill': ['home.yaml', 'shared/alias.yaml', 'shared/status.yaml'],
            'printer': None,
        })

    def test_alias_fallback_cannot_create_a_path(self):
        inventory = ScreenInventory({'text'}, locate='text')
        package = self.package(**{
            'home.yaml': (
                b'root: {kind: button, action: {kind: navigate, target: hidden.yaml}}\n'
                b'extensions:\n  smoothie-control:route-alias: '
                b'{kind: navigate, target: shared/status.yaml, arguments: {}}'),
            'hidden.yaml': b'root: {kind: text, id: hidden}',
        })
        inventory.include('printer', package)
        sites = {row['node_id']: row for row in inventory.rows() if row['type'] == 'component_site'}
        self.assertEqual(sites['hidden']['entry_paths'], {'printer': None})
        self.assertEqual(sites['status']['entry_paths']['printer'], ['home.yaml', 'shared/status.yaml'])

    def test_demo_does_not_count_as_a_family(self):
        inventory = ScreenInventory({'button', 'text'}, locate='text')
        inventory.include('demo', self.package())
        self.assertEqual(inventory.totals(), ({}, 0, 0))
        self.assertEqual(list(inventory.rows())[-1]['matched_sites'], 0)

    def test_shared_file_change_rejected(self):
        inventory = ScreenInventory({'text'})
        inventory.include('printer', self.package())
        changed = self.package(**{'shared/status.yaml': b'root: {kind: text, id: changed}'})
        with self.assertRaisesRegex(ValueError, 'shared file changed'):
            inventory.include('mill', changed)

    def test_cached_links_are_checked_for_each_caller(self):
        inventory = ScreenInventory({'text'})
        page = b'root: {kind: text, action: {kind: navigate, target: local.yaml}}'
        inventory.include('mill', self.package(**{
            'shared/status.yaml': page, 'local.yaml': b'root: {kind: text}'}))
        with self.assertRaisesRegex(ValueError, 'printer/shared/status.yaml.*local.yaml'):
            inventory.include('printer', self.package(**{'shared/status.yaml': page}))
        self.assertEqual(inventory.totals(), ({'mill': 2}, 1, 1))

    def test_unused_kind_and_typo_are_distinct(self):
        inventory = ScreenInventory({'alert'}, locate='alert')
        inventory.include('mill', self.package())
        summary = list(inventory.rows())[-1]
        self.assertEqual(summary['unused'], ['alert'])
        self.assertEqual(summary['matched_sites'], 0)
        with self.assertRaisesRegex(ValueError, 'Unknown component kind'):
            ScreenInventory({'alert'}, locate='alret')


class PackageReader(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name) / 'family'
        self.folder.mkdir()
        self.library = self.folder.parent / 'library'
        self.library.mkdir()
        self.manifest = self.folder / 'package.yaml'
        self.manifest.write_text('entry_screen: home.yaml\ntheme: theme.yaml\nplugins: []')
        (self.folder / 'home.yaml').write_text('root: {kind: text}')
        (self.folder / 'theme.yaml').write_text('palette: {}')

    def test_manifest_uses_the_same_snapshot_as_members(self):
        from screen_packages import read_content_members

        def change_after_read(folder, paths):
            snapshot = read_content_members(folder, paths)
            self.manifest.write_text('entry_screen: missing.yaml')
            return snapshot

        with patch('screen_packages.read_content_members', side_effect=change_after_read):
            package = ScreenPackage.read(self.folder, self.library)
        self.assertEqual(package.entry, 'home.yaml')
        self.assertEqual(package.manifest['plugins'], [])
        self.assertEqual(set(package.screens), {'home.yaml'})
        self.assertIn(b'home.yaml', package.members['package.yaml'])

    def test_theme_is_a_member_but_never_a_navigation_target(self):
        package = ScreenPackage.read(self.folder, self.library)
        package.check_links('home.yaml', [('theme', 'theme.yaml')])
        with self.assertRaisesRegex(ValueError, 'screen path'):
            package.check_links('home.yaml', [('navigation', 'theme.yaml')])

    def test_missing_prerequisite_before_traversal(self):
        self.manifest.write_text('entry_screen: home.yaml\nrequired_content: [missing.png]')
        with self.assertRaisesRegex(ValueError, 'missing.png'):
            ScreenPackage.read(self.folder, self.library)

    def test_duplicate_shared_name_rejected_before_bundling(self):
        (self.folder / 'SHARED').mkdir()
        (self.folder / 'SHARED/copy.yaml').write_text('root: {}')
        with self.assertRaisesRegex(ValueError, 'shadow'):
            ScreenPackage.read(self.folder, self.library)

    def test_unreachable_screen_still_has_to_resolve(self):
        (self.folder / 'unused.yaml').write_text('root: {kind: button, action: {kind: navigate, target: missing.yaml}}')
        package = ScreenPackage.read(self.folder, self.library)
        with self.assertRaisesRegex(ValueError, 'unused.yaml.*missing.yaml'):
            package.resolved_documents('family')

    def test_reject_alias_chain(self):
        for source, target in [('one', 'two'), ('two', 'home')]:
            (self.folder / (source + '.yaml')).write_text(
                'root: {kind: text}\nextensions:\n  smoothie-control:route-alias: '
                '{kind: navigate, target: ' + target + '.yaml, arguments: {axis: x}}')
        package = ScreenPackage.read(self.folder, self.library)
        with self.assertRaisesRegex(ValueError, 'Chained screen route alias'):
            package.resolved_documents('family')


if __name__ == '__main__':
    unittest.main()
