"""Regression checks for the literal reference audit of plain interface folders (plan U9)."""
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

import yaml

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'firmware/tools'))
from audit_sd_links import LOADER, ScreenTypes, audit, yaml_location

SCRATCH = Path(os.environ['SC_VALIDATION_SCRATCH'])


class PythonScreenLoader(ScreenTypes, yaml.SafeLoader):
    pass


class ScreenScalarRules(unittest.TestCase):
    def test_native_keys_and_plain_scalars(self):
        source = (
            'true: on\nfalse: off\nyes: no\n123: 2026-12-29\n'
            'options: [True, FALSE, NULL, Null, ~, 2026-12-29-a, "1e3", "3d.yaml"]\n'
            'typed: [null, true, false, 1e3, -1.25E-2, 9007199254740991]\n')
        for loader in (LOADER, PythonScreenLoader):
            with self.subTest(loader=loader):
                result = yaml.load(source, Loader=loader)
                self.assertEqual(result, {
                    'true': 'on', 'false': 'off', 'yes': 'no', '123': '2026-12-29',
                    'options': ['True', 'FALSE', 'NULL', 'Null', '~', '2026-12-29-a', '1e3', '3d.yaml'],
                    'typed': [None, True, False, 1000, -0.0125, 9007199254740991],
                })
        self.assertIs(yaml.safe_load('on'), True)

    def test_invalid_decimal_and_nonfinite_values_have_marks(self):
        for loader in (LOADER, PythonScreenLoader):
            for value in ('3d.yaml', '01', '.1', '1.', '+2', '1e', 'NaN', '-Infinity',
                          '9007199254740992', '1e500', '1e-500', '0x10'):
                with self.subTest(loader=loader, value=value), self.assertRaises(ValueError) as error:
                    yaml.load('root:\n  value: ' + value, Loader=loader)
                self.assertEqual(yaml_location(error.exception), {'line': 2, 'column': 10})

    def test_invalid_keys_and_merges_are_not_flattened(self):
        for loader in (LOADER, PythonScreenLoader):
            for key in ('constructor', '"__proto__"', 'prototype', '<<', '"<<"', '[a, b]'):
                with self.subTest(loader=loader, key=key), self.assertRaisesRegex(ValueError, 'Invalid mapping key'):
                    yaml.load('{' + key + ': {x: 1}}', Loader=loader)

    def test_quoted_and_plain_keys_are_the_same_key(self):
        for loader in (LOADER, PythonScreenLoader):
            with self.subTest(loader=loader), self.assertRaisesRegex(ValueError, 'Duplicate key'):
                yaml.load('true: a\n"true": b', Loader=loader)

    def test_recursion_is_preserved_for_the_reference_walker(self):
        for loader in (LOADER, PythonScreenLoader):
            document = yaml.load('root: &r {self: *r}', Loader=loader)
            self.assertIs(document['root']['self'], document['root'])


