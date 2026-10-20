"""TNC 640 purpose corrections must preserve history and independent acceptance."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews

FOLDER = Path(__file__).resolve().parent
IDENTITY = ('cnc-heidenhain-tnc640', 'mod')
RESOLUTION = 'tnc640-mod-navigation-purpose-20261020'

class Tnc640ModPurposeTest(unittest.TestCase):
    def setUp(self):
        load = lambda name: json.loads((FOLDER / name).read_text())
        self.catalog, self.source = load('catalog.json'), load('source-catalog.json')
        self.reviews, self.document = load('taxonomy-review.json'), load('purpose-review-resolutions.json')

    def evaluate(self, document=None):
        return evaluate_purpose_reviews(FOLDER, self.catalog, self.source, self.reviews,
                                       self.document if document is None else document)

    def test_source_bound_navigation_purpose_preserves_history(self):
        current = next(row for row in self.catalog['screens'] if (row['interface_id'], row['screen_id']) == IDENTITY)
        original = next(row for row in self.source['screens'] if (row['interface_id'], row['screen_id']) == IDENTITY)
        self.assertEqual((current['category_id'], current['type_id']), ('overview', 'navigation'))
        self.assertEqual(original['type_id'], 'machine-settings')
        result = self.evaluate()
        self.assertEqual(result['errors'], [])
        state = result['screens'][IDENTITY]
        self.assertEqual(state['status'], 'resolved')
        self.assertEqual(state['active_uncertainty_reasons'], [])
        self.assertTrue(state['historical_uncertainty_reasons'])
        self.assertIn(RESOLUTION, state['validated_resolutions'])

    def test_stale_documentary_evidence_restores_exact_hold(self):
        document = copy.deepcopy(self.document)
        row = next(row for row in document['resolutions'] if row['id'] == RESOLUTION)
        row['source']['artifact_sha256'] = '0' * 64
        result = self.evaluate(document)
        self.assertTrue(result['errors'])
        self.assertEqual(result['screens'][IDENTITY]['status'], 'uncertain')
        self.assertEqual(len(result['screens'][IDENTITY]['active_uncertainty_reasons']), 1)

if __name__ == '__main__':
    unittest.main()
