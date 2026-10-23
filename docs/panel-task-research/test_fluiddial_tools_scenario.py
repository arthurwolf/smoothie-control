"""Independent arithmetic and rejection gates for supplemental FluidDial demand."""
import copy
import json
from pathlib import Path
import unittest
from fluiddial_tools_scenario import validate

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = Path(__file__).with_name('fluiddial-tools-analytical-scenarios.json')

class FluidDialScenarioTests(unittest.TestCase):
    def setUp(self):
        self.data = json.loads(ARTIFACT.read_text())

    def row(self, data):
        return data['analyst_sensitivity_model']['profile_results'][0]['joint_workload_and_child_levels']['low']

    def reject(self, change):
        data = copy.deepcopy(self.data)
        change(data)
        with self.assertRaises(ValueError):
            validate(data, ROOT)

    def test_current_eighteen_cases(self):
        self.assertEqual(validate(self.data, ROOT)['cases'], 18)

    def test_reject_wrong_derived_value(self):
        self.reject(lambda d: self.row(d).__setitem__('expected_T_attempts_per_30_days', 9))

    def test_reject_nonfinite_and_boolean_numbers(self):
        for value in [float('nan'), float('inf'), True, -1]:
            with self.subTest(value=value):
                self.reject(lambda d: self.row(d).__setitem__('host_episodes_per_30_days', value))

    def test_reject_missing_or_wrong_profile(self):
        self.reject(lambda d: d['analyst_sensitivity_model']['profile_results'].pop())
        self.reject(lambda d: d['analyst_sensitivity_model']['profile_results'][0].__setitem__('profile_id', 'invented'))

    def test_reject_missing_level(self):
        self.reject(lambda d: d['analyst_sensitivity_model']['profile_results'][0]['fixed_reference_host_child_levels'].pop('high'))

    def test_reject_changed_host_interval(self):
        self.reject(lambda d: d['analyst_sensitivity_model']['profile_results'][0]['host_input_intervals'].__setitem__('episodes_per_30_days', [1, 24]))

    def test_reject_invalid_probability_and_overspend(self):
        self.reject(lambda d: self.row(d).__setitem__('tools_entry_probability_per_eligible_host_episode', 1.1))
        self.reject(lambda d: d['analyst_sensitivity_model']['analyst_parameters']['tools_attention_minutes_per_entry_low_reference_high'].__setitem__(2, 100))

    def test_reject_duplicate_profile_or_wrong_action(self):
        self.reject(lambda d: d['analyst_sensitivity_model']['profile_results'].__setitem__(1, copy.deepcopy(d['analyst_sensitivity_model']['profile_results'][0])))
        self.reject(lambda d: d['analyst_sensitivity_model']['profile_results'][0].__setitem__('host_action_instance_id', 'cnc-router--occasional/day-to-day/5/cnc-router.process'))

    def test_reject_budget_residual_and_gate_mutations(self):
        self.reject(lambda d: self.row(d).__setitem__('residual_after_named_conditional_debit_minutes_per_30_days', 0))
        self.reject(lambda d: d['analyst_sensitivity_model']['profile_results'][0]['conservative_named_budget_gate_per_episode'].__setitem__('maximum_realized_entry_debit_minutes', 0))
        self.reject(lambda d: d['integration_boundary'].__setitem__('canonical_files_unchanged', []))

    def test_reject_fingerprint(self):
        self.reject(lambda d: d['input_sha256'].__setitem__('tasks.json', '0' * 64))
        self.reject(lambda d: d['source_supported']['locators'][0].__setitem__('sha256', '0' * 64))

    def test_reject_complete_score_and_reconciliation_claim(self):
        self.reject(lambda d: d.__setitem__('complete_screen_score', 0))
        self.reject(lambda d: d['analyst_sensitivity_model'].__setitem__('canonical_score', 0))
        self.reject(lambda d: d['analyst_sensitivity_model']['profile_results'][0]['conservative_named_budget_gate_per_episode'].__setitem__('other_reservations_reconciled', True))

if __name__ == '__main__':
    unittest.main()
