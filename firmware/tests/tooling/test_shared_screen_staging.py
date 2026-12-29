"""SD staging copies plain interface folders and one physical shared library (plan section 3.1, U9)."""
import importlib.util
import io
import json
import os
import struct
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from unittest.mock import patch
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location('build_sd_content', ROOT / 'firmware/tools/build_sd_content.py')
stager = importlib.util.module_from_spec(spec)
spec.loader.exec_module(stager)
SCRATCH = Path(os.environ.get('SC_VALIDATION_SCRATCH', '/media/arthur/tmp/smoothie-shared-screen-tests'))


def framed_font(size):
    # Two empty glyphs and two non-overlapping maps form a small valid fixture.
    head = bytearray(40)
    struct.pack_into('<IH', head, 0, 1, 4)
    struct.pack_into('<H', head, 6, size)
    head[26:35] = bytes((1, 1, 1, 4, 8, 8, 16, 0, 0))
    def table(name, payload):
        return struct.pack('<I4s', len(payload) + 8, name) + payload
    cmap = (struct.pack('<I', 2) + struct.pack('<IIHHHBB', 0, 32, 1, 1, 0, 2, 0)
            + struct.pack('<IIHHHBB', 44, 128, 1, 1, 1, 1, 0) + struct.pack('<HH', 0, 0))
    loca = struct.pack('<III', 2, 8, 14)
    glyf = bytes(12)
    kern = struct.pack('<B3xHBB', 3, 2, 1, 1) + bytes(5)
    return (table(b'head', head) + table(b'cmap', cmap) + table(b'loca', loca)
            + table(b'glyf', glyf) + table(b'kern', kern))


