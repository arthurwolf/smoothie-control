"""Unknown documentary tasks must not acquire numeric episodes or nonuse."""
import json
import tempfile
import unittest
from pathlib import Path
from hypothetical_owners import resolve_hypothetical_owners

FOLDER = Path(__file__).resolve().parent


class UnknownTaskOwnersTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir='/media/arthur/tmp/smoothie-shared-screens-20261019')
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        for name in ('tasks.json', 'supplemental-model.json', 'hypothetical-owner-decisions.json', 'hypothetical-phase-policy.json'):
            (self.folder/name).write_bytes((FOLDER/name).read_bytes())
        self.task = {'id': 'documentary-unknown', 'phases': [], 'phase_status': 'unknown',
                     'usage_model_status': 'unknown', 'interaction_mode': 'screen'}

    def append(self, task):
        path = self.folder/'tasks.json'
        doc = json.loads(path.read_text()); doc['tasks'].append(task)
        path.write_text(json.dumps(doc))

    def test_unknown_emits_only_held_decisions_and_preserves_existing_output(self):
        baseline = resolve_hypothetical_owners(self.folder)
        self.append(self.task)
        actual = resolve_hypothetical_owners(self.folder)
        self.assertEqual(actual['episodes'], baseline['episodes'])
        held = [row for row in actual['decisions'] if row['task_id'] == self.task['id']]
        self.assertEqual(len(held), baseline['summary']['machine_count'] * baseline['summary']['profile_count'] * 4)
        self.assertEqual({row['disposition'] for row in held}, {'held-unknown'})
        self.assertEqual({row['phase'] for row in held}, {'setup','day-to-day','debugging','maintenance'})
        for row in held:
            self.assertIn('unknown', row['rationale'].lower())
            self.assertTrue({'frequency','active_minutes','panel_fraction'}.isdisjoint(row))
        self.assertEqual([row for row in actual['decisions'] if row['task_id'] != self.task['id']], baseline['decisions'])

    def test_missing_legacy_model_still_rejects(self):
        task = {'id': 'missing-legacy', 'phases': ['maintenance'], 'interaction_mode': 'screen'}
        self.append(task)
        with self.assertRaises(ValueError):
            resolve_hypothetical_owners(self.folder)

    def test_unknown_task_cannot_have_authored_numeric_owner(self):
        self.append(self.task)
        path = self.folder/'hypothetical-owner-decisions.json'
        doc = json.loads(path.read_text())
        doc['tasks'].append({**doc['tasks'][0], 'task_id': self.task['id']})
        path.write_text(json.dumps(doc))
        with self.assertRaises(ValueError):
            resolve_hypothetical_owners(self.folder)


if __name__ == '__main__':
    unittest.main()
