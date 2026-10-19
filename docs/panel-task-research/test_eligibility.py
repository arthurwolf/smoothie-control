"""Reject a documented state belonging to a different machine module."""
import json
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
import allocation_pilot


class ModuleEligibility(unittest.TestCase):
    def test_unknown_ledger_and_wrong_graph_are_rejected(self):
        folder = Path(__file__).resolve().parent
        path = folder / 'canonical-dx32-edit-allocation-model.json'
        original_model = json.loads(path.read_text())
        original_read = Path.read_text
        for field, value, error in [
            ('owner_ledger', 'unknown', 'Unknown allocation owner ledger'),
            ('source_file', 'docs/research/panel-research/data/cnc-bridgeport-ez-trak-1994.json', 'graph identity mismatch'),
        ]:
            model = {**original_model, field: value}
            with self.subTest(field=field):
                with patch.object(Path, 'read_text', lambda candidate, *args, **kwargs:
                                  json.dumps(model) if candidate == path else original_read(candidate, *args, **kwargs)):
                    with self.assertRaisesRegex(AssertionError, error):
                        allocation_pilot.generate_model(path)

    def test_printing_state_cannot_inherit_laser_task_budget(self):
        folder = Path(__file__).resolve().parent
        path = folder / 'multi-snapmaker-2-touch-laser-flow-laser-job-preview-allocation-model.json'
        model = json.loads(path.read_text())
        model['configurations'] = [{
            'id': 'wrong-module', 'requirement': 'Intentionally invalid regression fixture',
            'start_state': '3dp-files-local', 'edge_ids': [],
            'time_shares_by_state': {'3dp-files-local': 1},
        }]
        original = Path.read_text

        def read_text(candidate, *args, **kwargs):
            return json.dumps(model) if candidate == path else original(candidate, *args, **kwargs)

        with patch.object(Path, 'read_text', read_text):
            with self.assertRaisesRegex(AssertionError, 'State is outside machine/module applicability'):
                allocation_pilot.generate_model(path)


if __name__ == '__main__':
    unittest.main()
