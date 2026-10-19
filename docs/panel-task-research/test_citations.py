"""Regression check for a valid printed-source citation without an online URL."""
import copy
import json
from pathlib import Path
import unittest
import sys
sys.dont_write_bytecode = True
import allocation_pilot


class CitationRendering(unittest.TestCase):
    def test_printed_manual_without_url_remains_text(self):
        folder = Path(__file__).resolve().parent
        baseline = json.loads((folder / 'screen-allocation-pilot.json').read_text())
        item = copy.deepcopy(baseline['models'][0])
        item['source_documents'] = [{'id': 'S1', 'title': 'Printed-only manual', 'url': None}]
        rendered = allocation_pilot.render({'models': [item], 'parent_action_budgets': []})
        self.assertIn('<li>S1: Printed-only manual', rendered)
        self.assertNotIn('href="None"', rendered)
        self.assertNotIn('<a href="">', rendered)


if __name__ == '__main__':
    unittest.main()
