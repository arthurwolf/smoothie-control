"""Documented embroidery capabilities must not manufacture usage or state owners."""
import hashlib
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parent
NEW_TASKS = {
    'configure-embroidery-thread-trimming', 'configure-embroidery-stitch-filter',
    'configure-embroidery-thread-tail', 'configure-embroidery-support-stitch-distance',
    'configure-needlebar-color-policy', 'configure-needlebar-speed-cap',
    'configure-status-indicator-policy', 'configure-embroidery-link-mode',
    'review-maintenance-counters', 'review-machine-identity',
}
EXTENDED_TASKS = {
    'display-input', 'theme-footer', 'language', 'set-machine-lighting',
    'sensors', 'connect-host', 'transfer-file',
}


class BrotherTaskIntegrationTest(unittest.TestCase):
    def test_documented_capabilities_retain_unknown_demand_and_unassigned_states(self):
        tasks = json.loads((ROOT / 'tasks.json').read_text())['tasks']
        by_id = {row['id']: row for row in tasks}
        self.assertTrue(NEW_TASKS <= by_id.keys(), NEW_TASKS - by_id.keys())
        supplemental = json.loads((ROOT / 'supplemental-model.json').read_text())
        modeled = {row['task_id'] for row in supplemental['canonical_task_models']}
        self.assertEqual(len(modeled), 167)
        self.assertFalse(NEW_TASKS & modeled)
        for task_id in NEW_TASKS:
            task = by_id[task_id]
            self.assertEqual(task['usage_model_status'], 'unknown')
            self.assertEqual(task['phase_status'], 'unknown')
            self.assertEqual(task['phases'], [])
            self.assertEqual(task['machine_types'], ['embroidery'])
            self.assertTrue(task['evidence'])
            for source in task['evidence']:
                self.assertNotIn('screen_id', source)
                path = ROOT.parents[1] / source['local']
                self.assertTrue(path.is_file())
                self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(),
                                 '24af7a5c07668513bbced25702b3ddac98eee08236f97b57192f43701cd3c81a')
        for task_id in EXTENDED_TASKS:
            self.assertIn('embroidery', by_id[task_id]['machine_types'])
        self.assertNotIn('review-application-check-setting', by_id)
        self.assertNotIn('embroidery', by_id['software-update']['machine_types'])


if __name__ == '__main__':
    unittest.main()
