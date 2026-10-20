"""A corrected field-presence fact must not resolve a mixed-purpose screen."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews

FOLDER = Path(__file__).resolve().parent
IDENTITY = ('cnc-fluidnc-or-grbl-pendant', 'about')
RESOLUTION = 'fluiddial-about-firmware-version-fact-20261019'
PURPOSE_RESOLUTION = 'fluiddial-about-organizing-purpose-20261020'
OLD_REASON = 'The About title supplies no actual identity fields; the proposed identity purpose remains weakly evidenced.'


class FluidDialPartialReasonTest(unittest.TestCase):
    def setUp(self):
        load = lambda name: json.loads((FOLDER/name).read_text())
        self.catalog, self.source = load('catalog.json'), load('source-catalog.json')
        self.reviews, self.document = load('taxonomy-review.json'), load('purpose-review-resolutions.json')
        # Exercise the historical fact-only correction independently of the later
        # whole-domain purpose review, which is allowed to resolve its own hold.
        self.current_document = copy.deepcopy(self.document)
        self.document['resolutions'] = [row for row in self.document['resolutions']
                                        if row['id'] != PURPOSE_RESOLUTION]

    def test_later_purpose_review_resolves_hold_without_erasing_fact_history(self):
        result = self.evaluate(self.current_document)
        self.assertEqual(result['errors'], [])
        state = result['screens'][IDENTITY]
        self.assertEqual(state['status'], 'resolved')
        self.assertIn(RESOLUTION, state['validated_resolutions'])
        self.assertIn(PURPOSE_RESOLUTION, state['validated_resolutions'])
        self.assertIn(OLD_REASON, state['historical_uncertainty_reasons'])

    def evaluate(self, document=None, reviews=None):
        return evaluate_purpose_reviews(FOLDER, self.catalog, self.source,
                                       self.reviews if reviews is None else reviews,
                                       self.document if document is None else document)

    def test_obsolete_reason_is_historical_but_mixed_purpose_stays_uncertain(self):
        result = self.evaluate()
        self.assertEqual(result['errors'], [])
        state = result['screens'][IDENTITY]
        self.assertEqual(state['status'], 'uncertain')
        self.assertIn(OLD_REASON, state['historical_uncertainty_reasons'])
        self.assertNotIn(OLD_REASON, state['active_uncertainty_reasons'])
        self.assertIn(RESOLUTION, state['validated_resolutions'])
        self.assertEqual(len(state['active_uncertainty_reasons']), 1)
        self.assertIn('firmware-version', state['active_uncertainty_reasons'][0])

    def test_correction_affects_only_about_and_does_not_reduce_uncertain_count(self):
        document = copy.deepcopy(self.document)
        document['resolutions'] = [row for row in document['resolutions'] if row['id'] != RESOLUTION]
        reviews = copy.deepcopy(self.reviews)
        for group in reviews:
            if group['group'] == 'fluiddial-about-source-followup':
                group['reviewed'] = []
        before, after = self.evaluate(document, reviews), self.evaluate()
        self.assertEqual({key for key in before['screens'] if before['screens'][key] != after['screens'][key]}, {IDENTITY})
        for status in ('uncertain', 'resolved'):
            self.assertEqual(sum(row['status']==status for row in before['screens'].values()),
                             sum(row['status']==status for row in after['screens'].values()))

    def test_stale_evidence_cannot_suppress_the_old_claim(self):
        document = copy.deepcopy(self.document)
        next(row for row in document['resolutions'] if row['id']==RESOLUTION)['source']['artifact_sha256'] = '0'*64
        result = self.evaluate(document)
        self.assertTrue(result['errors'])
        state = result['screens'][IDENTITY]
        self.assertEqual(state['status'], 'uncertain')
        self.assertIn(OLD_REASON, state['active_uncertainty_reasons'])


if __name__ == '__main__':
    unittest.main()
