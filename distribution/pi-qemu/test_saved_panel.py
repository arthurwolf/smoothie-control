"""Check saved overlays with qemu-img and a synthetic bundle. No CPU emulation."""
import hashlib
import lzma
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class SavedPanel(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.bundle = self.root / "source"
        self.bundle.mkdir()
        self.cache = self.root / "panel, one"
        self.disk = self.cache / "disk.img"
        self.overlay = self.cache / "data.qcow2"
        image = b"factory " * 8192
        archive = self.bundle / "smoothie-control-pi.img.xz"
        archive.write_bytes(lzma.compress(image))
        archive.with_suffix(".xz.sha256").write_text(self.checksum(archive.name, archive.read_bytes()))
        records = [self.checksum("disk.img", image)]
        for name in ("vmlinuz", "initrd.img"):
            content = name.encode()
            (self.bundle / name).write_bytes(content)
            records.append(self.checksum(name, content))
        (self.bundle / "qemu.sha256").write_text("".join(records))
        self.verify()
        self.assertFalse(self.overlay.exists())

    @staticmethod
    def checksum(name, data):
        return f"{hashlib.sha256(data).hexdigest()}  {name}\n"

    def verify(self, error=None):
        env = dict(os.environ, SC_QEMU_CACHE=self.cache.name, SC_QEMU_DISK_SHA256="",
                   SC_QEMU_TEST_SCENARIO="", SC_PI_BASE_VARIANT="lite")
        result = subprocess.run(["bash", str(Path(__file__).resolve().with_name("run.sh")),
                                 "--bundle", str(self.bundle), "--verify-only", "--offline"],
                                cwd=self.root, env=env, text=True, capture_output=True, timeout=60)
        if error is None:
            self.assertEqual(result.returncode, 0, result.stderr)
        else:
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(error, result.stderr)

    def create(self, base, *size):
        subprocess.run(["qemu-img", "create", "-q", "-f", "qcow2", "-F", "raw",
                        "-b", base, self.overlay, *size], check=True, timeout=60)
        return self.overlay.read_bytes()

    def test_existing_overlay_preserved(self):
        saved = self.create(self.disk)
        self.verify()
        self.assertEqual(self.overlay.read_bytes(), saved)

    def test_other_cache_with_identical_disk(self):
        other = self.root / "other.img"
        other.write_bytes(self.disk.read_bytes())
        saved = self.create(other)
        self.verify("different backing disk")
        self.assertEqual(self.overlay.read_bytes(), saved)

    def test_resized_overlay(self):
        saved = self.create(self.disk, "128K")
        self.verify("different backing disk")
        self.assertEqual(self.overlay.read_bytes(), saved)

    def test_broken_overlay_link(self):
        self.overlay.symlink_to("missing")
        self.verify("regular emulator cache file")
        self.assertTrue(self.overlay.is_symlink())

    def test_automated_input_cannot_modify_saved_settings(self):
        saved = self.create(self.disk)
        # A stand-in prevents a failed guard from ever opening a guest.
        emulator = self.root / "qemu-system-aarch64"
        emulator.write_text("#!/bin/sh\ntouch guest-started\nexit 99\n")
        emulator.chmod(0o700)
        env = dict(os.environ, PATH=str(self.root) + os.pathsep + os.defpath,
                   SC_QEMU_CACHE=self.cache.name, SC_QEMU_TEST_SCENARIO="keyboard",
                   SC_QEMU_DISK_SHA256="", SC_PI_BASE_VARIANT="lite")
        result = subprocess.run(["bash", str(Path(__file__).resolve().with_name("run.sh")),
                                 "--bundle", str(self.bundle), "--offline", "--test", "output"],
                                cwd=self.root, env=env, text=True, capture_output=True, timeout=60)
        self.assertEqual(result.returncode, 2, result.stderr)
        self.assertIn("requires --ephemeral", result.stderr)
        self.assertFalse((self.root / "guest-started").exists())
        self.assertFalse((self.root / "output").exists())
        self.assertEqual(self.overlay.read_bytes(), saved)


if __name__ == "__main__":
    unittest.main()
