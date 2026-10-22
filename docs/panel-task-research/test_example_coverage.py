"""A concentrated allocation must not imply complete modeled UI coverage."""
import unittest
import json
from pathlib import Path
import completion_audit


class ExampleCoverageTests(unittest.TestCase):
    def test_waterjet_audit_distinguishes_documentary_routes_from_attention_assumptions(self):
        report = completion_audit.generate()
        requirement = next(row for row in report['requirements'] if row['id'] == 'task-taxonomy')
        self.assertNotIn('waterjet screen routes remain undocumented', requirement['remaining'])
        self.assertIn('17 documentary states', requirement['evidence'])
        self.assertIn('conditional attention', requirement['evidence'])
        self.assertNotIn('No waterjet screen importance is inferred.', completion_audit.render(report))
        self.assertFalse(report['complete'])

    def test_physical_reference_review_history_is_not_a_screen_classification_gap(self):
        report = completion_audit.generate()
        row = next(row for row in report['requirements'] if row['id'] == 'screen-catalog')
        coverage = json.loads((Path(__file__).parent / 'classification-review-coverage.json').read_text())
        unresolved = sum(screen.get('entity_kind') != 'physical-reference' and screen.get('effective_purpose_review', {}).get('status') == 'uncertain' for screen in coverage['screens'])
        self.assertIn(f'{unresolved} screen-state candidates', row['evidence'])
        self.assertIn('5 physical references', row['evidence'])
        self.assertNotIn('Resolve the 97', row['remaining'])

    def test_lathe_example_discloses_unresolved_budget_and_four_state_denominator(self):
        report = completion_audit.generate()
        row = next(row for row in report['conditional_examples'] if row['machine_id'] == 'lathe')
        self.assertIn('ui_budget_minutes', row, 'Examples omit their full modeled UI denominator')
        self.assertAlmostEqual(row['ui_budget_minutes'], 3348.400325)
        self.assertAlmostEqual(row['allocated_attention_minutes'], 1251.30864375)
        self.assertAlmostEqual(row['unresolved_attention_minutes'], 2097.09168125)
        self.assertEqual(row['eligible_state_count'], 4)
        self.assertEqual(row['numeric_state_count'], 4)
        self.assertEqual(row['top_state_count'], 4)
        self.assertAlmostEqual(row['allocated_share_of_ui_budget'], .37370341796)
        rendered = completion_audit.render(report)
        self.assertIn('1251.31 / 3348.40', rendered)
        self.assertIn('2097.09', rendered)


if __name__ == '__main__':
    unittest.main()
