"""Resolve each advertised selection against actual firmware configuration overlays."""
import os
from pathlib import Path
import shlex
import shutil
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / 'tools/targets'), str(ROOT / 'firmware/tools')]
import list_targets
import target_job
import targets


class BoardRecipes(unittest.TestCase):
    def test_selects_exact_board(self):
        manifests, errors = targets.load()
        self.assertEqual(errors, [])
        profiles = list_targets.branch_entries(targets.PROFILES.read_text())
        for _, record in manifests:
            if 'esp32' not in record:
                continue
            board = record['esp32']['board_id']
            with self.subTest(board=board):
                generic = {'route': 'remote_validate', 'command': 'python3 firmware/tools/remote_validate.py target'}
                self.assertTrue(targets.board_recipe_errors(dict(record, build=generic)))
                self.assertTrue(targets.board_recipe_errors(dict(record, device='board-other')))
                if board == 'waveshare-touch-185b':
                    self.assertNotIn('command', record['build'])
                    continue
                args = shlex.split(record['build']['command'])
                virtual = args[2] == 'emulate'
                confirmed = None if virtual else args[args.index('--confirmed-board-profile') + 1]
                with tempfile.TemporaryDirectory(dir=os.environ.get('SC_TEST_TMP')) as work:
                    root = Path(work)
                    (root / 'firmware').mkdir()
                    for path in (ROOT / 'firmware').glob('sdkconfig.*.defaults'):
                        shutil.copy(path, root / 'firmware')
                    overlay = target_job.board_defaults(root, confirmed, emulated=virtual).read_text().splitlines()
                    selected = [ident for symbol, option, ident, *_ in profiles
                                if option is None and symbol + '=y' in overlay]
                    self.assertEqual(selected, [board])


if __name__ == '__main__':
    unittest.main()
