"""The embedded demo is its folder plus the single shared library; nothing is read from a manifest list."""
import importlib.util
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location('embed_demo', ROOT / 'firmware/tools/embed_demo.py')
embedder = importlib.util.module_from_spec(spec)
spec.loader.exec_module(embedder)


class EmbeddedSharedScreens(unittest.TestCase):
    def setUp(self):
        scratch = Path(os.environ['SC_VALIDATION_SCRATCH'])
        self.assertTrue((scratch / '.scratch-reaper').is_file())
        self.temp = tempfile.TemporaryDirectory(dir=scratch)
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.source = self.root / 'demos/3d-printer'
        self.source.mkdir(parents=True)
        (self.source / 'package.yaml').write_text('schema_version: "0.1"\npackage_id: demo\nentry_screen: home.yaml\n')
        self.library = self.root / 'examples/shared-screens'
        self.library.mkdir(parents=True)
        (self.library / 'author.py').write_text('# tooling, never embedded\n')
        self.output = self.root / 'generated.hpp'
        (self.root / 'themes').mkdir()
        (self.root / 'themes/material-dark.yaml').write_bytes(b'test theme')
        self.relative = 'device-v1/responsive/interfaces.yaml'
        self.shared = self.library / self.relative
        self.shared.parent.mkdir(parents=True)
        self.shared.write_bytes(b'shared selector')

    def names(self):
        return [name for name, _ in embedder.collect(self.source.resolve(), self.library.resolve())]

    def test_shared_reference_embeds_the_canonical_library_without_demo_copy(self):
        (self.source / 'home.yaml').write_bytes(b'target: shared/' + self.relative.encode())
        count, _, packs, _ = embedder.generate(self.source, self.output)
        self.assertEqual(packs, 0)
        self.assertEqual(count, 3)
        self.assertEqual(self.names(), ['package.yaml', 'home.yaml', 'shared/' + self.relative])
        generated = self.output.read_text()
        self.assertIn(json.dumps('shared/' + self.relative), generated)
        self.assertIn(','.join(str(b) for b in b'shared selector'), generated)
        self.assertNotIn('author.py', generated)

    def test_demo_without_shared_references_embeds_only_its_folder(self):
        (self.source / 'home.yaml').write_bytes(b'local home')
        self.assertEqual(self.names(), ['package.yaml', 'home.yaml'])

    def test_standalone_demo_omits_machine_tasks_for_other_interfaces(self):
        (self.source / 'home.yaml').write_bytes(b'target: shared/' + self.relative.encode())
        (self.library / 'machine-v1').mkdir()
        (self.library / 'machine-v1/jobs.yaml').write_text('target: job-review.yaml\n')
        self.assertEqual(self.names(), ['package.yaml', 'home.yaml', 'shared/' + self.relative])

    def test_tooling_and_hidden_files_are_not_members(self):
        for name in ('README.md', 'source/author.py', 'source/content.json', '.hidden', '__pycache__/a.pyc'):
            (self.source / name).parent.mkdir(parents=True, exist_ok=True)
            (self.source / name).write_bytes(b'x')
        (self.source / 'icons').mkdir()
        (self.source / 'icons/a.png').write_bytes(b'png')
        self.assertEqual(self.names(), ['package.yaml', 'icons/a.png'])

    def test_package_local_shadow_of_the_library_is_rejected(self):
        shadow = self.source / 'shared' / self.relative
        shadow.parent.mkdir(parents=True)
        shadow.write_bytes(b'untrusted shadow')
        with self.assertRaisesRegex(ValueError, 'shadow'):
            embedder.generate(self.source, self.output)
        self.assertFalse(self.output.exists())

    def test_output_follows_every_embedded_byte(self):
        (self.source / 'home.yaml').write_bytes(b'shared/ user')
        embedder.generate(self.source, self.output)
        first = self.output.read_text()
        self.shared.write_bytes(b'changed')
        embedder.generate(self.source, self.output)
        self.assertNotEqual(self.output.read_text(), first)

    def test_application_budget_counts_stored_bytes(self):
        (self.source / 'home.yaml').write_bytes(b'a' * 1024)
        with patch.object(embedder, 'APPLICATION_BUDGET', 256):
            embedder.generate(self.source, self.output, compress=True)
            self.assertTrue(self.output.is_file())
            self.output.unlink()
            with self.assertRaisesRegex(ValueError, 'budget'):
                embedder.generate(self.source, self.output, compress=False)
            self.assertFalse(self.output.exists())
            (self.source / 'home.yaml').write_bytes(bytes(range(256)) * 4)
            with self.assertRaisesRegex(ValueError, 'budget'):
                embedder.generate(self.source, self.output, compress=True)
            self.assertFalse(self.output.exists())

    def test_symlinked_shared_member_is_rejected(self):
        (self.source / 'home.yaml').write_bytes(b'shared/ user')
        outside = self.root / 'outside.yaml'
        outside.write_bytes(self.shared.read_bytes())
        self.shared.unlink()
        self.shared.symlink_to(outside)
        with self.assertRaisesRegex(ValueError, '[Ss]ymlink'):
            embedder.generate(self.source, self.output)
        self.assertFalse(self.output.exists())

    def test_missing_package_yaml_is_rejected(self):
        (self.source / 'package.yaml').unlink()
        with self.assertRaisesRegex(ValueError, 'package.yaml'):
            embedder.generate(self.source, self.output)
        self.assertFalse(self.output.exists())


if __name__ == '__main__':
    unittest.main()
