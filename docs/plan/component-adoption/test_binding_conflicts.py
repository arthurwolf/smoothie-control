"""Regression cases for conflicting properties in authored component instances."""
import io
import json
import unittest
from contextlib import redirect_stderr
from hashlib import sha256
from pathlib import Path
from unittest.mock import patch

from audit import binding_conflicts, missing_component_ids
from check_sources import check_snapshot
from inventory import ScreenLoader, collect, yaml


class InventoryErrors(unittest.TestCase):
    def test_snapshot_reports_changed_alias_and_target_faults_together(self):
        body = b'id: target\nroot: {kind: label, text: fixed, bindings: {text: live.name}}'
        alias = b'id: alias\nroot: {kind: text, text: fallback}'
        digest = sha256(body).hexdigest()
        rows = [dict(scope='operator', source='alias.yaml', sha256='previous'),
                dict(scope='operator', source='target.yaml', sha256=digest)]
        scope = dict(destinations={'target.yaml': digest})
        with patch.object(Path, 'read_bytes', side_effect=[alias, body]):
            issues = list(check_snapshot(Path('.'), rows, scope, {'label': {'props': {'text': {}}}}))
        self.assertEqual([(i['source'], i['error']) for i in issues], [
            ('alias.yaml', 'changed'), ('target.yaml', 'missing_component_id'),
            ('target.yaml', 'set_and_bound')])

    def test_runtime_entries_share_one_source_without_parsing_cpp_as_yaml(self):
        raw = b'namespace recovery { }'
        digest = sha256(raw).hexdigest()
        scope = dict(destinations={'screen.hpp#one': digest, 'screen.hpp#two': digest})
        with patch.object(Path, 'read_bytes', return_value=raw) as read:
            self.assertEqual(list(check_snapshot(Path('.'), [], scope, {})), [])
        self.assertEqual(read.call_count, 1)

    def test_census_uses_runtime_boolean_and_string_rules(self):
        source = b'id: panel\nroot: {kind: button, enabled: false, text: on, events: {off: true}}'
        with patch('inventory.yaml_paths', return_value=['examples/panel.yaml']), patch.object(
            Path, 'read_bytes', return_value=source
        ):
            rows = list(collect({'button': {}}, {}))
        self.assertEqual(rows[0]['direct'], {'button': 1})
        root = yaml.load(source, Loader=ScreenLoader)['root']
        self.assertIs(root['enabled'], False)
        self.assertEqual(root['text'], 'on')
        self.assertIs(root['events']['off'], True)

    def test_only_top_level_screen_roots_use_restricted_scalars(self):
        names = ['contracts/components/layout/stack.yaml', 'docs/fixture.yaml']
        with patch('inventory.yaml_paths', return_value=names), patch.object(
            Path, 'read_bytes', side_effect=[
                b'parts: {root: {description: 2 lines}}',
                b'id: panel\nroot: {kind: button, text: off}',
            ]
        ):
            rows = list(collect({'button': {}}, {}))
        self.assertEqual([row['source'] for row in rows], ['docs/fixture.yaml'])

    def test_bad_sources_are_reported_together_before_publication(self):
        names = ['examples/one.yaml', 'examples/two.yaml']
        messages = io.StringIO()
        with patch('inventory.yaml_paths', return_value=names), patch.object(
            Path, 'read_bytes', side_effect=[b'root:\n  text: !bad text', b'root:\n  id: a\n  id: b']
        ), redirect_stderr(messages), self.assertRaisesRegex(ValueError, '2 unreadable'):
            list(collect({}, {}))
        reports = list(map(json.loads, messages.getvalue().splitlines()))
        self.assertEqual([(r['source'], r['line']) for r in reports], [(names[0], 2), (names[1], 3)])


class BindingConflicts(unittest.TestCase):
    def test_missing_component_id_points_to_slot_or_variant(self):
        screen = dict(root=dict(kind='sheet', id='confirm', actions=[
            dict(kind='button'), dict(kind='label', id='')]),
            variants=[dict(root=dict(kind='stack', children=[
                dict(kind='label', id=2), dict(kind='label', id='caption')]))])
        registry = dict.fromkeys(['label', 'sheet', 'stack'], {})
        self.assertEqual(list(missing_component_ids(screen, registry)), [
            ('/root/actions/1', 'label'), ('/variants/0/root', 'stack'),
            ('/variants/0/root/children/0', 'label')])

    registry = {'label': {'props': {'text': {'bindable': True}}},
                'empty_state': {'props': {'title': {'bindable': True}}}}

    def test_root_and_variant_report_the_owning_control(self):
        screen = dict(root=dict(kind='container', children=[
            dict(kind='label', id='endpoint', text='', bindings=dict(text='live.endpoint'))
        ]), variants=[dict(root=dict(kind='empty_state', id='offline',
                                    title='Offline', bindings=dict(title='network.internet')))])
        self.assertEqual(list(binding_conflicts(screen, self.registry)), [
            (0, 'endpoint', 'label', 'text'), (1, 'offline', 'empty_state', 'title')
        ])

    def test_primitive_fallback_and_bound_only_component_are_valid(self):
        screen = dict(root=dict(kind='container', children=[
            dict(kind='text', id='raw', text='Unknown', bindings=dict(text='live.endpoint')),
            dict(kind='label', id='endpoint', bindings=dict(text='live.endpoint')),
            dict(kind='empty_state', id='offline', title='Offline')
        ]))
        self.assertEqual(list(binding_conflicts(screen, self.registry)), [])
