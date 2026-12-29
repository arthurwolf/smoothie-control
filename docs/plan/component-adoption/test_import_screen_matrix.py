"""Current reviews reopen prior decisions and count missing pairs honestly."""
import json
import unittest

from import_screen_matrix import followup_rows, import_reviews, merge_reviews


class ScreenMatrixImportTests(unittest.TestCase):
    def test_followup_cannot_replace_current_review_with_stale_evidence(self):
        scope = {'destinations': {'a': 'current', 'b': 'current'}}
        first = [dict(destination='a', prompt_source_sha256='current'),
                 dict(destination='b', prompt_source_sha256='old')]
        later = [dict(destination='a', prompt_source_sha256='old'),
                 dict(destination='b', prompt_source_sha256='current')]
        chosen, displaced = merge_reviews(scope, first, later)
        self.assertEqual(chosen, [first[0], later[1]])
        self.assertEqual(displaced, [later[0], first[1]])

    def test_prompt_revision_must_match_even_when_imported_hash_is_current(self):
        scope = dict(destinations={'a': 'current'}, components={'heading': 'definition'})
        old = [dict(destination='a', kind='heading', status='unreviewed')]
        reviews = [dict(destination='a', current_source_sha256='current', prompt_source_sha256='old',
                        source_current_at_review=True, pair_decisions=['heading|retain|title|task|visible'])]
        _, evidence, _, summary = import_reviews(scope, old, reviews)
        self.assertEqual(evidence, [])
        self.assertEqual(summary['stale_screens'], 1)

    def test_followup_binds_each_response_to_its_own_manifest(self):
        target = dict(destination='a', source_sha256='original', scope='operator')
        manifest = dict(screen_count=1, requests=[dict(custom_id='run', targets=[target])])
        report = dict(target_id='a', source_sha256='original', assessment='Readout')
        part = dict(type='output_text', text=json.dumps(dict(targets=[report])))
        body = dict(status='completed', output=[dict(type='message', content=[part])])
        response = dict(custom_id='run', response=dict(status_code=200, body=body))
        rows = list(followup_rows(manifest, [response]))
        self.assertEqual(rows[0]['prompt_source_sha256'], 'original')
        self.assertEqual(rows[0]['assessment'], 'Readout')
        for responses in [[], [response, response]]:
            with self.assertRaises(ValueError):
                list(followup_rows(manifest, responses))
        target['source_sha256'] = 'edited'
        with self.assertRaisesRegex(ValueError, 'Unmatched review'):
            list(followup_rows(manifest, [response]))

    def test_missing_and_stale_review_pairs_do_not_keep_old_decisions(self):
        scope = dict(destinations={'a.yaml': 'source-a', 'b.yaml': 'source-b'},
                     components={'card': 'contract-card', 'meter': 'contract-meter'})
        old_rows = [
            dict(destination='a.yaml', kind='card', status='adequate', decision_reference='old'),
            dict(destination='a.yaml', kind='meter', status='unsuitable', decision_reference='old'),
            dict(destination='b.yaml', kind='card', status='verified', decision_reference='old'),
            dict(destination='b.yaml', kind='meter', status='pending_improvement', decision_reference='old'),
        ]
        reviews = [dict(destination='a.yaml', current_source_sha256='source-a',
                        source_current_at_review=True,
                        pair_decisions=['card|improve|accepts bounds|signed value|larger target'])]

        pairs, evidence, history, summary = import_reviews(scope, old_rows, reviews)

        self.assertEqual([(row['destination'], row['kind'], row['status']) for row in pairs], [
            ('a.yaml', 'card', 'pending_improvement'),
            ('a.yaml', 'meter', 'unreviewed'),
            ('b.yaml', 'card', 'unreviewed'),
            ('b.yaml', 'meter', 'unreviewed'),
        ])
        self.assertEqual(len(evidence), 1)
        self.assertEqual(summary['reviewed_pairs'], 1)
        self.assertEqual(summary['unreviewed_pairs'], 3)
        self.assertFalse(summary['within_miss_allowance'])
        self.assertEqual(sum(row['disposition'] == 'reopened_for_current_review' for row in history), 4)


if __name__ == '__main__':
    unittest.main()
