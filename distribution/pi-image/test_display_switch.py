"""Run the display switch shell with synthetic state and no system services."""
import fcntl
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class DisplaySwitch(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.state = self.root / "state"
        self.state.mkdir()
        self.display = self.root / "display"
        self.display.mkdir()
        self.request = self.display / "request"
        self.calls = self.root / "calls"
        self.panel = self.root / "active"
        self.panel.write_text("smoothie-control.service\n")
        source = Path(__file__).parent / "overlay/usr/libexec/smoothie-switch-display"
        script = source.read_text().replace("/usr/bin/labwc", "/bin/true")
        script = script.replace("/run/smoothie-display-mode", "./display").replace("/data/state", "./state")
        script = script.replace("/usr/bin/systemctl", "fixture_systemctl")
        self.script = """
fixture_systemctl() {
    case "${CHANGE_ON_STATUS:-}" in
        profile) touch state/machine.yaml ;;
        replace) mv state detached && mkdir state ;;
    esac
    [ "$1" = is-active ] && [ "$(cat active)" = "$3" ]
}
sudo() {
    [ "$1" = -n ] && [ "$2" = fixture_systemctl ] && [ "$3" = start ] || exit 99
    printf '%s\\n' "$4" >> calls
    if [ "$4" = "${FAIL_SERVICE:-}" ]; then
        : > active
        return 1
    fi
    printf '%s\\n' "$4" > active
}
""" + script

    def switch(self, mode="desktop", **settings):
        env = {"PATH": os.defpath, "SC_STATE_DIR": "./state", **settings}
        return subprocess.run(["/bin/sh", "-c", self.script, "fixture", mode], cwd=self.root,
                              env=env, text=True, capture_output=True, timeout=60).returncode

    def test_round_trip(self):
        self.assertEqual(self.switch(), 0)
        self.assertEqual(self.request.read_text(), "desktop\n")
        self.assertEqual(self.switch("smoothie-control"), 0)
        self.assertEqual(self.request.read_text(), "smoothie-control\n")
        self.assertEqual(self.calls.read_text().splitlines(), ["desktop.service", "smoothie-control.service"])

    def test_profile_or_override(self):
        for name in ("SC_MACHINE_HTTP_ORIGIN", "SC_MACHINE_SERIAL", "SC_MACHINE_GENERATION"):
            self.assertEqual(self.switch(**{name: ""}), 69)
        profile = self.state / "machine.yaml"
        profile.write_text("invalid")
        self.assertNotEqual(self.switch(), 0)
        profile.unlink()
        profile.symlink_to("missing")
        self.assertNotEqual(self.switch(), 0)
        self.assertFalse(self.calls.exists())
        self.assertFalse(self.request.exists())

    def test_profile_write(self):
        fd = os.open(self.state, os.O_DIRECTORY)
        try:
            fcntl.flock(fd, fcntl.LOCK_EX)
            self.assertEqual(self.switch(), 75)
            self.assertFalse(self.request.exists())
            self.assertFalse(self.calls.exists())
        finally:
            os.close(fd)
        self.assertEqual(self.switch(), 0)

    def test_controller_change_while_reading_service_state(self):
        self.request.write_text("smoothie-control\n")
        for change in ("profile", "replace"):
            with self.subTest(change=change):
                self.assertNotEqual(self.switch(CHANGE_ON_STATUS=change), 0)
                self.assertEqual(self.panel.read_text(), "smoothie-control.service\n")
                self.assertEqual(self.request.read_text(), "smoothie-control\n")
                self.assertFalse(self.calls.exists())
                if change == "profile":
                    self.assertTrue((self.state / "machine.yaml").is_file())
                    (self.state / "machine.yaml").unlink()
                else:
                    self.assertTrue((self.root / "detached").is_dir())

    def test_non_directory_state(self):
        self.state.rmdir()
        os.mkfifo(self.state)
        self.assertEqual(self.switch(), 69)
        self.assertFalse(self.request.exists())
        self.assertFalse(self.calls.exists())

    def test_restore_after_failed_start(self):
        self.assertEqual(self.switch(FAIL_SERVICE="desktop.service"), 1)
        self.assertEqual(self.request.read_text(), "smoothie-control\n")
        self.assertEqual(self.panel.read_text(), "smoothie-control.service\n")
        self.assertEqual(self.calls.read_text().splitlines(), ["desktop.service", "smoothie-control.service"])


if __name__ == "__main__":
    unittest.main()
