"""Physical reference identity is independent of historical task taxonomy."""
import copy
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
import build


class EntityKind(unittest.TestCase):
    def test_overlay_preserves_records_taxonomy_and_unverified_defaults(self):
        screens = [dict(interface_id='sample', screen_id=x, type_id='status') for x in ['drawing', 'display']]
        mapping = {'entity_kind_overrides': [dict(interface_id='sample', screen_id='drawing',
                    entity_kind='physical-reference', review_status='metadata-supported',
                    reason='Explicit hardware drawing', evidence=[{'source': 'S1', 'locator': 'p.1'}])]}
        original = copy.deepcopy(screens)
        build.apply_entity_kind_overrides(screens, mapping)
        self.assertEqual(len(screens), 2)
        self.assertEqual([s['type_id'] for s in screens], [s['type_id'] for s in original])
        self.assertEqual(screens[0]['entity_kind'], 'physical-reference')
        self.assertEqual(screens[1]['entity_kind_review_status'], 'legacy-unverified')
        self.assertEqual(build.proxy_members(screens, 'mill', {}), [screens[1]])
        self.assertEqual(build.proxy_members(screens, 'mill', {('sample', 'display'): {'machine_ids': []}}), [])

    def test_unknown_duplicate_and_uncited_overrides_rejected(self):
        screen = dict(interface_id='sample', screen_id='display', type_id='status')
        row = dict(interface_id='sample', screen_id='display', entity_kind='physical-reference',
                   review_status='metadata-supported', reason='Hardware drawing',
                   evidence=[{'source': 'S1', 'locator': 'p.1'}])
        for rows in [[{**row, 'screen_id': 'missing'}], [row, row], [{**row, 'evidence': []}]]:
            with self.subTest(rows=rows), self.assertRaises(AssertionError):
                build.apply_entity_kind_overrides([screen.copy()], {'entity_kind_overrides': rows})

    def test_build_excludes_reference_before_budget_split_and_denominators(self):
        screens = [dict(interface_id='sample', screen_id=key, category_id='overview',
                        type_id=kind, rationale='fixture', image={'src': 'fixture.png'})
                   for key, kind in [('drawing', 'entry'), ('display', 'status')]]
        inputs = {
            'source-catalog.json': {'screens': screens, 'coverage': {'source_screens': 2},
                                   'categories': [{'id': 'overview', 'types': [{'id': 'entry'}, {'id': 'status'}]}]},
            'tasks.json': {'tasks': [{'id': 'canonical', 'phases': ['day-to-day'], 'usage_model_status': 'unknown'}]},
            'usage-model.json': {'scenarios': [{'id': 'scenario', 'machine_id': 'mill', 'user_profile_id': 'profile',
                'timelines': {'day-to-day': [{'task_id': 'action', 'screen_type_tags': ['shared'],
                    'occurrences_per_30_days': [2, 2], 'active_minutes_per_occurrence': [10, 10],
                    'panel_fraction_range': [1, 1]}]}}],
                'corpus_reconciliation': [{'graph_id': 'sample', 'scenario_machine_ids': ['mill']}]},
            'mapping.json': {'timeline_tasks': [{'usage_task_id': 'action', 'canonical_task_ids': ['canonical']}],
                'screen_types': [{'type_id': t, 'usage_tags': ['shared']} for t in ['entry', 'status']],
                'entity_kind_overrides': [dict(interface_id='sample', screen_id='drawing', entity_kind='physical-reference',
                    review_status='metadata-supported', reason='Hardware drawing', evidence=[{'source': 'S1', 'locator': 'p.1'}])]},
            'supplemental-model.json': {'canonical_task_models': []},
            'input-manifest.json': {}, 'image-manifest.json': {},
            'classification-review-coverage.json': {'screens': []},
            'cnc-fluid-analytical-scenarios.json': {'tasks': []},
        }
        writes = {}
        temporary = tempfile.TemporaryDirectory(dir='/media/arthur/tmp/smoothie-panel-task-research-20261018', prefix='entity-kind-')
        self.addCleanup(temporary.cleanup)
        fixture_parent = Path(temporary.name)
        (fixture_parent / '.scratch-reaper').touch()
        fixture_root = fixture_parent / 'research'
        fixture_root.mkdir()
        (fixture_parent / 'panel-task-research.html').write_text(
            '0 of 0 records currently have numeric proxies and 0 remain explicitly unscored')
        with patch.object(build, 'ROOT', fixture_root), \
             patch.object(build, 'read', side_effect=lambda name: copy.deepcopy(inputs[name])), \
             patch.object(Path, 'is_file', return_value=True), \
             patch.object(Path, 'write_text', lambda path, text: writes.__setitem__(path.name, text)), \
             patch.object(sys, 'argv', ['build.py']), patch('builtins.print'):
            build.main()
        scores = json.loads(writes['scores.json'])
        reference = next(r for r in scores if r['screen_id'] == 'drawing' and r['phase'] == 'steady-state')
        actual = next(r for r in scores if r['screen_id'] == 'display' and r['phase'] == 'steady-state')
        self.assertIsNone(reference['score'])
        self.assertIsNone(reference['visits'])
        self.assertIsNone(reference['panel_minutes'])
        self.assertEqual(reference['task_ids'], [])
        self.assertIn('Not applicable', reference['unscored_reason'])
        self.assertEqual(actual['panel_minutes'], [20, 20])
        self.assertEqual(actual['visits'], [2, 2])
        audit = json.loads(writes['allocation-audit.json'])[0]
        self.assertEqual(audit['available_types'], 1)
        self.assertEqual(audit['allocated_panel_minutes'], [20, 20])
        self.assertEqual(audit['unresolved_panel_minutes'], [0, 0])
        self.assertEqual(len(json.loads(writes['catalog.json'])['screens']), 2)

    def test_eleven_inventory_overrides_and_external_attention_surface(self):
        folder = Path(__file__).resolve().parent
        mapping = json.loads((folder / 'mapping.json').read_text())
        screens = json.loads((folder / 'source-catalog.json').read_text())['screens']
        before = [(s['interface_id'], s['screen_id'], s['category_id'], s['type_id']) for s in screens]
        build.apply_entity_kind_overrides(screens, mapping)
        refs = [s for s in screens if s['entity_kind'] == 'physical-reference']
        self.assertEqual(len(refs), 11)
        self.assertEqual(len(screens), len(before))
        self.assertEqual(before, [(s['interface_id'], s['screen_id'], s['category_id'], s['type_id']) for s in screens])
        portal = next(s for s in screens if s['interface_id'] == 'cnc-fluidnc-or-grbl-pendant' and s['screen_id'] == 'captive-portal')
        self.assertEqual(portal['attention_surface']['kind'], 'external')
        self.assertNotIn(portal, build.proxy_members(screens, 'cnc-mill', {}))
        touch = next(s for s in screens if s['interface_id'] == 'cnc-heidenhain-tnc640' and s['screen_id'] == 'touch-panel')
        self.assertEqual(touch['entity_kind'], 'screen-state')


if __name__ == '__main__':
    unittest.main()
