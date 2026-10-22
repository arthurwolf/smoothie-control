"""Demand eligibility is independent of missing routes and interaction labels."""
from pathlib import Path
from contextlib import contextmanager
import json
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True
import canonical_coverage


class CanonicalCoverage(unittest.TestCase):
    @contextmanager
    def unknown_usage_fixture(self, *, usage_status='unknown', owners=None, allocations=None):
        scratch = Path('/media/arthur/tmp/smoothie-control-canonical-coverage-tests')
        scratch.mkdir(exist_ok=True)
        (scratch / '.scratch-reaper').touch()
        with tempfile.TemporaryDirectory(dir=scratch) as temporary:
            folder = Path(temporary)
            task = {'id': 'inspect-fluid', 'title': 'Inspect an identified supply',
                    'category_id': 'maintenance', 'phases': ['maintenance'],
                    'machine_types': ['mill'], 'interaction_mode': 'physical',
                    'usage_model_status': usage_status}
            inputs = {'tasks.json': {'tasks': [task]},
                      'mapping.json': {'timeline_tasks': []},
                      'supplemental-model.json': {'canonical_task_models': owners or []},
                      'canonical-allocation.json': {'models': allocations or []}}
            for name, value in inputs.items():
                (folder / name).write_text(json.dumps(value))
            yield folder

    def test_unquantified_physical_task_is_unknown_without_inventing_an_owner(self):
        with self.unknown_usage_fixture() as folder:
            data = canonical_coverage.generate(folder)
        row = data['tasks_absent_from_composite_mapping'][0]
        self.assertEqual(row['panel_demand_status'], 'unknown')
        self.assertFalse(row['panel_route_not_applicable'])
        self.assertEqual(row['effective_profile_rows'], 0)
        self.assertEqual(row['profile_rows'], [])
        self.assertEqual(row['model_ids'], [])
        self.assertEqual(row['supplemental_profile_ids'], [])
        self.assertEqual(row['missing_task_phase_models'], ['maintenance'])
        self.assertEqual(data['summary']['route_less_tasks_unknown_panel'], 1)
        self.assertEqual(data['summary']['route_less_tasks_zero_panel_not_applicable'], 0)
        self.assertIn('Inspect an identified supply', canonical_coverage.render(data))

    def test_missing_modeled_owner_remains_an_error(self):
        with self.unknown_usage_fixture(usage_status='modeled') as folder:
            with self.assertRaises(ValueError):
                canonical_coverage.generate(folder)

    def test_unquantified_task_cannot_acquire_a_numeric_owner(self):
        owner = {'task_id': 'inspect-fluid', 'phase': 'maintenance',
                 'machine_ids': ['mill'], 'profiles': {'occasional': {
                     'frequency': [1, 1], 'minutes': [1, 1], 'panel_fraction': [0, 0]}}}
        with self.unknown_usage_fixture(owners=[owner]) as folder:
            with self.assertRaises(ValueError):
                canonical_coverage.generate(folder)

    def test_unquantified_task_cannot_acquire_a_numeric_route(self):
        allocation = {'model': {'id': 'invented-route', 'owner_ledger': 'canonical-exclusive',
                                'usage_task_id': 'inspect-fluid'}, 'configurations': []}
        with self.unknown_usage_fixture(allocations=[allocation]) as folder:
            with self.assertRaisesRegex(ValueError, 'unknown usage'):
                canonical_coverage.generate(folder)

    def fixture(self):
        return ({'phases': ['maintenance'], 'interaction_mode': 'physical'},
                {'phase': 'maintenance', 'machine_ids': ['fdm', 'laser'],
                 'profiles': {'occasional': {'frequency': [1, 2], 'minutes': [3, 4], 'panel_fraction': [0, 0]}}})

    def test_zero_requires_valid_effective_rows_and_compatible_phase(self):
        task, owner = self.fixture()
        result = canonical_coverage.owner_panel_demand(task, owner)
        self.assertEqual(result['panel_demand_status'], 'explicit-zero')
        self.assertEqual(result['effective_profile_rows'], 2)
        task['phases'] = ['day-to-day']
        result = canonical_coverage.owner_panel_demand(task, owner)
        self.assertEqual(result['panel_demand_status'], 'no-compatible-phase')
        self.assertEqual(result['missing_task_phase_models'], ['day-to-day'])
        self.assertFalse(result['panel_route_not_applicable'])

    def test_machine_override_changes_zero_to_positive_despite_physical_label(self):
        task, owner = self.fixture()
        owner['machine_profile_overrides'] = {'laser': {'occasional': {'panel_fraction': [0, 0.5]}}}
        result = canonical_coverage.owner_panel_demand(task, owner)
        self.assertEqual(result['panel_demand_status'], 'positive-upper')
        self.assertEqual(result['profile_rows'][1]['panel_minutes'], [0, 4])
        self.assertFalse(result['panel_route_not_applicable'])

    def test_unknown_profile_cannot_be_classified_zero(self):
        task, owner = self.fixture()
        owner['profiles']['occasional']['frequency'] = [0, float('nan')]
        self.assertEqual(canonical_coverage.owner_panel_demand(task, owner)['panel_demand_status'], 'unknown')

    def test_setup_never_uses_monthly_frequency_as_episode_count(self):
        task, owner = self.fixture()
        task['phases'] = ['setup']
        owner['phase'] = 'setup'
        self.assertEqual(canonical_coverage.owner_panel_demand(task, owner)['panel_demand_status'], 'unknown')
        owner['profiles']['occasional']['commissioning_episode_count'] = [0, 1]
        self.assertEqual(canonical_coverage.owner_panel_demand(task, owner)['panel_demand_status'], 'explicit-zero')

    def test_current_inventory_keeps_raw_gaps_and_partial_limits(self):
        data = canonical_coverage.generate(Path(__file__).resolve().parent)
        summary = data['summary']
        records = data['tasks_absent_from_composite_mapping']
        self.assertEqual(summary['absent_from_composite_mapping'], 70)
        self.assertEqual(summary['absent_tasks_without_individual_routes'], sum(not row['model_ids'] for row in records))
        self.assertEqual(sum(summary[key] for key in ('route_less_tasks_zero_panel_not_applicable', 'route_less_tasks_positive_panel', 'route_less_tasks_unknown_panel', 'route_less_tasks_no_compatible_phase')), summary['absent_tasks_without_individual_routes'])
        by_task = {row['task_id']: row for row in records}
        for task in ('emergency', 'receive-job', 'housekeeping', 'handover', 'check-electrical', 'clean-fdm-path'):
            self.assertEqual(by_task[task]['owner_status'], 'not applicable: explicit zero-panel model')
        self.assertEqual(by_task['production-reports']['panel_demand_status'], 'positive-upper')
        self.assertEqual(summary['route_less_tasks_unknown_panel'], 10)
        for task in ('configure-alternative-hotend-fan-detection', 'configure-extruder-ecool-mode', 'set-machine-lighting', 'review-consumable-inventory'):
            row = by_task[task]
            self.assertEqual(row['panel_demand_status'], 'unknown')
            self.assertEqual(row['effective_profile_rows'], 0)
            self.assertEqual(row['model_ids'], [])
            self.assertFalse(row['panel_route_not_applicable'])
        self.assertEqual(summary['route_less_tasks_no_compatible_phase'], 0)
        for row in data['tasks_absent_from_composite_mapping']:
            self.assertFalse(row['complete_screen_allocation'])
            if row['model_ids']:
                self.assertEqual(row['owner_status'], 'partial alternative routes only')
        rendered = canonical_coverage.render(data)
        self.assertIn('explicit zero-panel model', rendered)
        self.assertIn('no compatible owner phase', rendered)


if __name__ == '__main__':
    unittest.main()
