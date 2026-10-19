"""End-to-end allocation rejection checks with isolated, complete owner fixtures."""
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import allocation_pilot


class AllocationEntityKindTests(unittest.TestCase):
    def setUp(self):
        scratch = Path('/media/arthur/tmp/smoothie-panel-task-research-20261018')
        if not (scratch / '.scratch-reaper').exists():
            raise RuntimeError('Tests require the marked panel research scratch directory')
        self.temporary = tempfile.TemporaryDirectory(prefix='entity-kind-test-', dir=scratch)
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.folder = self.root / 'docs' / 'panel-task-research'
        self.folder.mkdir(parents=True)
        self.interface_id = 'fixture-controller'
        self.catalog = {'screens': [dict(interface_id=self.interface_id, screen_id=s)
                                    for s in ['start', 'middle', 'end']]}
        self.mapping = {'timeline_tasks': [], 'screen_eligibility': []}
        self.graph = {'id': self.interface_id, 'form': 'physical',
                      'sources': [{'id': 'S1', 'title': 'Fixture source'}],
                      'screens': [{'id': s, 'title': s} for s in ['start', 'middle', 'end']],
                      'transitions': [dict(id='enter', **{'from': 'start', 'to': 'middle'},
                                           conditions='', evidence=[{'source': 'S1', 'locator': 'p.1'}]),
                                      dict(id='finish', **{'from': 'middle', 'to': 'end'},
                                           conditions='', evidence=[{'source': 'S1', 'locator': 'p.2'}])]}
        self.action = {'task_id': 'fixture-task', 'action_instance_id': 'fixture-action',
                       'occurrences_per_30_days': [1, 2],
                       'active_minutes_per_occurrence': [2, 4], 'panel_fraction_range': [0.5, 1]}
        self.usage = {'corpus_reconciliation': [{'graph_id': self.interface_id,
                                               'scenario_machine_ids': ['cnc-mill']}],
                      'scenarios': [{'id': 'fixture-scenario', 'machine_id': 'cnc-mill',
                                     'user_profile_id': 'fixture-profile',
                                     'timelines': {'day-to-day': [self.action]}}]}
        self.supplemental = {'canonical_task_models': [
            {'task_id': 'fixture-task', 'machine_ids': ['cnc-mill'], 'phase': 'day-to-day',
             'basis': 'test fixture', 'profiles': {'fixture-profile':
                {'frequency': [1, 2], 'minutes': [2, 4], 'panel_fraction': [0.5, 1]}}}]}
        self.model = {'id': 'fixture-model', 'interface_id': self.interface_id,
                      'source_file': 'fixture-graph.json', 'machine_id': 'cnc-mill',
                      'usage_task_id': 'fixture-task', 'phase': 'day-to-day',
                      'route_execution_probability': 0.5, 'subtask_panel_budget_share': 0.25,
                      'configurations': [{'id': 'fixture-route', 'start_state': 'start',
                                          'edge_ids': ['enter', 'finish'],
                                          'time_shares_by_state': {'start': 0.25, 'middle': 0.25, 'end': 0.5}}]}
        self.patch = patch.object(allocation_pilot, '__file__', str(self.folder / 'allocation_pilot.py'))
        self.patch.start()
        self.addCleanup(self.patch.stop)

    def generate(self, ledger):
        self.model['owner_ledger'] = ledger
        for name, data in [('catalog.json', self.catalog), ('mapping.json', self.mapping),
                           ('usage-model.json', self.usage), ('supplemental-model.json', self.supplemental),
                           ('fixture-model.json', self.model)]:
            (self.folder / name).write_text(json.dumps(data))
        (self.root / 'fixture-graph.json').write_text(json.dumps(self.graph))
        return allocation_pilot.generate_model(self.folder / 'fixture-model.json')

    def test_held_route_preserves_assumptions_without_state_allocation(self):
        self.model['allocation_status'] = 'held-source-route'
        self.model['hold_reason'] = 'Separate destination page is not established.'
        for ledger in ['composite', 'canonical-exclusive']:
            with self.subTest(ledger=ledger):
                value = self.generate(ledger)
                self.assertEqual(value['model']['route_execution_probability'], 0.5)
                self.assertEqual(value['model']['configurations'], self.model['configurations'])
                self.assertEqual(value['configurations'], [])
                self.assertTrue(value['results'])
                for row in value['results']:
                    self.assertEqual(row['states'], [])
                    self.assertEqual(row['allocated_panel_minutes'], [0, 0])
                    self.assertEqual(row['unresolved_panel_minutes'], row['parent_panel_minutes'])
                    self.assertEqual(row['allocation_status'], 'held-source-route')

    def test_held_route_reserves_no_parent_budget(self):
        self.model['allocation_status'] = 'held-source-route'
        self.model['hold_reason'] = 'Destination identity unknown.'
        self.generate('composite')
        (self.folder / 'fixture-registry.json').write_text(json.dumps({'models': ['fixture-model.json']}))
        result = allocation_pilot.generate('fixture-registry.json')
        budget = result['parent_action_budgets'][0]
        self.assertEqual(budget['allocated_parent_fraction'], 0)
        self.assertEqual(budget['unresolved_parent_fraction'], 1)

    def test_physical_reference_rejected_at_every_route_position_in_both_ledgers(self):
        for ledger in ['composite', 'canonical-exclusive']:
            for index in range(3):
                with self.subTest(ledger=ledger, position=index):
                    self.catalog['screens'][index]['entity_kind'] = 'physical-reference'
                    with self.assertRaisesRegex(ValueError, 'Physical reference'):
                        self.generate(ledger)
                    del self.catalog['screens'][index]['entity_kind']

    def test_zero_attention_physical_transit_is_still_rejected(self):
        self.catalog['screens'][1]['entity_kind'] = 'physical-reference'
        self.model['configurations'][0]['time_shares_by_state'] = {'start': 0.5, 'middle': 0, 'end': 0.5}
        for ledger in ['composite', 'canonical-exclusive']:
            with self.subTest(ledger=ledger), self.assertRaisesRegex(ValueError, 'Physical reference'):
                self.generate(ledger)

    def test_external_surface_rejected_at_every_position_in_both_ledgers(self):
        for ledger in ['composite', 'canonical-exclusive']:
            for index in range(3):
                with self.subTest(ledger=ledger, position=index):
                    self.catalog['screens'][index]['attention_surface'] = {
                        'owner_interface_id': 'external-phone-computer', 'kind': 'external'}
                    with self.assertRaisesRegex(ValueError, 'another interface'):
                        self.generate(ledger)
                    del self.catalog['screens'][index]['attention_surface']

    def test_legitimate_desktop_same_owner_and_legacy_candidates_preserve_results(self):
        for ledger in ['composite', 'canonical-exclusive']:
            with self.subTest(ledger=ledger):
                original = self.generate(ledger)
                self.graph['form'] = 'desktop'
                self.catalog['screens'][1]['attention_surface'] = {
                    'owner_interface_id': self.interface_id, 'kind': 'desktop-controller'}
                explicit = self.generate(ledger)
                self.assertEqual(original['results'], explicit['results'])
                self.assertEqual(explicit['configurations'][0]['state_sequence'], ['start', 'middle', 'end'])
                self.assertIn('docs/panel-task-research/catalog.json', explicit['input_sha256'])
                del self.catalog['screens'][1]['attention_surface']

    def test_desktop_form_does_not_override_explicit_external_ownership(self):
        self.graph['form'] = 'desktop'
        self.catalog['screens'][2]['attention_surface'] = {'owner_interface_id': 'another-computer'}
        for ledger in ['composite', 'canonical-exclusive']:
            with self.subTest(ledger=ledger), self.assertRaisesRegex(ValueError, 'another interface'):
                self.generate(ledger)

    def test_malformed_explicit_surface_fails_closed(self):
        for value in [None, 'external', {}, {'owner_interface_id': ''}]:
            self.catalog['screens'][1]['attention_surface'] = value
            for ledger in ['composite', 'canonical-exclusive']:
                with self.subTest(value=value, ledger=ledger), self.assertRaisesRegex(ValueError, 'Invalid explicit'):
                    self.generate(ledger)

    def test_existing_machine_eligibility_still_rejects(self):
        self.mapping['screen_eligibility'] = [{'interface_id': self.interface_id,
                                             'screen_id': 'middle', 'machine_ids': ['lathe']}]
        for ledger in ['composite', 'canonical-exclusive']:
            with self.subTest(ledger=ledger), self.assertRaisesRegex(AssertionError, 'machine/module'):
                self.generate(ledger)


if __name__ == '__main__':
    unittest.main()
