"""A source-bound channel selector resolves purpose without inventing demand."""
import copy
import json
from pathlib import Path
import unittest
from purpose_reviews import canonical_sha256, evaluate_purpose_reviews
from build import apply_entity_kind_overrides

FOLDER = Path(__file__).resolve().parent
IDENTITY = ('cnc-siemens-840d-hmi-embedded-2004', 'channel_switch')
RESOLUTION = 'siemens840d-channel-selection-purpose-20261023'
TYPE = 'operating-channel-selection'

class SiemensChannelPurposeTests(unittest.TestCase):
    def setUp(self):
        load = lambda name: json.loads((FOLDER / name).read_text())
        self.source = load('source-catalog.json')
        self.mapping = load('mapping.json')
        self.history = load('taxonomy-review.json')
        self.document = load('purpose-review-resolutions.json')
        self.catalog = copy.deepcopy(self.source)
        apply_entity_kind_overrides(self.catalog['screens'], self.mapping)
        corrections = {(r['interface_id'], r['screen_id']): r for r in self.mapping['corrections']}
        for screen in self.catalog['screens']:
            correction = corrections.get((screen['interface_id'], screen['screen_id']))
            if correction:
                screen.update(category_id=correction['category_id'], type_id=correction['type_id'])

    def evaluate(self, document=None, catalog=None):
        return evaluate_purpose_reviews(FOLDER, self.catalog if catalog is None else catalog,
            self.source, self.history, self.document if document is None else document)

    def test_exact_source_bound_purpose_resolves_with_caveats(self):
        screen = next(r for r in self.catalog['screens'] if (r['interface_id'], r['screen_id']) == IDENTITY)
        self.assertEqual((screen['category_id'], screen['type_id']), ('overview', TYPE))
        self.assertEqual(screen['entity_kind_review_status'], 'legacy-unverified')
        self.assertEqual(screen['image']['type'], 'screenshot')
        baseline = next(r for r in self.source['screens'] if (r['interface_id'], r['screen_id']) == IDENTITY)
        self.assertEqual((baseline['category_id'], baseline['type_id']), ('configuration', 'network'))
        result = self.evaluate()
        self.assertEqual(result['errors'], [])
        effective = result['screens'][IDENTITY]
        self.assertEqual(effective['status'], 'resolved')
        self.assertEqual(effective['active_uncertainty_reasons'], [])
        self.assertTrue(effective['historical_uncertainty_reasons'])
        self.assertIn(RESOLUTION, effective['validated_resolutions'])

    def test_new_type_has_no_invented_demand(self):
        definition = next(t for c in self.source['categories'] if c['id'] == 'overview' for t in c['types'] if t['id'] == TYPE)
        self.assertTrue(definition['include'])
        self.assertTrue(definition['exclude'])
        self.assertTrue(definition['qualification'])
        mapping = next(r for r in self.mapping['screen_types'] if r['type_id'] == TYPE)
        for field in ('usage_tags', 'canonical_task_ids', 'supplemental_canonical_tasks'):
            self.assertEqual(mapping[field], [])
        self.assertTrue(mapping['unmapped_reason'])
        identities = [(r['interface_id'], r['screen_id']) for r in self.mapping['corrections']]
        self.assertEqual(identities.count(IDENTITY), 1)

    def test_stale_evidence_or_definition_preserves_only_exact_hold(self):
        reference = self.evaluate()
        for field in ('artifact', 'definition', 'history', 'baseline', 'pages'):
            with self.subTest(field=field):
                document = copy.deepcopy(self.document)
                row = next(r for r in document['resolutions'] if r['id'] == RESOLUTION)
                if field == 'artifact':
                    row['source']['artifact_sha256'] = '0' * 64
                elif field == 'definition':
                    row['type_definition_sha256'] = '0' * 64
                elif field == 'history':
                    row['supersedes'][0]['row_sha256'] = '0' * 64
                elif field == 'baseline':
                    row['baseline_screen_sha256'] = '0' * 64
                else:
                    row['source']['pdf_pages'] = [1]
                result = self.evaluate(document)
                self.assertTrue(result['errors'])
                self.assertEqual(result['screens'][IDENTITY]['status'], 'uncertain')
                self.assertTrue(result['screens'][IDENTITY]['active_uncertainty_reasons'])
                self.assertEqual({key for key in result['screens'] if result['screens'][key] != reference['screens'][key]}, {IDENTITY})

    def test_mutated_type_definition_invalidates_acceptance(self):
        catalog = copy.deepcopy(self.catalog)
        definition = next(t for c in catalog['categories'] for t in c['types'] if t['id'] == TYPE)
        definition['exclude'].append('Unreviewed additional exclusion')
        result = self.evaluate(catalog=catalog)
        self.assertEqual(result['screens'][IDENTITY]['status'], 'uncertain')
        self.assertTrue(result['errors'])

if __name__ == '__main__':
    unittest.main()
