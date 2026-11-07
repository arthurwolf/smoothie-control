"""Research-only exclusive ownership and conserved phase expectations."""
import json
import unittest
from pathlib import Path
from unittest.mock import patch
from hypothetical_owners import resolve_hypothetical_owners


class HypotheticalOwnerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.result = resolve_hypothetical_owners(Path(__file__).parent)

    def test_every_canonical_id_and_context_has_a_decision(self):
        self.assertEqual(183, self.result['summary']['canonical_task_count'])
        decisions = self.result['decisions']
        keys = [(d['task_id'], d['machine_id'], d['profile_id'], d['phase']) for d in decisions]
        self.assertEqual(len(keys), len(set(keys)))
        self.assertEqual(183 * 14 * 3 * 4, len(keys))

    def test_registered_unknown_fluid_tasks_never_create_numeric_episodes(self):
        root = Path(__file__).parent
        tasks = json.loads((root / 'tasks.json').read_text())['tasks']
        held = {task['id'] for task in tasks if task.get('usage_model_status') == 'unknown'}
        self.assertEqual(16, len(held))
        decisions = [row for row in self.result['decisions'] if row['task_id'] in held]
        self.assertEqual(16 * 14 * 3 * 4, len(decisions))
        self.assertEqual({'held-unknown'}, {row['disposition'] for row in decisions})
        self.assertFalse(any(row['task_id'] in held for row in self.result['episodes']))
        for row in decisions:
            self.assertFalse({'frequency', 'active_minutes', 'panel_fraction'} & row.keys())

    def test_source_specific_holds_preserve_unknown_applicability(self):
        held = {'configure-alternative-hotend-fan-detection', 'configure-extruder-ecool-mode'}
        decisions = [row for row in self.result['decisions'] if row['task_id'] in held]
        self.assertEqual(336, len(decisions))
        self.assertEqual({'held-unknown'}, {row['disposition'] for row in decisions})
        self.assertFalse(any(row['task_id'] in held for row in self.result['episodes']))

    def test_lighting_inventory_remain_unknown_without_numeric_templates(self):
        held = {'set-machine-lighting', 'review-consumable-inventory'}
        decisions = [row for row in self.result['decisions'] if row['task_id'] in held]
        self.assertEqual(336, len(decisions))
        self.assertEqual({'held-unknown'}, {row['disposition'] for row in decisions})
        self.assertFalse(any(row['task_id'] in held for row in self.result['episodes']))
        root = Path(__file__).parent
        models = json.loads((root / 'supplemental-model.json').read_text())['canonical_task_models']
        for row in models:
            if row['task_id'] not in held:
                continue
            self.assertEqual([], row['machine_ids'])
            self.assertEqual({}, row['profiles'])
            self.assertIsNone(row['empirical_demand'])
            for field in ('frequency_status', 'duration_status', 'population_prevalence_status', 'generic_applicability_status'):
                self.assertEqual('unknown', row[field])

    def test_horizons_physical_and_emergency(self):
        for row in self.result['episodes']:
            self.assertEqual(3, len(row['frequency']))
            if row['phase'] == 'setup':
                self.assertEqual('commissioning_episode', row['horizon_unit'])
            if row['task_id'] in ('site-check', 'cam-prepare', 'emergency'):
                self.assertEqual([0, 0, 0], row['panel_fraction'])
            if row['task_id'] == 'emergency':
                self.assertEqual([0, 0, 0], row['frequency'])

    def test_recurring_phase_reference_and_simplex_conserve(self):
        roots = {}
        for row in self.result['episodes']:
            if row['horizon_unit'] == 'day':
                roots.setdefault(row['recurring_root_id'], []).append(row)
        self.assertTrue(roots)
        for rows in roots.values():
            root = rows[0]['root_frequency']
            for index in range(3):
                self.assertAlmostEqual(root[index], sum(r['frequency'][index] for r in rows))
            for variant in rows[0]['phase_simplex_vertices']:
                self.assertEqual(1, sum(variant.values()))

    def test_effective_machine_overrides_survive_exclusive_compilation(self):
        folder = Path(__file__).parent
        source = json.loads((folder / 'supplemental-model.json').read_text())
        owners = json.loads((folder / 'hypothetical-owner-decisions.json').read_text())
        scales = {row['task_id']: row['duration_scale'] for row in owners['tasks']}
        found = 0
        for task in source['canonical_task_models']:
            for machine, profiles in task.get('machine_profile_overrides', {}).items():
                for profile, override in profiles.items():
                    if 'minutes' not in override:
                        continue
                    row = next(row for row in self.result['episodes']
                               if row['task_id'] == task['task_id']
                               and row['machine_id'] == machine
                               and row['profile_id'] == profile)
                    self.assertEqual(override['minutes'][0] * scales[task['task_id']], row['active_minutes'][0])
                    found += 1
        self.assertGreater(found, 0)

    def _reject_mutated_input(self, filename, mutate, message):
        folder = Path(__file__).parent
        payloads = {name: (folder / name).read_text() for name in (
            'tasks.json', 'supplemental-model.json',
            'hypothetical-owner-decisions.json', 'hypothetical-phase-policy.json')}
        changed = json.loads(payloads[filename])
        mutate(changed)
        payloads[filename] = json.dumps(changed)
        with patch.object(Path, 'read_text', lambda path: payloads[path.name]):
            with self.assertRaisesRegex(ValueError, message):
                resolve_hypothetical_owners(folder)

    def test_setup_only_counts_reject_bool_and_nonfinite(self):
        for value in (True, float('inf'), float('nan')):
            with self.subTest(value=value):
                def mutate(source):
                    task = next(row for row in source['canonical_task_models']
                                if row['task_id'] == 'site-check')
                    task['profiles']['occasional']['commissioning_episode_count'] = [value, value]
                self._reject_mutated_input('supplemental-model.json', mutate, 'interval')

    def test_duplicate_supplemental_ids_rejected(self):
        self._reject_mutated_input(
            'supplemental-model.json',
            lambda source: source['canonical_task_models'].append(source['canonical_task_models'][0]),
            'Duplicate supplemental')

    def test_duration_scale_rejects_bool_nonfinite_and_nonpositive(self):
        for value in (True, float('inf'), float('nan'), 0, -1):
            with self.subTest(value=value):
                self._reject_mutated_input(
                    'hypothetical-owner-decisions.json',
                    lambda registry: registry['tasks'][0].update(duration_scale=value),
                    'duration_scale')

    def test_setup_and_model_overrides_are_explicit(self):
        self.assertGreater(self.result['summary']['authored_commissioning_root_count'], 0)
        self.assertEqual('canonical-only-replacement', self.result['phase_policy']['ledger_mode'])
        self.assertTrue(all(d['semantic_boundary'] for d in self.result['decisions']))


if __name__ == '__main__':
    unittest.main()
