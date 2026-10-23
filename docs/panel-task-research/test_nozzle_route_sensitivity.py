import copy
import math
import unittest
from nozzle_route_sensitivity import CASES, PROFILES, CONFIGURATION, WORLD, generate_sensitivity, allocate


def fixture():
    audits, scopes = [], []
    for profile in PROFILES:
        for case in CASES:
            audits.append(dict(configuration_id=CONFIGURATION, conditional_world_id=WORLD,
                profile_id=profile, phase='debugging', case_id=case,
                owner_receipts=[dict(owner_id='canonical:home', event_count=2,
                    active_budget_minutes=10, ui_budget_minutes=8)]))
        for phase in ('debugging', 'steady-state'):
            scopes.append(dict(scope=dict(configuration_id=CONFIGURATION,
                user_profile_id=profile, phase=phase), results=[dict(
                record_key='waterjet-wazer-v7/lift-nozzle', status='unresolved',
                score=None, state_use_episodes=None, attention_minutes=None)]))
    spec = dict(bindings=[dict(conditional_world_id=WORLD, owner_id='canonical:home',
        part_id='baseline', phases=['day-to-day'], components=[dict(
        component_id='clearance_confirmation', ui_share=.2, participation='required',
        members=[dict(state_id='waterjet-wazer-v7:lift-nozzle', role='glance')])])])
    return dict(accounting_audit=audits, scopes=scopes), spec


class NozzleSensitivityTests(unittest.TestCase):
    def test_endpoints_and_preservation(self):
        model, spec = fixture()
        before = copy.deepcopy((model, spec))
        result = generate_sensitivity(model, spec)
        self.assertEqual((model, spec), before)
        self.assertEqual(len(result['endpoint_records']), 90)
        self.assertEqual(len(result['reference_comparisons']), 3)
        self.assertEqual(len(result['preserved_unresolved_gaps']), 6)
        zero, all_routes = result['endpoint_records'][:2]
        self.assertEqual(zero['allocated_ui_minutes'], 0)
        self.assertEqual(all_routes['allocated_ui_minutes'], 1.6)
        self.assertEqual(all_routes['residual_owner_ui_minutes'], 6.4)
        self.assertEqual(all_routes['hypothesized_prompt_episodes'], 2)

    def test_invalid_numbers(self):
        for value in (-1, math.nan, math.inf, True, '1'):
            for field in ('event_count', 'active_budget_minutes', 'ui_budget_minutes'):
                receipt = dict(event_count=2, active_budget_minutes=10, ui_budget_minutes=8)
                receipt[field] = value
                with self.subTest(value=value, field=field), self.assertRaises(ValueError):
                    allocate(receipt, 1)
        for q in (-.1, 1.1, math.nan, math.inf, True):
            with self.assertRaises(ValueError):
                allocate(dict(event_count=2, active_budget_minutes=10, ui_budget_minutes=8), q)

    def test_unresolved_numeric_score_rejected(self):
        for field in ('score', 'importance_score'):
            for value in (0, .5):
                model, spec = fixture()
                model['scopes'][0]['results'][0][field] = value
                with self.subTest(field=field, value=value), self.assertRaises(ValueError):
                    generate_sensitivity(model, spec)

    def test_zero_and_inconsistent_budgets(self):
        self.assertEqual(allocate(dict(event_count=0, active_budget_minutes=0, ui_budget_minutes=0), 1)['allocated_ui_minutes'], 0)
        for n, a, u in ((0, 1, 0), (1, 1, 2)):
            with self.assertRaises(ValueError):
                allocate(dict(event_count=n, active_budget_minutes=a, ui_budget_minutes=u), 1)

    def test_matrix_owner_binding_and_gap_guards(self):
        mutations = [lambda m,s: m['accounting_audit'].pop(),
            lambda m,s: m['accounting_audit'].append(copy.deepcopy(m['accounting_audit'][0])),
            lambda m,s: m['accounting_audit'][0]['owner_receipts'].append(copy.deepcopy(m['accounting_audit'][0]['owner_receipts'][0])),
            lambda m,s: s['bindings'][0]['components'][0].update(ui_share=.3),
            lambda m,s: m['scopes'][0]['results'][0].update(status='estimated')]
        for mutate in mutations:
            model, spec = fixture()
            mutate(model, spec)
            with self.assertRaises(ValueError):
                generate_sensitivity(model, spec)

if __name__ == '__main__':
    unittest.main()
