"""Protect source-bound task participation from unsupported zero/use estimates."""
import unittest
from pathlib import Path

from hypothetical_states import resolve_hypothetical_states
from hypothetical_model import _records_for_world, _raw_context

FOLDER = Path(__file__).parent


class CallerTaskEvidenceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.model = resolve_hypothetical_states(FOLDER)
        cls.records = {r['state_id']: r for r in cls.model['records']}

    def test_unspecified_fanuc_message_demand_is_unknown_not_explicit_zero(self):
        state_id = 'cnc-fanuc-20ta-crt-mdi-1994:msg-msg'
        record = self.records[state_id]
        self.assertEqual(record['entity_status'], 'unresolved')
        self.assertEqual(record['task_ids'], [])
        self.assertNotEqual(record.get('participation'), 'explicit_nonuse')
        self.assertTrue(record['hold_reason'])
        config = next(c for c in self.model['configurations']
                      if c['configuration_id'] == 'cnc-fanuc-20ta-crt-mdi-1994:reference')
        self.assertNotIn(state_id, config['eligible_state_ids'])
        rows = [r for r in self.model['records'] if r['interface_id'] == config['interface_id']]
        compiled, _ = _records_for_world(rows, config)
        result = next(r for r in compiled if r['record_key'].endswith('/msg-msg'))
        self.assertEqual(result['disposition'], 'unresolved')

    def test_documented_klipperscreen_shutdown_uses_existing_caller_without_new_budget(self):
        interface = 'fdm-klipperscreen-touch'
        caller = self.records[interface + ':splash']
        confirm = self.records[interface + ':splash-confirm']
        self.assertIn('shutdown', caller['task_ids'])
        self.assertEqual(confirm['caller_state_ids'], [caller['state_id']])
        self.assertIn('initialized', caller['source_conditions'])
        config = next(c for c in self.model['configurations']
                      if c['configuration_id'] == interface + ':reference')
        records = [r for r in self.model['records'] if r['interface_id'] == interface]
        owner = dict(owner_id='test:shutdown', task_id='shutdown', phase='day-to-day',
                     frequency=[1, 1, 1], active_minutes=[3, 3, 3], panel_fraction=[.5, .5, .5])
        context, audits = _raw_context(config, 'occasional', 'day-to-day', records,
                                      {('fdm', 'occasional', 'day-to-day'): [owner]})
        reference = next(a for a in audits if a['case_id'] == 'reference')
        self.assertAlmostEqual(reference['ui_budget_minutes'], 1.5)
        self.assertAlmostEqual(reference['allocated_attention_minutes'], 1.5)
        self.assertAlmostEqual(reference['unresolved_attention_minutes'], 0)
        demand = next(c for c in context['cases'] if c['case_id'] == 'reference')['demand']
        self.assertGreater(demand[interface + '/splash']['attention_minutes'], 0)
        self.assertGreater(demand[interface + '/splash-confirm']['attention_minutes'], 0)


if __name__ == '__main__':
    unittest.main()
