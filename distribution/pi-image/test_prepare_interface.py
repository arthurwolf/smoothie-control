"""Offline Pi staging, using a synthetic interface and no mounted card."""
import hashlib
from pathlib import Path
import tempfile
import unittest

from prepare_interface import prepare


class PrepareInterface(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.pack = self.root / "author"
        self.pack.mkdir()
        self.output = self.root / "ready/workshop"
        (self.pack / "interface.yaml").write_text(
            "schema_version: '0.1'\nid: workshop\ntitle: Workshop\ndescription: Trial\n")
        (self.pack / "package.yaml").write_text(
            "schema_version: '0.1'\npackage_id: workshop\npackage_version: '1.0.0'\nentry_screen: home.yaml\n")
        (self.pack / "home.yaml").write_text(
            "schema_version: '0.1'\nid: workshop\nroot: {kind: text, id: name, text: Ready}\n")

    def test_panel_fixture(self):
        result = prepare(self.pack, self.output)
        self.assertEqual(result["bytes"], 239)
        self.assertEqual(result["sha256"], "90fa610b8fb181656f6d9af638af71aee9657d2d7c5f92f4b4d4099067fddf1e")

    def test_digest_and_staging(self):
        (self.pack / "a").mkdir()
        (self.pack / "a/view.yaml").write_text("screen")
        (self.pack / "a.png").write_bytes(b"asset")
        (self.pack / "README.md").write_text("authoring note")
        result = prepare(self.pack, self.output)
        self.assertEqual(result["files"], 5)
        self.assertFalse((self.output / "README.md").exists())
        index = hashlib.sha256()
        for name in ("a/view.yaml", "a.png", "home.yaml", "interface.yaml", "package.yaml"):
            contents = (self.pack / name).read_bytes()
            self.assertEqual(contents, (self.output / name).read_bytes())
            index.update(name.encode() + b"\0" + hashlib.sha256(contents).hexdigest().encode())
        self.assertEqual(index.hexdigest(), result["sha256"])
        self.assertEqual(result["panel_digest"], index.hexdigest()[:12])
        with self.assertRaises(FileExistsError):
            prepare(self.pack, self.output)

    def test_refuse_changed_identity(self):
        for target in (self.root / "other", self.pack / "workshop"):
            with self.assertRaises(ValueError):
                prepare(self.pack, target)
            self.assertFalse(target.exists())

    def test_refuse_unsupported_members(self):
        for name in ("plugin.wasm", "module.WASM", "empty.yaml"):
            file = self.pack / name
            file.write_bytes(b"test" if name != "empty.yaml" else b"")
            with self.subTest(name=name), self.assertRaises(ValueError):
                prepare(self.pack, self.output)
            file.unlink()
        (self.pack / "link").symlink_to(self.pack / "home.yaml")
        with self.assertRaises(ValueError):
            prepare(self.pack, self.output)
        self.assertFalse(self.output.exists())

    def test_missing_required_or_declared_plugin(self):
        path = self.pack / "package.yaml"
        original = path.read_text()
        for add in ("required_content: [missing.yaml]", "plugins: [{id: foo}]", "frame: frame.yaml"):
            path.write_text(original + add + "\n")
            with self.assertRaises(ValueError):
                prepare(self.pack, self.output)
        self.assertFalse(self.output.exists())


if __name__ == "__main__":
    unittest.main()
