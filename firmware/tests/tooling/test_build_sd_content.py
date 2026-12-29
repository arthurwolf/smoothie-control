"""Compiled packs in the staged SD tree (compiled-screens plan Task 5.2). Runs tools/screens-compile.ts through bun
with the committed Emscripten module; compiles every screen for every board target, so it takes a while."""
import contextlib, hashlib, importlib.util, io, json, os, shutil, subprocess, sys, tempfile, unittest
from pathlib import Path
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location('build_sd_content_packs', ROOT / 'firmware/tools/build_sd_content.py')
stager = importlib.util.module_from_spec(spec)
spec.loader.exec_module(stager)
GOLDEN = ROOT / 'packages/screen-compiler/src/test/golden'
BUN = shutil.which('bun') or str(Path.home() / '.bun/bin/bun')


def board_targets():
    lines = (ROOT / 'tools/screen-compiler/targets.txt').read_text().splitlines()
    return [line.split()[0] for line in lines if line and not line.startswith('#')]


def scratch():
    base = os.environ.get('SC_VALIDATION_SCRATCH')
    return tempfile.TemporaryDirectory(prefix='sc-packs-', dir=base)


@unittest.skipUnless(os.access(BUN, os.X_OK), 'bun is not installed')
class BuildSdContentPacksTest(unittest.TestCase):
    def test_stages_packs_for_all_targets(self):
        with scratch() as folder:
            out, fonts = Path(folder) / 'sd', Path(folder) / 'fonts'
            fonts.mkdir()
            for size in stager.REQUIRED_FONT_SIZES:
                (fonts / f'montserrat-{size}.bin').write_bytes(b'x')
            output = io.StringIO()
            # Font validation has its own tests; only the compiled tree matters here.
            with patch.object(stager, 'validate_font_tables', lambda path, size: path.read_bytes()), \
                    patch('sys.argv', ['build_sd_content.py', '--out', str(out), '--fonts', str(fonts)]), \
                    contextlib.redirect_stdout(output):
                stager.main()
            screens = out / 'data/screens'
            metadata = {'package.yaml', 'interface.yaml', 'config.yaml'}
            sources = sorted(path.relative_to(screens / 'src').with_suffix('').as_posix()
                             for path in (screens / 'src').rglob('*.yaml') if path.name not in metadata)
            self.assertGreater(len(sources), 100)
            targets = board_targets()
            for target in targets:
                root = screens / 'compiled' / target
                packs = sorted(path.relative_to(root).with_suffix('').as_posix() for path in root.rglob('*.scpk'))
                self.assertEqual(packs, sources, target)
                for pack in root.rglob('*.scpk'):
                    header = pack.read_bytes()[:10]
                    self.assertEqual((header[:4], header[9]), (b'SCPK', 1), f'{pack}: pc_stamps')
            registry = hashlib.sha256(
                (ROOT / 'contracts/components/out/component-registry.screg').read_bytes()).hexdigest()
            self.assertRegex((screens / 'compiled/FORMAT').read_text(), rf'^scpk 5 abi 5 registry {registry}\n$')
            summary = [json.loads(line) for line in output.getvalue().splitlines()]
            self.assertIn(len(sources) * len(targets), [line.get('packs') for line in summary])

    def test_screens_compile_cli_matches_sc_compile(self):
        """The golden pack was written by the native sc-compile (tools/screen-compiler/parity_job.sh, which also compares
        both CLIs over every demo); SC_COMPILE_BIN, when set, compares a whole run against that binary."""
        with scratch() as folder:
            card = Path(folder)
            shutil.copytree(GOLDEN / 'src', card / 'src')
            for path in (card / 'src').rglob('*'):
                os.utime(path, (1_700_000_000, 1_700_000_000))
            arguments = ['--src', str(card), '--target', 'round-360', '--only', '3d-printer/home.yaml', '--jsonl']
            result = subprocess.run([BUN, str(stager.SCREEN_COMPILER), *arguments, '--out', str(card / 'wasm')],
                                    capture_output=True, text=True, timeout=120)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            relative = 'compiled/round-360/3d-printer/home.scpk'
            self.assertEqual((card / 'wasm' / relative).read_bytes(), (GOLDEN / 'home.round-360.scpk').read_bytes())
            native = os.environ.get('SC_COMPILE_BIN')
            if native:
                other = subprocess.run([native, *arguments, '--out', str(card / 'native')],
                                       capture_output=True, text=True, timeout=120)
                self.assertEqual((other.returncode, other.stdout), (result.returncode, result.stdout))
                self.assertEqual((card / 'native' / relative).read_bytes(), (card / 'wasm' / relative).read_bytes())

    def test_screens_compile_preserves_equal_outputs_and_detects_conflicts(self):
        with scratch() as folder:
            card = Path(folder)
            shutil.copytree(GOLDEN / 'src', card / 'src')
            source = card / 'src/3d-printer/home.yaml'
            pack = card / 'compiled/round-360/3d-printer/home.scpk'

            def compile_folder(*extra):
                return subprocess.run([BUN, str(stager.SCREEN_COMPILER), '--src', str(card), '--out', str(card),
                                       '--target', 'round-360', '--jsonl', *extra],
                                      capture_output=True, text=True, timeout=120)

            initial = compile_folder()
            self.assertEqual(initial.returncode, 0, initial.stdout + initial.stderr)
            expected = pack.read_bytes()
            os.utime(pack, (1234567890, 1234567890))
            self.assertEqual(compile_folder().returncode, 0)
            self.assertEqual(pack.stat().st_mtime, 1234567890)
            pack.write_bytes(expected[:-1] + bytes([expected[-1] ^ 1]))
            busy = pack.with_name('.home.scpk.sc-tmp.0')
            busy.write_bytes(b'other writer')
            self.assertEqual(compile_folder().returncode, 0)
            self.assertEqual(pack.read_bytes(), expected)
            self.assertEqual(busy.read_bytes(), b'other writer')
            self.assertEqual(compile_folder('--only', '3d-printer/../3d-printer/home.yaml').returncode, 3)
            source.with_suffix('.yml').write_bytes(source.read_bytes())
            self.assertEqual(compile_folder().returncode, 3)
            self.assertEqual(pack.read_bytes(), expected)

    def test_a_broken_screen_fails_staging_with_its_error_line(self):
        with scratch() as folder:
            screens = Path(folder)
            (screens / 'src/demo').mkdir(parents=True)
            (screens / 'src/demo/home.yaml').write_text('root: [\n')
            with self.assertRaisesRegex(ValueError, '"source":"demo/home.yaml"'):
                stager.compile_packs(screens)


if __name__ == '__main__':
    unittest.main()
