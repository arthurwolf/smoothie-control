"""Keep reviewed improvements separate from missed pair reviews."""
import json
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from audit import decision_errors, pending_implementation_count, reviewed_pair_status


class PairReviewStatusTests(unittest.TestCase):
    def test_matching_screen_hash_does_not_certify_another_kind_or_implementation(self):
        filename = 'screen-matrix-evidence-test.jsonl'
        reference = 'decisions.md#test | ' + filename
        rows = [dict(destination='a.yaml', kind=kind, status=status, decision_reference=reference)
                for kind, status in [('heading', 'verified'), ('tag', 'adequate'), ('card', 'unsuitable')]]
        record = dict(destination='a.yaml', sha256='current', pair_decisions=[
            'heading|improve|Task name|Generic title|Identify routine',
            'card|not_fit|Related readings|Single action|No readings to group'])
        with TemporaryDirectory() as directory, patch('audit.LEDGER', Path(directory)):
            (Path(directory) / 'decisions.md').write_text('## Test\n')
            (Path(directory) / filename).write_text(json.dumps(record) + '\n')
            errors, diagnostics, missing = decision_errors(rows, {'a.yaml': (False, 'current')})
        self.assertEqual(missing, 2)
        self.assertEqual(diagnostics['unsupported_pair_disposition'], 2)
        self.assertEqual(errors['unproved_implementation'], 1)

    def test_pending_improvement_is_reviewed_but_not_implemented(self):
        self.assertTrue(reviewed_pair_status('pending_improvement'))
        self.assertEqual(pending_implementation_count([
            {'status': 'pending_improvement'},
            {'status': 'verified'},
            {'status': 'unreviewed'},
        ]), 1)

    def test_unreviewed_and_unknown_statuses_are_not_reviewed(self):
        self.assertFalse(reviewed_pair_status('unreviewed'))
        self.assertFalse(reviewed_pair_status('candidate_only'))


if __name__ == '__main__':
    unittest.main()