class SharedScreenStaging(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if 'SC_VALIDATION_SCRATCH' not in os.environ:
            if not Path('/media/arthur/tmp').is_mount():
                raise RuntimeError('Scratch disk is not mounted; set SC_VALIDATION_SCRATCH to a marked scratch directory')
            SCRATCH.mkdir(exist_ok=True)
            (SCRATCH / '.scratch-reaper').touch()
        if not SCRATCH.is_dir() or not (SCRATCH / '.scratch-reaper').is_file():
            raise RuntimeError('SC_VALIDATION_SCRATCH must name an existing marked scratch directory')

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir=SCRATCH)
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.relative = 'device-v1/responsive/wifi.yaml'
        # These trees hold placeholder YAML; pack compilation is covered by test_build_sd_content.py.
        compile_packs = patch.object(stager, 'compile_packs', return_value={'compiled': 0, 'failed': 0})
        compile_packs.start()
        self.addCleanup(compile_packs.stop)

    def interface(self, folder, identifier, extra=None):
        """Write a minimal valid interface folder: metadata only, no files list."""
        folder.mkdir(parents=True)
        (folder / 'package.yaml').write_text('schema_version: "0.1"\npackage_id: ' + identifier
                                             + '\npackage_version: "1"\nentry_screen: home.yaml\n')
        (folder / 'interface.yaml').write_text('schema_version: "0.1"\nid: ' + identifier + '\n')
        (folder / 'home.yaml').write_text('id: home\n')
        for name, data in (extra or {}).items():
            (folder / name).parent.mkdir(parents=True, exist_ok=True)
            (folder / name).write_bytes(data)
        return folder

    def tree(self, families=()):
        """A repository-shaped tree with the demo, families and a shared library; returns the font folder."""
        self.interface(self.root / 'demos/3d-printer', 'demo')
        (self.root / 'examples/interface-sets').mkdir(parents=True)
        for name in families:
            self.interface(self.root / 'examples/interface-sets' / name, name)
        library = self.root / 'examples/shared-screens'
        (library / self.relative).parent.mkdir(parents=True)
        (library / self.relative).write_bytes(b'shared screen')
        (library / 'author.py').write_text('# tooling\n')
        fonts = self.root / 'fonts'
        fonts.mkdir()
        for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        return fonts

    def run_main(self, *arguments):
        with patch.object(stager, 'ROOT', self.root), patch('sys.argv', ['build_sd_content.py', *arguments]):
            stager.main()

    def test_emulator_stages_only_selected_interfaces_and_shared_files(self):
        fonts = self.tree(['printer', 'cnc'])
        output = self.root / 'card'
        with redirect_stdout(io.StringIO()):
            self.run_main('--out', str(output), '--fonts', str(fonts), '--no-packs', '--emulate-interfaces', 'cnc')
        screens = output / 'data/screens/src'
        self.assertEqual(sorted(path.name for path in screens.iterdir()), ['cnc', 'shared'])
        self.assertEqual((screens / 'shared' / self.relative).read_bytes(), b'shared screen')
        with self.assertRaisesRegex(SystemExit, 'Unknown emulated interfaces'):
            self.run_main('--out', str(self.root / 'bad'), '--fonts', str(fonts), '--no-packs',
                          '--emulate-interfaces', 'unknown')

    def test_staging_writes_plain_folders_and_one_shared_library(self):
        fonts = self.tree(['printer', 'cnc'])
        output = self.root / 'card'
        with redirect_stdout(io.StringIO()):
            self.run_main('--out', str(output), '--fonts', str(fonts))
        screens = output / 'data/screens/src'
        self.assertEqual(sorted(path.name for path in screens.iterdir()), ['cnc', 'demo', 'printer', 'shared'])
        for name in ('demo', 'printer', 'cnc'):
            self.assertEqual(sorted(path.name for path in (screens / name).iterdir()),
                             ['home.yaml', 'interface.yaml', 'package.yaml'])
        self.assertEqual((screens / 'shared' / self.relative).read_bytes(), b'shared screen')
        self.assertFalse((screens / 'shared/author.py').exists())
        self.assertEqual(len(list((output / 'data/fonts').iterdir())), 9)
        self.assertFalse((output / 'revisions').exists())

    def test_content_rule_skips_tooling_and_hidden_files(self):
        source = self.interface(self.root / 'src/printer', 'printer', {
            'icons/a.png': b'png', 'sounds/beep.wav': b'wav', 'README.md': b'notes', 'generate.py': b'',
            'source/content.json': b'{}', 'tests/case.yaml': b'', '__pycache__/x.pyc': b'',
            '.hidden': b'', '.cache/a.yaml': b''})
        stager.stage_package(source, self.root / 'sd/printer')
        staged = sorted(path.relative_to(self.root / 'sd/printer').as_posix()
                        for path in (self.root / 'sd/printer').rglob('*') if path.is_file())
        self.assertEqual(staged, ['home.yaml', 'icons/a.png', 'interface.yaml', 'package.yaml', 'sounds/beep.wav'])

    def test_package_yaml_files_list_is_rejected(self):
        source = self.interface(self.root / 'src/printer', 'printer')
        with (source / 'package.yaml').open('a') as manifest:
            manifest.write('files:\n  - path: home.yaml\n    sha256: "' + '0' * 64 + '"\n')
        with self.assertRaisesRegex(ValueError, 'metadata only'):
            stager.stage_package(source, self.root / 'sd/printer')
        self.assertFalse((self.root / 'sd/printer').exists())

    def test_interface_id_must_equal_the_card_folder_name(self):
        source = self.interface(self.root / 'src/printer', 'laser')
        with self.assertRaisesRegex(ValueError, 'folder name'):
            stager.stage_package(source, self.root / 'sd/printer')
        self.assertFalse((self.root / 'sd/printer').exists())

    def test_missing_entry_screen_or_metadata_is_rejected_before_writes(self):
        source = self.interface(self.root / 'src/printer', 'printer')
        (source / 'home.yaml').unlink()
        with self.assertRaisesRegex(ValueError, 'missing file'):
            stager.stage_package(source, self.root / 'sd/printer')
        (source / 'home.yaml').write_text('id: home\n')
        (source / 'interface.yaml').unlink()
        with self.assertRaisesRegex(ValueError, 'interface.yaml'):
            stager.stage_package(source, self.root / 'sd/printer')
        self.assertFalse((self.root / 'sd/printer').exists())

    def test_case_colliding_members_are_rejected_before_writes(self):
        for extra in ({'A.yaml': b'x', 'a.yaml': b'x'}, {'a.yaml': b'x', 'A.yaml/child.yaml': b'x'},
                      {'Icons/a.png': b'x', 'icons/b.png': b'x'}):
            with self.subTest(extra=sorted(extra)):
                source = self.interface(self.root / 'src' / str(len(list(self.root.glob('src/*')))), 'x', extra)
                with self.assertRaisesRegex(ValueError, '[Cc]ase|[Cc]ollision'):
                    stager.stage_package(source, self.root / 'sd/x')
                self.assertFalse((self.root / 'sd/x').exists())

    def test_batch_rechecks_the_directory_after_a_case_alias_appears(self):
        source = self.interface(self.root / 'demo', 'demo')

        def names():
            yield 'package.yaml'
            (source / 'HOME.yaml').write_bytes(b'collision')
            info = source.stat()
            os.utime(source, ns=(info.st_atime_ns, info.st_mtime_ns + 2_000_000_000))
            yield 'home.yaml'

        with self.assertRaisesRegex(ValueError, 'Case collision'):
            stager.read_content_members(source, names())

    def test_symlinks_inside_an_interface_are_rejected_before_writes(self):
        outside = self.root / 'outside.yaml'
        outside.write_text('id: outside\n')
        for name in ('linked.yaml', 'package.yaml'):
            with self.subTest(name=name):
                source = self.interface(self.root / 'src' / name, 'x')
                (source / name).unlink(missing_ok=True)
                (source / name).symlink_to(outside)
                with self.assertRaisesRegex(ValueError, '[Ss]ymlink'):
                    stager.stage_package(source, self.root / 'sd/x')
                self.assertFalse((self.root / 'sd/x').exists())

    def test_local_shared_tree_cannot_shadow_the_library(self):
        source = self.interface(self.root / 'src/printer', 'printer', {'shared/' + self.relative: b'shadow'})
        with self.assertRaisesRegex(ValueError, 'shadow'):
            stager.stage_package(source, self.root / 'sd/printer')
        self.assertFalse((self.root / 'sd/printer').exists())

    def test_existing_target_folder_is_never_merged(self):
        source = self.interface(self.root / 'src/printer', 'printer')
        (self.root / 'sd/printer').mkdir(parents=True)
        with self.assertRaises(FileExistsError):
            stager.stage_package(source, self.root / 'sd/printer')
        self.assertEqual(list((self.root / 'sd/printer').iterdir()), [])

    def test_reserved_invalid_or_case_duplicate_family_names_are_rejected(self):
        for name in ('shared', 'Shared', 'Demo', 'bad name'):
            with self.subTest(name=name), tempfile.TemporaryDirectory(dir=SCRATCH) as temporary:
                self.root = Path(temporary)
                fonts = self.tree()
                self.interface(self.root / 'examples/interface-sets' / name, name)
                output = self.root / 'card'
                with self.assertRaises(SystemExit):
                    self.run_main('--out', str(output), '--fonts', str(fonts))
                self.assertFalse(output.exists())

    def test_logical_path_text_matches_runtime_limits(self):
        common = self.root / 'common'
        common.mkdir()
        for path in ('/'.join(['é' * 100] * 6), 'bad\ud800.yaml',
                     '/'.join(['a' * 171] * 3), 'name./screen.yaml',
                     'name /screen.yaml', 'bad*.yaml', 'bad".yaml',
                     'bad<.yaml', 'bad>.yaml', 'bad|.yaml'):
            with self.subTest(path=repr(path)):
                with self.assertRaisesRegex(ValueError, 'Invalid content path'):
                    stager.safe_member(common, path)
        boundary = '/'.join(['a' * 170] * 3)
        self.assertEqual(stager.safe_member(common, boundary), common / boundary)

    def test_publish_fonts_takes_the_card_root(self):
        staged, card = self.root / 'staged', self.root / 'card'
        (staged / 'data/fonts').mkdir(parents=True)
        card.mkdir()
        for size in stager.REQUIRED_FONT_SIZES:
            (staged / f'data/fonts/montserrat-{size}.bin').write_bytes(framed_font(size))
        output = io.StringIO()
        with redirect_stdout(output):
            self.run_main('--out', str(staged), '--publish-fonts', str(card))
        self.assertEqual(json.loads(output.getvalue())['fonts_written'], 9)
        for removed in ('--isolated', '--publish-card', '--revision'):
            with self.subTest(option=removed), redirect_stdout(io.StringIO()), patch('sys.stderr', io.StringIO()):
                with self.assertRaises(SystemExit):
                    self.run_main('--out', str(staged), removed, 'x')

    def test_card_comparison_reuses_listings_until_directory_changes(self):
        staged, card = self.root / 'staged', self.root / 'card'
        for folder in (staged, card):
            folder.mkdir()
            for name in ('a', 'b', 'c'):
                (folder / name).write_bytes(b'test')
        with patch.object(os, 'listdir', wraps=os.listdir) as listing:
            rows = stager.iter_card_comparison(staged, card)
            self.assertEqual(next(rows)['path'], 'a')
            first = listing.call_count
            self.assertEqual(next(rows)['path'], 'b')
            self.assertEqual(listing.call_count, first)
            (card / 'C').write_bytes(b'collision')
            stamp = card.stat().st_mtime_ns + 2_000_000_000
            os.utime(card, ns=(stamp, stamp))
            with self.assertRaisesRegex(ValueError, 'Case collision'):
                next(rows)

    def test_card_comparison_rechecks_replaced_ancestor_and_preserves_order(self):
        staged, card = self.root / 'staged', self.root / 'card'
        for root in (staged, card):
            (root / 'a').mkdir(parents=True)
            for name in ('a.yaml', 'a/z', 'a/b'):
                (root / name).write_bytes(b'test')
        rows = stager.iter_card_comparison(staged, card)
        self.assertEqual(next(rows)['path'], 'a/b')
        (card / 'a').rename(card / 'old')
        (card / 'a').symlink_to(card / 'old')
        with self.assertRaisesRegex(ValueError, 'Symlink'):
            next(rows)

    def test_card_comparison_does_not_skip_unreadable_subdirectories(self):
        staged, card = self.root / 'staged', self.root / 'card'
        (staged / 'nested').mkdir(parents=True)
        card.mkdir()
        (staged / 'a').write_bytes(b'test')
        (staged / 'nested' / 'b').write_bytes(b'test')
        rows = stager.iter_card_comparison(staged, card)
        self.assertEqual(next(rows)['path'], 'a')
        (staged / 'nested').rename(staged / 'moved')
        with self.assertRaises(FileNotFoundError):
            next(rows)

    def test_card_update_plan_distinguishes_identical_and_conflicting_bytes(self):
        staged = self.root / 'staged'
        card = self.root / 'card'
        staged.mkdir()
        card.mkdir()
        for name, data in (('same', b'abc'), ('changed', b'abc'), ('new', b'new')):
            (staged / name).write_bytes(data)
        (card / 'same').write_bytes(b'abc')
        (card / 'changed').write_bytes(b'xyz')
        (card / 'unrelated').write_bytes(b'preserve')
        result = stager.plan_card_update(staged, card)
        self.assertEqual({item['path']: item['status'] for item in result},
                         {'same': 'identical', 'changed': 'conflict', 'new': 'missing'})
        self.assertEqual((card / 'changed').read_bytes(), b'xyz')
        self.assertEqual((card / 'unrelated').read_bytes(), b'preserve')
        self.assertFalse((card / 'new').exists())

    def test_font_install_retries_missing_files_without_overwriting_existing_data(self):
        staged, card = self.root / 'staged', self.root / 'card'
        fonts = staged / 'data/fonts'
        fonts.mkdir(parents=True)
        existing = card / 'data/fonts'
        existing.mkdir(parents=True)
        for size in stager.REQUIRED_FONT_SIZES:
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        (existing / 'montserrat-12.bin').write_bytes(framed_font(12))
        (existing / 'unrelated.bin').write_bytes(b'keep')
        with patch('sys.argv', ['build_sd_content.py', '--out', str(staged), '--publish-fonts', str(card)]):
            with redirect_stdout(io.StringIO()) as output:
                stager.main()
        self.assertEqual(json.loads(output.getvalue())['fonts_written'], len(stager.REQUIRED_FONT_SIZES) - 1)
        for size in stager.REQUIRED_FONT_SIZES:
            self.assertEqual((existing / f'montserrat-{size}.bin').read_bytes(), framed_font(size))
        self.assertEqual((existing / 'unrelated.bin').read_bytes(), b'keep')
        stager.publish_missing_fonts(staged, card)

    def test_font_install_rejects_conflicts_before_writing_any_missing_fonts(self):
        staged, card = self.root / 'staged', self.root / 'card'
        fonts = staged / 'data/fonts'
        fonts.mkdir(parents=True)
        existing = card / 'data/fonts'
        existing.mkdir(parents=True)
        for size in stager.REQUIRED_FONT_SIZES:
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        conflict = existing / 'montserrat-32.bin'
        conflict.write_bytes(b'user data')
        with self.assertRaises(ValueError):
            stager.publish_missing_fonts(staged, card)
        self.assertEqual(conflict.read_bytes(), b'user data')
        self.assertFalse((existing / 'montserrat-12.bin').exists())

    def test_interrupted_font_write_preserves_final_name_and_allows_retry(self):
        staged, card = self.root / 'staged', self.root / 'card'
        fonts = staged / 'data/fonts'
        fonts.mkdir(parents=True)
        card.mkdir()
        for size in stager.REQUIRED_FONT_SIZES:
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        with patch.object(stager.os, 'fsync', side_effect=OSError('injected interrupted write')):
            with self.assertRaises(OSError):
                stager.publish_missing_fonts(staged, card)
        self.assertFalse((card / 'data/fonts/montserrat-12.bin').exists())
        stager.publish_missing_fonts(staged, card)
        for size in stager.REQUIRED_FONT_SIZES:
            self.assertEqual((card / f'data/fonts/montserrat-{size}.bin').read_bytes(), framed_font(size))

    def test_font_install_does_not_replace_a_file_created_after_preflight(self):
        staged, card = self.root / 'staged', self.root / 'card'
        fonts = staged / 'data/fonts'
        fonts.mkdir(parents=True)
        card.mkdir()
        for size in stager.REQUIRED_FONT_SIZES:
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        destination = card / 'data/fonts/montserrat-12.bin'
        def race(_):
            destination.write_bytes(b'concurrent user data')
            return '0123456789abcdef0123456789abcdef'
        with patch.object(stager.secrets, 'token_hex', side_effect=race):
            with self.assertRaises(OSError):
                stager.publish_missing_fonts(staged, card)
        self.assertEqual(destination.read_bytes(), b'concurrent user data')


    def test_card_update_plan_refuses_links_and_case_aliases(self):
        staged = self.root / 'staged'
        card = self.root / 'card'
        staged.mkdir()
        card.mkdir()
        (staged / 'folder').mkdir()
        (staged / 'folder' / 'member').write_bytes(b'data')
        (card / 'Folder').mkdir()
        with self.assertRaisesRegex(ValueError, '[Cc]ase'):
            stager.plan_card_update(staged, card)
        (card / 'Folder').rename(card / 'other')
        (card / 'folder').symlink_to(card / 'other', target_is_directory=True)
        with self.assertRaisesRegex(ValueError, '[Ss]ymlink'):
            stager.plan_card_update(staged, card)

    def test_card_comparison_distinguishes_missing_and_blocked_ancestors(self):
        staged, card = self.root / 'staged', self.root / 'card'
        card.mkdir()
        (staged / 'folder' / 'nested').mkdir(parents=True)
        (staged / 'folder' / 'nested' / 'member').write_bytes(b'data')
        result, = stager.plan_card_update(staged, card)
        self.assertEqual(result['status'], 'missing')
        (card / 'folder').write_bytes(b'keep')
        with self.assertRaisesRegex(ValueError, 'parent is not a directory'):
            stager.plan_card_update(staged, card)
        self.assertEqual((card / 'folder').read_bytes(), b'keep')

    def test_card_update_command_reports_conflicts_without_writing(self):
        staged, card = self.root / 'staged', self.root / 'card'
        staged.mkdir()
        card.mkdir()
        (staged / 'screen.yaml').write_bytes(b'new')
        (card / 'screen.yaml').write_bytes(b'old')
        output = io.StringIO()
        with patch('sys.argv', ['build_sd_content.py', '--out', str(staged), '--compare-card', str(card)]), redirect_stdout(output):
            stager.main()
        records = [json.loads(line) for line in output.getvalue().splitlines()]
        self.assertEqual(records[0]['status'], 'conflict')
        self.assertEqual(records[0]['path'], 'screen.yaml')
        self.assertEqual(records[-1]['type'], 'summary')
        self.assertEqual(records[-1]['conflict'], 1)
        self.assertEqual((card / 'screen.yaml').read_bytes(), b'old')

    def test_card_update_plan_rejects_nested_roots(self):
        staged = self.root / 'staged'
        card = staged / 'card'
        card.mkdir(parents=True)
        with self.assertRaisesRegex(ValueError, 'separate'):
            stager.plan_card_update(staged, card)

    def test_card_comparison_preserves_completed_results_on_read_failure(self):
        staged, card = self.root / 'staged', self.root / 'card'
        staged.mkdir()
        card.mkdir()
        for name in ('a.yaml', 'b.yaml'):
            (staged / name).write_bytes(b'content')
            (card / name).write_bytes(b'content')
        digest = stager.file_digest
        def fail_second_card_file(path):
            if path == card / 'b.yaml':
                raise OSError('card disconnected')
            return digest(path)
        output = io.StringIO()
        with patch('sys.argv', ['build_sd_content.py', '--out', str(staged), '--compare-card', str(card)]), \
             patch.object(stager, 'file_digest', side_effect=fail_second_card_file), redirect_stdout(output):
            with self.assertRaisesRegex(SystemExit, 'card disconnected'):
                stager.main()
        records = [json.loads(line) for line in output.getvalue().splitlines()]
        self.assertEqual([(item['path'], item['status']) for item in records], [('a.yaml', 'identical')])
        self.assertFalse(any(item['type'] == 'summary' for item in records))

    def test_card_comparison_can_limit_scope_to_one_subtree(self):
        staged, card = self.root / 'staged', self.root / 'card'
        for root in (staged, card):
            (root / 'data/screens/src/printer').mkdir(parents=True)
            (root / 'data/screens/src/printer/home.yaml').write_bytes(b'content')
            (root / 'data/screens/src/laser').mkdir(parents=True)
            (root / 'data/screens/src/laser/home.yaml').write_bytes(b'other')
        output = io.StringIO()
        args = ['build_sd_content.py', '--out', str(staged), '--compare-card', str(card),
                '--compare-prefix', 'data/screens/src/printer']
        with patch('sys.argv', args), redirect_stdout(output):
            stager.main()
        records = [json.loads(line) for line in output.getvalue().splitlines()]
        self.assertEqual([item['path'] for item in records if item['type'] == 'comparison'],
                         ['data/screens/src/printer/home.yaml'])
        self.assertEqual(records[-1]['scope'], 'data/screens/src/printer')
        self.assertEqual(records[-1]['identical'], 1)

    def test_card_comparison_rejects_invalid_or_missing_scope(self):
        staged, card = self.root / 'staged', self.root / 'card'
        staged.mkdir()
        card.mkdir()
        for prefix in ('../outside', 'missing'):
            args = ['build_sd_content.py', '--out', str(staged), '--compare-card', str(card),
                    '--compare-prefix', prefix]
            with patch('sys.argv', args), self.assertRaises(SystemExit):
                stager.main()


    def test_missing_fonts_rejects_card_staging_before_publishing_packages(self):
        self.interface(self.root / 'demos/3d-printer', 'demo')
        (self.root / 'examples/shared-screens').mkdir(parents=True)
        (self.root / 'examples/interface-sets').mkdir(parents=True)
        fonts = self.root / 'fonts'
        fonts.mkdir()
        output = self.root / 'card'
        with patch.object(stager, 'ROOT', self.root), patch('sys.argv', [
                'build_sd_content.py', '--out', str(output), '--fonts', str(fonts)]):
            with self.assertRaises(SystemExit):
                stager.main()
        self.assertFalse((output / 'data/screens/src/demo/package.yaml').exists())

    def test_corrupt_nonempty_font_set_is_rejected_before_publishing_packages(self):
        self.interface(self.root / 'demos/3d-printer', 'demo')
        (self.root / 'examples/shared-screens').mkdir(parents=True)
        (self.root / 'examples/interface-sets').mkdir(parents=True)
        fonts = self.root / 'fonts'
        fonts.mkdir()
        for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
            (fonts / f'montserrat-{size}.bin').write_bytes(b'not a binary font')
        output = self.root / 'card'
        with patch.object(stager, 'ROOT', self.root), patch('sys.argv', [
                'build_sd_content.py', '--out', str(output), '--fonts', str(fonts)]):
            with self.assertRaises(SystemExit):
                stager.main()
        self.assertFalse(output.exists())

    def test_framing_rejects_truncation_size_mismatch_and_trailing_data(self):
        path = self.root / 'montserrat-12.bin'
        valid = framed_font(12)
        for data in (valid[:-1], framed_font(14), valid + b'extra'):
            with self.subTest(length=len(data)):
                path.write_bytes(data)
                with self.assertRaises(ValueError):
                    stager.validate_font_tables(path, 12)

    def test_framing_accepts_generated_lvgl_fonts(self):
        caches = sorted(Path('/data').glob('smoothie-control-esp32-validation-deps-*/managed-components-cache/*/lvgl__lvgl_*/src/font'))
        if os.environ.get('SC_LVGL_FONT_SOURCES'):
            caches = [Path(os.environ['SC_LVGL_FONT_SOURCES'])]
        symbols = Path('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf')
        if not caches or not symbols.is_file():
            self.skipTest('Pinned LVGL font sources and DejaVu font are unavailable')
        generated = self.root / 'generated'
        subprocess.run([sys.executable, str(ROOT / 'firmware/tools/generate_sd_fonts.py'),
                        '--lvgl-fonts', str(caches[0]), '--symbol-font', str(symbols),
                        '--out', str(generated)], check=True, stdout=subprocess.DEVNULL)
        for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
            path = generated / f'montserrat-{size}.bin'
            self.assertEqual(stager.validate_font_tables(path, size), path.read_bytes())
        # The table lengths remain intact, but an impossible glyph count must
        # not be accepted for publication onto a card.
        path = generated / 'montserrat-12.bin'
        original = path.read_bytes()
        loca = 48 + struct.unpack_from('<I', original, 48)[0]
        glyf = loca + struct.unpack_from('<I', original, loca)[0]
        kern = glyf + struct.unpack_from('<I', original, glyf)[0]
        for offset, replacement in ((loca + 8, b'\xff\xff\xff\xff'),
                                    (loca + 16, b'\x00\x00\x00\x00'),
                                    (kern + 16, b'\xff'),
                                    (48 + 22, b'\xff\xff')):
            damaged = bytearray(original)
            damaged[offset:offset + len(replacement)] = replacement
            path.write_bytes(damaged)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                stager.validate_font_tables(path, 12)
        staged = self.root / 'staged'
        fonts = staged / 'data/fonts'
        fonts.mkdir(parents=True)
        card = self.root / 'card'
        card.mkdir()
        for size in stager.REQUIRED_FONT_SIZES:
            (fonts / f'montserrat-{size}.bin').write_bytes((generated / f'montserrat-{size}.bin').read_bytes())
        with self.assertRaises(ValueError):
            stager.publish_missing_fonts(staged, card)
        self.assertEqual(list(card.iterdir()), [])

    def test_complete_font_set_is_staged_and_a_partial_set_is_rejected(self):
        self.interface(self.root / 'demos/3d-printer', 'demo')
        (self.root / 'examples/shared-screens').mkdir(parents=True)
        (self.root / 'examples/interface-sets').mkdir(parents=True)
        fonts = self.root / 'fonts'
        fonts.mkdir()
        for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        (fonts / 'montserrat-24.bin').unlink()
        partial = self.root / 'partial'
        with patch.object(stager, 'ROOT', self.root), patch('sys.argv', [
                'build_sd_content.py', '--out', str(partial), '--fonts', str(fonts)]):
            with self.assertRaises(SystemExit):
                stager.main()
        self.assertFalse(partial.exists())
        (fonts / 'montserrat-24.bin').write_bytes(framed_font(24))
        complete = self.root / 'complete'
        with patch.object(stager, 'ROOT', self.root), patch('sys.argv', [
                'build_sd_content.py', '--out', str(complete), '--fonts', str(fonts)]):
            stager.main()
        self.assertEqual((complete / 'data/fonts/montserrat-24.bin').read_bytes(), framed_font(24))
        self.assertEqual(len(list((complete / 'data/fonts').iterdir())), 9)

    def test_interface_directory_without_manifest_is_not_silently_skipped(self):
        self.interface(self.root / 'demos/3d-printer', 'demo')
        (self.root / 'examples/shared-screens').mkdir(parents=True)
        (self.root / 'examples/interface-sets/incomplete').mkdir(parents=True)
        fonts = self.root / 'fonts'
        fonts.mkdir()
        for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        output = self.root / 'card'
        with patch.object(stager, 'ROOT', self.root), patch('sys.argv', [
                'build_sd_content.py', '--out', str(output), '--fonts', str(fonts)]):
            with self.assertRaises(SystemExit):
                stager.main()
        self.assertFalse(output.exists())

    def test_dangling_interface_link_is_not_silently_skipped(self):
        self.interface(self.root / 'demos/3d-printer', 'demo')
        (self.root / 'examples/shared-screens').mkdir(parents=True)
        families = self.root / 'examples/interface-sets'
        families.mkdir(parents=True)
        (families / 'missing').symlink_to(self.root / 'does-not-exist', target_is_directory=True)
        fonts = self.root / 'fonts'
        fonts.mkdir()
        for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        output = self.root / 'card'
        with patch.object(stager, 'ROOT', self.root), patch('sys.argv', [
                'build_sd_content.py', '--out', str(output), '--fonts', str(fonts)]):
            with self.assertRaises(SystemExit):
                stager.main()
        self.assertFalse(output.exists())

    def test_linked_staging_output_does_not_write_into_its_target(self):
        self.interface(self.root / 'demos/3d-printer', 'demo')
        (self.root / 'examples/shared-screens').mkdir(parents=True)
        (self.root / 'examples/interface-sets').mkdir(parents=True)
        fonts = self.root / 'fonts'
        fonts.mkdir()
        for size in (12, 14, 16, 18, 20, 22, 24, 28, 32):
            (fonts / f'montserrat-{size}.bin').write_bytes(framed_font(size))
        target = self.root / 'unintended-target'
        target.mkdir()
        output = self.root / 'linked-output'
        output.symlink_to(target, target_is_directory=True)
        with patch.object(stager, 'ROOT', self.root), patch('sys.argv', [
                'build_sd_content.py', '--out', str(output), '--fonts', str(fonts)]):
            with self.assertRaises(SystemExit):
                stager.main()
        self.assertEqual(list(target.iterdir()), [])


if __name__ == '__main__':
    unittest.main()
