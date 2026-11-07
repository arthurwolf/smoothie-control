"""Documented screens need not invent an attention role to remain in the corpus."""
import copy
import json
from pathlib import Path
import tempfile
import unittest
from hypothetical_states import validate_registry


class UnallocatedDocumentaryStates(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir='/media/arthur/tmp/smoothie-shared-screens-20261019', prefix='documentary-state-')
        self.addCleanup(self.temp.cleanup)
        self.folder = Path(self.temp.name)
        for name, value in {
            'catalog.json': {'screens': [{'interface_id': 'synthetic', 'screen_id': 'documentary'}]},
            'tasks.json': {'tasks': [{'id': 'task'}]},
            'supplemental-model.json': {'normalized_machine_ids': ['machine']},
        }.items():
            (self.folder / name).write_text(json.dumps(value))
        self.record = dict(interface_id='synthetic', screen_id='documentary', state_id='synthetic:documentary',
            entity_status='unresolved', attention_owner_id='synthetic', task_ids=[], source_task_ids=[],
            role=None, attention_role_weight=None, component_id=None, compatible_configuration_ids=[],
            relationship='distinct state', hold_reason='No qualified attention allocation or encounter demand.')

    def validate(self, record):
        validate_registry(self.folder, {'records': [record], 'configurations': []})

    def test_unknown_role_is_valid_for_strictly_unallocated_documentary_state(self):
        before = copy.deepcopy(self.record)
        self.validate(self.record)
        self.assertEqual(self.record, before)

    def test_unknown_role_cannot_hide_allocation_metadata(self):
        for field, value in [('task_ids', ['task']), ('source_task_ids', ['source:task']),
                             ('compatible_configuration_ids', ['world']), ('component_id', 'component'),
                             ('attention_role_weight', 2), ('hold_reason', ''), ('hold_reason', '   ')]:
            with self.subTest(field=field):
                record = {**self.record, field: value}
                with self.assertRaisesRegex(ValueError, 'Unallocated documentary'):
                    self.validate(record)

    def test_unknown_role_is_not_an_active_or_alias_state(self):
        for status in ['assumed_state', 'alias', 'physical_reference']:
            with self.subTest(status=status), self.assertRaises(ValueError):
                self.validate({**self.record, 'entity_status': status})

    def test_known_display_surface_is_still_required(self):
        for owner in [None, 'other-panel']:
            with self.subTest(owner=owner), self.assertRaisesRegex(ValueError, 'Unknown attention owner'):
                self.validate({**self.record, 'attention_owner_id': owner})

    def test_existing_unresolved_role_metadata_still_valid(self):
        self.validate({**self.record, 'role': 'read', 'attention_role_weight': 2, 'component_id': 'legacy-component'})

    def test_unknown_role_flows_to_null_result_without_numeric_zero(self):
        from hypothetical_model import _records_for_world, _project, _normalize
        configuration = dict(interface_id='synthetic', machine_id='machine',
                             configuration_id='synthetic:hold', eligible_state_ids=[])
        compiled, modelled = _records_for_world([self.record], configuration)
        self.assertEqual(modelled, {})
        context = dict(configuration=configuration, profile='profile', phase='day-to-day',
                       records=[self.record], compiled=compiled,
                       cases=[dict(case_id='reference', demand={})])
        result = _normalize(_project(context))[0]['results'][0]
        self.assertEqual(result['status'], 'unresolved')
        self.assertEqual(result['reason'], self.record['hold_reason'])
        self.assertEqual(result['attention_owner_id'], 'synthetic')
        for field in ('score', 'state_use_episodes', 'attention_minutes'):
            self.assertIsNone(result[field])


if __name__ == '__main__':
    unittest.main()
