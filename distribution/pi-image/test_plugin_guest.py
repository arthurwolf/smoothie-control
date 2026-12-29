"""Check the real reference package and reject altered copies before image assembly."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
STAGING = ROOT / "distribution/pi-image/plugin_guest.sh"
FIXTURE = ROOT / "demos/plugin-hello"


class ReferencePackage(unittest.TestCase):
    def setUp(self):
        area = tempfile.TemporaryDirectory()
        self.addCleanup(area.cleanup)
        self.root = Path(area.name)
        (self.root / "firmware").symlink_to(ROOT / "firmware", target_is_directory=True)
        self.source = self.root / "demos/plugin-hello"
        shutil.copytree(FIXTURE, self.source)
        self.destination = self.root / "sd/data/screens/src/plugin-hello"

    def stage(self):
        return subprocess.run(
            ["bash", "-ec", 'source "$1"; stage_plugin_guest "$2"', "stage", str(STAGING), str(self.root / "sd")],
            cwd=self.root, capture_output=True, text=True, timeout=30)

    def test_selected_package(self):
        result = self.stage()
        self.assertEqual(result.returncode, 0, result.stderr)
        for member in ("home.yaml", "interface.yaml", "package.yaml", "plugins/hello.wasm"):
            self.assertEqual((self.destination / member).read_bytes(), (FIXTURE / member).read_bytes())
        self.assertFalse((self.destination / "home.md").exists())
        self.assertNotEqual(self.stage().returncode, 0, "A second stage must not merge with a prior package")

    def test_excess_permissions(self):
        manifest = self.source / "package.yaml"
        manifest.write_text(manifest.read_text().replace("[scene]", "[scene, machine]"))
        result = self.stage()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Unexpected plugin reference declaration", result.stderr)

    def test_replaced_module(self):
        module = self.source / "plugins/hello.wasm"
        module.write_bytes(module.read_bytes() + b"\0")
        result = self.stage()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Unexpected reference module digest", result.stderr)

    def test_extra_module(self):
        (self.source / "plugins/other.WASM").write_bytes(b"fixture")
        result = self.stage()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Expected one reference module", result.stderr)


if __name__ == "__main__":
    unittest.main()
