"""Additive WAZER world: finite ownership and conserved full-comparator tests."""
import copy
import json
from pathlib import Path
import unittest
from wazer_clearance_alternative import generate_alternative, validate_proposal

FOLDER = Path(__file__).resolve().parent
PROPOSAL = FOLDER / 'wazer-debug-clearance-alternative-v1.json'

class WazerClearanceProposalTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proposal = json.loads(PROPOSAL.read_text())

    def reject(self, change):
        proposal = copy.deepcopy(self.proposal)
        change(proposal)
        with self.assertRaises(ValueError):
            validate_proposal(FOLDER, proposal)

    def test_current_proposal(self):
        self.assertEqual(validate_proposal(FOLDER, self.proposal)['closed_owners'], 20)

    def test_missing_or_duplicate_owner(self):
        self.reject(lambda p: p['debugging_owner_exhaustiveness']['owner_dispositions'].pop())
        self.reject(lambda p: p['debugging_owner_exhaustiveness']['owner_dispositions'].__setitem__(0, copy.deepcopy(p['debugging_owner_exhaustiveness']['owner_dispositions'][1])))

    def test_unlisted_owner_or_wrong_exclusion(self):
        self.reject(lambda p: p['debugging_owner_exhaustiveness']['owner_dispositions'][0].__setitem__('owner_id', 'canonical:invented'))
        self.reject(lambda p: p['debugging_owner_exhaustiveness']['owner_dispositions'][0].__setitem__('lift_participation', 'included'))

    def test_wrong_binding(self):
        for key, value in [('owner_id', 'canonical:cancel'), ('part_id', 'invented'), ('phases', ['day-to-day'])]:
            with self.subTest(key=key):
                self.reject(lambda p: p['participation']['debugging']['new_binding'].__setitem__(key, value))

    def test_wrong_component_or_member(self):
        self.reject(lambda p: p['participation']['debugging']['new_binding']['components'][0].__setitem__('ui_share', .3))
        self.reject(lambda p: p['participation']['debugging']['new_binding']['components'][0].__setitem__('participation', 'optional'))
        self.reject(lambda p: p['participation']['debugging']['new_binding']['components'][0]['members'][0].__setitem__('state_id', 'waterjet-wazer-v7:main-menu'))

    def test_nonfinite_boolean_or_nonrequired_q(self):
        for value in [float('nan'), True, .5, -1]:
            with self.subTest(value=value):
                self.reject(lambda p: p['alternative_world'].__setitem__('selected_sensitivity_q', value))

    def test_changed_source_fingerprint(self):
        self.reject(lambda p: p['original_inputs']['attention_spec'].__setitem__('sha256', '0' * 64))

    def test_changed_reference_pair_or_result(self):
        self.reject(lambda p: p['numerical_sensitivity']['case_values']['occasional']['reference'].__setitem__(0, 99))
        self.reject(lambda p: p['proposed_v2_result_rows'][0].__setitem__('expected_reference_attention_minutes', 99))

    def test_wrong_preservation_or_claim(self):
        self.reject(lambda p: p['historical_preservation'].__setitem__('preserve_original_world', False))
        self.reject(lambda p: p.__setitem__('measured_behavior', True))
        self.reject(lambda p: p.__setitem__('complete_source_importance', 1))

class WazerClearanceGenerationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proposal = json.loads(PROPOSAL.read_text())
        cls.result, cls.configurations = generate_alternative(FOLDER, cls.proposal)

    def test_full_separate_comparator(self):
        self.assertEqual(len(self.result['scopes']), 15)
        self.assertEqual(sum(len(s['results']) for s in self.result['scopes']), 255)
        self.assertEqual(len(self.configurations['configurations']), 1)
        for scope in self.result['scopes']:
            self.assertEqual(len(scope['results']), 17)
            self.assertIn('wazer_v7_reselection_clearance_v1', scope['scope']['comparator_id'])
            self.assertEqual(scope['case_count'], 12 if scope['scope']['phase'] == 'setup' else 15)

    def test_sidecar_record_and_timeline_identities_are_separate(self):
        for record in self.result['records']:
            self.assertEqual(record['conditional_world_id'], 'wazer_v7_reselection_clearance_v1')
            self.assertEqual(record['compatible_configuration_ids'], ['waterjet-wazer-v7:v7-reselection-clearance-v1'])
        for timeline in self.result['timelines']:
            self.assertEqual(timeline['configuration_id'], 'waterjet-wazer-v7:v7-reselection-clearance-v1')
            self.assertEqual(timeline['conditional_world_id'], 'wazer_v7_reselection_clearance_v1')

    def test_target_six_rows_estimated(self):
        for scope in self.result['scopes']:
            if scope['scope']['phase'] not in ('debugging', 'steady-state'):
                continue
            row = next(r for r in scope['results'] if r['screen_id'] == 'lift-nozzle')
            self.assertEqual(row['status'], 'estimated')
            self.assertIsInstance(row['score'], (int, float))
            self.assertIsNone(row['complete_source_importance'])
            self.assertIsNone(row['empirical_importance'])
        self.assertEqual(self.result['validation']['preserved_baseline_audits'], 171)

if __name__ == '__main__':
    unittest.main()
