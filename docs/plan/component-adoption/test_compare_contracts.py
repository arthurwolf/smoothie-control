"""Reopening a review must compare one coherent screen revision."""
from hashlib import sha256
from pathlib import Path
import unittest
from unittest.mock import patch

from compare_contracts import inspect_change
from inventory import yaml


class RevisionFacts(unittest.TestCase):
    source = b"""id: tuning
root:
  kind: number_input
  id: amount
  bindings: {value: session.amount}
  events:
    change: [{kind: set_state, scope: session, key: amount, value: {expr: screen.draft_amount}}]
variants:
  - max_width: 319
    root: {kind: text, id: reading, bindings: {text: live.reading}}
"""
    row = dict(destination='examples/tuning.yaml', before='earlier', sha256=sha256(source).hexdigest())

    def test_one_decode_supplies_every_layout_and_event(self):
        with patch.object(Path, 'read_bytes', return_value=self.source), patch.object(
            yaml, 'load', wraps=yaml.load
        ) as decode:
            facts = inspect_change(self.row, {})
        self.assertEqual(decode.call_count, 1)
        for key in ('inputs', 'observations', 'series'):
            self.assertEqual(facts[key]['sha256'], self.row['sha256'])
            self.assertEqual(len(facts[key]['layouts']), 2)
        self.assertEqual(facts['inputs']['layouts'][0]['effects'], ['set_state:amount'])
        self.assertEqual(facts['observations']['layouts'][1]['references'], ['live.reading'])
        self.assertEqual(facts['series']['writes'], {'session.amount': ['"screen.draft_amount"']})
        self.assertFalse(facts['prior_available'])

    def test_concurrent_edit_never_gets_the_reviewed_hash(self):
        for reads in ([b'changed'], [self.source, b'changed']):
            with patch.object(Path, 'read_bytes', side_effect=reads), self.assertRaisesRegex(ValueError, 'changed'):
                inspect_change(self.row, {})
