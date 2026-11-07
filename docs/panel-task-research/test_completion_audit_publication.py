"""Regenerating audit data must not rewrite the historical publication."""
import contextlib
import io
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import completion_audit

SCRATCH = os.environ.get(
    'NI_BUILD_OUTPUT',
    '/media/arthur/tmp/smoothie-shared-screens-20261019/objective-reconciliation-20261023/prusa-belt-facet',
)


class CompletionAuditPublicationTests(unittest.TestCase):
    def fixture(self):
        temporary = tempfile.TemporaryDirectory(dir=SCRATCH, prefix='audit-publication-')
        self.addCleanup(temporary.cleanup)
        docs = Path(temporary.name)
        folder = docs / 'panel-task-research'
        folder.mkdir()
        return folder

    def run_audit(self, folder, *arguments):
        result = {'requirements': [], 'families_without_any_individual_route_allocation': []}
        with patch.object(completion_audit, '__file__', str(folder / 'completion_audit.py')), \
                patch.object(completion_audit, 'generate', return_value=result), \
                patch.object(completion_audit, 'render', return_value='<p>Current audit</p>'), \
                patch('sys.argv', ['completion_audit.py', *arguments]), \
                contextlib.redirect_stdout(io.StringIO()):
            completion_audit.main()
        return result

    def test_data_only_preserves_historical_html_bytes_and_updates_json(self):
        folder = self.fixture()
        publication = folder.parent / 'panel-task-research.html'
        historical = b'<article>Old audit\r\n</article>\n<article>Another old audit</article>'
        publication.write_bytes(historical)
        (folder / 'completion-audit.json').write_text('{"old":true}')
        expected = self.run_audit(folder, '--data-only')
        self.assertEqual(publication.read_bytes(), historical)
        self.assertEqual(json.loads((folder / 'completion-audit.json').read_text()), expected)

    def test_data_only_does_not_require_a_publication(self):
        folder = self.fixture()
        self.run_audit(folder, '--data-only')
        self.assertFalse((folder.parent / 'panel-task-research.html').exists())
        self.assertTrue((folder / 'completion-audit.json').exists())

    def test_publication_updates_only_live_audit_and_preserves_archive_snapshots(self):
        folder = self.fixture()
        publication = folder.parent / 'panel-task-research.html'
        historical = ('<!-- completion-audit:start --><p>Live audit</p><!-- completion-audit:end -->'
                      '<details>Archived <!-- completion-audit:start --><p>Old audit</p>'
                      '<!-- completion-audit:end --></details>')
        publication.write_text(historical)
        self.run_audit(folder)
        self.assertEqual(publication.read_text(),
                         '<p>Current audit</p><details>Archived <!-- completion-audit:start -->'
                         '<p>Old audit</p><!-- completion-audit:end --></details>')

    def test_verification_and_regeneration_modes_are_mutually_exclusive(self):
        folder = self.fixture()
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as stopped:
            self.run_audit(folder, '--data-only', '--verify-only')
        self.assertEqual(stopped.exception.code, 2)
        self.assertFalse((folder / 'completion-audit.json').exists())


if __name__ == '__main__':
    unittest.main()
