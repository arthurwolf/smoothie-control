"""Source-bound BTT print-summary organizing-purpose acceptance."""
import copy
import json
import unittest
from pathlib import Path
from purpose_reviews import evaluate_purpose_reviews

FOLDER = Path(__file__).resolve().parent
IDENTITY = ('fdm-marlin-btt-tft35-touch', 'print_summary')
RESOLUTION = 'btt-print-summary-organizing-purpose-20261022'
HOLD = 'This single INFO dialog is used for both successful print completion and aborted print outcomes, and may also be opened to inspect previous print data. Successful completion aligns with completion reporting; an aborted result aligns with recovery status; prior-print metrics align with a report. The retained record does not establish one exclusive primary purpose, and the screen offers acknowledgement rather than recovery controls. Limits: The same screen and record merge completion, abort, and prior-print-summary contexts. The reconstruction uses variable runtime data and is not a captured print outcome. No recovery action is shown; do not infer that an aborted print is being recovered here.'


class BttPrintSummaryPurposeTest(unittest.TestCase):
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
            ('support', 'statistics'))
        self.assertEqual((raw['category_id'], raw['type_id']),
            ('programs', 'file-management'))
        self.assertEqual(screen['entity_kind_review_status'], 'legacy-unverified')
        self.assertEqual(screen['image']['type'], 'reconstruction')
        state = result['screens'][IDENTITY]
        self.assertEqual(state['status'], 'resolved')
        self.assertEqual(state['active_uncertainty_reasons'], [])
        self.assertIn(HOLD, state['historical_uncertainty_reasons'])
        self.assertIn(RESOLUTION, state['validated_resolutions'])

    def test_stale_bindings_restore_only_exact_hold(self):
        reference = self.evaluate()
        for target in ('artifact', 'source0', 'source1', 'source2', 'source3', 'source4', 'ranges', 'type', 'baseline'):
            with self.subTest(target=target):
                document = copy.deepcopy(self.document)
                row = next(r for r in document['resolutions'] if r['id'] == RESOLUTION)
                if target == 'artifact':
                    row['source']['artifact_sha256'] = '0' * 64
                elif target.startswith('source'):
                    row['source']['files'][int(target[-1])]['sha256'] = '0' * 64
                elif target == 'ranges':
                    row['source']['files'][0]['line_ranges'] = [[1, 1]]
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
