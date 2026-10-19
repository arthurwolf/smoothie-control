"""Missing research evidence must never silently become a numeric zero."""
import unittest
from task_evidence import validate_task_evidence


class TaskEvidenceTest(unittest.TestCase):
    def test_deliberate_unknown_needs_no_numeric_model(self):
        result = validate_task_evidence([
            {'id': 'documented', 'phases': [], 'phase_status': 'unknown',
             'usage_model_status': 'unknown'}], [])
        self.assertEqual(result, {'unknown_usage_task_ids': ['documented'],
                                  'unknown_phase_task_ids': ['documented']})

    def test_legacy_model_still_requires_exact_coverage(self):
        self.assertEqual(validate_task_evidence(
            [{'id': 'modeled', 'phases': ['setup']}], [{'task_id': 'modeled'}]),
            {'unknown_usage_task_ids': [], 'unknown_phase_task_ids': []})
        with self.assertRaises(ValueError):
            validate_task_evidence([{'id': 'missing', 'phases': ['setup']}], [])

    def test_unknown_cannot_hide_numeric_or_phase_claims(self):
        unknown = {'id': 'held', 'phases': [], 'phase_status': 'unknown',
                   'usage_model_status': 'unknown'}
        for task, models in [
            (unknown, [{'task_id': 'held'}]),
            ({**unknown, 'phases': ['maintenance']}, []),
            ({'id': 'held', 'phases': [], 'usage_model_status': 'unknown'}, []),
            ({**unknown, 'usage_model_status': 'typo'}, []),
            ({**unknown, 'phase_status': 'typo'}, []),
        ]:
            with self.subTest(task=task, models=models), self.assertRaises(ValueError):
                validate_task_evidence([task], models)

    def test_duplicate_or_extra_identities_reject(self):
        task = {'id': 'a', 'phases': ['setup']}
        for tasks, models in [([task, task], [{'task_id': 'a'}]),
                              ([task], [{'task_id': 'a'}, {'task_id': 'a'}]),
                              ([task], [{'task_id': 'a'}, {'task_id': 'extra'}])]:
            with self.subTest(tasks=tasks, models=models), self.assertRaises(ValueError):
                validate_task_evidence(tasks, models)

    def test_empty_phase_list_requires_explicit_unknown(self):
        with self.assertRaises(ValueError):
            validate_task_evidence([{'id': 'a', 'phases': []}], [{'task_id': 'a'}])


if __name__ == '__main__':
    unittest.main()
