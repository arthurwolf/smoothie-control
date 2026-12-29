import unittest
from pathlib import Path

from matched_views import compare, frame_key, match_environment


class MatchedViews(unittest.TestCase):
    def setUp(self):
        self.path = 'examples/shared-screens/job.yaml'
        self.case = dict(host='examples/interface-sets/printer', destination=self.path,
                         parameters=dict(axis='z', mode='move'))
        self.jobs = dict(cases=[self.case], presets=[['bar', '640', '172', 'rect']],
                         bundle='engine', capture_inputs='fixture')
        self.key = frame_key(self.jobs, 0, 0)
        self.first = dict(source='old', sha256='image-one', viewport=dict(density=1), issues=[])
        self.last = dict(self.first, source='new', sha256='image-two')

    def pair(self, key, last):
        return list(compare({self.key: (Path('before'), self.first)}, {key: (Path('after'), last)},
                            {self.path: 'old'}, {self.path: 'new'}))

    def test_equal_arguments_ignore_field_order_but_not_their_values(self):
        case = dict(self.case, parameters=dict(mode='move', axis='z'))
        key = frame_key(dict(self.jobs, cases=[case]), 0, 0)
        self.assertEqual(self.pair(key, self.last)[0]['status'], 'needs-inspection')
        for change in [dict(host='laser'), dict(parameters=dict(axis='x', mode='move'))]:
            key = frame_key(dict(self.jobs, cases=[dict(case, **change)]), 0, 0)
            self.assertCountEqual([row['status'] for row in self.pair(key, self.last)],
                                  ['missing-before', 'missing-after'])

    def test_same_pixels_and_unsupported_geometry_do_not_count(self):
        last = dict(self.last, sha256=self.first['sha256'])
        self.assertEqual(self.pair(self.key, last)[0]['status'], 'unchanged-image')
        self.key = ('examples/interface-sets/universal-large', *self.key[1:])
        self.assertEqual(self.pair(self.key, self.last)[0]['status'], 'unsupported-size')

    def test_changed_sources_density_or_fixture_block_matching(self):
        for patch in [dict(source='stale'), dict(viewport=dict(density=2))]:
            with self.assertRaises(ValueError):
                self.pair(self.key, dict(self.last, **patch))
        for patch in [dict(bundle='older'), dict(capture_inputs=None), dict(capture_inputs='dark')]:
            with self.assertRaises(ValueError):
                match_environment(self.jobs, dict(self.jobs, **patch))
