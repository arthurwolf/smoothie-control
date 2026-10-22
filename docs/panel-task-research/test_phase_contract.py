"""Canonical phase scope and composite equivalence must agree with task purpose."""
import hashlib
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parent


def read(name):
    return json.loads((ROOT / name).read_text())


def profile_digest(models):
    payload = {r['task_id']: {'profiles': r['profiles'],
               'machine_profile_overrides': r.get('machine_profile_overrides', {})} for r in models}
    return hashlib.sha256(json.dumps(payload, sort_keys=True, separators=(',', ':'),
                                     ensure_ascii=False).encode()).hexdigest()


class PhaseContract(unittest.TestCase):
    def test_all_canonical_owners_have_compatible_phase(self):
        tasks = {r['id']: r for r in read('tasks.json')['tasks']}
        owners = read('supplemental-model.json')['canonical_task_models']
        self.assertEqual(len(tasks), 173)
        self.assertEqual(len(owners), 167)
        self.assertEqual({key for key, task in tasks.items() if task.get('usage_model_status') != 'unknown'}, {r['task_id'] for r in owners})
        self.assertEqual(set(tasks['emergency']['phases']),
                         {'setup', 'day-to-day', 'debugging', 'maintenance'})
        emergency = [row for row in owners if row['task_id'] == 'emergency']
        self.assertEqual(len(emergency), 1)
        self.assertEqual(emergency[0]['phase'], 'day-to-day')
        for row in owners:
            with self.subTest(task=row['task_id']):
                self.assertIn(row['phase'], tasks[row['task_id']]['phases'])

    def test_review_and_backup_cannot_inherit_incident_or_report_demand(self):
        rows = read('mapping.json')['timeline_tasks']
        safety = [r for r in rows if r['usage_task_id'].endswith('.safety')]
        backups = [r for r in rows if r['usage_task_id'].endswith('.backup')]
        self.assertEqual(len(safety), 14)
        self.assertEqual(len(backups), 14)
        for row in safety:
            self.assertNotIn('emergency', row['canonical_task_ids'])
            self.assertIn('prove-safety', row['canonical_task_ids'])
        for row in backups:
            self.assertNotIn('production-reports', row['canonical_task_ids'])
            self.assertIn('saved-config', row['canonical_task_ids'])
            self.assertIn('alarm-history', row['canonical_task_ids'])
        represented = {id for r in rows for id in r['canonical_task_ids']}
        self.assertEqual(len(read('tasks.json')['tasks']) - len(represented), 70)
        self.assertNotIn('emergency', represented)
        self.assertNotIn('production-reports', represented)

    def test_retained_amendment_proves_profiles_and_other_mapping_ids_unchanged(self):
        amendments = read('model-amendments.json')
        selected = [r for r in amendments if r.get('id') == 'canonical-phase-and-mapping-reconciliation-2026-10-18']
        self.assertEqual(len(selected), 1)
        amendment = selected[0]
        owners = read('supplemental-model.json')['canonical_task_models']
        # This retained amendment predates the nineteen source-supported additions.
        added = {'digitise-surface-geometry', 'configure-measurement-result-output',
                 'configure-plotter-output', 'configure-plot-palette', 'configure-plot-page-format',
                 'review-device-data-sharing', 'run-service-diagnostic-test',
                 'configure-gcode-check-policy', 'configure-laser-scan-parameters',
                 'configure-automatic-feed-sequence', 'configure-laser-border-output',
                 'configure-post-job-return-position', 'configure-ruida-work-speeds',
                 'configure-rotary-controller-parameters', 'configure-array-processing-option',
                 'configure-alternative-hotend-fan-detection', 'configure-extruder-ecool-mode',
                 'set-machine-lighting', 'review-consumable-inventory'}
        baseline = [row for row in owners if row['task_id'] not in added]
        self.assertEqual(len(baseline), 148)
        self.assertEqual(profile_digest(baseline), amendment['preserved_all_profile_values_sha256'])
        current_tasks = {row['id']: row for row in read('tasks.json')['tasks']}
        for before, after in zip(amendment['before']['tasks'], amendment['after']['tasks']):
            self.assertEqual(current_tasks[after['id']], after)
            self.assertEqual({k: v for k, v in before.items() if k not in ['phases', 'phase_scope_rationale']},
                             {k: v for k, v in after.items() if k not in ['phases', 'phase_scope_rationale']})
        for before, after in zip(amendment['before']['supplemental_models'], amendment['after']['supplemental_models']):
            self.assertEqual(before['profiles'], after['profiles'])
            self.assertEqual(before.get('machine_profile_overrides'), after.get('machine_profile_overrides'))
            self.assertEqual({k: v for k, v in before.items() if k not in ['phase', 'rationale']},
                             {k: v for k, v in after.items() if k not in ['phase', 'rationale']})
        current = {r['usage_task_id']: r for r in read('mapping.json')['timeline_tasks']}
        for before, after in zip(amendment['before']['timeline_mappings'], amendment['after']['timeline_mappings']):
            removed = 'emergency' if before['usage_task_id'].endswith('.safety') else 'production-reports'
            self.assertEqual(after['canonical_task_ids'], [id for id in before['canonical_task_ids'] if id != removed])
            self.assertEqual(current[after['usage_task_id']], after)
            self.assertEqual({k: v for k, v in before.items() if k not in ['canonical_task_ids', 'rationale']},
                             {k: v for k, v in after.items() if k not in ['canonical_task_ids', 'rationale']})


if __name__ == '__main__':
    unittest.main()
