"""Synthetic readback regressions; no production artifacts are written."""
import copy
import json
from pathlib import Path
import unittest
from unittest.mock import patch
from verify_hypothetical import verify


class HypotheticalReadbackTests(unittest.TestCase):
    def setUp(self):
        self.folder = Path(__file__).parent.resolve()
        scope = dict(scope_id='synthetic-scope', configuration_id='synthetic-config',
                     comparator_id='synthetic-comparator', phase='day-to-day',
                     horizon_unit='day', horizon_length=30)
        row = dict(interface_id='synthetic', screen_id='a', score=0,
                   status='explicit_zero', state_use_episodes=0,
                   attention_minutes=0, tested_score_range=[0, 0])
        self.output = dict(scope=scope, results=[row])
        self.model = dict(
            records=[dict(interface_id='synthetic', screen_id='a')],
            input_sha256={}, scopes=[self.output], accounting_audit=[],
            timelines=[dict(machine_id=str(machine), profile_id=str(profile), phase=phase)
                       for machine in range(14) for profile in range(3)
                       for phase in ('setup', 'day-to-day', 'debugging', 'maintenance')])
        self.embedded = copy.deepcopy({key: value for key, value in self.model.items()
                                       if key not in ('scopes', 'accounting_audit')})
        self.embedded.update(scopes=[dict(scope=copy.deepcopy(scope))],
                             scope_files={'synthetic-config':
                                          'panel-task-research/hypothetical-configurations/synthetic.js'})
        self.chunk = [copy.deepcopy(self.output)]

    def readback(self):
        prefix = ('window.PANEL_HYPOTHETICAL_SCOPES ??= {};\n'
                  'window.PANEL_HYPOTHETICAL_SCOPES["synthetic-config"] = ')
        files = {'hypothetical-results.json': json.dumps(self.model),
                 'catalog.json': json.dumps(dict(screens=self.model['records'])),
                 'data.js': 'window.PANEL_RESEARCH = ' + json.dumps(dict(hypothetical=self.embedded)) + ';\n',
                 'synthetic.js': prefix + json.dumps(self.chunk) + ';\n'}
        # Source-world arithmetic has separate positive and corruption checks;
        # this fixture isolates exact bundle/chunk readback.
        with patch.object(Path, 'read_text', lambda path: files[path.name]), \
                patch('verify_hypothetical.verify_source_model', return_value=[]):
            return verify(self.folder)

    def test_matching_synthetic_readback_passes(self):
        self.assertEqual(1, self.readback()['numeric_results'])

    def test_stale_comparator_metadata_rejected(self):
        self.embedded['scopes'][0]['scope']['comparator_id'] = 'WRONG-STALE'
        with self.assertRaisesRegex(AssertionError, 'comparator metadata is stale'):
            self.readback()

    def test_stale_lightweight_field_rejected(self):
        self.embedded['records'][0]['screen_id'] = 'WRONG-STALE'
        with self.assertRaisesRegex(AssertionError, 'field is stale: records'):
            self.readback()

    def test_drifted_configuration_chunk_rejected(self):
        self.chunk[0]['results'][0]['attention_minutes'] = 1
        with self.assertRaises(AssertionError):
            self.readback()


if __name__ == '__main__':
    unittest.main()
