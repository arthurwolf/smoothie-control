"""Focused synthetic contracts for the independent sensitivity ledger."""
from copy import deepcopy
import json
from pathlib import Path
import tempfile
import unittest

from phase_sensitivity import TARGET_TASK_IDS, generate
from phase_sensitivity_presentation import render


class PhaseSensitivityTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(
            dir='/media/arthur/tmp/smoothie-panel-task-research-20261018')
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        self.tasks = [{'id': key, 'phases': ['day-to-day', 'debugging']}
                      for key in sorted(TARGET_TASK_IDS)]
        self.owners = [dict(task_id=key, machine_ids=['a', 'b'], phase='day-to-day',
                            profiles={'prototype': {'frequency': [2, 20],
                                      'minutes': [1, 3], 'panel_fraction': [.5, 1]}})
                       for key in sorted(TARGET_TASK_IDS)]
        self.gaps = [{'task_id': key} for key in sorted(TARGET_TASK_IDS)]
        self.write()

    def write(self):
        for name, data in [('tasks.json', {'tasks': self.tasks}),
                           ('supplemental-model.json', {'canonical_task_models': self.owners}),
                           ('phase-gap-review.json', {'deferrals': self.gaps})]:
            (self.folder / name).write_text(json.dumps(data))

    def root(self, ledger, key='cancel', machine='a'):
        task = next(task for task in ledger['tasks'] if task['task_id'] == key)
        return next(root for root in task['roots'] if root['machine_id'] == machine)

    def test_presentation_exposes_every_alternative_and_escapes_identifiers(self):
        ledger = generate(self.folder)
        ledger['tasks'][0]['task_id'] = '<script>unsafe</script>'
        body = render(ledger)
        self.assertNotIn('<script>', body)
        self.assertIn('&lt;script&gt;unsafe&lt;/script&gt;', body)
        expected_rows = sum(len(scenario['phase_slices']) for task in ledger['tasks']
                            for root in task['roots'] for scenario in root['recurring']['scenarios'])
        self.assertEqual(body.count('<tr>'), expected_rows + ledger['summary']['recurring_roots'])
        self.assertIn('never sum alternatives', body)
        self.assertIn('missing episode counts remain unknown', body)
        self.assertIn('do not supply routes or complete screen-importance scores', body)

    def test_inventory_drift_fails_closed(self):
        original = deepcopy(self.gaps)
        for gaps in [original[:-1], original + [{'task_id': 'unexpected'}],
                     original + [original[0]]]:
            self.gaps = gaps
            self.write()
            with self.assertRaises(ValueError):
                generate(self.folder)

    def test_every_alternative_conserves_both_endpoints(self):
        ledger = generate(self.folder)
        self.assertEqual(len(ledger['tasks']), 15)
        for task in ledger['tasks']:
            for root in task['roots']:
                recurring = root['recurring']
                self.assertEqual(len(recurring['scenarios']), 3)
                for scenario in recurring['scenarios']:
                    for field in ('frequency', 'panel_minutes'):
                        for endpoint in (0, 1):
                            self.assertAlmostEqual(sum(s[field][endpoint] for s in
                                scenario['phase_slices'].values()),
                                recurring['root_totals'][field][endpoint])

    def test_setup_explicit_and_unknown_remain_separate(self):
        for task in self.tasks:
            task['phases'].append('setup')
        self.owners[0]['profiles']['prototype']['commissioning_episode_count'] = [0, 1]
        self.write()
        ledger = generate(self.folder)
        explicit = self.root(ledger)['commissioning']
        self.assertEqual(explicit['expected_panel_minutes'], [0, 3])
        self.assertEqual(explicit['commissioning_episode_count'], [0, 1])
        unknown = self.root(ledger, 'emergency')['commissioning']
        self.assertEqual(unknown['status'], 'unknown')
        self.assertNotIn('expected_panel_minutes', unknown)
        self.assertEqual(self.root(ledger)['recurring']['root_totals']['frequency'], [2, 20])

    def test_effective_override_is_targeted(self):
        self.owners[0]['machine_profile_overrides'] = {'a': {'prototype': {'frequency': [4, 8]}}}
        self.write()
        ledger = generate(self.folder)
        self.assertEqual(self.root(ledger)['recurring']['root_totals']['frequency'], [4, 8])
        self.assertEqual(self.root(ledger, machine='b')['recurring']['root_totals']['frequency'], [2, 20])

    def test_deterministic_read_only_and_alternative_warnings(self):
        before = {path.name: path.read_bytes() for path in self.folder.iterdir()}
        first = generate(self.folder)
        self.assertEqual(first, generate(self.folder))
        self.assertEqual(before, {path.name: path.read_bytes() for path in self.folder.iterdir()})
        self.assertTrue(first['scenarios_are_alternatives'])
        self.assertIsNone(first['chosen_default'])
        self.assertFalse(first['add_to_composite_totals'])
        self.assertIn('zero', ' '.join(first['limits']))

    def test_one_phase_deduplicated_zero_budget_preserved(self):
        self.tasks[0]['phases'] = ['day-to-day']
        self.owners[0]['profiles']['prototype']['panel_fraction'] = [0, 0]
        self.write()
        recurring = self.root(generate(self.folder))['recurring']
        self.assertEqual(len(recurring['scenarios']), 1)
        self.assertEqual(recurring['root_totals']['panel_minutes'], [0, 0])

    def test_three_phase_simplex_and_zero_share(self):
        self.tasks[0]['phases'] = ['day-to-day', 'debugging', 'maintenance']
        self.write()
        scenarios = self.root(generate(self.folder))['recurring']['scenarios']
        self.assertEqual(len(scenarios), 4)
        self.assertEqual(scenarios[0]['phase_slices']['debugging']['frequency'], [0, 0])
        self.assertEqual(set(scenarios[-1]['phase_shares'].values()), {1 / 3})

    def test_invalid_explicit_commissioning_rejected(self):
        self.tasks[0]['phases'].append('setup')
        for pair in ([False, 1], [0, float('nan')], [0, float('inf')], [2, 1], [-1, 1]):
            self.owners[0]['profiles']['prototype']['commissioning_episode_count'] = pair
            self.write()
            with self.assertRaises(ValueError):
                generate(self.folder)

    def test_duplicate_owner_and_invalid_applicability_rejected(self):
        self.owners.append(deepcopy(self.owners[0]))
        self.write()
        with self.assertRaises(ValueError):
            generate(self.folder)
        self.owners.pop()
        self.tasks[0]['phases'] = ['setup']
        self.write()
        with self.assertRaises(ValueError):
            generate(self.folder)


if __name__ == '__main__':
    unittest.main()
