"""Use an isolated data tree. No system service or privileged command runs."""
from importlib.machinery import SourceFileLoader
from importlib.util import module_from_spec, spec_from_loader
import fcntl
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

loader = SourceFileLoader("startup", str(Path(__file__).parent / "overlay/usr/bin/smoothie-boot-default"))
startup = module_from_spec(spec_from_loader(loader.name, loader))
loader.exec_module(startup)

power_loader = SourceFileLoader("power", str(Path(__file__).parent / "overlay/usr/libexec/smoothie-panel-poweroff"))
power = module_from_spec(spec_from_loader(power_loader.name, power_loader))
power_loader.exec_module(power)


class PowerRequestTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.data = Path(work.name)
        self.state = self.data / "state"
        self.state.mkdir()
        self.env = self.data / "host.env"
        self.env.write_text((Path(__file__).parent / "overlay/etc/smoothie-control/host.env").read_text())
        self.calls = []

    def request(self, mounted=True, during_status=None):
        def fake_run(command, *, check):
            self.assertTrue(check)
            self.calls.append(command)
            if command[1] == "is-active" and during_status:
                during_status()
        with patch.object(Path, "is_mount", return_value=mounted):
            power.request_shutdown(self.data, self.env, fake_run)

    def test_unconfigured_appliance(self):
        self.request()
        self.assertEqual(self.calls, [
            ["/usr/bin/systemctl", "is-active", "--quiet", "smoothie-control.service"],
            ["/usr/bin/systemctl", "--no-block", "poweroff"]])

    def test_settings_conflicts(self):
        with self.assertRaises(ValueError):
            self.request(mounted=False)
        fd = os.open(self.state, os.O_DIRECTORY)
        try:
            fcntl.flock(fd, fcntl.LOCK_EX)
            with self.assertRaises(BlockingIOError):
                self.request()
        finally:
            os.close(fd)
        profile = self.state / "machine.yaml"
        profile.touch()
        with self.assertRaises(ValueError):
            self.request()
        profile.unlink()
        profile.symlink_to("missing")
        with self.assertRaises(ValueError):
            self.request()
        self.assertFalse(self.calls)

    def test_environment_override(self):
        for field in ("SC_MACHINE_SERIAL=/dev/serial0", "SC_MACHINE_HTTP_ORIGIN=http://fixture",
                      "SC_MACHINE_GENERATION=v1", "SC_STATE_DIR=/other"):
            self.env.write_text("SC_STATE_DIR=/data/state\n" + field)
            with self.assertRaises(ValueError):
                self.request()
        self.assertFalse(self.calls)

    def assert_status_only(self, change):
        with self.assertRaises((ValueError, OSError)):
            self.request(during_status=change)
        self.assertEqual(self.calls, [
            ["/usr/bin/systemctl", "is-active", "--quiet", "smoothie-control.service"]])

    def test_profile_created_during_status(self):
        self.assert_status_only(lambda: (self.state / "machine.yaml").symlink_to("missing"))

    def test_replaced_state_during_status(self):
        def replace():
            self.state.rename(self.data / "old-state")
            self.state.mkdir()
        self.assert_status_only(replace)

    def test_replaced_environment_during_status(self):
        def replace():
            saved = self.env.rename(self.data / "old-env")
            self.env.write_bytes(saved.read_bytes())
        self.assert_status_only(replace)

    def test_edited_environment_during_status(self):
        self.assert_status_only(lambda: self.env.write_text("SC_STATE_DIR=/data/state\nSC_MACHINE_GENERATION=v1\n"))

    def test_special_environment_rejected_before_status(self):
        original = self.env.rename(self.data / "old-env")
        for kind in ("link", "fifo", "oversize", "nul"):
            with self.subTest(kind=kind):
                if kind == "link":
                    self.env.symlink_to(original)
                elif kind == "fifo":
                    os.mkfifo(self.env)
                else:
                    self.env.write_bytes(original.read_bytes() + (b"#" * 65537 if kind == "oversize" else b"\0"))
                with self.assertRaises((ValueError, OSError)):
                    self.request()
                self.env.unlink()
        self.assertFalse(self.calls)


class StartupTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.record = self.root / "boot-default"
        self.record.write_bytes(b"smoothie-control\n")
        self.record.chmod(0o644)
        self.desktop = self.root / "labwc"
        self.desktop.touch(mode=0o755)
        actual_stat = os.fstat

        def fixture_owner(fd):
            fields = list(actual_stat(fd))
            fields[4] = 0
            return os.stat_result(fields)

        for change in (patch.object(startup, "DATA", self.root),
                       patch.object(startup, "DESKTOP", self.desktop),
                       patch.object(Path, "is_mount", return_value=True),
                       patch.object(startup.os, "fstat", side_effect=fixture_owner)):
            change.start()
            self.addCleanup(change.stop)

    def test_persistent_choice(self):
        for mode in ("desktop", "smoothie-control"):
            self.assertEqual(startup.startup(mode)["mode"], mode)
            self.assertEqual(startup.startup("--status"), {"mode": mode, "desktop": True})
            self.assertEqual(self.record.stat().st_mode & 0o777, 0o644)

    def test_lite(self):
        self.desktop.unlink()
        self.assertFalse(startup.startup("--status")["desktop"])
        with self.assertRaises(ValueError):
            startup.startup("desktop")
        self.assertEqual(self.record.read_bytes(), b"smoothie-control\n")

    def test_interrupted_publication(self):
        for operation in ("replace", "fsync"):
            with patch.object(startup.os, operation, side_effect=OSError("storage full")):
                with self.assertRaises(OSError):
                    startup.startup("desktop")
            self.assertEqual(self.record.read_bytes(), b"smoothie-control\n")
            self.assertEqual(set(self.root.iterdir()), {self.desktop, self.record})

    def test_unrecognized_record_preserved(self):
        self.record.write_bytes(b"future-mode\n")
        with self.assertRaises(ValueError):
            startup.startup("desktop")
        self.assertEqual(self.record.read_bytes(), b"future-mode\n")

    def test_service_selection(self):
        startup.startup("desktop")
        self.assertEqual(startup.boot_mode(), "desktop")
        self.desktop.unlink()
        self.assertEqual(startup.boot_mode(), "smoothie-control")
        self.desktop.touch(mode=0o755)
        for data in (b"desktop\n\n", b"desktop", b"other\n"):
            self.record.write_bytes(data)
            self.assertEqual(startup.boot_mode(), "smoothie-control")
            self.assertEqual(self.record.read_bytes(), data)

    def test_untrusted_record(self):
        self.record.write_bytes(b"desktop\n")
        self.record.chmod(0o664)
        self.assertEqual(startup.boot_mode(), "smoothie-control")
        with self.assertRaises(ValueError):
            startup.startup("smoothie-control")
        self.record.unlink()
        self.assertEqual(startup.boot_mode(), "smoothie-control")
        self.record.symlink_to(self.desktop)
        self.assertEqual(startup.boot_mode(), "smoothie-control")

    def test_missing_mount(self):
        with patch.object(Path, "is_mount", return_value=False):
            with self.assertRaises(ValueError):
                startup.startup("desktop")


if __name__ == "__main__":
    unittest.main()
