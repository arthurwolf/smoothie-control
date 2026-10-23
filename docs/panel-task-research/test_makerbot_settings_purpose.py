"""Source-bound MakerBot settings purpose; preserve history and reject stale evidence."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews

FOLDER = Path(__file__).resolve().parent
IDENTITY = ('fdm-makerbot-replicator2-lcd', 'settings')
RESOLUTION = 'makerbot-replicator2-settings-organizing-purpose-20261022'
HOLD = 'The supplied record combines distinct settings, status, diagnostic, navigation or domain tasks, or gives insufficient detail to establish one dominant task; retain as uncertain rather than force a single purpose.'


class MakerbotSettingsPurposeTest(unittest.TestCase):
    def setUp(self):
        load = lambda name: json.loads((FOLDER / name).read_text())
        self.catalog = load('catalog.json')
        self.source = load('source-catalog.json')
        self.reviews = load('taxonomy-review.json')
        self.document = load('purpose-review-resolutions.json')

    def evaluate(self, document=None):
        return evaluate_purpose_reviews(FOLDER, self.catalog, self.source, self.reviews,
            self.document if document is None else document)

    def test_existing_pair_resolves_with_history_and_entity_preserved(self):
        result = self.evaluate()
        self.assertEqual(result['errors'], [])
        screen = next(r for r in self.catalog['screens']
            if (r['interface_id'], r['screen_id']) == IDENTITY)
        raw = next(r for r in self.source['screens']
            if (r['interface_id'], r['screen_id']) == IDENTITY)
        self.assertEqual((screen['category_id'], screen['type_id']),
            ('configuration', 'machine-settings'))
        self.assertEqual((raw['category_id'], raw['type_id']),
            ('configuration', 'machine-settings'))
        self.assertEqual(screen['entity_kind_review_status'], 'legacy-unverified')
        self.assertEqual(screen['image']['type'], 'reconstruction')
        state = result['screens'][IDENTITY]
        self.assertEqual(state['status'], 'resolved')
        self.assertEqual(state['active_uncertainty_reasons'], [])
        self.assertIn(HOLD, state['historical_uncertainty_reasons'])
        self.assertIn(RESOLUTION, state['validated_resolutions'])

    def test_stale_bindings_restore_only_exact_hold(self):
        reference = self.evaluate()
        for target in ('artifact', 'menu-source', 'locale-source', 'type', 'baseline'):
            with self.subTest(target=target):
                document = copy.deepcopy(self.document)
                row = next(r for r in document['resolutions'] if r['id'] == RESOLUTION)
                if target == 'artifact':
                    row['source']['artifact_sha256'] = '0' * 64
                elif target == 'menu-source':
                    row['source']['files'][0]['sha256'] = '0' * 64
                elif target == 'locale-source':
                    row['source']['files'][1]['sha256'] = '0' * 64
                elif target == 'type':
                    row['type_definition_sha256'] = '0' * 64
                else:
                    row['baseline_screen_sha256'] = '0' * 64
                result = self.evaluate(document)
                self.assertTrue(result['errors'])
                state = result['screens'][IDENTITY]
                self.assertEqual(state['status'], 'uncertain')
                self.assertEqual(state['active_uncertainty_reasons'], [HOLD])
                self.assertEqual({k for k in result['screens']
                    if result['screens'][k] != reference['screens'][k]}, {IDENTITY})


if __name__ == '__main__':
    unittest.main()
