"""Orchestration fixtures. Never recursively launch the authoring batch."""
from pathlib import Path
import ast
import tempfile
import unittest
from unittest.mock import patch

import authoring_checks as checks


class AuthoringChecks(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)

    def test_marker_and_isolation(self):
        with self.assertRaisesRegex(ValueError, 'marked'):
            checks.new_run(self.root)
        (self.root / '.scratch-reaper').touch()
        one, two = checks.new_run(self.root), checks.new_run(self.root)
        self.assertNotEqual(one, two)
        self.assertTrue((one / '.scratch-reaper').is_file())
        with patch.object(checks, 'ROOT', self.root):
            with self.assertRaisesRegex(ValueError, 'outside'):
                checks.new_run(one)

    def test_snapshot_addition_removal_and_same_length_edit(self):
        folder = self.root / 'screens'
        folder.mkdir()
        (folder / 'removed').write_text('before')
        (folder / 'changed').write_text('a')
        original = checks.snapshot(self.root, ['screens'])
        (folder / 'removed').rename(folder / 'added')
        (folder / 'changed').write_text('b')
        after = checks.snapshot(self.root, ['screens'])
        self.assertEqual(checks.changes(original, after),
                         ['screens/added', 'screens/changed', 'screens/removed'])

    def test_linked_inputs_are_not_followed(self):
        (self.root / 'link').symlink_to('absent')
        with self.assertRaisesRegex(ValueError, 'Linked input'):
            checks.snapshot(self.root, ['link'])

    def test_frozen_sources_do_not_follow_author_edits(self):
        page = self.root / 'screen.yaml'
        page.write_text('first')
        frozen = self.root / 'source'
        hashes = checks.snapshot(self.root, ['screen.yaml'], destination=frozen)
        page.write_text('later')
        self.assertEqual(checks.snapshot(frozen, ['screen.yaml']), hashes)
        self.assertEqual((frozen / 'screen.yaml').read_text(), 'first')

    def test_mid_copy_edit_aborts_before_execution(self):
        page = self.root / 'screen.yaml'
        page.write_text('first')
        read = checks.read_snapshot

        def edit(path, expected):
            path.write_text('later!')
            return read(path, expected)

        with patch.object(checks, 'read_snapshot', side_effect=edit):
            with self.assertRaisesRegex(ValueError, 'file changed while reading'):
                checks.snapshot(self.root, ['screen.yaml'], destination=self.root / 'source')
        self.assertFalse((self.root / 'source/screen.yaml').exists())

    def test_suite_names_do_not_collide(self):
        self.assertEqual(len(checks.SUITES), len({Path(p).stem for p in checks.SUITES}))

    def test_native_sources_used_by_pi_inventory_are_fingerprinted(self):
        source = checks.ROOT / 'tools/pi_action_inventory.py'
        values = {node.value for node in ast.walk(ast.parse(source.read_bytes()))
                  if isinstance(node, ast.Constant) and isinstance(node.value, str)
                  and node.value.startswith(('contracts/', 'native/', 'firmware/'))
                  and node.value.endswith(('.cpp', '.hpp'))}
        self.assertEqual(values, set(checks.PI_INPUTS))

    def test_incomplete_or_skipped_suite_never_qualifies(self):
        for log in ['', 'Ran 0 tests in 0s\nOK', 'Ran 4 tests in 1s\nOK (skipped=1)',
                    'Ran 3 tests in 1s\nFAILED (errors=1)']:
            with self.subTest(log=log):
                self.assertEqual(checks.suite_result(log)['outcome'], 'failed')
        self.assertEqual(checks.suite_result('Ran 1 test in 0.1s\n\nOK\n'), {'tests': 1})

    def test_checkpoint_retains_each_result_before_the_next_case(self):
        import json
        rows = [dict(name='inventory', outcome='failed'), dict(name='replay', outcome='blocked')]
        with patch.object(checks, 'emit'):
            for row in rows:
                checks.save_result(self.root, row)
        lines = (self.root / 'commands.jsonl').read_text().splitlines()
        self.assertEqual([json.loads(line) for line in lines], rows)

    def test_failed_inventory_blocks_replay_only(self):
        def simulate(run, name, args):
            return dict(name=name, outcome='failed' if name == 'components' else 'passed')
        with patch.object(checks, 'emit'):
            records = checks.batch(self.root, execute=simulate)
        self.assertEqual(records[-1]['outcome'], 'blocked')
        self.assertEqual(records[-2]['outcome'], 'blocked')
        self.assertEqual(records[-3], dict(name='pi', outcome='passed'))
        self.assertEqual(len(records), len(checks.SUITES)+6)

    def test_replay_reads_exact_producer_outputs(self):
        def simulate(run, name, args):
            return dict(name=name, outcome='passed', args=args, stdout=name+'.output')
        replay = checks.batch(self.root, execute=simulate)[-1]
        self.assertEqual(replay['args'], ['tools/inventory_evidence.py',
                                          '--components', str(self.root / 'components.output'),
                                          '--pi', str(self.root / 'pi.output')])


if __name__ == '__main__':
    unittest.main()
