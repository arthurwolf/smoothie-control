"""Data-only builds preserve publication history without changing derived data."""
import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
import build

SCRATCH = '/media/arthur/tmp/smoothie-shared-screens-20261019/wazer-phase-participation'
PARAGRAPH = '1 of 2 records currently have numeric proxies and 1 remain explicitly unscored'


class BuildPublicationModeTest(unittest.TestCase):
    def fixture(self, html):
        temporary = tempfile.TemporaryDirectory(dir=SCRATCH, prefix='build-publication-')
        self.addCleanup(temporary.cleanup)
        docs = Path(temporary.name)
        folder = docs / 'panel-task-research'
        folder.mkdir()
        (docs / 'panel-task-research.html').write_bytes(html)
        inputs = {
            'source-catalog.json': {'categories': [{'id': 'support', 'types': [{'id': 'statistics'}]}], 'screens': [], 'coverage': {'source_screens': 0}},
            'tasks.json': {'tasks': []},
            'usage-model.json': {'scenarios': [], 'corpus_reconciliation': []},
            'mapping.json': {'timeline_tasks': [], 'screen_types': [{'type_id': 'statistics'}]},
            'supplemental-model.json': {'canonical_task_models': []},
            'image-manifest.json': {},
            'classification-review-coverage.json': {},
            'hypothetical-results.json': {'input_sha256': {}, 'scopes': [
                {'scope': {'configuration_id': 'fixture'}, 'results': [], 'case_results': []}
            ]},
        }
        for name, value in inputs.items():
            (folder / name).write_text(json.dumps(value))
        return folder

    def run_build(self, folder, *options):
        with patch.object(build, 'ROOT', folder), patch('sys.argv', ['build.py', *options]), contextlib.redirect_stdout(io.StringIO()):
            build.main()

    def test_data_only_preserves_duplicate_historical_html_and_identical_data(self):
        historical = ('<article>' + PARAGRAPH + '</article>\r\n<article>' + PARAGRAPH + '</article>').encode()
        data_only = self.fixture(historical)
        default = self.fixture(PARAGRAPH.encode())
        self.run_build(data_only, '--data-only')
        self.assertEqual((data_only.parent / 'panel-task-research.html').read_bytes(), historical)
        self.run_build(default)
        for name in ('catalog.json', 'scores.json', 'allocation-audit.json', 'summary.json', 'data.js'):
            with self.subTest(name=name):
                self.assertEqual((data_only / name).read_bytes(), (default / name).read_bytes())
        chunks = list((data_only / 'hypothetical-configurations').glob('*.js'))
        self.assertEqual(len(chunks), 1)
        for chunk in chunks:
            self.assertEqual(chunk.read_bytes(), (default / 'hypothetical-configurations' / chunk.name).read_bytes())
        self.assertIn('0 of 0 records currently have numeric proxies and 0 remain explicitly unscored', (default.parent / 'panel-task-research.html').read_text())

    def test_default_missing_or_duplicate_paragraph_fails_without_html_mutation(self):
        for text in ('no coverage paragraph', PARAGRAPH + '\n' + PARAGRAPH):
            with self.subTest(text=text):
                original = text.encode()
                folder = self.fixture(original)
                with self.assertRaisesRegex(AssertionError, 'Missing unique score-coverage paragraph'):
                    self.run_build(folder)
                self.assertEqual((folder.parent / 'panel-task-research.html').read_bytes(), original)

    def test_default_updates_current_coverage_without_rewriting_historical_chapters(self):
        historical = '<details class="chapter" id="history">' + PARAGRAPH + '</details>'
        folder = self.fixture(('<p>' + PARAGRAPH + '</p>' + historical).encode())
        self.run_build(folder)
        text = (folder.parent / 'panel-task-research.html').read_text()
        self.assertTrue(text.startswith('<p>0 of 0 records currently have numeric proxies and 0 remain explicitly unscored</p>'))
        self.assertTrue(text.endswith(historical))

    def test_data_only_does_not_require_a_publication_file(self):
        folder = self.fixture(b'')
        publication = folder.parent / 'panel-task-research.html'
        publication.unlink()
        self.run_build(folder, '--data-only')
        self.assertFalse(publication.exists())
        self.assertTrue((folder / 'data.js').is_file())

    def test_unknown_options_rejected_before_output_writes(self):
        folder = self.fixture(PARAGRAPH.encode())
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as result:
            self.run_build(folder, '--unknown-mode')
        self.assertEqual(result.exception.code, 2)
        self.assertFalse((folder / 'catalog.json').exists())

    def test_separate_fluid_estimates_are_bundled_without_numerical_owners(self):
        folder = self.fixture(PARAGRAPH.encode())
        fluid = {'schema': 'fixture', 'task_entries': [{'id': 'separate-fluid-task'}]}
        (folder / 'cnc-fluid-analytical-scenarios.json').write_text(json.dumps(fluid))
        self.run_build(folder, '--data-only')
        text = (folder / 'data.js').read_text()
        data = json.loads(text.removeprefix('window.PANEL_RESEARCH = ').removesuffix(';\n'))
        self.assertEqual(data['fluid_task_scenarios'], fluid)
        self.assertEqual(data['supplemental']['canonical_task_models'], [])
        self.assertEqual(data['scores'], [])


if __name__ == '__main__':
    unittest.main()
