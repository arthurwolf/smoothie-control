"""CLI checks of sc-compile (plan Task 3.4).

Run with the built binary: SC_COMPILE_BIN=/path/to/sc-compile python3 -B tools/screen-compiler/test_cli.py
Temporary trees go under SC_VALIDATION_SCRATCH when it is set (it must be a marked scratch folder), otherwise under the
system temporary folder (inside a remote ni-build job).
"""
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
DEMO = ROOT / 'demos/3d-printer'
METADATA = {'package.yaml', 'interface.yaml', 'config.yaml'}


def binary():
    path = os.environ.get('SC_COMPILE_BIN')
    if not path or not Path(path).is_file():
        raise RuntimeError('SC_COMPILE_BIN must name the built sc-compile binary')
    return path


def board_targets():
    lines = (ROOT / 'tools/screen-compiler/targets.txt').read_text().splitlines()
    return [line.split()[0] for line in lines if line and not line.startswith('#')]


def scratch_dir():
    scratch = os.environ.get('SC_VALIDATION_SCRATCH')
    if scratch is None:
        return None
    if not (Path(scratch) / '.scratch-reaper').is_file():
        raise RuntimeError('SC_VALIDATION_SCRATCH must name a marked scratch directory')
    return scratch


class ScreenCompilerCli(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir=scratch_dir())
        self.addCleanup(self.temp.cleanup)
        self.card = Path(self.temp.name) / 'card'
        shutil.copytree(DEMO, self.card / 'src/3d-printer')
        self.screens = sorted(p.relative_to(self.card / 'src').with_suffix('').as_posix()
                              for p in (self.card / 'src').rglob('*.yaml') if p.name not in METADATA)
        self.assertGreater(len(self.screens), 20)

    def run_cli(self, *args):
        result = subprocess.run([binary(), '--src', str(self.card), '--out', str(self.card), '--jsonl', *args],
                                capture_output=True, text=True, timeout=600)
        lines = [json.loads(line) for line in result.stdout.splitlines() if line.strip()]
        return result.returncode, lines, result.stderr

    def test_compiles_the_demo_for_every_board_target(self):
        code, lines, stderr = self.run_cli('--all-board-targets')
        self.assertEqual(code, 0, stderr + json.dumps([l for l in lines if l['type'] == 'error'])[:4000])
        targets = board_targets()
        self.assertGreaterEqual(len(targets), 4)
        for target in targets:
            packs = sorted(p.relative_to(self.card / 'compiled' / target).with_suffix('').as_posix()
                           for p in (self.card / 'compiled' / target).rglob('*.scpk'))
            self.assertEqual(packs, self.screens, target)
            for screen in self.screens:
                data = (self.card / 'compiled' / target / (screen + '.scpk')).read_bytes()
                self.assertEqual(data[:4], b'SCPK')
                self.assertEqual(data[9], 1, 'stamp_origin must be pc')
        results = [l for l in lines if l['type'] == 'result']
        self.assertEqual(len(results), len(self.screens) * len(targets))
        self.assertTrue(all(l['bytes'] > 64 and l['pack'].endswith('.scpk') for l in results))
        self.assertEqual(lines[-1], {'type': 'summary', 'compiled': len(results), 'failed': 0})
        format_line = (self.card / 'compiled/FORMAT').read_text()
        self.assertTrue(format_line.startswith('scpk '), format_line)
        self.assertRegex(format_line.strip(), r'^scpk 5 abi 5 registry [0-9a-f]{64}$')

    def test_output_is_deterministic(self):
        self.assertEqual(self.run_cli('--target', 'round-360')[0], 0)
        first = {p: p.read_bytes() for p in (self.card / 'compiled').rglob('*.scpk')}
        self.assertEqual(self.run_cli('--target', 'round-360')[0], 0)
        self.assertEqual({p: p.read_bytes() for p in (self.card / 'compiled').rglob('*.scpk')}, first)

    def test_broken_yaml_is_a_diagnostic_with_its_line(self):
        broken = self.card / 'src/3d-printer/broken.yaml'
        broken.write_text('schema_version: "0.1"\nid: "broken"\nroot:\n  kind: "container"\n  children:\n'
                          '    - kind: "text"\n   text: "misindented"\n')
        # A pack left by an earlier good version of the file must not survive the broken edit.
        stale = self.card / 'compiled/round-360/3d-printer/broken.scpk'
        stale.parent.mkdir(parents=True)
        stale.write_bytes(b'old pack')
        code, lines, _ = self.run_cli('--target', 'round-360')
        self.assertEqual(code, 2)
        errors = [l for l in lines if l['type'] == 'error']
        self.assertEqual(len(errors), 1, errors)
        self.assertEqual(errors[0]['source'], '3d-printer/broken.yaml')
        self.assertEqual(errors[0]['line'], 7)
        self.assertGreater(errors[0]['column'], 0)
        self.assertTrue(errors[0]['code'] and errors[0]['message'])
        self.assertFalse(stale.exists())
        self.assertEqual(lines[-1], {'type': 'summary', 'compiled': len(self.screens), 'failed': 1})
        # The other screens still compiled.
        self.assertTrue((self.card / 'compiled/round-360/3d-printer/home.scpk').is_file())

    def test_only_and_argument_errors(self):
        code, lines, _ = self.run_cli('--target', 'rect-800x480', '--only', '3d-printer/home.yaml')
        self.assertEqual(code, 0)
        self.assertEqual([l['source'] for l in lines if l['type'] == 'result'], ['3d-printer/home.yaml'])
        self.assertEqual(self.run_cli('--target', 'square-3')[0], 3)
        self.assertEqual(self.run_cli()[0], 3)
        self.assertEqual(self.run_cli('--target', 'round-360', '--only', '3d-printer/none.yaml')[0], 3)

    def test_repeat_preserves_equal_outputs_and_repairs_same_length_damage(self):
        args = ('--target', 'round-360', '--only', '3d-printer/home.yaml')
        self.assertEqual(self.run_cli(*args)[0], 0)
        pack = self.card / 'compiled/round-360/3d-printer/home.scpk'
        marker = self.card / 'compiled/FORMAT'
        original = pack.read_bytes()
        for path in (pack, marker):
            os.utime(path, (1234567890, 1234567890))
        self.assertEqual(self.run_cli(*args)[0], 0)
        self.assertEqual([path.stat().st_mtime for path in (pack, marker)], [1234567890] * 2)
        pack.write_bytes(original[:-1] + bytes([original[-1] ^ 1]))
        busy = pack.with_name('.home.scpk.sc-tmp.0')
        busy.write_bytes(b'other writer')
        self.assertEqual(self.run_cli(*args)[0], 0)
        self.assertEqual(pack.read_bytes(), original)
        self.assertEqual(busy.read_bytes(), b'other writer')

    def test_only_requires_a_relative_member(self):
        member = self.card / 'src/3d-printer/home.yaml'
        for name in (str(member), '3d-printer/../3d-printer/home.yaml', '3d-printer//home.yaml'):
            self.assertEqual(self.run_cli('--target', 'round-360', '--only', name)[0], 3)
        self.assertFalse((self.card / 'compiled').exists())

    def test_conflicting_extensions_fail_before_writing(self):
        home = self.card / 'src/3d-printer/home.yaml'
        home.with_suffix('.yml').write_bytes(home.read_bytes())
        code, lines, _ = self.run_cli('--target', 'round-360')
        self.assertEqual(code, 3)
        self.assertIn('Multiple sources', lines[0]['message'])
        self.assertFalse((self.card / 'compiled').exists())

    def test_adaptive_target_writes_a_separate_pack(self):
        code, lines, _ = self.run_cli('--target', 'adaptive', '--target', 'round-360', '--only', '3d-printer/home.yaml')
        self.assertEqual(code, 0, lines)
        outputs = {line['target']: self.card / line['pack'] for line in lines if line['type'] == 'result'}
        self.assertEqual(set(outputs), {'adaptive', 'round-360'})
        self.assertNotEqual(outputs['adaptive'].read_bytes(), outputs['round-360'].read_bytes())


if __name__ == '__main__':
    unittest.main()
