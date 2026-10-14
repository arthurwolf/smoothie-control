"""Runner recovery/hash boundaries, with no compilation or network access."""
import contextlib
import hashlib
import importlib.util
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]
TOOLS = ROOT / "firmware/tools"


class ValidationBoundaries(unittest.TestCase):
    def setUp(self):
        base = Path(os.environ["SC_VALIDATION_SCRATCH"])
        self.assertTrue((base / ".scratch-reaper").is_file())
        self.scratch = tempfile.TemporaryDirectory(prefix="tooling-", dir=base)
        self.addCleanup(self.scratch.cleanup)
        self.task = Path(self.scratch.name)
        (self.task / ".scratch-reaper").touch()

    def probe(self):
        result = subprocess.run([sys.executable, str(TOOLS / "remote_validate.py"), "host", "--task-dir", str(self.task), "--probe"], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        value = json.loads(result.stdout)
        self.assertTrue(value["job_id"])
        return value

    def test_missing_state_reports_unknown_without_traceback(self):
        value = self.probe()
        self.assertEqual(value["status"], "error")
        self.assertIn("unknown", value["message"])

    def test_vanished_owner_is_terminal_error(self):
        (self.task / "progress.json").write_text(json.dumps({"job_id": "test-only", "status": "running", "percent": 10, "message": "test-only"}))
        (self.task / "owner.json").write_text(json.dumps({"pid": 2147483647, "boot": Path("/proc/sys/kernel/random/boot_id").read_text().strip()}))
        self.assertEqual(self.probe()["status"], "error")

    def test_boot_change_is_terminal_error(self):
        (self.task / "progress.json").write_text(json.dumps({"job_id": "test-only", "status": "running", "percent": 10, "message": "test-only"}))
        (self.task / "owner.json").write_text(json.dumps({"pid": os.getpid(), "boot": "different-test-boot"}))
        self.assertEqual(self.probe()["status"], "error")

    def test_terminal_result_needs_no_live_process(self):
        state = {"job_id": "test-only", "status": "done", "percent": 100, "message": "test-only result"}
        (self.task / "progress.json").write_text(json.dumps(state))
        self.assertEqual(self.probe(), state)

    def test_cached_archive_must_match_pinned_digest(self):
        spec = importlib.util.spec_from_file_location("target_job", TOOLS / "target_job.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        archive = self.task / "dependency.tar.gz"
        archive.write_bytes(b"abc")
        with contextlib.redirect_stdout(io.StringIO()):
            module.download("test-only://must-not-be-fetched", archive, hashlib.sha256(b"abc").hexdigest())
        with self.assertRaisesRegex(ValueError, "checksum mismatch"):
            module.download("test-only://must-not-be-fetched", archive, "0" * 64)
        self.assertEqual(archive.read_bytes(), b"abc")


if __name__ == "__main__":
    unittest.main()
