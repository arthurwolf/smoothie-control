"""Accounting regressions for hypothetical, not observed, state demand."""
import copy
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest

from hypothetical_scoring import evaluate_scope, evaluate_scopes


class HypotheticalScoringTests(unittest.TestCase):
    def setUp(self):
        self.fixture = json.loads(Path(__file__).with_name('hypothetical-worked-example.json').read_text())

    def test_accounting_audit_is_reproducible_across_hash_seeds(self):
        # Unequal shares expose unordered floating-point accumulation while
        # each individual state's demand remains identical.
        keys = ['state-' + str(i) for i in range(20)]
        shares = [0.9] + [0.1 / 19] * 19
        ledger = dict(
            scope=dict(horizon_unit='day', horizon_length=1),
            policy=dict(frequency_metric='state_use_episodes', episode_phase_policy='one_phase_per_episode', selected_case_id='reference'),
            records=[dict(record_key=key, disposition='modelled') for key in keys],
            episodes=[dict(episode_id='episode', owner_id='owner', event_count=1,
                           active_minutes_per_episode=100, ui_attention_fraction=1,
                           alternatives=[dict(alternative_id='branch', probability=1,
                                              active_state_keys=keys, unresolved_ui_share=0,
                                              attention_allocations=[dict(record_key=key, share=share) for key, share in zip(keys, shares)])])],
            parameter_priors={}, cases=[dict(case_id='reference', parameter_overrides={})])
        code = 'import json,sys; from hypothetical_scoring import scope_raw; print(json.dumps(scope_raw(json.load(sys.stdin))["cases"][0],sort_keys=True))'
        outputs = [subprocess.run([sys.executable, '-c', code], input=json.dumps(ledger),
                                  text=True, capture_output=True, check=True,
                                  cwd=Path(__file__).parent,
                                  env=dict(os.environ, PYTHONHASHSEED=str(seed))).stdout
                   for seed in (1, 2, 3)]
        self.assertEqual(outputs[0], outputs[1])
        self.assertEqual(outputs[0], outputs[2])

    def test_reproduces_independent_worked_fixture(self):
        actual = evaluate_scope(self.fixture)
        expected = self.fixture['computed']
        for name in ('frequency_log_denominator', 'attention_log_denominator'):
            self.assertAlmostEqual(actual[name], expected[name])
        self.assertEqual(actual['weighted_evaluation_count'], 21)
        for got, want in zip(actual['results'], expected['results']):
            for name in ('state_use_episodes', 'attention_minutes', 'score'):
                self.assertAlmostEqual(got[name], want[name], places=5)
            for got_value, want_value in zip(got['tested_score_range'], want['tested_score_range']):
                self.assertAlmostEqual(got_value, want_value, places=5)
            self.assertEqual(got['tested_rank_range'], [1, 2])
        self.assertAlmostEqual(sum(r['attention_minutes'] for r in actual['results']), 1)

    def test_rejects_probability_and_attention_leaks(self):
        for field in ('probability', 'unresolved_ui_share'):
            bad = copy.deepcopy(self.fixture)
            bad['episodes'][0]['alternatives'][0][field] = 0.9
            with self.assertRaises(ValueError):
                evaluate_scope(bad)

    def test_rejects_unknown_state_and_duplicate_owner(self):
        bad = copy.deepcopy(self.fixture)
        bad['episodes'][0]['alternatives'][0]['active_state_keys'] = ['missing']
        with self.assertRaises(ValueError):
            evaluate_scope(bad)
        bad = copy.deepcopy(self.fixture)
        clone = copy.deepcopy(bad['episodes'][0])
        clone['episode_id'] = 'another_label'
        bad['episodes'].append(clone)
        with self.assertRaises(ValueError):
            evaluate_scope(bad)

    def test_rejects_zero_attention_active_use_and_nonfinite_numbers(self):
        for value in (0, float('nan'), True):
            bad = copy.deepcopy(self.fixture)
            bad['episodes'][0]['ui_attention_fraction'] = value
            with self.assertRaises(ValueError):
                evaluate_scope(bad)

    def test_alias_is_one_state_not_an_extra_encounter_or_attention(self):
        bad = copy.deepcopy(self.fixture)
        clone = copy.deepcopy(bad['records'][0])
        clone.update(record_key='crop', alias_of=clone['record_key'])
        bad['records'].append(clone)
        actual = evaluate_scope(bad)
        original = evaluate_scope(self.fixture)
        self.assertEqual(actual['frequency_log_denominator'], original['frequency_log_denominator'])
        self.assertEqual(actual['attention_log_denominator'], original['attention_log_denominator'])
        self.assertEqual(actual['results'][-1]['status'], 'alias')
        self.assertEqual(actual['results'][-1]['alias_of'], clone['alias_of'])

    def test_cyclic_aliases_and_physical_participation_are_rejected(self):
        bad = copy.deepcopy(self.fixture)
        bad['records'][0]['alias_of'] = bad['records'][1]['record_key']
        bad['records'][1]['alias_of'] = bad['records'][0]['record_key']
        with self.assertRaises(ValueError):
            evaluate_scope(bad)
        bad = copy.deepcopy(self.fixture)
        bad['records'][0]['disposition'] = 'not_applicable'
        with self.assertRaises(ValueError):
            evaluate_scope(bad)

    def test_profiles_share_a_fixed_comparator_and_horizons_do_not_mix(self):
        second = copy.deepcopy(self.fixture)
        second['scope']['scope_id'] = 'second'
        second['scope']['user_profile_id'] = 'production'
        second['parameter_priors']['episode_count'].update(low=10, base=10, high=10)
        pair = evaluate_scopes([self.fixture, second])
        self.assertEqual(pair[0]['frequency_log_denominator'], pair[1]['frequency_log_denominator'])
        self.assertLess(pair[0]['results'][0]['score'], pair[1]['results'][0]['score'])
        second['scope']['horizon_unit'] = 'day'
        second['scope']['horizon_length'] = 30
        with self.assertRaises(ValueError):
            evaluate_scopes([self.fixture, second])

    def test_unresolved_attention_is_conserved_and_explicit_zero_is_numeric(self):
        item = copy.deepcopy(self.fixture)
        item['episodes'][0]['alternatives'][1]['unresolved_ui_share'] = 0.5
        for allocation in item['episodes'][0]['alternatives'][1]['attention_allocations']:
            allocation['share'] = 0.25
        result = evaluate_scope(item)
        self.assertAlmostEqual(result['case_audits'][0]['unresolved_attention_minutes'], 0.2)
        for audit in result['case_audits']:
            self.assertAlmostEqual(audit['allocated_attention_minutes'] + audit['unresolved_attention_minutes'], audit['ui_budget_minutes'])
        item['episodes'] = []
        with self.assertRaises(ValueError):
            evaluate_scope(item)
        for record in item['records']:
            record['explicit_nonuse_reason'] = 'No applicable task in this declared scope'
        result = evaluate_scope(item)
        self.assertTrue(all(row['status'] == 'explicit_zero' and row['score'] == 0 for row in result['results']))

    def test_rejects_invalid_horizon_and_normalization_overflow(self):
        for value in (float('nan'), float('inf'), True):
            item = copy.deepcopy(self.fixture)
            item['scope']['horizon_length'] = value
            with self.assertRaises(ValueError):
                evaluate_scope(item)
        item = copy.deepcopy(self.fixture)
        item['parameter_priors']['episode_count'].update(low=10, base=10, high=10)
        item['policy']['frequency_reference'] = 1e-308
        result = evaluate_scope(item)
        import math
        self.assertTrue(math.isfinite(result['frequency_log_denominator']))
        self.assertTrue(all(math.isfinite(row['score']) for row in result['results']))
        item['parameter_priors']['episode_count'].update(low=1e308, base=1e308, high=1e308)
        with self.assertRaises(ValueError):
            evaluate_scope(item)


if __name__ == '__main__':
    unittest.main()
