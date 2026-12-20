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

    def test_receipt_must_be_complete_and_match_the_submitted_job(self):
        state = {"job_id": "test-only", "status": "running", "percent": 10, "message": "test-only"}
        (self.task / "progress.json").write_text(json.dumps(state))
        log = self.task / "dispatcher.jsonl"
        progress = json.dumps({"type": "progress", "job_id": "expected"}) + "\n"
        for job, code, ending, expected in [
            ("other", 0, "\n", "error"),
            ("expected", False, "\n", "error"),
            ("expected", 0, "", "error"),
            ("expected", 75, "\n", "error"),
            ("expected", 0, "\n", "done"),
        ]:
            with self.subTest(job=job, code=code, ending=ending):
                event = json.dumps({"type": "receipt", "job_id": job, "exit_code": code})
                log.write_text(progress + "not JSON\n[]\n" + event + ending)
                status = self.probe()
                self.assertEqual(status["status"], expected)
                if code == 75:
                    self.assertIn("75", status["error"])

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

    def test_hardware_confirmation_changes_only_private_build_defaults(self):
        spec = importlib.util.spec_from_file_location("target_job", TOOLS / "target_job.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        work = self.task / "private-build"
        (work / "firmware").mkdir(parents=True)
        original = work / "firmware/sdkconfig.defaults"
        original.write_text("CONFIG_IDF_TARGET=\"esp32s3\"\n")
        self.assertEqual(module.board_defaults(work, None), original)
        configured = module.board_defaults(work, "waveshare-original-touch-185")
        self.assertIn("CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH=y", configured.read_text())
        self.assertIn("CONFIG_SC_PROFILE_CONFIRMED=y", configured.read_text())
        self.assertNotIn("PROFILE_CONFIRMED", original.read_text())
        with self.assertRaises(ValueError):
            module.board_defaults(work, "unsupported-test-only-board")

    def test_diagnostic_overrides_take_precedence_over_latency_defaults(self):
        from types import SimpleNamespace
        spec = importlib.util.spec_from_file_location("target_job", TOOLS / "target_job.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        work = self.task / "diagnostic-build"
        (work / "firmware").mkdir(parents=True)
        latency = work / "firmware/sdkconfig.latency.defaults"
        latency.write_text("CONFIG_LOG_DEFAULT_LEVEL_WARN=y\n")
        args = SimpleNamespace(confirmed_board_profile="waveshare-original-touch-185", debug_usb=True,
                               size_optimized=False, emulate_display=False, s3_usb_local_only=True,
                               extra_config=["CONFIG_LOG_DEFAULT_LEVEL_WARN=n", "CONFIG_LOG_DEFAULT_LEVEL_NONE=y"])
        module.board_defaults_with_extra(work, args)
        self.assertTrue(latency.read_text().endswith("CONFIG_LOG_DEFAULT_LEVEL_WARN=n\nCONFIG_LOG_DEFAULT_LEVEL_NONE=y\n"))

    def test_square_target_rejects_unsupported_framed_usb_debug(self):
        for tool, args in (("remote_validate.py", ["target", "--task-dir", str(self.task / "missing")]),
                           ("target_job.py", [])):
            result = subprocess.run([sys.executable, str(TOOLS / tool), *args,
                                     "--target", "esp32c6", "--debug-usb"],
                                    capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("C6 does not support framed USB debug", result.stderr)

    def test_debug_variant_does_not_override_board_partition_selection(self):
        spec = importlib.util.spec_from_file_location("target_job", TOOLS / "target_job.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        work = self.task / "private-build"
        (work / "firmware").mkdir(parents=True)
        (work / "firmware/sdkconfig.defaults").write_text('CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions/16mb-ota.csv"\n')
        variant = module.board_defaults(work, None, debug_usb=True)
        self.assertNotIn("CONFIG_PARTITION_TABLE_CUSTOM_FILENAME", variant.read_text())
        self.assertIn("CONFIG_SC_DEBUG_USB=y", variant.read_text())

    def test_flash_bundle_preserves_sdk_offsets_and_rejects_escaped_image(self):
        spec = importlib.util.spec_from_file_location("target_job", TOOLS / "target_job.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        build = self.task / "build"
        out = self.task / "bundle"
        (build / "bootloader").mkdir(parents=True)
        (build / "config").mkdir()
        out.mkdir()
        (build / "bootloader/bootloader.bin").write_bytes(b"test-only-boot")
        (build / "app.bin").write_bytes(b"test-only-app")
        manifest = {"flash_files": {"0x0": "bootloader/bootloader.bin", "0x20000": "app.bin"}}
        (build / "flasher_args.json").write_text(json.dumps(manifest))
        (build / "flash_args").write_text("test-only-sdk-arguments")
        (build / "config/sdkconfig.json").write_text("{}")
        module.export_flash_bundle(build, out)
        self.assertEqual(json.loads((out / "flasher_args.json").read_text()), manifest)
        self.assertEqual((out / "bootloader/bootloader.bin").read_bytes(), b"test-only-boot")
        self.assertEqual((out / "app.bin").read_bytes(), b"test-only-app")
        outside = self.task / "outside.bin"
        outside.write_bytes(b"must-not-be-exported")
        manifest["flash_files"] = {"0x0": "../outside.bin"}
        (build / "flasher_args.json").write_text(json.dumps(manifest))
        with self.assertRaisesRegex(ValueError, "escapes"):
            module.export_flash_bundle(build, out)
        self.assertFalse((out / "outside.bin").exists())

    def test_emulator_requires_every_case_not_a_green_subset(self):
        spec = importlib.util.spec_from_file_location("target_job", TOOLS / "target_job.py")
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        lines = ["test.cpp:1:" + name + ":PASS" for name in module.SDK_TEST_NAMES]
        trailer = f"\n{len(lines)} Tests 0 Failures 0 Ignored\nSC_PLATFORM_UNITY_FINISHED\n"
        module.validate_sdk_transcript("\n".join(lines) + trailer)
        for transcript in ("\n".join(lines[:-1]) + trailer,
                           "\n".join(lines + [lines[0]]) + trailer,
                           "\n".join(lines) + trailer.replace("0 Ignored", "1 Ignored"),
                           "\n".join(lines).replace(":PASS", ":FAIL", 1) + trailer):
            with self.assertRaises(RuntimeError):
                module.validate_sdk_transcript(transcript)


if __name__ == "__main__":
    unittest.main()
