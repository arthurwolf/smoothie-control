"""Exercise the shipped diagnostic command against isolated synthetic files."""
import hashlib
import runpy
from pathlib import Path
import subprocess
import tempfile
import unittest


class PanelDiagnostics(unittest.TestCase):
    def test_panel_report(self):
        helper = Path(__file__).parent / "overlay/usr/libexec/smoothie-diagnostics-page"
        report = runpy.run_path(str(helper))["format_report"]
        self.assertEqual(report("diagnostics_version=2"), {"status": "Cannot read this diagnostic report"})
        observed = report("diagnostics_version=1\npanel_binary_matches_image=no\n"
                          "network_service=failed\nusb_serial_device_present=yes\n"
                          "panel_service=synthetic private data\nrecent_controller_error=synthetic private data\n"
                          "recent_controller_error=transport_busy\n")
        self.assertTrue(observed["status"].startswith("Panel differs from image"))
        self.assertIn("Network: failed", observed["services"])
        self.assertIn("USB serial: detected", observed["devices"])
        self.assertIn("Controller link busy", observed["errors"])
        self.assertNotIn("synthetic private data", str(observed))
        self.assertEqual(report("diagnostics_version=1")["errors"], "Controller history unavailable")
        self.assertIn("No recognized errors", report("diagnostics_version=1\ncontroller_history=readable")["errors"])

    def test_installed_binary_and_image_record(self):
        source = Path(__file__).parent / "overlay/usr/bin/smoothie-panel-diagnostics"
        script = source.read_text().replace("/usr/bin/smoothie-control", "./panel")
        script = script.replace("/usr/share/smoothie-control/panel-binary.sha256", "./record")
        script = script.replace("/usr/bin/smoothie-boot-default", "fixture_startup")
        stubs = """
fixture_startup() { cat record; }
systemctl() { echo active; }
findmnt() { return 1; }
journalctl() { echo 'synthetic private data'; echo 'machine controller identity: installation_identity_mismatch'; }
"""
        with tempfile.TemporaryDirectory() as work:
            panel = Path(work) / "panel"
            record = Path(work) / "record"
            digest = hashlib.sha256(b"panel").hexdigest()
            for contents, expected, matches in (
                (b"panel", digest, "yes"),
                (b"other", digest, "no"),
                (b"panel", "synthetic private data", "unknown"),
                (b"panel", "desktop", "unknown"),
                (b"panel", "smoothie-control", "unknown"),
                (None, digest, "unknown"),
            ):
                with self.subTest(contents=contents, expected=expected):
                    if contents is None:
                        panel.unlink()
                    else:
                        panel.write_bytes(contents)
                    record.write_text(expected + "\n")
                    report = subprocess.run(["sh"], input=stubs + script, cwd=work, text=True,
                                            capture_output=True, check=True, timeout=5)
                    self.assertNotIn("synthetic private data", report.stdout + report.stderr)
                    fields = dict(line.split("=", 1) for line in report.stdout.splitlines())
                    actual = hashlib.sha256(contents).hexdigest() if contents else "unknown"
                    self.assertEqual(fields["panel_binary_sha256"], actual)
                    self.assertEqual(fields["panel_binary_matches_image"], matches)
                    self.assertEqual(fields["hostname_restore_service"], "active")
                    self.assertEqual(fields["boot_service"], "active")
                    self.assertEqual(fields["effective_startup"],
                                     expected if expected in ("smoothie-control", "desktop") else "unknown")
                    self.assertEqual(fields["recent_controller_error"], "installation_identity_mismatch")
                    self.assertEqual(fields["controller_history"], "readable")
            for body, expected in (("return 0", "unavailable"),
                                   ("echo 'synthetic private data'; return 1", "unavailable"),
                                   ("echo 'synthetic private data'", "readable")):
                fixture = stubs + "journalctl() { " + body + "; }\n" + script
                result = subprocess.run(["sh"], input=fixture, cwd=work, text=True,
                                        capture_output=True, check=True, timeout=5)
                self.assertIn("controller_history=" + expected, result.stdout.splitlines())
                self.assertNotIn("synthetic private data", result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
