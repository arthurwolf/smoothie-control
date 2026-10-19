"""A concentrated allocation must not imply complete modeled UI coverage."""
import unittest
import completion_audit


class ExampleCoverageTests(unittest.TestCase):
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
