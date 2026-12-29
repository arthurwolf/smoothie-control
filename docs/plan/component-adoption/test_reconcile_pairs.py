"""Exercise review invalidation without editing the rollout ledger."""
from copy import deepcopy
from itertools import product
import unittest

from reconcile_pairs import reconcile


class PairReview(unittest.TestCase):
    def setUp(self):
        self.old = dict(destinations={'a': '1', 'b': '2'}, components={'panel': '3', 'tag': '4'},
                        proposals={}, contexts={'a': ['menu'], 'b': ['history']},
                        presets=[], controls=[], registry='5', themes={})
        self.new = deepcopy(self.old)
        self.rows = [dict(destination=dest, kind=kind, status='adopted', decision_reference='proof')
                     for dest, kind in product(self.old['destinations'], self.old['components'])]

    def test_new_destination_gets_every_kind(self):
        self.new['destinations']['c'] = '6'
        rows, history = reconcile(self.old, self.new, self.rows)
        self.assertEqual(history, [])
        self.assertEqual(rows[:4], self.rows)
        self.assertEqual([(r['kind'], r['status'], r['decision_reference']) for r in rows[4:]],
                         [('panel', 'unreviewed', ''), ('tag', 'unreviewed', '')])

    def test_caller_change_and_contract_change_intersect_once(self):
        self.new['contexts']['a'] = ['history']
        self.new['components']['tag'] = '7'
        rows, history = reconcile(self.old, self.new, self.rows)
        self.assertEqual([r for r in rows if r['decision_reference']], [self.rows[2]])
        self.assertEqual([(r['context_changed'], r['contract_changed']) for r in history],
                         [(True, False), (True, True), (False, True)])

    def test_changed_screen_preserves_provenance(self):
        self.new['destinations']['b'] = '8'
        self.rows[2].update(status='unreviewed', decision_reference='')
        rows, history = reconcile(self.old, self.new, self.rows)
        self.assertEqual(len(history), 1)
        self.assertEqual(history[0]['source_before'], '2')
        self.assertEqual(history[0]['source_after'], '8')
        self.assertEqual(history[0]['decision_reference'], 'proof')
        self.assertEqual(rows[3]['status'], 'unreviewed')

    def test_rejects_duplicate_or_missing_previous_decisions(self):
        for rows in [self.rows[:-1], self.rows + self.rows[:1]]:
            with self.assertRaises(ValueError):
                reconcile(self.old, self.new, rows)

    def test_component_change_reopens_that_kind_when_generated_registry_changes(self):
        self.new['components']['tag'] = '7'
        self.new['registry'] = '8'
        rows, history = reconcile(self.old, self.new, self.rows)
        self.assertEqual(len(history), 2)
        self.assertTrue(all(item['contract_changed'] for item in history))
        self.assertEqual(sum(row['status'] == 'unreviewed' for row in rows), 2)

    def test_registry_drift_without_component_change_requires_explicit_review(self):
        self.new['registry'] = '8'
        with self.assertRaises(ValueError):
            reconcile(self.old, self.new, self.rows)

    def test_retirement_and_global_drift_require_explicit_review(self):
        for key in ('destinations', 'components', 'themes', 'controls', 'presets'):
            with self.subTest(key=key), self.assertRaises(ValueError):
                reconcile(self.old, {**self.new, key: None if key == 'registry' else
                                      {} if key in ('destinations', 'components') else ['changed']}, self.rows)
