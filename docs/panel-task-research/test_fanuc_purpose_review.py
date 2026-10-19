"""The execution-display correction must supersede only its exact purpose hold."""
import copy
import json
import unittest
from pathlib import Path

from purpose_reviews import evaluate_purpose_reviews

FOLDER = Path(__file__).resolve().parent
IDENTITY = ('cnc-fanuc-30i-lathe-2004', 'prog-program')
RESOLUTION = 'fanuc-program-purpose-20261019'


def load(name):
    return json.loads((FOLDER / name).read_text())


class FanucPurposeReviewTest(unittest.TestCase):
    def setUp(self):
        self.catalog = load('catalog.json')
        self.source = load('source-catalog.json')
        self.reviews = load('taxonomy-review.json')
        self.document = load('purpose-review-resolutions.json')

    def evaluate(self, document):
        return evaluate_purpose_reviews(FOLDER, self.catalog, self.source, self.reviews, document)

    def test_execution_display_resolves_only_with_historical_reason_retained(self):
        result = self.evaluate(self.document)
        self.assertEqual(result['errors'], [])
        state = result['screens'][IDENTITY]
        self.assertEqual(state['status'], 'resolved')
        self.assertEqual(state['validated_resolutions'], [RESOLUTION])
        self.assertTrue(state['historical_uncertainty_reasons'])
        self.assertEqual(state['active_uncertainty_reasons'], [])
        screen = next(row for row in self.catalog['screens'] if (row['interface_id'], row['screen_id']) == IDENTITY)
        self.assertEqual((screen['category_id'], screen['type_id']), ('jobs', 'job-control'))

    def test_removing_binding_restores_only_this_purpose_hold(self):
        document = copy.deepcopy(self.document)
        document['resolutions'] = [row for row in document['resolutions'] if row['id'] != RESOLUTION]
        old, new = self.evaluate(document), self.evaluate(self.document)
        self.assertEqual({key for key in old['screens'] if old['screens'][key] != new['screens'][key]}, {IDENTITY})
        self.assertEqual(old['screens'][IDENTITY]['status'], 'uncertain')

    def test_stale_artifact_or_wrong_page_cannot_resolve_purpose(self):
        for field, value in [('artifact_sha256', '0' * 64), ('pdf_pages', [1])]:
            with self.subTest(field=field):
                document = copy.deepcopy(self.document)
                resolution = next(row for row in document['resolutions'] if row['id'] == RESOLUTION)
                resolution['source'][field] = value
                result = self.evaluate(document)
                self.assertTrue(result['errors'])
                self.assertEqual(result['screens'][IDENTITY]['status'], 'uncertain')


if __name__ == '__main__':
    unittest.main()
