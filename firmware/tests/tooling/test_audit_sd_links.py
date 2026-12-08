"""Regression checks for the literal reference audit of plain interface folders (plan U9)."""
import os
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'firmware/tools'))
from audit_sd_links import audit

SCRATCH = Path(os.environ['SC_VALIDATION_SCRATCH'])


class AuditLinks(unittest.TestCase):
    def setUp(self):
        if not (SCRATCH / '.scratch-reaper').is_file():
            raise RuntimeError('SC_VALIDATION_SCRATCH must name a marked scratch directory')
        self.temp = tempfile.TemporaryDirectory(dir=SCRATCH)
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.source = self.root / 'demos/3d-printer'
        self.source.mkdir(parents=True)
        (self.root / 'examples/interface-sets').mkdir(parents=True)
        (self.root / 'examples/shared-screens/lib').mkdir(parents=True)
        (self.root / 'examples/shared-screens/lib/back.yaml').write_text('kind: back\n')
        (self.source / 'package.yaml').write_text('package_id: demo\nentry_screen: home.yaml\n')
        (self.source / 'home.yaml').write_text('kind: navigate\ntarget: next.yaml\nasset: icon.bin\n')
        (self.source / 'next.yaml').write_text('name: next\n')
        (self.source / 'icon.bin').write_bytes(b'icon')

    def errors(self, staged=None):
        events = list(audit(staged, self.root))
        return [event for event in events if event['type'] == 'error']

    def test_valid_literal_references(self):
        self.assertEqual(self.errors(), [])

    def test_interface_directory_without_manifest_is_reported(self):
        (self.root / 'examples/interface-sets/incomplete').mkdir()
        errors = self.errors()
        self.assertEqual(len(errors), 1)
        self.assertEqual(errors[0]['family'], 'incomplete')
        self.assertEqual(errors[0]['operation'], 'manifest')

    def test_dangling_interface_link_is_reported(self):
        (self.root / 'examples/interface-sets/missing').symlink_to(self.root / 'absent', target_is_directory=True)
        errors = self.errors()
        self.assertEqual(len(errors), 1)
        self.assertEqual(errors[0]['family'], 'missing')
        self.assertEqual(errors[0]['operation'], 'discover')

    def test_missing_navigation_and_asset_are_reported(self):
        (self.source / 'home.yaml').write_text('kind: navigate\ntarget: absent.yaml\nasset: absent.bin\n')
        self.assertEqual({e['kind'] for e in self.errors()}, {'navigation', 'asset'})

    def test_missing_nonliteral_and_malformed_are_errors(self):
        (self.source / 'home.yaml').write_text('kind: navigate\ntarget: [dynamic]\n')
        self.assertEqual(self.errors()[0]['error'], 'non-literal target')
        (self.source / 'home.yaml').write_text('kind: navigate\n')
        self.assertEqual(self.errors()[0]['error'], 'non-literal target')
        (self.source / 'home.yaml').write_text('invalid: [\n')
        self.assertEqual(self.errors()[0]['operation'], 'parse')

    def test_symlink_files_list_and_missing_entry_are_manifest_errors(self):
        (self.source / 'linked.yaml').symlink_to(self.source / 'home.yaml')
        self.assertEqual(self.errors()[0]['operation'], 'manifest')
        (self.source / 'linked.yaml').unlink()
        (self.source / 'package.yaml').write_text('package_id: demo\nentry_screen: home.yaml\nfiles: []\n')
        self.assertIn('metadata only', self.errors()[0]['error'])
        (self.source / 'package.yaml').write_text('package_id: demo\nentry_screen: absent.yaml\n')
        self.assertEqual(self.errors()[0]['operation'], 'manifest')

    def test_shared_targets_resolve_against_the_library_and_tooling_is_ignored(self):
        (self.source / 'next.yaml').write_text('kind: navigate\ntarget: shared/lib/back.yaml\n')
        (self.source / 'README.md').write_text('kind: navigate\ntarget: absent.yaml\n')
        self.assertEqual(self.errors(), [])
        (self.source / 'next.yaml').write_text('kind: navigate\ntarget: shared/lib/absent.yaml\n')
        self.assertEqual(self.errors()[0]['target'], 'shared/lib/absent.yaml')

    def test_shared_screens_are_checked_in_each_interface_context(self):
        (self.root / 'examples/shared-screens/lib/back.yaml').write_text('kind: navigate\ntarget: settings.yaml\n')
        errors = self.errors()
        self.assertEqual([(e['family'], e['path']) for e in errors], [('demo', 'shared/lib/back.yaml')])
        (self.source / 'settings.yaml').write_text('name: settings\n')
        self.assertEqual(self.errors(), [])

    def test_machine_library_callbacks_are_checked_only_for_transitive_consumers(self):
        library = self.root / 'examples/shared-screens/machine-v1'
        library.mkdir()
        (library / 'start.yaml').write_text('kind: navigate\ntarget: shared/machine-v1/review.yaml\n')
        (library / 'review.yaml').write_text('kind: navigate\ntarget: local-review.yaml\n')
        cnc = self.root / 'examples/interface-sets/cnc'
        cnc.mkdir()
        (cnc / 'package.yaml').write_text('package_id: cnc\nentry_screen: home.yaml\n')
        (cnc / 'home.yaml').write_text(
            'variants:\n  - root: {kind: navigate, target: shared/machine-v1/start.yaml}\n')
        self.assertEqual(
            [(e['family'], e['path'], e['target']) for e in self.errors() if 'target' in e],
            [('cnc', 'shared/machine-v1/review.yaml', 'local-review.yaml')])
        (cnc / 'local-review.yaml').write_text('kind: back\n')
        self.assertEqual(self.errors()[0]['missing'], [
            'local-review.yaml', 'shared/machine-v1/review.yaml', 'shared/machine-v1/start.yaml'])
        (cnc / 'package.yaml').write_text(
            'package_id: cnc\nentry_screen: home.yaml\n'
            'required_content: [local-review.yaml, shared/machine-v1/review.yaml, shared/machine-v1/start.yaml]\n')
        self.assertEqual(self.errors(), [])

    def test_staged_tree_is_audited_by_folder(self):
        staged = self.root / 'card'
        screens = staged / 'data/screens/src'
        (screens / 'shared/lib').mkdir(parents=True)
        (screens / 'shared/lib/back.yaml').write_text('kind: back\n')
        printer = screens / 'printer'
        printer.mkdir()
        (printer / 'package.yaml').write_text('package_id: printer\nentry_screen: home.yaml\n')
        (printer / 'home.yaml').write_text('kind: navigate\ntarget: shared/lib/back.yaml\n')
        (screens / '.incoming-x').mkdir()
        self.assertEqual(self.errors(staged), [])
        (printer / 'home.yaml').write_text('kind: navigate\ntarget: gone.yaml\n')
        self.assertEqual([e['target'] for e in self.errors(staged)], ['gone.yaml'])
        self.assertEqual(self.errors(self.root / 'not-staged')[0]['operation'], 'discover')

    def test_recursive_yaml_alias_does_not_loop(self):
        (self.source / 'home.yaml').write_text('loop: &loop\n  next: *loop\n')
        self.assertEqual(self.errors(), [])


if __name__ == '__main__':
    unittest.main()
