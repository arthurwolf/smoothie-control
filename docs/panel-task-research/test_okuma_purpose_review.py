"""Real-corpus Okuma purpose supersession must remain exact and purpose-only."""
import copy
import hashlib
import json
import unittest
from pathlib import Path

from purpose_reviews import evaluate_purpose_reviews

FOLDER = Path(__file__).resolve().parent
INTERFACE = 'cnc-okuma-osp-e100-macman-2003'
STATES = ('param-out1', 'param-out2', 'param-out3')


def load(name):
    return json.loads((FOLDER / name).read_text())


class OkumaPurposeReviewTest(unittest.TestCase):
    def setUp(self):
        self.catalog = load('catalog.json')
        self.source = load('source-catalog.json')
        self.reviews = load('taxonomy-review.json')
        self.document = load('purpose-review-resolutions.json')

    def evaluate(self, document):
        return evaluate_purpose_reviews(FOLDER, self.catalog, self.source, self.reviews, document)

    def test_three_exact_states_resolve_with_history_retained(self):
        result = self.evaluate(self.document)
        self.assertEqual(result['errors'], [])
        for state in STATES:
            with self.subTest(state=state):
                row = result['screens'][(INTERFACE, state)]
                self.assertEqual(row['status'], 'resolved')
                self.assertTrue(row['historical_uncertainty_reasons'])
                self.assertEqual(row['active_uncertainty_reasons'], [])
                self.assertEqual(row['validated_resolutions'], [f'okuma-{state}-purpose-20261019'])

    def test_without_resolutions_only_exact_okuma_holds_return(self):
        document = copy.deepcopy(self.document)
        document['resolutions'] = [row for row in document['resolutions'] if row['interface_id'] != INTERFACE]
        old, new = self.evaluate(document), self.evaluate(self.document)
        changed = {identity for identity in old['screens'] if old['screens'][identity] != new['screens'][identity]}
        self.assertEqual(changed, {(INTERFACE, state) for state in STATES})
        for state in STATES:
            self.assertEqual(old['screens'][(INTERFACE, state)]['status'], 'uncertain')

    def test_each_state_rejects_stale_source_or_wrong_page(self):
        for state in STATES:
            for field, value in [('artifact_sha256', '0' * 64), ('pdf_pages', [1])]:
                document = copy.deepcopy(self.document)
                resolution = next(row for row in document['resolutions'] if row.get('interface_id') == INTERFACE and row['screen_id'] == state)
                resolution['source'][field] = value
                result = self.evaluate(document)
                self.assertTrue(result['errors'])
                self.assertEqual(result['screens'][(INTERFACE, state)]['status'], 'uncertain')

    def test_retained_manual_and_figures_match_evidence(self):
        artifact = load('okuma-output-purpose-followup.json')
        root = FOLDER.parents[1]
        source = artifact['source']
        self.assertEqual(hashlib.sha256((root / source['path']).read_bytes()).hexdigest(), source['sha256'])
        for row in artifact['screen_state_identity']:
            self.assertEqual(hashlib.sha256((root / row['image']).read_bytes()).hexdigest(), row['image_sha256'])


if __name__ == '__main__':
    unittest.main()
