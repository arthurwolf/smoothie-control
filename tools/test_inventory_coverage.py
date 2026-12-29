"""Synthetic full inventory with two families sharing one variant-only control."""
from copy import deepcopy
import unittest

from inventory_coverage import reconcile


class CoverageReconciliation(unittest.TestCase):
    def setUp(self):
        path = 'shared/status.yaml'
        families = ['laser', 'mill']
        self.site = dict(type='component_site', file='examples/shared-screens/status.yaml',
                         selector='variants[0].root', kind='text', source=path, families=families,
                         entry_paths={'laser': None, 'mill': None}, layout='variant:1')
        self.used = dict(type='component', kind='text', bodies=1, sources=[path],
                         families=families, variant_only=[path])
        self.unused = dict(type='component', kind='gauge', bodies=0, sources=[],
                           families=[], variant_only=[])
        self.groups = [dict(type='component_family', kind='text', family=family,
                            bodies=1, layouts={path: ['variant:1']}) for family in families]
        self.summary = dict(type='summary', registered=2, components=1, unused=['gauge'],
                            local=2, matched_sites=1, located_kind='text')
        self.rows = [dict(type='result', family=family, bodies=1) for family in families]
        self.rows.extend([self.site, self.used, self.unused, *self.groups, self.summary])

    def test_shared_body_counts_once(self):
        self.assertEqual(reconcile(self.rows), dict(type='summary', registered=2, used=1,
                         families=2, family_rows=2, located_kind='text', sites=1,
                         source_layouts=1, unused=['gauge']))

    def test_two_controls_in_one_layout(self):
        self.rows.insert(2, dict(self.site, selector='variants[0].root.children[0]'))
        self.summary['matched_sites'] = 2
        result = reconcile(self.rows)
        self.assertEqual((result['sites'], result['source_layouts']), (2, 1))

    def test_zero_sites_requires_an_unused_kind(self):
        self.rows.remove(self.site)
        self.summary['matched_sites'] = 0
        with self.assertRaisesRegex(ValueError, 'inconsistent site layouts'):
            reconcile(self.rows)
        self.summary['located_kind'] = 'gauge'
        self.assertEqual(reconcile(self.rows)['sites'], 0)

    def test_duplicate_rows_and_missing_summary(self):
        for row in self.rows[:-1]:
            with self.subTest(row=row['type']), self.assertRaisesRegex(ValueError, 'Duplicate'):
                reconcile([row, *self.rows])
        with self.assertRaisesRegex(ValueError, 'Incomplete'):
            reconcile(self.rows[:-1])
        with self.assertRaisesRegex(ValueError, 'after coverage summary'):
            reconcile(self.rows + [self.used])

    def test_independent_edits_to_the_saved_report_are_detected(self):
        for row, field, value in [
            (self.site, 'families', ['laser']), (self.site, 'entry_paths', {}),
            (self.site, 'layout', 'base'), (self.site, 'kind', 'gauge'),
            (self.site, 'file', 'other.yaml'), (self.site, 'selector', 'variants[1].root'),
            (self.site, 'selector', 'root.events'), (self.rows[0], 'bodies', True),
            (self.used, 'variant_only', []), (self.used, 'bodies', 2),
            (self.used, 'sources', []), (self.used, 'families', ['mill']),
            (self.groups[0], 'bodies', True), (self.groups[0], 'family', 'other'),
            (self.summary, 'registered', 1), (self.summary, 'unused', []),
            (self.summary, 'matched_sites', 2), (self.summary, 'components', 2),
            (self.summary, 'local', 1), (self.summary, 'located_kind', 'unknown'),
        ]:
            rows = deepcopy(self.rows)
            rows[self.rows.index(row)][field] = value
            with self.subTest(field=field, value=value), self.assertRaises(ValueError):
                reconcile(rows)

    def test_order_and_shared_source_conflicts(self):
        for labels in [[], ['base'], ['variant:0'], ['variant:2', 'base'], ['base', 'base']]:
            self.groups[0]['layouts']['shared/status.yaml'] = labels
            with self.subTest(labels=labels), self.assertRaises(ValueError):
                reconcile(self.rows)


if __name__ == '__main__':
    unittest.main()
