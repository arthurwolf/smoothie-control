"""Separate analytical budgets must remain visibly non-additive."""
import sys
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
import canonical_allocation


class CanonicalPresentation(unittest.TestCase):
    def test_warning_and_downloads_stay_in_separate_ledger(self):
        shared = ('<h2>Explicit partial task-to-screen allocations</h2>'
                  '<a href="panel-task-research/screen-allocation-pilot.json">Data</a>'
                  '<a href="panel-task-research/allocation-coverage.json">'
                  'Inspect every state’s allocation gaps</a>')
        with patch.object(canonical_allocation.allocation_pilot, 'render', return_value=shared):
            rendered = canonical_allocation.render({})
        self.assertIn('never add these estimates to composite timeline totals', rendered)
        self.assertIn('activities may overlap composite actions', rendered)
        self.assertEqual(rendered.count('panel-task-research/canonical-allocation.json'), 2)
        self.assertNotIn('screen-allocation-pilot.json', rendered)
        self.assertNotIn('allocation-coverage.json', rendered)

    def test_shared_heading_change_cannot_silently_drop_warning(self):
        with patch.object(canonical_allocation.allocation_pilot, 'render',
                          return_value='<h2>A changed shared heading</h2>'):
            with self.assertRaisesRegex(AssertionError, 'preserve separate-ledger warning'):
                canonical_allocation.render({})


if __name__ == '__main__':
    unittest.main()
