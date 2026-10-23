"""Scope-preserving coverage for hypothetical screen importance results."""
import copy
import hashlib
import math
import unittest

import score_coverage


class ScoreCoverageTests(unittest.TestCase):
    def setUp(self):
        self.data = {
            'records': [
                {'interface_id': 'panel', 'screen_id': 'a', 'entity_status': 'documented'},
                {'interface_id': 'panel', 'screen_id': 'b', 'entity_status': 'documented'},
                {'interface_id': 'panel', 'screen_id': 'c', 'entity_status': 'alias'},
                {'interface_id': 'panel', 'screen_id': 'd', 'entity_status': 'physical-na'},
                {'interface_id': 'panel', 'screen_id': 'e', 'entity_status': 'documented'},
            ],
            'configurations': [{'configuration_id': 'panel:one'}, {'configuration_id': 'panel:two'}],
            'scopes': [
                {'scope': {'configuration_id': 'panel:one', 'user_profile_id': 'operator', 'phase': 'setup'},
                 'results': [
                     {'record_key': 'panel/a', 'status': 'unresolved', 'score': None},
                     {'record_key': 'panel/b', 'status': 'explicit_zero', 'score': 0},
                     {'record_key': 'panel/c', 'status': 'alias', 'score': None},
                     {'record_key': 'panel/d', 'status': 'not_applicable', 'score': None},
                     {'record_key': 'panel/e', 'status': 'unresolved', 'score': None},
                 ]},
                {'scope': {'configuration_id': 'panel:two', 'user_profile_id': 'operator', 'phase': 'run'},
                 'results': [
                     {'record_key': 'panel/a', 'status': 'estimated', 'score': 12.5},
                     {'record_key': 'panel/b', 'status': 'estimated', 'score': 0.1},
                     {'record_key': 'panel/c', 'status': 'alias', 'score': None},
                     {'record_key': 'panel/d', 'status': 'not_applicable', 'score': None},
                     {'record_key': 'panel/e', 'status': 'unresolved', 'score': None},
                 ]},
            ],
        }

    def test_unresolved_is_not_filled_from_another_scope_and_zero_is_scored(self):
        result = score_coverage.generate(self.data)
        by_key = {record['record_key']: record for record in result['records']}
        self.assertEqual(by_key['panel/a']['coverage'], 'unresolved_but_scored_in_other_scope')
        self.assertEqual(by_key['panel/a']['unresolved_by_configuration'], {'panel:one': 1})
        self.assertEqual(by_key['panel/a']['status_counts']['estimated'], 1)
        self.assertEqual(by_key['panel/b']['coverage'], 'scored_without_unresolved_scopes')
        self.assertEqual(by_key['panel/b']['status_counts']['explicit_zero'], 1)
        self.assertEqual(result['summary']['unresolved_rows'], 3)
        self.assertEqual(result['summary']['partly_scored_unresolved_keys'], 1)
        self.assertEqual(result['summary']['wholly_unscored_unresolved_keys'], 1)

    def test_alias_and_not_applicable_are_preserved_not_scored(self):
        result = score_coverage.generate(self.data)
        by_key = {record['record_key']: record for record in result['records']}
        self.assertEqual(by_key['panel/c']['coverage'], 'no_numeric_or_explicit_zero')
        self.assertEqual(by_key['panel/c']['status_counts']['alias'], 2)
        self.assertEqual(by_key['panel/d']['coverage'], 'no_numeric_or_explicit_zero')
        self.assertEqual(by_key['panel/d']['status_counts']['not_applicable'], 2)

    def test_all_metadata_keys_are_included(self):
        result = score_coverage.generate(self.data)
        self.assertEqual({row['record_key'] for row in result['records']},
                         {'panel/a', 'panel/b', 'panel/c', 'panel/d', 'panel/e'})

    def test_duplicate_record_key_within_scope_is_rejected(self):
        data = copy.deepcopy(self.data)
        data['scopes'][0]['results'].append(copy.deepcopy(data['scopes'][0]['results'][0]))
        with self.assertRaisesRegex(ValueError, 'duplicate record_key'):
            score_coverage.generate(data)

    def test_record_universe_mismatch_is_rejected(self):
        data = copy.deepcopy(self.data)
        data['records'].pop()
        with self.assertRaisesRegex(ValueError, 'universe mismatch'):
            score_coverage.generate(data)

    def test_results_are_aggregated_when_metadata_is_unavailable(self):
        data = copy.deepcopy(self.data)
        del data['records']
        result = score_coverage.generate(data)
        self.assertEqual(result['summary']['record_key_count'], 5)
        self.assertEqual({row['record_key'] for row in result['records']},
                         {'panel/a', 'panel/b', 'panel/c', 'panel/d', 'panel/e'})

    def test_unknown_status_is_rejected(self):
        data = copy.deepcopy(self.data)
        data['scopes'][0]['results'][0]['status'] = 'maybe'
        with self.assertRaisesRegex(ValueError, 'unknown status'):
            score_coverage.generate(data)

    def test_estimated_status_requires_finite_real_score(self):
        for score in (None, True, math.nan, math.inf, -math.inf):
            with self.subTest(score=score):
                data = copy.deepcopy(self.data)
                row = data['scopes'][1]['results'][0]
                row['score'] = score
                with self.assertRaisesRegex(ValueError, 'estimated score must be finite numeric'):
                    score_coverage.generate(data)

    def test_explicit_zero_requires_numeric_zero(self):
        data = copy.deepcopy(self.data)
        data['scopes'][0]['results'][1]['score'] = 7
        with self.assertRaisesRegex(ValueError, 'explicit_zero score must equal zero'):
            score_coverage.generate(data)

    def test_non_scored_statuses_require_null_score(self):
        for status in ('unresolved', 'alias', 'not_applicable'):
            with self.subTest(status=status):
                data = copy.deepcopy(self.data)
                row = next(row for row in data['scopes'][0]['results'] if row['status'] == status)
                row['score'] = 0
                with self.assertRaisesRegex(ValueError, 'must have null score'):
                    score_coverage.generate(data)

    def test_score_field_is_required_for_every_status(self):
        data = copy.deepcopy(self.data)
        del data['scopes'][0]['results'][0]['score']
        with self.assertRaisesRegex(ValueError, 'missing score field'):
            score_coverage.generate(data)

    def test_explicit_result_identity_must_match_record_key(self):
        data = copy.deepcopy(self.data)
        data['scopes'][0]['results'][0]['interface_id'] = 'other-panel'
        data['scopes'][0]['results'][0]['screen_id'] = 'a'
        with self.assertRaisesRegex(ValueError, 'identity fields disagree with record_key'):
            score_coverage.generate(data)

    def test_authored_partial_contributions_preserve_scope_metric_and_null_score(self):
        data = copy.deepcopy(self.data)
        row = data['scopes'][0]['results'][4]
        row.update(allocated_state_use_episodes=3.5, allocated_attention_minutes=2.25,
                   owner_coverage_complete=False, unresolved_owner_ids=['owner:other'],
                   importance_scope='authored_task_contributions_only')
        original = copy.deepcopy(data)
        result = score_coverage.generate(data)
        record = next(r for r in result['records'] if r['record_key'] == 'panel/e')
        contribution = record['authored_task_contributions'][0]
        self.assertEqual(contribution['scope']['configuration_id'], 'panel:one')
        self.assertEqual(contribution['scalar_case_id'], 'reference')
        self.assertEqual(contribution['allocated_state_use_episodes'], 3.5)
        self.assertEqual(contribution['allocated_attention_minutes'], 2.25)
        self.assertEqual(contribution['unresolved_owner_ids'], ['owner:other'])
        self.assertIsNone(contribution['complete_screen_score'])
        self.assertEqual(result['summary']['unresolved_rows'], 3)
        self.assertEqual(result['authored_contribution_summary']['scope_rows'], 1)
        self.assertEqual(data, original)
        self.assertNotIn('encounters', contribution)

    def test_authored_partial_contributions_reject_incomplete_or_invalid_pairs(self):
        for fields in [dict(allocated_attention_minutes=1),
                       dict(allocated_attention_minutes=-1, allocated_state_use_episodes=1),
                       dict(allocated_attention_minutes=math.inf, allocated_state_use_episodes=1),
                       dict(allocated_attention_minutes=1, allocated_state_use_episodes=True)]:
            data = copy.deepcopy(self.data)
            data['scopes'][0]['results'][4].update(fields)
            with self.assertRaises(ValueError):
                score_coverage.generate(data)

    def test_authored_unknown_pair_stays_unknown_not_zero(self):
        data = copy.deepcopy(self.data)
        row = data['scopes'][0]['results'][4]
        row.update(allocated_state_use_episodes=None, allocated_attention_minutes=None,
                   owner_coverage_complete=False, unresolved_owner_ids=['owner:other'])
        result = score_coverage.generate(data)
        record = next(r for r in result['records'] if r['record_key'] == 'panel/e')
        contribution = record['authored_task_contributions'][0]
        self.assertIsNone(contribution['allocated_attention_minutes'])
        self.assertIsNone(contribution['allocated_state_use_episodes'])
        self.assertEqual(result['authored_contribution_summary']['numeric_scope_rows'], 0)
        self.assertEqual(result['authored_contribution_summary']['unknown_scope_rows'], 1)
        row['allocated_attention_minutes'] = 1
        with self.assertRaises(ValueError):
            score_coverage.generate(data)

    def supplemental_case(self):
        return {'record_key': 'panel/a', 'scenario_id': 'optional-field',
                'user_profile_id': 'operator', 'phase': 'setup',
                'assumption': 'Arrival-conditioned analyst scenario, not complete demand.',
                'levels': [{'id': 'reference', 'encounters': 2.0,
                            'attention_minutes': 1.0, 'accepted_inputs': 1.5}]}

    def test_partial_demand_does_not_fill_complete_score_gaps(self):
        report = score_coverage.generate(self.data)
        original = copy.deepcopy(report)
        result = score_coverage.attach_partial_demand(report, [self.supplemental_case()])
        self.assertEqual(report, original, 'overlay must not mutate its input')
        self.assertEqual(result['summary']['status_counts'], original['summary']['status_counts'])
        self.assertEqual(result['summary']['unresolved_rows'], 3)
        row = next(r for r in result['records'] if r['record_key'] == 'panel/a')
        self.assertEqual(row['coverage'], 'unresolved_but_scored_in_other_scope')
        self.assertEqual(row['supplemental_partial_demand'][0]['levels'][0]['encounters'], 2)
        self.assertIsNone(row['supplemental_partial_demand'][0]['complete_screen_score'])
        self.assertEqual(result['supplemental_summary']['sensitivity_cells'], 1)

    def test_partial_demand_rejects_unknown_identity_and_duplicate_scope(self):
        case = self.supplemental_case()
        report = score_coverage.generate(self.data)
        with self.assertRaisesRegex(ValueError, 'duplicate supplemental'):
            score_coverage.attach_partial_demand(report, [case, case])
        case['record_key'] = 'panel/unknown'
        with self.assertRaisesRegex(ValueError, 'unknown supplemental identity'):
            score_coverage.attach_partial_demand(report, [case])

    def test_partial_demand_rejects_invalid_quantities_and_outcome_double_count(self):
        for field, value in [('encounters', -1), ('attention_minutes', math.inf),
                             ('accepted_inputs', 3), ('encounters', True)]:
            with self.subTest(field=field, value=value):
                case = self.supplemental_case()
                case['levels'][0][field] = value
                with self.assertRaises(ValueError):
                    score_coverage.attach_partial_demand(score_coverage.generate(self.data), [case])

    def test_partial_demand_requires_assumption_and_unique_level(self):
        case = self.supplemental_case()
        case['assumption'] = ''
        with self.assertRaisesRegex(ValueError, 'assumption'):
            score_coverage.attach_partial_demand(score_coverage.generate(self.data), [case])
        case = self.supplemental_case()
        case['levels'].append(copy.deepcopy(case['levels'][0]))
        with self.assertRaisesRegex(ValueError, 'duplicate sensitivity'):
            score_coverage.attach_partial_demand(score_coverage.generate(self.data), [case])

    def test_unknown_partial_outcomes_require_explicit_reason(self):
        case = self.supplemental_case()
        level = case['levels'][0]
        level['accepted_inputs'] = None
        report = score_coverage.generate(self.data)
        with self.assertRaisesRegex(ValueError, 'unknown accepted inputs require'):
            score_coverage.attach_partial_demand(report, [case])
        level['accepted_inputs_unknown_reason'] = 'Retained route model does not estimate accepted actions.'
        result = score_coverage.attach_partial_demand(report, [case])
        row = next(r for r in result['records'] if r['record_key'] == 'panel/a')
        self.assertIsNone(row['supplemental_partial_demand'][0]['levels'][0]['accepted_inputs'])
        del level['accepted_inputs']
        with self.assertRaises(ValueError):
            score_coverage.attach_partial_demand(report, [case])

    def test_partial_sources_reject_stale_and_escaping_inputs(self):
        partial = {'schema': 'supplemental-partial-demand.v1',
                   'input_sha256': {'source.json': hashlib.sha256(b'current').hexdigest()}}
        score_coverage.verify_partial_sources(partial, lambda name: b'current')
        with self.assertRaisesRegex(ValueError, 'stale supplemental source'):
            score_coverage.verify_partial_sources(partial, lambda name: b'changed')
        partial['input_sha256'] = {'../source.json': hashlib.sha256(b'current').hexdigest()}
        with self.assertRaisesRegex(ValueError, 'invalid supplemental source'):
            score_coverage.verify_partial_sources(partial, lambda name: self.fail('must reject before reading'))


if __name__ == '__main__':
    unittest.main()
