"""Demand eligibility is independent of missing routes and interaction labels."""
from pathlib import Path
import sys
import unittest

sys.dont_write_bytecode = True
import canonical_coverage


class CanonicalCoverage(unittest.TestCase):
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
        self.assertEqual(summary['absent_from_composite_mapping'], 64)
        self.assertEqual(summary['absent_tasks_without_individual_routes'], sum(not row['model_ids'] for row in records))
        self.assertEqual(sum(summary[key] for key in ('route_less_tasks_zero_panel_not_applicable', 'route_less_tasks_positive_panel', 'route_less_tasks_unknown_panel', 'route_less_tasks_no_compatible_phase')), summary['absent_tasks_without_individual_routes'])
        by_task = {row['task_id']: row for row in records}
        for task in ('emergency', 'receive-job', 'housekeeping', 'handover', 'check-electrical', 'clean-fdm-path'):
            self.assertEqual(by_task[task]['owner_status'], 'not applicable: explicit zero-panel model')
        self.assertEqual(by_task['production-reports']['panel_demand_status'], 'positive-upper')
        self.assertEqual(summary['route_less_tasks_unknown_panel'], 4)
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
