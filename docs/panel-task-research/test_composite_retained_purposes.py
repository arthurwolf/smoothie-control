"""Four family-purpose resolutions retain pairs, history and acceptance boundaries."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews

FOLDER = Path(__file__).resolve().parent
TARGETS = {
    ('cnc-fluidnc-or-grbl-pendant', 'about'): ('identity', 'fluiddial-about-organizing-purpose-20261020'),
    ('cnc-heidenhain-itnc530', 'mod_functions'): ('machine-settings', 'itnc530-mod-organizing-purpose-20261020'),
    ('cnc-heidenhain-tnc426-iso-1995', 'mod'): ('machine-settings', 'tnc426-mod-organizing-purpose-20261020'),
    ('cnc-masso-g3-touch', 'f4-tools'): ('tool-management', 'masso-f4-organizing-purpose-20261020'),
}

class CompositeRetainedPurposeTest(unittest.TestCase):
    def setUp(self):
        load = lambda n: json.loads((FOLDER / n).read_text())
        self.catalog, self.source = load('catalog.json'), load('source-catalog.json')
        self.reviews, self.document = load('taxonomy-review.json'), load('purpose-review-resolutions.json')

    def evaluate(self, document=None):
        return evaluate_purpose_reviews(FOLDER, self.catalog, self.source, self.reviews,
                                       self.document if document is None else document)

    def test_current_pairs_resolve_only_purpose_and_preserve_history(self):
        result = self.evaluate()
        self.assertEqual(result['errors'], [])
        for identity, (type_id, resolution) in TARGETS.items():
            with self.subTest(identity=identity):
                screen = next(r for r in self.catalog['screens'] if (r['interface_id'], r['screen_id']) == identity)
                self.assertEqual(screen['type_id'], type_id)
                self.assertEqual(screen['entity_kind_review_status'], 'legacy-unverified')
                state = result['screens'][identity]
                self.assertEqual(state['status'], 'resolved')
                self.assertEqual(state['active_uncertainty_reasons'], [])
                self.assertTrue(state['historical_uncertainty_reasons'])
                self.assertIn(resolution, state['validated_resolutions'])
        self.assertIn('fluiddial-about-firmware-version-fact-20261019', result['screens'][('cnc-fluidnc-or-grbl-pendant', 'about')]['validated_resolutions'])

    def test_each_stale_evidence_restores_only_its_exact_purpose_hold(self):
        reference = self.evaluate()
        for identity, (_, resolution) in TARGETS.items():
            with self.subTest(identity=identity):
                document = copy.deepcopy(self.document)
                next(r for r in document['resolutions'] if r['id'] == resolution)['source']['artifact_sha256'] = '0' * 64
                result = self.evaluate(document)
                self.assertTrue(result['errors'])
                self.assertEqual(result['screens'][identity]['status'], 'uncertain')
                self.assertEqual({key for key in result['screens'] if result['screens'][key] != reference['screens'][key]}, {identity})

if __name__ == '__main__':
    unittest.main()
