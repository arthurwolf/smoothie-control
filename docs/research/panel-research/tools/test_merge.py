"""Regression coverage for graph projection without inventing coverage reviews."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class ExplorerMergeTests(unittest.TestCase):
    def test_unreviewed_graph_is_discovered_and_blocked_record_is_preserved(self):
        scratch = os.environ.get('PANEL_MERGE_TEST_SCRATCH')
        self.assertIsNotNone(scratch, 'Set PANEL_MERGE_TEST_SCRATCH to a marked scratch directory')
        with tempfile.TemporaryDirectory(dir=scratch) as temp:
            root = Path(temp)
            for folder in ('tools', 'data', 'fragments/coverage', 'fragments/inventory'):
                (root / folder).mkdir(parents=True)
            shutil.copy2(Path(__file__).with_name('merge.ts'), root / 'tools/merge.ts')
            graph = {'id': 'unreviewed', 'title': 'Unreviewed panel', 'machine_type': 'other-cnc',
                     'form': 'physical', 'identity': {'era': 'unknown'}, 'initial_screen': 'home',
                     'sources': [{'id': 'S1'}], 'screens': [{'id': 'home', 'image': {'type': 'missing'},
                     'evidence': [{'source': 'S1', 'locator': 'p.1'}]}], 'transitions': []}
            (root / 'data/unreviewed.json').write_text(json.dumps(graph))
            blocked = {'id': 'blocked', 'status': 'blocked', 'screens': 0, 'transitions': 0,
                       'blockers': ['No permitted source'], 'next_steps': ['Retain uncertainty']}
            (root / 'fragments/coverage/blocked.json').write_text(json.dumps(blocked))
            (root / 'inventory.json').write_text('["retained inventory"]')
            run = subprocess.run(['bun', str(root / 'tools/merge.ts'), '--explorer-only'],
                                 capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
            coverage = json.loads((root / 'coverage.json').read_text())
            rows = {row['id']: row for row in coverage['interfaces']}
            self.assertEqual(rows['blocked'], blocked)
            self.assertEqual(rows['unreviewed']['status'], 'discovered')
            self.assertEqual(rows['unreviewed']['visual_status'], 'some-missing')
            self.assertIn('coverage fragment', ' '.join(rows['unreviewed']['blockers']))
            self.assertEqual(coverage['counts'], {'interfaces': 2, 'complete': 0, 'partial': 0,
                                                  'blocked': 1, 'discovered': 1})
            self.assertEqual(json.loads((root / 'data/index.json').read_text())[0]['status'], 'discovered')
            text = (root / 'data/bundle.js').read_text()
            bundle = json.loads(text.removeprefix('window.PANEL_DATA=').removesuffix(';\n'))
            self.assertEqual(bundle['graphs'], [graph])
            self.assertEqual(bundle['counts'], coverage['counts'])
            self.assertEqual((root / 'inventory.json').read_text(), '["retained inventory"]')


if __name__ == '__main__':
    unittest.main()
