import unittest

from simulation_results import parse, reconcile


class SimulationEvidence(unittest.TestCase):
    a = 'packages/core/src/test/096-devices.test.ts'
    b = 'packages/core/src/test/247-outputs.test.ts'

    def test_summary_does_not_assign_every_failure_to_the_last_file(self):
        cases = parse([self.a + ':', '(fail) fan 2 [15.32ms]', self.b + ':',
                       '(pass) fan 2 [1.01s]', '1 test failed:', '(fail) fan 2 [15.32ms]',
                       ' 1 pass', ' 1 fail'])
        self.assertEqual(cases, {(self.a, 'fan 2'): ['fail'], (self.b, 'fan 2'): ['pass']})

    def test_truncated_or_mismatched_results_are_not_a_success(self):
        for footer in [[], [' 1 pass', ' 1 fail'], [' 0 pass', ' 0 fail']]:
            with self.assertRaisesRegex(ValueError, 'Incomplete'):
                parse([self.a + ':', '(pass) heater', *footer])

    def test_filtered_cases_and_duplicate_titles_stay_open(self):
        previous = [dict(source=self.a, case='heater')] * 2 + [dict(source=self.b, case='switch')]
        for observed, status in [(['pass'], 'unobserved'), (['pass', 'fail'], 'failed'),
                                 (['pass', 'pass'], 'passed-in-log')]:
            rows = list(reconcile(previous, {(self.a, 'heater'): observed, (self.b, 'fan'): ['fail']}))
            self.assertEqual([r['status'] for r in rows], [status, 'failed', 'unobserved'])
