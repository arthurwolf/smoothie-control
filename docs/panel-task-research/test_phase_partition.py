"""Conservation and fail-closed inputs for isolated monthly phase arithmetic."""
import copy
import unittest

from phase_partition import effective_profile, monthly_phase_slices


class PhasePartitionTests(unittest.TestCase):
    def setUp(self):
        self.profile = {'frequency': [2, 20], 'minutes': [1, 3],
                        'panel_fraction': [0.5, 1],
                        'commissioning_episode_count': [0, 1]}
        self.shares = {'day-to-day': 0.75, 'debugging': 0.25}
        self.phases = ['day-to-day', 'debugging']

    def test_conserves_frequency_and_attention_at_both_endpoints(self):
        result = monthly_phase_slices(self.profile, self.shares, self.phases)
        self.assertEqual(result['root_totals']['frequency'], [2, 20])
        self.assertEqual(result['root_totals']['panel_minutes'], [1, 60])
        self.assertEqual(result['phase_slices']['day-to-day']['frequency'], [1.5, 15])
        self.assertEqual(result['phase_slices']['debugging']['panel_minutes'], [0.25, 15])
        for field in ('frequency', 'panel_minutes'):
            for endpoint in (0, 1):
                self.assertAlmostEqual(sum(row[field][endpoint] for row in result['phase_slices'].values()),
                                       result['root_totals'][field][endpoint])
        self.assertEqual(result['provenance'], 'analytical sensitivity, not measured')
        self.assertEqual(result['units'], 'per 30 calendar days')

    def test_override_applies_only_to_requested_machine_and_profile(self):
        task = {'machine_ids': ['fdm', 'laser'],
                'profiles': {'light': self.profile, 'heavy': self.profile},
                'machine_profile_overrides': {'laser': {'light': {'frequency': [1, 4]}}}}
        before = copy.deepcopy(task)
        self.assertEqual(effective_profile(task, 'laser', 'light')['frequency'], [1, 4])
        self.assertEqual(effective_profile(task, 'fdm', 'light')['frequency'], [2, 20])
        self.assertEqual(effective_profile(task, 'laser', 'heavy')['frequency'], [2, 20])
        returned = effective_profile(task, 'laser', 'light')
        returned['frequency'][0] = 99
        returned['minutes'][0] = 99
        self.assertEqual(task, before)

    def test_monthly_arithmetic_does_not_mutate_or_convert_episode_counts(self):
        before = copy.deepcopy((self.profile, self.shares, self.phases))
        result = monthly_phase_slices(self.profile, self.shares, self.phases)
        self.assertEqual((self.profile, self.shares, self.phases), before)
        result['root_totals']['frequency'][0] = 99
        self.assertEqual(self.profile['frequency'], [2, 20])
        self.assertNotIn('commissioning_episode_count', result['root_totals'])

    def test_zero_share_and_zero_panel_budget_are_valid(self):
        result = monthly_phase_slices(self.profile, {'day-to-day': 1, 'debugging': 0}, self.phases)
        self.assertEqual(result['phase_slices']['debugging']['panel_minutes'], [0, 0])
        self.profile['panel_fraction'] = [0, 0]
        result = monthly_phase_slices(self.profile, self.shares, self.phases)
        self.assertEqual(result['root_totals']['panel_minutes'], [0, 0])
        self.profile['frequency'] = [0, 0]
        self.assertEqual(monthly_phase_slices(self.profile, self.shares, self.phases)['root_totals']['frequency'], [0, 0])

    def test_rejects_invalid_intervals_for_every_monthly_field(self):
        bad = [None, [], [1], [0, 1, 2], [True, 1], [0, False],
               ['0', 1], [0, float('nan')], [0, float('inf')], [-1, 1], [2, 1]]
        for field in ('frequency', 'minutes', 'panel_fraction'):
            for value in bad:
                with self.subTest(field=field, value=value):
                    profile = {**self.profile, field: value}
                    with self.assertRaises(ValueError):
                        monthly_phase_slices(profile, self.shares, self.phases)
            profile = dict(self.profile)
            del profile[field]
            with self.assertRaises(ValueError):
                monthly_phase_slices(profile, self.shares, self.phases)
        with self.assertRaises(ValueError):
            monthly_phase_slices({**self.profile, 'panel_fraction': [0, 1.1]}, self.shares, self.phases)

    def test_rejects_overflow_in_attention_product(self):
        with self.assertRaises(ValueError):
            monthly_phase_slices({**self.profile, 'frequency': [1, 1e308], 'minutes': [1, 1e308]}, self.shares, self.phases)

    def test_finite_attention_is_not_rejected_by_intermediate_overflow(self):
        profile = {'frequency': [1e200, 1e200], 'minutes': [1e200, 1e200],
                   'panel_fraction': [1e-200, 1e-200]}
        result = monthly_phase_slices(profile, self.shares, self.phases)
        self.assertEqual(result['root_totals']['panel_minutes'], [1e200, 1e200])
        profile['panel_fraction'] = [0, 0]
        self.assertEqual(monthly_phase_slices(profile, self.shares, self.phases)
                         ['root_totals']['panel_minutes'], [0, 0])
        profile = {'frequency': [1e200, 1e200], 'minutes': [1e-200, 1e-200],
                   'panel_fraction': [1e-200, 1e-200]}
        value = monthly_phase_slices(profile, self.shares, self.phases)['root_totals']['panel_minutes'][0]
        self.assertGreater(value, 0)
        self.assertAlmostEqual(value / 1e-200, 1)

    def test_rejects_missing_extra_setup_or_unknown_phases(self):
        for phases, shares in [([], {}), (self.phases, {'day-to-day': 1}),
                               (['day-to-day'], self.shares),
                               (['setup'], {'setup': 1}),
                               (['setup', 'maintenance'], {'setup': 0, 'maintenance': 1}),
                               (['other'], {'other': 1}),
                               (['debugging', 'debugging'], {'debugging': 1}),
                               ('debugging', {'debugging': 1})]:
            with self.subTest(phases=phases, shares=shares), self.assertRaises(ValueError):
                monthly_phase_slices(self.profile, shares, phases)

    def test_rejects_invalid_share_values_and_bad_sum(self):
        for value in (True, '0.25', -0.25, float('nan'), float('inf'), 0.5):
            with self.subTest(value=value), self.assertRaises(ValueError):
                monthly_phase_slices(self.profile, {'day-to-day': 0.75, 'debugging': value}, self.phases)
        result = monthly_phase_slices(self.profile, {'day-to-day': 1 - 1e-13, 'debugging': 0}, self.phases)
        self.assertEqual(result['phase_slices']['debugging']['frequency'], [0, 0])

    def test_rejects_invalid_override_maps_and_unknown_identifiers(self):
        task = {'machine_ids': ['fdm'], 'profiles': {'light': self.profile}}
        for overrides in (None, [], {'unknown': {}}, {'fdm': []},
                          {'fdm': {'unknown': {}}}, {'fdm': {'light': None}}):
            with self.subTest(overrides=overrides), self.assertRaises(ValueError):
                effective_profile({**task, 'machine_profile_overrides': overrides}, 'fdm', 'light')
        for machine, profile in [('unknown', 'light'), ('fdm', 'unknown')]:
            with self.assertRaises(ValueError):
                effective_profile(task, machine, profile)
        for malformed in ({}, {'machine_ids': ['fdm'], 'profiles': []},
                          {'machine_ids': ['fdm'], 'profiles': {'light': None}}):
            with self.assertRaises(ValueError):
                effective_profile(malformed, 'fdm', 'light')


if __name__ == '__main__':
    unittest.main()
