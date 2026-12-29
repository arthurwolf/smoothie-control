"""Saved Pi report fixtures. No board, plugin or machine execution."""
from copy import deepcopy
import unittest

from pi_action_evidence import reconcile


def example(family):
    page = dict(family=family, page='home.yaml', group='home')
    profiles = {version: {'classification': 'unverified'} for version in ('v1', 'v2')}
    counts = {'setup_denied': 1, 'home.screens': 1, 'alias.screens': 1, 'home.set_setting': 1,
              'home.machine_request': 1, 'home.origin.button': 1, 'home.feedback_unmapped': 1,
              'home.unmapped.button': 1, 'home.no_related_text': 1}
    return [
        dict(type='setup_denied', family=family, page='home.yaml', target='alias.yaml'),
        dict(type='screen', **page, alias=None),
        dict(type='action', **page, category='set_setting', setting='units', action={'key': 'units'},
             location=['root', 'events', 'activate', 0]),
        dict(type='action', **page, category='machine_request', profiles=profiles,
             location=['root', 'events', 'activate', 1],
             request_origin='button', feedback_bindings={}, related_display_data={}),
        dict(type='screen', family=family, page='alias.yaml', alias='home.yaml', group='alias'),
        dict(type='setting_references', family=family, setting='units', occurrences=1),
        dict(type='summary', family=family, counts=counts,
             classifications={v: {'home.unverified': 1} for v in profiles}),
    ]


class PiReport(unittest.TestCase):
    def setUp(self):
        self.rows = example('cnc') + example('laser') + example('printer')

    def test_valid(self):
        result = reconcile(self.rows)
        self.assertEqual(result['families']['laser'],
                         dict(screens=2, actions=2, writes=1, denied=1, requests=1))

    def test_every_row_has_a_consumer(self):
        for index in range(len(example('cnc'))):
            with self.subTest(index=index), self.assertRaises(ValueError):
                reconcile(self.rows[:index] + self.rows[index+1:])
            with self.subTest(duplicate=index), self.assertRaises(ValueError):
                reconcile(self.rows[:index] + self.rows[index: index+1] + self.rows[index:])

    def test_correct_number_of_screens_does_not_prove_actions(self):
        for index, key, value in [(0, 'target', 'absent.yaml'), (2, 'group', 'alias'),
                                  (2, 'setting', 'speed'), (3, 'profiles', {}),
                                  (3, 'page', 'other.yaml'), (3, 'request_origin', 'timer'),
                                  (3, 'feedback_bindings', {'delivery': ['result']}),
                                  (3, 'related_display_data', {'state': ['running']}),
                                  (4, 'alias', None), (5, 'occurrences', True),
                                  (6, 'classifications', {'v2': {}})]:
            rows = deepcopy(self.rows)
            rows[index][key] = value
            with self.subTest(index=index, key=key), self.assertRaises(ValueError):
                reconcile(rows)

    def test_guidance_is_not_an_action(self):
        self.rows[6]['counts']['home.static_reading'] = 1
        self.rows.insert(2, dict(type='guidance_layout', family='cnc', page='home.yaml',
                                 group='home', category='static_reading', layout=0))
        self.assertEqual(reconcile(self.rows)['families']['cnc']['actions'], 2)
        self.rows[2]['type'] = 'action'
        with self.assertRaisesRegex(ValueError, 'invalid category'):
            reconcile(self.rows)

    def test_classification_changed_for_one_version(self):
        self.rows[3]['profiles']['v2']['classification'] = 'unknown'
        with self.assertRaisesRegex(ValueError, 'v2: mismatched'):
            reconcile(self.rows)

    def test_substituting_a_neighbour_can_preserve_all_totals(self):
        self.rows[6]['counts']['home.set_setting'] = 2
        self.rows[5]['occurrences'] = 2
        self.rows.insert(3, dict(self.rows[2], location=['root', 'events', 'activate', 2]))
        self.assertEqual(reconcile(self.rows)['families']['cnc']['writes'], 2)
        self.rows[3] = deepcopy(self.rows[2])
        with self.assertRaisesRegex(ValueError, 'duplicate location'):
            reconcile(self.rows)

    def test_malformed_location_is_not_an_index(self):
        for value in [False, 'root', [True], [-1], [{}]]:
            self.rows[2]['location'] = value
            with self.subTest(value=value), self.assertRaisesRegex(ValueError, 'invalid action location'):
                reconcile(self.rows)

    def test_complete_text_binding_case(self):
        self.rows[3]['feedback_bindings'] = {'delivery': ['result']}
        counts = self.rows[6]['counts']
        for field in ('feedback_unmapped', 'unmapped.button', 'no_related_text'):
            del counts['home.' + field]
        counts['home.feedback_text_candidate'] = 1
        self.assertEqual(reconcile(self.rows)['families']['cnc']['requests'], 1)

    def test_alias_fallback_is_not_an_action_source(self):
        self.rows.insert(5, dict(self.rows[2], page='alias.yaml', group='alias'))
        with self.assertRaisesRegex(ValueError, 'wrong screen'):
            reconcile(self.rows)

    def test_missing_family_and_post_summary_rows(self):
        with self.assertRaisesRegex(ValueError, 'Missing summaries'):
            reconcile(self.rows[:-1])
        with self.assertRaisesRegex(ValueError, 'unexpected family'):
            reconcile(self.rows + [self.rows[1]])


if __name__ == '__main__':
    unittest.main()
