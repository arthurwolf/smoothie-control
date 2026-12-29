"""Synthetic source replay with independent expected locations and routes."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import inventory_evidence as evidence


class InventoryReplay(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.root = root
        families = root / 'examples/interface-sets'
        library = root / 'examples/shared-screens'
        overrides = patch.multiple(evidence, ROOT=root, FAMILY_ROOT=families, SHARED_LIBRARY=library)
        overrides.start()
        self.addCleanup(overrides.stop)
        self.addCleanup(evidence.read_page.cache_clear)
        library.mkdir(parents=True)
        self.screen = library / 'status.yaml'
        self.screen.write_text('root: {}\nvariants: [{root: {children: [{kind: text, id: status}]}}]')
        folder = families / 'cnc'
        folder.mkdir(parents=True)
        (folder / 'package.yaml').write_text('entry_screen: home.yaml')
        (folder / 'home.yaml').write_text('root: {events: {activate: [{kind: navigate, target: shared/status.yaml}]}}')
        self.profile = root / 'components'
        self.pi = root / 'pi'
        self.route = ['home.yaml', 'shared/status.yaml']
        self.site = dict(type='component_site', file='examples/shared-screens/status.yaml',
                         selector='variants[0].root.children[0]', source='shared/status.yaml',
                         kind='text', layout='variant:1', node_id='status', families=['cnc'],
                         entry_paths={'cnc': self.route})
        self.summary = dict(type='summary', located_kind='text', matched_sites=1)
        self.raw = hashlib.sha256(self.screen.read_bytes()).hexdigest()
        self.rows = []
        for family in ('cnc', 'laser', 'printer'):
            self.rows.extend([dict(type='screen', family=family, page='shared/status.yaml',
                                   home=self.route, group='home', sha256=self.raw),
                              dict(type='summary', family=family, counts={'home.screens': 1})])

    def run_replay(self, *rows):
        self.profile.write_text(''.join(json.dumps(r)+'\n' for r in rows))
        self.pi.write_text(''.join(json.dumps(r)+'\n' for r in self.rows))
        return evidence.replay(self.profile, self.pi)

    def test_exact_site(self):
        self.assertEqual(self.run_replay(self.site, self.summary),
                         dict(type='summary', kind='text', sites=1, literal_family_routes=1,
                              pi_family_comparisons=1))

    def test_explanation_reports_the_authored_control_once(self):
        self.run_replay(self.site, self.summary)
        result = evidence.replay(self.profile, self.pi, explain=True)
        explanation, = result['conditions']
        self.assertEqual(explanation['node_id'], 'status')
        self.assertEqual(explanation['sha256'], self.raw)
        self.assertEqual(explanation['guards'], [])

    def test_conditions_include_only_selected_ancestors_and_preserve_false(self):
        screen = {'variants': [{'shape': 'round', 'min_width': 160, 'priority': 0,
                                'root': {'visible_when': 'is_lathe', 'children': [
                                    {'enabled': False, 'bindings': {'visible': 'ready', 'text': 'note'}},
                                    {'enabled_when': 'sibling_only'}]}}]}
        label, layout, chain = evidence.selection(screen, 'variants[0].root.children[0]')
        result = evidence.conditions(layout, label, chain)
        self.assertEqual(result['variant'], {'shape': 'round', 'min_width': 160, 'priority': 0})
        self.assertEqual(result['guards'], [
            dict(selector='variants[0].root', node_id=None, fields={'visible_when': 'is_lathe'}),
            dict(selector='variants[0].root.children[0]', node_id=None,
                 fields={'enabled': False, 'bindings.visible': 'ready'})])

    def test_base_has_no_variant_criteria(self):
        label, layout, chain = evidence.selection({'when': 'other', 'root': {'visible': False}}, 'root')
        self.assertEqual(evidence.conditions(layout, label, chain),
                         dict(variant={}, guards=[dict(selector='root', node_id=None, fields={'visible': False})]))

    def test_absence_of_literal_path_is_not_runtime_denial(self):
        row = dict(self.site, entry_paths={'cnc': None})
        self.assertEqual(self.run_replay(row, self.summary)['literal_family_routes'], 0)

    def test_drifted_selector_or_identity(self):
        for key, value in [('selector', 'root.children[0]'), ('selector', 'root.__class__'),
                           ('layout', 'base'), ('kind', 'button'), ('node_id', 'other'),
                           ('file', 'elsewhere.yaml'), ('source', 'shared/../status.yaml')]:
            with self.subTest(key=key), self.assertRaises(ValueError):
                self.run_replay(dict(self.site, **{key: value}), self.summary)

    def test_bad_path(self):
        for route in [[], ['other.yaml'], ['home.yaml', 'home.yaml', 'shared/status.yaml'],
                      ['home.yaml', 'missing.yaml', 'shared/status.yaml']]:
            with self.subTest(route=route), self.assertRaises(ValueError):
                self.run_replay(dict(self.site, entry_paths={'cnc': route}), self.summary)

    def test_redirect_fallback_cannot_substitute_for_destination(self):
        doc = {'root': {'kind': 'navigate', 'target': 'fallback.yaml'},
               'extensions': {'smoothie-control:route-alias': {
                   'kind': 'navigate', 'target': 'shared/home.yaml', 'arguments': {}}}}
        load = {'package.yaml': {'entry_screen': 'start.yaml'}, 'start.yaml': doc}.__getitem__
        with self.assertRaisesRegex(ValueError, 'missing edge'):
            evidence.replay_route('cnc', 'fallback.yaml', ['start.yaml', 'fallback.yaml'], load)

    def test_cross_inventory_source_change(self):
        self.screen.write_text(self.screen.read_text()+'\n')
        with self.assertRaisesRegex(ValueError, 'Pi inventory disagrees'):
            self.run_replay(self.site, self.summary)

    def test_partial_pi_stream_with_intact_summary(self):
        self.rows[1]['counts']['home.screens'] = 2
        with self.assertRaisesRegex(ValueError, 'screen rows disagree'):
            self.run_replay(self.site, self.summary)

    def test_nested_host_evidence(self):
        source = self.root / 'native/host.cpp'
        source.parent.mkdir()
        source.write_bytes(b'first\r\nsecond\r\n')
        trace = dict(path='native/host.cpp', sha256=hashlib.sha256(b'first\nsecond\n').hexdigest(),
                     lines=[1, 2])
        row = dict(type='host_operation', source=trace, wire=trace, stages=[trace])
        self.rows.insert(0, row)
        self.assertEqual(self.run_replay(self.site, self.summary)['sites'], 1)
        for invalid in [[], [0], [3], [True], ['1']]:
            row['stages'] = [dict(trace, lines=invalid)]
            with self.subTest(lines=invalid), self.assertRaisesRegex(ValueError, 'source lines'):
                self.run_replay(self.site, self.summary)
        row['stages'] = [trace]
        row['wire'] = dict(trace, sha256='wrong')
        with self.assertRaisesRegex(ValueError, 'stale host source'):
            self.run_replay(self.site, self.summary)

    def test_plugin_source_identity(self):
        source = self.root / 'contracts/native/plugin.hpp'
        source.parent.mkdir(parents=True)
        source.write_text('fixture')
        self.rows.insert(0, dict(type='plugin_contract', source='contracts/native/plugin.hpp',
                                 sha256=hashlib.sha256(source.read_bytes()).hexdigest()))
        self.assertEqual(self.run_replay(self.site, self.summary)['sites'], 1)
        source.write_text('changed')
        with self.assertRaisesRegex(ValueError, 'stale host source'):
            self.run_replay(self.site, self.summary)

    def test_unrelated_pi_route_is_not_corroboration(self):
        self.rows[0]['home'] = ['home.yaml', 'other.yaml']
        with self.assertRaisesRegex(ValueError, 'invalid Pi home route'):
            self.run_replay(self.site, self.summary)

    def test_post_summary_action_is_rejected(self):
        self.rows.append(dict(type='action', family='laser'))
        with self.assertRaisesRegex(ValueError, 'after summary'):
            self.run_replay(self.site, self.summary)

    def test_correct_pi_destination_does_not_prove_the_path(self):
        for prefix in [['wrong.yaml'], ['home.yaml', 'invented.yaml'], ['home.yaml', 'home.yaml']]:
            self.rows[0]['home'] = prefix + ['shared/status.yaml']
            with self.subTest(prefix=prefix), self.assertRaisesRegex(ValueError, 'invalid Pi home route'):
                self.run_replay(self.site, self.summary)

    def test_pi_gesture_is_not_a_literal_menu_link(self):
        home = self.root / 'examples/interface-sets/cnc/home.yaml'
        home.write_text('root: {kind: gesture, action: {kind: open_screen, path: shared/status.yaml}}')
        site = dict(self.site, entry_paths={'cnc': None})
        result = self.run_replay(site, self.summary)
        self.assertEqual(result['literal_family_routes'], 0)
        self.assertEqual(result['pi_family_comparisons'], 1)
        with self.assertRaisesRegex(ValueError, 'missing edge'):
            self.run_replay(self.site, self.summary)
        home.write_text('root: {kind: gesture, action: {kind: open_screen, path: other.yaml}}')
        with self.assertRaisesRegex(ValueError, 'invalid Pi home route'):
            self.run_replay(site, self.summary)

    def test_missing_pi_path_and_summary(self):
        self.rows[0]['home'] = None
        with self.assertRaisesRegex(ValueError, 'Pi inventory disagrees'):
            self.run_replay(self.site, self.summary)
        self.rows.pop()
        with self.assertRaisesRegex(ValueError, 'Incomplete Pi'):
            self.run_replay(self.site, self.summary)

    def test_truncation_duplicate_and_post_summary_records(self):
        for rows in [(self.site,), (self.site, self.site, self.summary),
                     (self.summary, self.site), (self.site, dict(self.summary, matched_sites=2))]:
            with self.subTest(rows=rows), self.assertRaises(ValueError):
                self.run_replay(*rows)


if __name__ == '__main__':
    unittest.main()
