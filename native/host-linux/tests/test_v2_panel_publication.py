"""Controller-side checks for the packaged Pi printer replay."""

from io import BytesIO
from pathlib import Path
import tempfile
import unittest

from run_v2_firmware_staging import supervisor_tail, verified_build, verify_panel_publication


class SupervisorDiagnostics(unittest.TestCase):
    def test_tail_handles_split_utf8_and_binary_firmware_output(self):
        self.assertEqual(supervisor_tail(BytesIO()), "")
        self.assertEqual(supervisor_tail(BytesIO("180°".encode())), "180°")
        log = BytesIO("180°".encode() + b"." * 7998 + b"\xdb")
        self.assertEqual(supervisor_tail(log), r"\xb0" + "." * 7998 + r"\xdb")


class PanelPublication(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.card = Path(temporary.name)
        self.file = self.card / ("sc-stage-" + "0a" * 16 + ".gcode")
        self.report = {"path": "/sd/www/" + self.file.name}

    def test_only_one_verified_build_can_seed_the_panel(self):
        event = dict(type="result", pinned_build_transfer_and_selection=True, firmware_version="native-experimental")
        self.assertEqual(verified_build([event]), "native-experimental")
        for entries in [[], [event, event], [dict(event, type="progress")],
                        [dict(event, pinned_build_transfer_and_selection=1)]]:
            with self.subTest(entries=entries), self.assertRaises(RuntimeError):
                verified_build(entries)
        for version in [None, "", 42, "a" * 129, "x\nallow_job_pause: true", 'build"']:
            with self.subTest(version=version), self.assertRaises(RuntimeError):
                verified_build([dict(event, firmware_version=version)])

    def test_exact_published_bytes(self):
        self.file.write_bytes(b"G21\n")
        verify_panel_publication(self.card, self.report)

    def test_missing_or_changed_file(self):
        with self.assertRaises(RuntimeError):
            verify_panel_publication(self.card, self.report)
        self.file.write_bytes(b"G20\n")
        with self.assertRaises(RuntimeError):
            verify_panel_publication(self.card, self.report)

    def test_partial_or_duplicate_publication(self):
        self.file.write_bytes(b"G21\n")
        self.file.with_suffix(".part").write_bytes(b"G21\n")
        with self.assertRaises(RuntimeError):
            verify_panel_publication(self.card, self.report)

    def test_alias_or_unrelated_name(self):
        other = self.card / "other.gcode"
        other.write_bytes(b"G21\n")
        self.file.symlink_to(other)
        for path in (self.report["path"], "/sd/www/other.gcode", "/sd/www/../" + self.file.name, None):
            with self.subTest(path=path), self.assertRaises(RuntimeError):
                verify_panel_publication(self.card, {"path":path})


if __name__ == "__main__":
    unittest.main()
