"""Check the real boot decision with a synthetic mount and no service calls."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

OVERLAY = Path(__file__).parent / "overlay"


class MissingStorage(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.env = {"PATH": os.defpath, "SC_SD_ROOT": "./sd", "SC_STATE_DIR": "./state"}

    def choose(self, mounted=True, desktop=True):
        script = (OVERLAY / "usr/libexec/smoothie-boot-select").read_text()
        script = script.replace("/usr/bin/findmnt", "true" if mounted else "false")
        script = script.replace("/usr/libexec/smoothie-boot-gate", "true" if desktop else "false")
        script = script.replace("exec /usr/bin/systemctl", "echo")
        self.assertNotIn("systemctl", script)
        run = subprocess.run(["sh"], input=script, text=True, env=self.env, cwd=self.root,
                             check=True, capture_output=True, timeout=5)
        return run.stdout.strip()

    def test_priority(self):
        recovery = "--no-block start smoothie-storage-recovery.service"
        self.assertEqual(self.choose(), recovery)
        (self.root / "state").mkdir()
        self.assertEqual(self.choose(), recovery)
        (self.root / "sd/data/screens/src").mkdir(parents=True)
        self.assertEqual(self.choose(mounted=False), recovery)
        self.assertEqual(self.choose(), "--no-block start desktop.service")
        self.assertEqual(self.choose(desktop=False), "--no-block start smoothie-control.service")

    def test_substituted_storage(self):
        (self.root / "state").mkdir()
        (self.root / "sd/data/screens/src").mkdir(parents=True)
        for name in ("state", "sd/data/screens/src", "sd/data/screens", "sd/data", "sd"):
            with self.subTest(path=name):
                real = self.root / name
                moved = self.root / "moved"
                real.rename(moved)
                real.symlink_to(moved, target_is_directory=True)
                self.assertEqual(self.choose(), "--no-block start smoothie-storage-recovery.service")
                real.unlink()
                moved.rename(real)
                self.assertEqual(self.choose(desktop=False), "--no-block start smoothie-control.service")

    def test_isolated_renderer(self):
        script = (OVERLAY / "usr/libexec/smoothie-control-start").read_text()
        script = script.replace(". /etc/smoothie-control/host.env", ":")
        script = script.replace(". /usr/libexec/smoothie-touch-axes", ":")
        script = script.replace('exec /usr/bin/smoothie-control "$@"', """
test -z "${SC_MACHINE_SERIAL+x}${SC_MACHINE_GENERATION+x}${SC_MACHINE_HTTP_ORIGIN+x}" || exit 1
printf '%s\\n' "$@"
""")
        self.assertNotIn("exec /usr/bin/smoothie-control", script)
        env = dict(self.env, SC_MACHINE_GENERATION="v1", SC_MACHINE_SERIAL="fixture",
                   SC_MACHINE_HTTP_ORIGIN="fixture", SC_TOUCH_DEVICE="fixture", SC_DRM_DEVICE="fixture",
                   SC_THEME="/data/broken-theme.yaml")
        run = subprocess.run(["sh", "-c", script, "launcher", "--storage-unavailable"], cwd=self.root,
                             env=env, text=True, check=True, capture_output=True, timeout=5)
        args = run.stdout.splitlines()[1:]
        self.assertEqual(args[:3], ["--run", "/usr/share/smoothie-control", "storage-unavailable.yaml"])
        self.assertNotIn("--sd", args)
        self.assertEqual(args[-2:], ["--theme", "/usr/share/smoothie-control/themes/material-dark.yaml"])
        self.assertTrue((OVERLAY / args[1].lstrip("/") / args[2]).is_file())


if __name__ == "__main__":
    unittest.main()
