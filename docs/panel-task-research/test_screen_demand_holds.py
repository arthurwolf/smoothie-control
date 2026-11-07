"""Unknown demand must not masquerade as zero, machine exclusion or lost safety significance."""
import contextlib
import copy
import importlib.util
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
PROJECT = HERE
sys.dont_write_bytecode = True
sys.path.insert(0, str(PROJECT))


def load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


build = load_module('hold_build', HERE / 'build.py')
NUMERIC_FIELDS = ('screen_score', 'functional_type_proxy_score', 'score', 'score_low',
                  'score_high', 'rank_low', 'rank_high', 'visits', 'panel_minutes')


class ScreenDemandHolds(unittest.TestCase):
    def inputs(self):
        screens = [dict(interface_id='synthetic', screen_id=k, category_id='configuration',
                        type_id=t, rationale='Synthetic fixture only', image={'src': 'fixture.dat'})
                   for k, t in [('active-a', 'alpha'), ('active-b', 'beta')]]
        return {
            'source-catalog.json': {'screens': screens, 'coverage': {'source_screens': 2},
                'categories': [{'id': 'configuration', 'types': [{'id': t} for t in ('alpha', 'beta', 'gamma')]}]},
            'tasks.json': {'tasks': [{'id': 'canonical', 'phases': ['day-to-day'], 'usage_model_status': 'unknown'}]},
            'usage-model.json': {'scenarios': [{'id': 'scenario', 'machine_id': 'embroidery',
                'user_profile_id': 'profile', 'timelines': {'day-to-day': [{'task_id': 'action',
                    'screen_type_tags': ['shared'], 'occurrences_per_30_days': [2, 2],
                    'active_minutes_per_occurrence': [10, 10], 'panel_fraction_range': [1, 1]}]}}],
                'corpus_reconciliation': [{'graph_id': 'synthetic', 'scenario_machine_ids': ['embroidery']}]},
            'mapping.json': {'timeline_tasks': [{'usage_task_id': 'action', 'canonical_task_ids': ['canonical']}],
                'screen_types': [{'type_id': t, 'usage_tags': ['shared'], 'critical': 3} for t in ('alpha', 'beta', 'gamma')]},
            'supplemental-model.json': {'canonical_task_models': []},
            'image-manifest.json': {}, 'classification-review-coverage.json': {}}

    def fixture(self, inputs):
        temporary = tempfile.TemporaryDirectory(dir='/media/arthur/tmp/smoothie-shared-screens-20261019', prefix='screen-demand-hold-')
        self.addCleanup(temporary.cleanup)
        folder = Path(temporary.name) / 'panel-task-research'
        folder.mkdir()
        (folder.parent / 'fixture.dat').write_bytes(b'Synthetic image-presence fixture; not source evidence')
        for name, value in inputs.items():
            (folder / name).write_text(json.dumps(value))
        return folder

    def execute(self, module, folder, *args):
        with patch.object(module, 'ROOT', folder), patch.object(sys, 'argv', ['build.py', '--data-only', *args]), contextlib.redirect_stdout(io.StringIO()):
            module.main()

    def outputs(self, folder):
        return {name: (folder / name).read_bytes() for name in
                ('catalog.json', 'scores.json', 'allocation-audit.json', 'summary.json', 'data.js')}

    def add_holds(self, inputs):
        catalog = inputs['source-catalog.json']
        for i, t in enumerate(('alpha', 'beta', 'gamma', 'gamma', 'alpha'), 1):
            catalog['screens'].append(dict(interface_id='synthetic', screen_id='documentary-'+str(i),
                category_id='configuration', type_id=t, rationale='Synthetic documentary state', image={'src': 'fixture.dat'}))
        catalog['coverage']['source_screens'] = len(catalog['screens'])
        inputs['mapping.json']['screen_demand_holds'] = [dict(interface_id='synthetic',
            screen_id='documentary-'+str(i), status='unknown', reason='No source-qualified demand or owner.') for i in range(1, 6)]

    def test_five_holds_are_null_even_when_same_type_has_demand(self):
        inputs = self.inputs(); self.add_holds(inputs)
        folder = self.fixture(inputs); self.execute(build, folder)
        rows = json.loads((folder / 'scores.json').read_text())
        held = [r for r in rows if r['screen_id'].startswith('documentary-')]
        self.assertEqual(len(held), 10)
        for row in held:
            with self.subTest(screen=row['screen_id'], phase=row['phase']):
                for field in NUMERIC_FIELDS:
                    self.assertIsNone(row[field], field)
                self.assertEqual(row['task_ids'], [])
                self.assertEqual(row.get('demand_status'), 'unknown')
                self.assertIn('Unknown demand', row['unscored_reason'])
                self.assertIn('No source-qualified demand or owner.', row['unscored_reason'])
                self.assertEqual(row['eligibility_status'], 'held: unknown demand')
                self.assertNotIn('inapplicable', row['unscored_reason'].lower())
        self.assertEqual(len(json.loads((folder / 'catalog.json').read_text())['screens']), 7)

    def test_held_safety_classification_survives_unknown_usage(self):
        inputs = self.inputs(); self.add_holds(inputs)
        next(row for row in inputs['mapping.json']['screen_types'] if row['type_id'] == 'alpha')['critical'] = True
        folder = self.fixture(inputs); self.execute(build, folder)
        rows = json.loads((folder / 'scores.json').read_text())
        held_safety = [row for row in rows if row['screen_id'] == 'documentary-1']
        self.assertEqual(len(held_safety), 2)
        for row in held_safety:
            self.assertIs(row['critical'], True)
            self.assertIsNone(row['score'])
            self.assertEqual(row['task_ids'], [])
            self.assertEqual(row['demand_status'], 'unknown')

    def test_hold_status_and_module_applicability_are_separate(self):
        for machine_ids, expected in [(['embroidery'], 'eligible under explicit module rule'),
                                      ([], 'excluded by explicit module rule')]:
            with self.subTest(machine_ids=machine_ids):
                inputs = self.inputs()
                before = self.fixture(inputs); self.execute(build, before)
                self.add_holds(inputs)
                rule = dict(interface_id='synthetic', screen_id='documentary-1',
                            machine_ids=machine_ids, basis='Synthetic independent applicability rule')
                inputs['mapping.json']['screen_eligibility'] = [copy.deepcopy(rule)]
                folder = self.fixture(inputs); self.execute(build, folder)
                rows = json.loads((folder / 'scores.json').read_text())
                for row in [r for r in rows if r['screen_id'] == 'documentary-1']:
                    self.assertEqual(row['eligibility_status'], 'held: unknown demand')
                    self.assertEqual(row.get('machine_applicability_status'), expected)
                    self.assertEqual(row['demand_status'], 'unknown')
                    self.assertIn('Unknown demand', row['unscored_reason'])
                    self.assertNotIn('printing-module', row['unscored_reason'])
                    self.assertNotIn('Excluded', row['unscored_reason'])
                    self.assertIsNone(row['score'])
                    self.assertEqual(row['task_ids'], [])
                unheld = [r for r in rows if r['screen_id'].startswith('active-')]
                self.assertEqual(unheld, json.loads((before / 'scores.json').read_text()))
                self.assertEqual(inputs['mapping.json']['screen_eligibility'], [rule])

    def test_added_held_states_do_not_change_existing_rows_or_allocation(self):
        inputs = self.inputs()
        before = self.fixture(inputs); self.execute(build, before)
        self.add_holds(inputs)
        after = self.fixture(inputs); self.execute(build, after)
        old_rows = json.loads((before / 'scores.json').read_text())
        unheld = [r for r in json.loads((after / 'scores.json').read_text()) if r['screen_id'].startswith('active-')]
        self.assertEqual(json.dumps(unheld, separators=(',', ':')), json.dumps(old_rows, separators=(',', ':')))
        self.assertEqual((after / 'allocation-audit.json').read_bytes(), (before / 'allocation-audit.json').read_bytes())
        steady = next(r for r in unheld if r['phase'] == 'steady-state')
        self.assertEqual(steady['panel_minutes'], [10, 10])

    def test_empty_hold_list_preserves_scores_and_audit_bytes(self):
        inputs = self.inputs(); before = self.fixture(inputs); self.execute(build, before)
        inputs['mapping.json']['screen_demand_holds'] = []
        after = self.fixture(inputs); self.execute(build, after)
        for name in ('catalog.json', 'scores.json', 'allocation-audit.json', 'summary.json'):
            self.assertEqual((after / name).read_bytes(), (before / name).read_bytes())

    def test_module_eligibility_semantics_and_inputs_are_unchanged(self):
        inputs = self.inputs()
        eligibility = [dict(interface_id='synthetic', screen_id='active-b', machine_ids=[], basis='Synthetic explicit rule')]
        inputs['mapping.json']['screen_eligibility'] = eligibility
        before = self.fixture(inputs); self.execute(build, before)
        self.add_holds(inputs)
        after = self.fixture(inputs); self.execute(build, after)
        old = json.loads((before / 'scores.json').read_text())
        actual = [r for r in json.loads((after / 'scores.json').read_text()) if r['screen_id'].startswith('active-')]
        self.assertEqual(actual, old)
        self.assertEqual(inputs['mapping.json']['screen_eligibility'], eligibility)
        self.assertIn('excluded by explicit module rule', [r['eligibility_status'] for r in actual])

    def test_all_held_preserves_unresolved_budget_without_numeric_zero_rows(self):
        inputs = self.inputs()
        inputs['mapping.json']['screen_demand_holds'] = [dict(interface_id='synthetic', screen_id=x,
            status='unknown', reason='Unknown documentary demand') for x in ('active-a', 'active-b')]
        folder = self.fixture(inputs); self.execute(build, folder)
        rows = json.loads((folder / 'scores.json').read_text())
        self.assertTrue(all(row['score'] is None and row['task_ids'] == [] for row in rows))
        audit = json.loads((folder / 'allocation-audit.json').read_text())[0]
        self.assertEqual(audit['allocated_panel_minutes'], [0, 0])
        self.assertEqual(audit['unresolved_panel_minutes'], [20, 20])
        self.assertEqual(audit['available_types'], 0)

    def test_invalid_holds_rejected_before_outputs_including_verify_only(self):
        valid = dict(interface_id='synthetic', screen_id='active-a', status='unknown', reason='Unmeasured demand')
        cases = [None, {}, [None], [valid, valid], [{**valid, 'screen_id': 'missing'}],
                 [{**valid, 'interface_id': 'missing'}], [{**valid, 'reason': ''}],
                 [{**valid, 'reason': '   '}], [{**valid, 'reason': 7}],
                 [{**valid, 'status': 'not-applicable'}], [{k:v for k,v in valid.items() if k != 'status'}],
                 [{k:v for k,v in valid.items() if k != 'screen_id'}]]
        for rows in cases:
            for options in ((), ('--verify-only',)):
                with self.subTest(rows=rows, options=options):
                    inputs = self.inputs(); inputs['mapping.json']['screen_demand_holds'] = copy.deepcopy(rows)
                    folder = self.fixture(inputs)
                    with self.assertRaisesRegex(AssertionError, 'demand hold'):
                        self.execute(build, folder, *options)
                    self.assertFalse((folder / 'catalog.json').exists())
                    self.assertFalse((folder / 'scores.json').exists())


if __name__ == '__main__':
    unittest.main(verbosity=2)
