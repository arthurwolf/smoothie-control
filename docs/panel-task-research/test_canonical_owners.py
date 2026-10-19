"""Canonical estimates stay in a separate, non-additive task ledger."""
import copy
import json
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
from canonical_owners import resolve_scenarios


class CanonicalOwners(unittest.TestCase):
    def setUp(self):
        folder = Path(__file__).resolve().parent
        self.usage, self.supplemental, self.mapping = [
            json.loads((folder / name).read_text()) for name in
            ['usage-model.json', 'supplemental-model.json', 'mapping.json']]
        self.model = {'owner_ledger': 'canonical-exclusive', 'usage_task_id': 'edit-program',
                      'machine_id': 'cnc-mill', 'phase': 'day-to-day'}

    def test_exact_profiles_preserve_existing_budgets_with_distinct_ids(self):
        results = resolve_scenarios(self.model, self.usage, self.supplemental, self.mapping)
        task = next(row for row in self.supplemental['canonical_task_models'] if row['task_id'] == 'edit-program')
        original_ids = {row['action_instance_id'] for scenario in self.usage['scenarios']
                        for actions in scenario['timelines'].values() for row in actions}
        self.assertEqual(len(results), 3)
        for scenario in results:
            row = scenario['timelines']['day-to-day'][0]
            profile = task['profiles'][scenario['user_profile_id']]
            self.assertEqual(row['occurrences_per_30_days'], profile['frequency'])
            self.assertEqual(row['active_minutes_per_occurrence'], profile['minutes'])
            self.assertEqual(row['panel_fraction_range'], profile['panel_fraction'])
            self.assertNotIn(row['action_instance_id'], original_ids)
            self.assertTrue(scenario['id'].startswith('canonical-exclusive:'))
            self.assertEqual(row['aggregation_rule'], 'Never add to composite timeline budgets')

    def test_machine_override_changes_only_target_profile_without_mutating_inputs(self):
        supplemental = copy.deepcopy(self.supplemental)
        task = next(row for row in supplemental['canonical_task_models'] if row['task_id'] == 'edit-program')
        task['machine_profile_overrides'] = {'cnc-mill': {'occasional': {'frequency': [2, 3]}}}
        before = copy.deepcopy(supplemental)
        results = resolve_scenarios(self.model, self.usage, supplemental, self.mapping)
        for scenario in results:
            profile_id = scenario['user_profile_id']
            row = scenario['timelines']['day-to-day'][0]
            expected = [2, 3] if profile_id == 'occasional' else task['profiles'][profile_id]['frequency']
            self.assertEqual(row['occurrences_per_30_days'], expected)
            self.assertEqual(row['active_minutes_per_occurrence'], task['profiles'][profile_id]['minutes'])
        self.assertEqual(supplemental, before)

    def test_task_already_named_in_composite_mapping_is_rejected(self):
        mapping = copy.deepcopy(self.mapping)
        mapping['timeline_tasks'][0]['canonical_task_ids'].append('edit-program')
        with self.assertRaisesRegex(AssertionError, 'already represented'):
            resolve_scenarios(self.model, self.usage, self.supplemental, mapping)

    def test_wrong_phase_or_machine_is_rejected(self):
        for field, value in [('phase', 'setup'), ('machine_id', 'not-a-machine')]:
            with self.subTest(field=field), self.assertRaises(AssertionError):
                resolve_scenarios({**self.model, field: value}, self.usage, self.supplemental, self.mapping)

    def test_duplicate_supplemental_owner_is_rejected(self):
        supplemental = copy.deepcopy(self.supplemental)
        supplemental['canonical_task_models'].append(next(row for row in supplemental['canonical_task_models'] if row['task_id'] == 'edit-program'))
        with self.assertRaisesRegex(AssertionError, 'exactly one supplemental owner'):
            resolve_scenarios(self.model, self.usage, supplemental, self.mapping)

    def test_setup_uses_commissioning_counts(self):
        model = {**self.model, 'usage_task_id': 'site-check', 'phase': 'setup'}
        mapping = copy.deepcopy(self.mapping)
        for row in mapping['timeline_tasks']:
            row['canonical_task_ids'] = [task for task in row['canonical_task_ids'] if task != 'site-check']
        for scenario in resolve_scenarios(model, self.usage, self.supplemental, mapping):
            row = scenario['timelines']['setup'][0]
            self.assertEqual(row['occurrences_per_30_days'], [0, 0])
            self.assertEqual(row['occurrences_per_commissioning_episode'], [1, 1])

    def test_monthly_configuration_cadence_cannot_become_setup_episode(self):
        model = {**self.model, 'usage_task_id': 'network-address', 'phase': 'setup'}
        supplemental = copy.deepcopy(self.supplemental)
        for task in supplemental['canonical_task_models']:
            if task['task_id'] == 'network-address':
                for profile in task['profiles'].values():
                    profile.pop('commissioning_episode_count', None)
        with self.assertRaisesRegex(AssertionError, 'lacks commissioning count'):
            resolve_scenarios(model, self.usage, supplemental, self.mapping)

    def test_unknown_profile_and_ledger_are_rejected(self):
        usage = copy.deepcopy(self.usage)
        next(row for row in usage['scenarios'] if row['machine_id'] == 'cnc-mill')['user_profile_id'] = 'unknown'
        with self.assertRaisesRegex(AssertionError, 'Unknown canonical workload profile'):
            resolve_scenarios(self.model, usage, self.supplemental, self.mapping)
        with self.assertRaises(AssertionError):
            resolve_scenarios({**self.model, 'owner_ledger': 'unknown'}, self.usage, self.supplemental, self.mapping)

    def test_canonical_registry_cannot_enter_composite_generation(self):
        import allocation_pilot
        with self.assertRaisesRegex(AssertionError, 'Do not mix allocation ledgers'):
            allocation_pilot.generate('canonical-allocation-registry.json')

    def test_shared_canonical_owner_cannot_exceed_parent_budget(self):
        import allocation_pilot

        def oversized(path):
            return {'model': {
                'id': path.stem, 'owner_ledger': 'canonical-exclusive',
                'interface_id': 'cnc-bridgeport-dx32-1993', 'machine_id': 'cnc-mill',
                'phase': 'day-to-day', 'usage_task_id': 'edit-program',
                'route_execution_probability': 1, 'subtask_panel_budget_share': 0.6,
                'subtask_partition_assumption': 'Deliberately excessive regression fixture',
            }}

        with patch.object(allocation_pilot, 'generate_model', oversized):
            with self.assertRaisesRegex(AssertionError, 'Parent action overallocated'):
                allocation_pilot.generate('canonical-allocation-registry.json', 'canonical-exclusive')


if __name__ == '__main__':
    unittest.main()