class AuditLinks(unittest.TestCase):
    def setUp(self):
        if not (SCRATCH / '.scratch-reaper').is_file():
            raise RuntimeError('SC_VALIDATION_SCRATCH must name a marked scratch directory')
        self.temp = tempfile.TemporaryDirectory(dir=SCRATCH)
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.source = self.root / 'demos/3d-printer'
        self.source.mkdir(parents=True)
        (self.root / 'examples/interface-sets').mkdir(parents=True)
        (self.root / 'examples/shared-screens/lib').mkdir(parents=True)
        (self.root / 'examples/shared-screens/lib/back.yaml').write_text('kind: back\n')
        (self.source / 'package.yaml').write_text('package_id: demo\nentry_screen: home.yaml\n')
        (self.source / 'home.yaml').write_text('kind: navigate\ntarget: next.yaml\nasset: icon.bin\n')
        (self.source / 'next.yaml').write_text('name: next\n')
        (self.source / 'icon.bin').write_bytes(b'icon')

    def errors(self, staged=None):
        events = list(audit(staged, self.root))
        return [event for event in events if event['type'] == 'error']

    def test_valid_literal_references(self):
        self.assertEqual(self.errors(), [])

    def redirect(self, path, target, arguments='{axis: x}'):
        path.write_text('root: {kind: text}\nextensions:\n  smoothie-control:route-alias:\n'
                        f'    kind: navigate\n    target: {target}\n    arguments: {arguments}\n')

    def test_one_hop_only_even_when_every_file_exists(self):
        self.redirect(self.source / 'home.yaml', 'next.yaml')
        (self.source / 'next.yaml').write_text('root: {kind: text}\n')
        self.assertEqual(self.errors(), [])
        self.redirect(self.source / 'next.yaml', 'shared/lib/back.yaml', '{}')
        (self.root / 'examples/shared-screens/lib/back.yaml').write_text('root: {kind: text}\n')
        self.assertEqual([e['error'] for e in self.errors()], ['Chained screen route alias'])
        self.redirect(self.source / 'next.yaml', 'next.yaml')
        self.assertEqual(len(self.errors()), 2)

    def test_alias_cannot_land_on_binary_or_unparameterized_local_page(self):
        self.redirect(self.source / 'home.yaml', 'icon.bin')
        self.assertEqual(self.errors()[0]['kind'], 'route-alias')
        self.redirect(self.source / 'home.yaml', 'next.yaml', '{}')
        self.assertEqual(self.errors()[0]['error'], 'Invalid screen route alias')

    def test_alias_accepts_literal_limits_and_argument_names_that_look_like_links(self):
        (self.source / 'next.yaml').write_text('root: {kind: text}\n')
        arguments = ['asset: no-such-image.png', 'kind: navigate', 'target: absent.yaml',
                     '_' + 'x' * 63 + ': "' + 'é' * 32 + '"']
        arguments.extend(f'arg{i}: "0"' for i in range(12))
        self.redirect(self.source / 'home.yaml', 'next.yaml', '{' + ', '.join(arguments) + '}')
        self.assertEqual(self.errors(), [])
        arguments.append('extra: value')
        self.redirect(self.source / 'home.yaml', 'next.yaml', '{' + ', '.join(arguments) + '}')
        self.assertIn('16 arguments', self.errors()[0]['error'])

    def test_alias_rejects_bad_names_and_nonliteral_or_oversized_values(self):
        (self.source / 'next.yaml').write_text('root: {kind: text}\n')
        for argument in ('9axis: x', 'axis-name: x', 'é: x', 'x' * 65 + ': x',
                         'axis: 1e3', 'axis: 1', 'axis: null', 'axis: false', 'axis: ""',
                         'axis: {expr: event.value}', 'axis: [x]', 'axis: "' + 'é' * 32 + 'x"'):
            with self.subTest(argument=argument):
                self.redirect(self.source / 'home.yaml', 'next.yaml', '{' + argument + '}')
                errors = self.errors()
                self.assertEqual(len(errors), 1)
                self.assertEqual(errors[0]['operation'], 'parse')
                self.assertIn('argument', errors[0]['error'])

    def test_alias_and_manifest_accept_native_string_literals(self):
        self.redirect(self.source / 'home.yaml', 'next.yaml', '{true: on, mode: off, stamp: 2026-12-29}')
        (self.source / 'next.yaml').write_text('root: {kind: text}\n')
        (self.source / '2026-12-29').touch()
        (self.source / 'package.yaml').write_text('entry_screen: home.yaml\nrequired_content: [2026-12-29]\n')
        self.assertEqual(self.errors(), [])

    def test_numeric_prefix_in_filename_requires_quotes(self):
        (self.source / '3d.yaml').write_text('root: {kind: text}\n')
        package = self.source / 'package.yaml'
        package.write_text('entry_screen: 3d.yaml\n')
        self.assertEqual(self.errors()[0]['error'], 'Invalid decimal representation')
        package.write_text('entry_screen: "3d.yaml"\n')
        self.assertEqual(self.errors(), [])

    def test_alias_requires_a_valid_path_and_mapping_parameters(self):
        home = self.source / 'home.yaml'
        self.redirect(home, '"../next.yaml"')
        self.assertIn('Invalid content path', self.errors()[0]['error'])
        self.redirect(home, 'next.yaml')
        home.write_text(home.read_text() + 'parameters: []\n')
        self.assertEqual(self.errors()[0]['error'], 'Invalid screen route alias')

    def test_alias_does_not_exempt_fallback_navigation(self):
        home = self.source / 'home.yaml'
        self.redirect(home, 'next.yaml')
        (self.source / 'next.yaml').write_text('root: {kind: text}\n')
        home.write_text(home.read_text().replace(
            '{kind: text}', '{kind: button, events: {activate: [{kind: navigate, target: icon.bin}]}}'))
        self.assertEqual([(e['kind'], e['target']) for e in self.errors()], [('navigation', 'icon.bin')])

    def test_missing_alias_destination_has_one_diagnostic(self):
        self.redirect(self.source / 'home.yaml', 'missing.yaml')
        self.assertEqual([(e['kind'], e['target']) for e in self.errors()], [('route-alias', 'missing.yaml')])

    def test_duplicate_target_cannot_hide_a_broken_link(self):
        (self.source / 'home.yaml').write_text('kind: navigate\ntarget: gone.yaml\ntarget: next.yaml\n')
        event = self.errors()[0]
        self.assertEqual(event['error'], "Duplicate key 'target' at line 3")
        self.assertEqual((event['line'], event['column']), (3, 1))

    def test_manifest_yaml_syntax_has_one_based_coordinates(self):
        (self.source / 'package.yaml').write_text('entry_screen: home.yaml\nrequired_content: @bad\n')
        event = self.errors()[0]
        self.assertEqual(event['operation'], 'manifest')
        self.assertEqual((event['family'], event['path']), ('demo', 'package.yaml'))
        self.assertEqual((event['line'], event['column']), (2, 19))
        json.dumps(event)

    def test_shared_yaml_syntax_points_to_problem_instead_of_context(self):
        (self.root / 'examples/shared-screens/lib/back.yaml').write_text(
            'root:\n  children: [\n    }\n')
        event = self.errors()[0]
        self.assertEqual(event['operation'], 'parse')
        self.assertEqual(event['path'], 'shared/lib/back.yaml')
        self.assertEqual((event['line'], event['column']), (3, 5))
        json.dumps(event)

    def test_missing_manifest_entry_has_no_guessed_location(self):
        (self.source / 'package.yaml').write_text('package_id: demo\n')
        event = self.errors()[0]
        self.assertNotIn('line', event)
        self.assertNotIn('column', event)

    def test_declared_task_is_checked_even_without_a_literal_incoming_edge(self):
        library = self.root / 'examples/shared-screens/machine-v1'
        library.mkdir()
        (library / 'start.yaml').write_text('kind: navigate\ntarget: callback.yaml\n')
        (self.source / 'package.yaml').write_text(
            'entry_screen: home.yaml\nrequired_content: [shared/machine-v1/start.yaml]\n')
        self.assertEqual([e['target'] for e in self.errors() if 'target' in e], ['callback.yaml'])

    def test_manifest_lists_all_missing_members_in_authored_order(self):
        (self.source / 'package.yaml').write_text(
            'entry_screen: home.yaml\nrequired_content: [z.yaml, home.yaml, shared/lib/back.yaml, a.bin]\n')
        errors = self.errors()
        self.assertEqual(len(errors), 1)
        self.assertEqual(errors[0]['family'], 'demo')
        self.assertEqual(errors[0]['missing'], ['z.yaml', 'a.bin'])
        self.assertEqual(errors[0]['positions'], {'z.yaml': 1, 'a.bin': 4})

    def test_manifest_reports_one_based_item_positions(self):
        for value, reason in [
                ('[home.yaml, "../next.yaml"]', 'item 2: Invalid content path'),
                ('[home.yaml, {name: bad}]', 'item 2: expected a path, got dict'),
                ('[home.yaml, next.yaml, home.yaml]', "'home.yaml' at items 1 and 3"),
                ('&paths [home.yaml, *paths]', 'item 2: expected a path, got list')]:
            with self.subTest(value=value):
                (self.source / 'package.yaml').write_text(
                    f'entry_screen: home.yaml\nrequired_content: {value}\n')
                errors = self.errors()
                self.assertEqual(len(errors), 1)
                self.assertIn(reason, errors[0]['error'])

    def test_manifest_recursion_does_not_abort_other_families(self):
        other = self.root / 'examples/interface-sets/second'
        other.mkdir()
        (other / 'package.yaml').write_text('entry_screen: home.yaml\n')
        (other / 'home.yaml').write_text('root: {kind: text}\n')
        load = yaml.load

        def nested_manifest(data, **options):
            if data.startswith(b'package_id: demo'):
                raise RecursionError
            return load(data, **options)

        with patch('audit_sd_links.yaml.load', side_effect=nested_manifest):
            events = list(audit(root=self.root))
        self.assertEqual(events[0], dict(type='error', family='demo', operation='manifest',
                                         error='Excessive nesting in package.yaml'))
        self.assertEqual(events[1]['family'], 'second')
        self.assertEqual(events[1]['type'], 'result')
        self.assertEqual(events[-1]['errors'], 1)

    def test_shared_alias_is_resolved_for_each_caller(self):
        self.redirect(self.root / 'examples/shared-screens/lib/back.yaml', 'next.yaml')
        (self.source / 'next.yaml').write_text('root: {kind: text}\n')
        other = self.root / 'examples/interface-sets/second'
        other.mkdir()
        (other / 'package.yaml').write_text('entry_screen: home.yaml\n')
        (other / 'home.yaml').write_text('root: {kind: text}\n')
        self.assertEqual([e['family'] for e in self.errors() if e.get('kind') == 'route-alias'], ['second'])

    def test_interface_directory_without_manifest_is_reported(self):
        (self.root / 'examples/interface-sets/incomplete').mkdir()
        errors = self.errors()
        self.assertEqual(len(errors), 1)
        self.assertEqual(errors[0]['family'], 'incomplete')
        self.assertEqual(errors[0]['operation'], 'manifest')

    def test_dangling_interface_link_is_reported(self):
        (self.root / 'examples/interface-sets/missing').symlink_to(self.root / 'absent', target_is_directory=True)
        errors = self.errors()
        self.assertEqual(len(errors), 1)
        self.assertEqual(errors[0]['family'], 'missing')
        self.assertEqual(errors[0]['operation'], 'discover')

    def test_missing_navigation_and_asset_are_reported(self):
        (self.source / 'home.yaml').write_text('kind: navigate\ntarget: absent.yaml\nasset: absent.bin\n')
        self.assertEqual({e['kind'] for e in self.errors()}, {'navigation', 'asset'})

    def test_missing_nonliteral_and_malformed_are_errors(self):
        (self.source / 'home.yaml').write_text('kind: navigate\ntarget: [dynamic]\n')
        self.assertEqual(self.errors()[0]['error'], 'non-literal target')
        (self.source / 'home.yaml').write_text('kind: navigate\n')
        self.assertEqual(self.errors()[0]['error'], 'non-literal target')
        (self.source / 'home.yaml').write_text('invalid: [\n')
        self.assertEqual(self.errors()[0]['operation'], 'parse')

    def test_symlink_files_list_and_missing_entry_are_manifest_errors(self):
        (self.source / 'linked.yaml').symlink_to(self.source / 'home.yaml')
        self.assertEqual(self.errors()[0]['operation'], 'manifest')
        (self.source / 'linked.yaml').unlink()
        (self.source / 'package.yaml').write_text('package_id: demo\nentry_screen: home.yaml\nfiles: []\n')
        self.assertIn('metadata only', self.errors()[0]['error'])
        (self.source / 'package.yaml').write_text('package_id: demo\nentry_screen: absent.yaml\n')
        self.assertEqual(self.errors()[0]['operation'], 'manifest')

    def test_shared_targets_resolve_against_the_library_and_tooling_is_ignored(self):
        (self.source / 'next.yaml').write_text('kind: navigate\ntarget: shared/lib/back.yaml\n')
        (self.source / 'README.md').write_text('kind: navigate\ntarget: absent.yaml\n')
        self.assertEqual(self.errors(), [])
        (self.source / 'next.yaml').write_text('kind: navigate\ntarget: shared/lib/absent.yaml\n')
        self.assertEqual(self.errors()[0]['target'], 'shared/lib/absent.yaml')

    def test_shared_screens_are_checked_in_each_interface_context(self):
        (self.root / 'examples/shared-screens/lib/back.yaml').write_text('kind: navigate\ntarget: settings.yaml\n')
        errors = self.errors()
        self.assertEqual([(e['family'], e['path']) for e in errors], [('demo', 'shared/lib/back.yaml')])
        (self.source / 'settings.yaml').write_text('name: settings\n')
        self.assertEqual(self.errors(), [])

    def test_machine_library_callbacks_are_checked_only_for_transitive_consumers(self):
        library = self.root / 'examples/shared-screens/machine-v1'
        library.mkdir()
        (library / 'start.yaml').write_text('kind: navigate\ntarget: shared/machine-v1/review.yaml\n')
        (library / 'review.yaml').write_text('kind: navigate\ntarget: local-review.yaml\n')
        cnc = self.root / 'examples/interface-sets/cnc'
        cnc.mkdir()
        (cnc / 'package.yaml').write_text('package_id: cnc\nentry_screen: home.yaml\n')
        (cnc / 'home.yaml').write_text(
            'variants:\n  - root: {kind: navigate, target: shared/machine-v1/start.yaml}\n')
        self.assertEqual(
            [(e['family'], e['path'], e['target']) for e in self.errors() if 'target' in e],
            [('cnc', 'shared/machine-v1/review.yaml', 'local-review.yaml')])
        (cnc / 'local-review.yaml').write_text('kind: back\n')
        error, = self.errors()
        self.assertEqual(error['referenced_by'], {
            'local-review.yaml': ['shared/machine-v1/review.yaml'],
            'shared/machine-v1/review.yaml': ['shared/machine-v1/start.yaml'],
            'shared/machine-v1/start.yaml': ['home.yaml'],
        })
        self.assertEqual(error['missing'], [
            'local-review.yaml', 'shared/machine-v1/review.yaml', 'shared/machine-v1/start.yaml'])
        (cnc / 'package.yaml').write_text(
            'package_id: cnc\nentry_screen: home.yaml\n'
            'required_content: [local-review.yaml, shared/machine-v1/review.yaml, shared/machine-v1/start.yaml]\n')
        self.assertEqual(self.errors(), [])

    def test_omitted_icon_lists_each_referencing_machine_screen_once(self):
        library = self.root / 'examples/shared-screens/machine-v1'
        library.mkdir()
        (self.source / 'package.yaml').write_text(
            'entry_screen: home.yaml\nrequired_content: [shared/machine-v1/b.yaml, shared/machine-v1/a.yaml]\n')
        for name in ('b.yaml', 'a.yaml'):
            (library / name).write_text('children: [{asset: icon.bin}, {asset: icon.bin}]')
        error, = self.errors()
        self.assertEqual(error['missing'], ['icon.bin'])
        self.assertEqual(error['referenced_by'], {
            'icon.bin': ['shared/machine-v1/a.yaml', 'shared/machine-v1/b.yaml']})

    def test_staged_tree_is_audited_by_folder(self):
        staged = self.root / 'card'
        screens = staged / 'data/screens/src'
        (screens / 'shared/lib').mkdir(parents=True)
        (screens / 'shared/lib/back.yaml').write_text('kind: back\n')
        printer = screens / 'printer'
        printer.mkdir()
        (printer / 'package.yaml').write_text('package_id: printer\nentry_screen: home.yaml\n')
        (printer / 'home.yaml').write_text('kind: navigate\ntarget: shared/lib/back.yaml\n')
        (screens / '.incoming-x').mkdir()
        self.assertEqual(self.errors(staged), [])
        (printer / 'home.yaml').write_text('kind: navigate\ntarget: gone.yaml\n')
        self.assertEqual([e['target'] for e in self.errors(staged)], ['gone.yaml'])
        self.assertEqual(self.errors(self.root / 'not-staged')[0]['operation'], 'discover')

    def test_recursive_yaml_alias_does_not_loop(self):
        (self.source / 'home.yaml').write_text('loop: &loop\n  next: *loop\n')
        self.assertEqual(self.errors(), [])


if __name__ == '__main__':
    unittest.main()
