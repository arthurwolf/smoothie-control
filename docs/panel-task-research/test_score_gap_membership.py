import copy
import unittest

from score_gap_membership import build_membership_audit


class MembershipTests(unittest.TestCase):
    def setUp(self):
        self.model = {
            'records': [dict(interface_id='i', screen_id=x, state_id='i:' + x,
                             compatible_configuration_ids=['c'] if x != 'outside' else [])
                        for x in ('eligible', 'compatible', 'outside')],
            'configurations': [dict(configuration_id='c', interface_id='i',
                                    eligible_state_ids=['i:eligible'])],
            'scopes': [dict(scope=dict(scope_id='s', configuration_id='c', interface_id='i'),
                            results=[dict(record_key='i/' + x, state_id='i:' + x,
                                          status='unresolved', score=None)
                                     for x in ('eligible', 'compatible', 'outside')])],
        }
        scope = self.model['scopes'][0]
        self.gap = {'unresolved_rows': [dict(scope=copy.deepcopy(scope['scope']), result=copy.deepcopy(r))
                                        for r in scope['results']]}

    def test_membership_classes_preserve_unknown_and_inputs(self):
        before = copy.deepcopy((self.gap, self.model))
        result = build_membership_audit(self.gap, self.model)
        self.assertEqual(result['counts'], dict(unresolved_rows=3, compatible_rows=2,
            eligible_rows=1, compatible_but_not_eligible_rows=1, incompatible_rows=1))
        self.assertTrue(all(r['score'] is None for r in result['rows']))
        self.assertEqual(before, (self.gap, self.model))

    def test_deterministic_under_gap_order(self):
        first = build_membership_audit(self.gap, self.model)
        self.gap['unresolved_rows'].reverse()
        self.assertEqual(first, build_membership_audit(self.gap, self.model))

    def test_input_summary_separates_model_inventory_from_gap_rows(self):
        result = build_membership_audit(self.gap, self.model)
        self.assertEqual(result['input_summary'], dict(model_records=3, model_configurations=1,
                                                     model_scopes=1, gap_rows=3))

    def test_duplicate_gap_rejected(self):
        self.gap['unresolved_rows'].append(copy.deepcopy(self.gap['unresolved_rows'][0]))
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)

    def test_duplicate_scope_rejected(self):
        self.model['scopes'].append(copy.deepcopy(self.model['scopes'][0]))
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)

    def test_duplicate_record_rejected(self):
        self.model['records'].append(copy.deepcopy(self.model['records'][0]))
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)

    def test_missing_configuration_rejected(self):
        self.model['configurations'] = []
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)

    def test_eligible_incompatible_rejected(self):
        self.model['records'][0]['compatible_configuration_ids'] = []
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)

    def test_missing_result_rejected(self):
        self.model['scopes'][0]['results'].pop()
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)

    def test_zero_is_not_unknown(self):
        self.gap['unresolved_rows'][0]['result']['score'] = 0
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)

    def test_conflicting_state_rejected(self):
        self.gap['unresolved_rows'][0]['result']['state_id'] = 'i:other'
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)

    def test_malformed_membership_rejected(self):
        self.model['records'][0]['compatible_configuration_ids'] = 'c'
        with self.assertRaises(ValueError): build_membership_audit(self.gap, self.model)


if __name__ == '__main__':
    unittest.main()
