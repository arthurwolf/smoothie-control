"""Retained pendant source must not inherit unrelated file/tool demand."""
import unittest
from pathlib import Path

from hypothetical_states import resolve_hypothetical_states
from hypothetical_model import _records_for_world, _raw_context

FOLDER = Path(__file__).parent
INTERFACE = 'cnc-fluidnc-or-grbl-pendant'


class FluidDialTaskEvidenceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        model = resolve_hypothetical_states(FOLDER)
        cls.records = [r for r in model['records'] if r['interface_id'] == INTERFACE]
        cls.config = next(c for c in model['configurations']
                          if c['configuration_id'] == INTERFACE + ':reference')

    def test_existing_file_selection_does_not_absorb_transfer_or_deletion(self):
        files = next(r for r in self.records if r['screen_id'] == 'files')
        self.assertEqual(files['task_ids'], ['select-file'])
        self.assertIn('USE_WMB_FSS', files['source_conditions'])
        owner = dict(owner_id='test:transfer', task_id='transfer-file', phase='day-to-day',
                     frequency=[1, 1, 1], active_minutes=[3, 3, 3], panel_fraction=[.5, .5, .5])
        _, audits = _raw_context(self.config, 'occasional', 'day-to-day', self.records,
                                {('cnc-router', 'occasional', 'day-to-day'): [owner]})
        reference = next(a for a in audits if a['case_id'] == 'reference')
        self.assertAlmostEqual(reference['ui_budget_minutes'], 1.5)
        self.assertAlmostEqual(reference['allocated_attention_minutes'], 0)
        self.assertAlmostEqual(reference['unresolved_attention_minutes'], 1.5)

    def test_tool_command_source_does_not_manufacture_job_review_or_nonuse(self):
        tools = next(r for r in self.records if r['screen_id'] == 'tools')
        self.assertEqual(tools['entity_status'], 'unresolved')
        self.assertEqual(tools['task_ids'], [])
        self.assertTrue(tools['hold_reason'])
        self.assertNotIn(tools['state_id'], self.config['eligible_state_ids'])
        compiled, _ = _records_for_world(self.records, self.config)
        self.assertEqual(next(r for r in compiled if r['record_key'].endswith('/tools'))
                         ['disposition'], 'unresolved')


if __name__ == '__main__':
    unittest.main()
