"""Embedded demo members use the same hash-pinned shared library as SD staging."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import tempfile
import unittest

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
        self.library = self.root / 'examples/shared-screens'
        self.library.mkdir(parents=True)
        self.output = self.root / 'generated.hpp'
        (self.root / 'themes').mkdir()
        (self.root / 'themes/material-dark.yaml').write_bytes(b'test theme')
        self.relative = 'device-v1/responsive/interfaces.yaml'
        self.shared = self.library / self.relative
        self.shared.parent.mkdir(parents=True)
        self.shared.write_bytes(b'shared selector')

    def manifest(self, members):
        text = 'files:\n'
        for name, data in members:
            text += ('  - file_id: "test"\n    path: ' + json.dumps(name)
                     + '\n    byte_length: ' + str(len(data))
                     + '\n    sha256: "' + hashlib.sha256(data).hexdigest()
                     + '"\n    media_type: "application/yaml"\n')
        (self.source / 'package.yaml').write_text(text)

    def test_shared_member_uses_canonical_library_without_demo_copy(self):
        (self.source / 'home.yaml').write_bytes(b'local home')
        self.manifest([('home.yaml', b'local home'),
                       ('shared/' + self.relative, self.shared.read_bytes())])
        count, _ = embedder.generate(self.source, self.output)
        self.assertEqual(count, 3)
        self.assertFalse((self.source / 'shared').exists())
        generated = self.output.read_text()
        self.assertIn(json.dumps('shared/' + self.relative), generated)
        self.assertIn(','.join(str(b) for b in b'shared selector'), generated)

    def test_package_local_shadow_cannot_replace_canonical_shared_bytes(self):
        shadow = self.source / 'shared' / self.relative
        shadow.parent.mkdir(parents=True)
        shadow.write_bytes(b'untrusted shadow')
        self.manifest([('shared/' + self.relative, self.shared.read_bytes())])
        embedder.generate(self.source, self.output)

    def test_changed_shared_bytes_fail_before_output(self):
        self.manifest([('shared/' + self.relative, self.shared.read_bytes())])
        self.shared.write_bytes(b'changed')
        with self.assertRaisesRegex(ValueError, 'digest/length mismatch'):
            embedder.generate(self.source, self.output)
        self.assertFalse(self.output.exists())

    def test_symlinked_shared_member_is_rejected(self):
        data = self.shared.read_bytes()
        self.manifest([('shared/' + self.relative, data)])
        outside = self.root / 'outside.yaml'
        outside.write_bytes(data)
        self.shared.unlink()
        self.shared.symlink_to(outside)
        with self.assertRaisesRegex(ValueError, '[Ss]ymlink'):
            embedder.generate(self.source, self.output)
        self.assertFalse(self.output.exists())

    def test_traversal_is_rejected_before_reading(self):
        self.manifest([('shared/../outside.yaml', b'outside')])
        with self.assertRaisesRegex(ValueError, 'Unsafe'):
            embedder.generate(self.source, self.output)
        self.assertFalse(self.output.exists())


if __name__ == '__main__':
    unittest.main()
