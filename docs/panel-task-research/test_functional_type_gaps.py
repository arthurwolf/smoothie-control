"""Dedicated capabilities need distinct types without inherited generic demand."""
import json
import unittest
from pathlib import Path
ROOT = Path(__file__).parent

def read(name):
    return json.loads((ROOT / name).read_text())

class FunctionalTypeGapTests(unittest.TestCase):
    def test_current_corrections_have_unique_identities(self):
        rows = read('mapping.json')['corrections']
        keys = [(r['interface_id'], r['screen_id']) for r in rows]
        self.assertEqual(len(keys), len(set(keys)))

    def test_types_have_no_unqualified_demand_mapping(self):
        types = {t['id']: c['id'] for c in read('source-catalog.json')['categories'] for t in c['types']}
        mapping = {r['type_id']: r for r in read('mapping.json')['screen_types']}
        for type_id, category in [('lighting-output', 'process'), ('live-video', 'overview'), ('consumable-inventory', 'materials'), ('pattern-composition-editing', 'programs')]:
            self.assertEqual(types.get(type_id), category)
            self.assertEqual(mapping[type_id]['usage_tags'], [])
            self.assertEqual(mapping[type_id]['canonical_task_ids'], [])
            self.assertTrue(mapping[type_id]['unmapped_reason'])

    def test_eight_initial_candidates_and_source_qualified_followup(self):
        review = read('functional-type-gap-review.json')['independent_review']
        corrections = {(r['interface_id'], r['screen_id']): r for r in read('mapping.json')['corrections']}
        count = 0
        for row in review['candidates']:
            key = (row['interface_id'], row['screen_id'])
            if row['independent_disposition'] in ('safe_whole_screen', 'safe_primary_with_secondary'):
                self.assertEqual(corrections[key]['type_id'], row['proposed_type_id'])
                count += 1
            elif key == ('fdm-stratasys-dimension-bst-sst-1200-2006', 'setup_maint'):
                # The later full manual review supersedes this original mixed-screen hold.
                followup = read('dimension-functional-review.json')
                qualified = next(r for r in followup['states'] if r['screen_id'] == 'setup_maint')
                self.assertEqual(qualified['proposal'], {
                    'verdict': 'correct', 'category_id': 'process', 'type_id': 'lighting-output'})
                self.assertTrue(qualified['evidence'])
                self.assertEqual(corrections[key]['type_id'], qualified['proposal']['type_id'])
                self.assertEqual(corrections[key]['category_id'], qualified['proposal']['category_id'])
            else:
                self.assertNotEqual(corrections.get(key, {}).get('type_id'), row['proposed_type_id'])
        self.assertEqual(count, 8)
