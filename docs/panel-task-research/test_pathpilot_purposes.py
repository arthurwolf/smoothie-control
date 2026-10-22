"""PathPilot parent purpose acceptance does not accept mixed children or demand."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews

FOLDER = Path(__file__).resolve().parent
INTERFACE = 'cnc-tormach-pathpilot-touch'
RESOLUTION = 'pathpilot-settings-purpose-20261021'


class PathPilotPurposeTest(unittest.TestCase):
    def setUp(self):
        load = lambda name: json.loads((FOLDER / name).read_text())
        self.catalog, self.source = load('catalog.json'), load('source-catalog.json')
        self.reviews, self.document = load('taxonomy-review.json'), load('purpose-review-resolutions.json')

    def evaluate(self, document=None):
        return evaluate_purpose_reviews(FOLDER, self.catalog, self.source, self.reviews,
                                       self.document if document is None else document)

    def test_settings_existing_pair_resolves_with_history_and_separate_acceptance(self):
        result = self.evaluate()
        self.assertEqual(result['errors'], [])
        state = result['screens'][(INTERFACE, 'settings')]
        self.assertEqual(state['status'], 'resolved')
        self.assertIn(RESOLUTION, state['validated_resolutions'])
        self.assertTrue(state['historical_uncertainty_reasons'])
        self.assertEqual(state['active_uncertainty_reasons'], [])
        screen = next(r for r in self.catalog['screens'] if (r['interface_id'], r['screen_id']) == (INTERFACE, 'settings'))
        self.assertEqual((screen['category_id'], screen['type_id']), ('configuration', 'machine-settings'))
        self.assertEqual(screen['entity_kind_review_status'], 'legacy-unverified')

    def test_offsets_and_status_stay_held(self):
        for screen_id in ('offsets', 'status'):
            state = self.evaluate()['screens'][(INTERFACE, screen_id)]
            self.assertEqual(state['status'], 'uncertain')
            self.assertTrue(state['active_uncertainty_reasons'])
            self.assertEqual(state['validated_resolutions'], [])

    def test_stale_artifact_html_or_image_restores_only_settings_hold(self):
        reference = self.evaluate()
        for component in ('artifact', 'html', 'image'):
            with self.subTest(component=component):
                document = copy.deepcopy(self.document)
                row = next(r for r in document['resolutions'] if r['id'] == RESOLUTION)
                if component == 'artifact':
                    row['source']['artifact_sha256'] = '0' * 64
                else:
                    row['source']['files' if component == 'html' else 'images'][0]['sha256'] = '0' * 64
                result = self.evaluate(document)
                self.assertTrue(result['errors'])
                self.assertEqual(result['screens'][(INTERFACE, 'settings')]['status'], 'uncertain')
                self.assertEqual({key for key in result['screens'] if result['screens'][key] != reference['screens'][key]}, {(INTERFACE, 'settings')})

    def test_source_boundary_and_power_cycle_limit(self):
        artifact = json.loads((FOLDER / 'pathpilot-purpose-source-followup.json').read_text())
        settings = next(r for r in artifact['records'] if r['screen_id'] == 'settings')
        self.assertEqual(settings['decision'], 'accepted_existing_pair_purpose_resolution')
        self.assertEqual(settings['evidence'][0]['line_ranges'], [[1578, 1625]])
        self.assertIn('power-cycle', ' '.join(settings['unknowns']))
        self.assertNotIn('persistent operating defaults', settings['rationale'])


if __name__ == '__main__':
    unittest.main()
