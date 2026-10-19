"""Commissioning input failures must precede verification success and output writes."""
import copy
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.dont_write_bytecode = True
import build


class BuildInputs(unittest.TestCase):
    def setUp(self):
        self.supplemental = {'canonical_task_models': [{
            'task_id': 'optional-config', 'phase': 'setup',
            'machine_ids': ['machine-a', 'machine-b'],
            'profiles': {'prototype': {'commissioning_episode_count': [0, 1]}},
        }]}

    def test_valid_optional_count_and_effective_override(self):
        model = self.supplemental['canonical_task_models'][0]
        model['machine_profile_overrides'] = {
            'machine-b': {'prototype': {'commissioning_episode_count': [1, 2]}}}
        build.validate_commissioning_counts(self.supplemental)
        self.assertEqual(build.effective_profile(model, 'machine-b', 'prototype')
                         ['commissioning_episode_count'], [1, 2])
        self.assertEqual(model['profiles']['prototype']['commissioning_episode_count'], [0, 1])

    def test_invalid_base_and_effective_override_counts(self):
        for value in [None, [], [1], [0, 1, 2], [-1, 1], [2, 1],
                      [0, float('nan')], [0, float('inf')], ['0', 1], [False, 1]]:
            for override in [False, True]:
                with self.subTest(value=value, override=override):
                    supplemental = copy.deepcopy(self.supplemental)
                    model = supplemental['canonical_task_models'][0]
                    if override:
                        model['machine_profile_overrides'] = {
                            'machine-b': {'prototype': {'commissioning_episode_count': value}}}
                    else:
                        model['profiles']['prototype']['commissioning_episode_count'] = value
                    with self.assertRaisesRegex(AssertionError, 'commissioning count'):
                        build.validate_commissioning_counts(supplemental)

    def test_missing_count_rejected_before_verify_or_any_output_write(self):
        del self.supplemental['canonical_task_models'][0]['profiles']['prototype']['commissioning_episode_count']
        for flags in [[], ['--verify-only']]:
            with self.subTest(flags=flags), \
                    patch.object(sys, 'argv', ['build.py', *flags]), \
                    patch.object(build, 'read', side_effect=lambda name:
                                 self.supplemental if name == 'supplemental-model.json' else {}), \
                    patch.object(Path, 'write_text') as write:
                with self.assertRaisesRegex(AssertionError, 'commissioning count'):
                    build.main()
                write.assert_not_called()

    def test_incompatible_phase_rejected_before_verify_or_output_write(self):
        tasks = {'tasks': [{'id': 'optional-config', 'phases': ['maintenance']}]}
        for flags in [[], ['--verify-only']]:
            with self.subTest(flags=flags), patch.object(sys, 'argv', ['build.py', *flags]), patch.object(build, 'read', side_effect=lambda name: self.supplemental if name == 'supplemental-model.json' else tasks if name == 'tasks.json' else {}), patch.object(Path, 'write_text') as write:
                with self.assertRaisesRegex(AssertionError, 'owner phase'):
                    build.main()
                write.assert_not_called()

    def test_current_setup_profiles_validate(self):
        build.validate_commissioning_counts(build.read('supplemental-model.json'))


if __name__ == '__main__':
    unittest.main()
