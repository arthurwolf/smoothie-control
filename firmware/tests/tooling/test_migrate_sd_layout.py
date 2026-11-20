"""Tests for firmware/tools/migrate_sd_layout.py (plan Task 1.9): old card layout -> data/screens/src."""
import contextlib
import importlib.util
import io
import json
import tempfile
import unittest
from pathlib import Path

MODULE = Path(__file__).resolve().parents[2] / 'tools/migrate_sd_layout.py'
spec = importlib.util.spec_from_file_location('migrate_sd_layout', MODULE)
migrate = importlib.util.module_from_spec(spec)
spec.loader.exec_module(migrate)

PACKAGE = '''schema_version: "0.1"
package_id: "smoothie-control.cnc"
package_version: "1.0.0"
entry_screen: "home.yaml"
files:
  -
    path: "home.yaml"
    byte_length: 3
    sha256: "aa"
    media_type: "application/yaml"
- path: "odd.yaml"
title_hint: "kept"
'''


def interface(root, folder, interface_id=None):
    root.mkdir(parents=True)
    (root / 'package.yaml').write_text(PACKAGE)
    (root / 'interface.yaml').write_text(f'schema_version: "0.1"\nid: "{interface_id or folder}"\ntitle: "T"\n')
    (root / 'home.yaml').write_text('a: 1')


def card(base):
    interface(base / 'interfaces/cnc', 'cnc')
    (base / 'shared/device-v1/round-360').mkdir(parents=True)
    (base / 'shared/device-v1/round-360/menu.yaml').write_text('m: 1')
    interface(base / 'revisions/sc-0123456789abcdef', 'x', 'laser')
    interface(base / 'revisions/sc-fedcba9876543210', 'y')
    (base / 'revisions/sc-fedcba9876543210/.staging').write_text('')
    (base / 'selection.0').write_text('rev')
    (base / 'sc-platform').mkdir()
    (base / '.smoothie-screen-cache-1').mkdir()
    (base / 'config.yaml').write_text('k: v')


def tree(base):
    return sorted(str(p.relative_to(base)) for p in base.rglob('*'))


def run(argv):
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        code = migrate.main(argv)
    return code, [json.loads(line) for line in out.getvalue().splitlines() if line.strip()]


class MigrateSdLayoutTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.base = Path(self.tmp.name) / 'card'
        card(self.base)

    def tearDown(self):
        self.tmp.cleanup()

    def test_dry_run_changes_nothing(self):
        before = tree(self.base)
        texts = {p: (self.base / p).read_bytes() for p in before if (self.base / p).is_file()}
        code, lines = run([str(self.base)])
        self.assertEqual(code, 0)
        self.assertEqual(tree(self.base), before)
        for p, data in texts.items():
            self.assertEqual((self.base / p).read_bytes(), data)
        moves = [l for l in lines if l['type'] == 'progress' and l.get('action') == 'move']
        self.assertTrue(moves and all(not m['applied'] for m in moves))
        self.assertEqual(lines[-1]['type'], 'summary')
        self.assertFalse(lines[-1]['applied'])

    def test_apply_moves_interfaces_and_shared(self):
        code, lines = run([str(self.base), '--apply'])
        self.assertEqual(code, 0)
        src = self.base / 'data/screens/src'
        self.assertEqual((src / 'cnc/home.yaml').read_text(), 'a: 1')
        self.assertEqual((src / 'shared/device-v1/round-360/menu.yaml').read_text(), 'm: 1')
        self.assertTrue((src / 'imported-01234567/home.yaml').exists())
        self.assertFalse((self.base / 'interfaces/cnc').exists())
        self.assertFalse((self.base / 'shared').exists())
        self.assertEqual((self.base / 'config.yaml').read_text(), 'k: v')
        # Leftovers stay in place and are reported as safe to delete.
        for name in ('selection.0', 'sc-platform', '.smoothie-screen-cache-1'):
            self.assertTrue((self.base / name).exists())
        safe = {l['path'] for l in lines if l['type'] == 'warning' and l.get('reason') == 'safe_to_delete'}
        self.assertTrue({'selection.0', 'sc-platform', '.smoothie-screen-cache-1'} <= safe)
        self.assertEqual(lines[-1]['type'], 'summary')
        self.assertEqual(lines[-1]['moved'], 3)
        # Running again finds nothing more to move.
        code, again = run([str(self.base), '--apply'])
        self.assertEqual(code, 0)
        self.assertEqual(again[-1]['moved'], 0)

    def test_imported_revision_id_matches_folder(self):
        run([str(self.base), '--apply'])
        text = (self.base / 'data/screens/src/imported-01234567/interface.yaml').read_text()
        self.assertIn('id: "imported-01234567"', text)
        self.assertNotIn('laser', text)

    def test_incomplete_revision_with_staging_is_skipped_with_warning(self):
        code, lines = run([str(self.base), '--apply'])
        self.assertEqual(code, 0)
        self.assertTrue((self.base / 'revisions/sc-fedcba9876543210/home.yaml').exists())
        self.assertFalse((self.base / 'data/screens/src/imported-fedcba98').exists())
        self.assertTrue(any(l['type'] == 'warning' and l.get('reason') == 'incomplete_revision' for l in lines))

    def test_package_yaml_files_list_removed_other_fields_kept(self):
        run([str(self.base), '--apply'])
        text = (self.base / 'data/screens/src/cnc/package.yaml').read_text()
        self.assertNotIn('files:', text)
        self.assertNotIn('sha256', text)
        self.assertNotIn('odd.yaml', text)
        for kept in ('schema_version: "0.1"', 'package_id: "smoothie-control.cnc"', 'entry_screen: "home.yaml"', 'title_hint: "kept"'):
            self.assertIn(kept, text)

    def test_existing_target_is_never_overwritten(self):
        target = self.base / 'data/screens/src/cnc'
        target.mkdir(parents=True)
        (target / 'mine.yaml').write_text('keep')
        code, lines = run([str(self.base), '--apply'])
        self.assertEqual(code, 0)
        self.assertEqual(sorted(p.name for p in target.iterdir()), ['mine.yaml'])
        self.assertTrue((self.base / 'interfaces/cnc/home.yaml').exists())
        self.assertTrue(any(l['type'] == 'warning' and l.get('reason') == 'target_exists' for l in lines))

    def test_invalid_folder_name_is_skipped(self):
        interface(self.base / 'interfaces/Bad Name', 'bad')
        code, lines = run([str(self.base), '--apply'])
        self.assertEqual(code, 0)
        self.assertTrue((self.base / 'interfaces/Bad Name').exists())
        self.assertTrue(any(l['type'] == 'warning' and l.get('reason') == 'invalid_folder' for l in lines))

    def test_missing_root_is_an_error(self):
        code, lines = run([str(self.base / 'nope')])
        self.assertEqual(code, 2)
        self.assertEqual(lines[-1]['type'], 'error')


if __name__ == '__main__':
    unittest.main()
