"""Target-job protocol and emulator readiness regression tests."""
import importlib.util
from pathlib import Path
import time
import unittest

ROOT = Path(__file__).resolve().parents[3]
SPEC = importlib.util.spec_from_file_location("target_job", ROOT / "firmware/tools/target_job.py")
TARGET_JOB = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(TARGET_JOB)


class SharedToolSelection(unittest.TestCase):
    def test_s3_application_prepares_qemu_before_releasing_shared_lock(self):
        self.assertTrue(TARGET_JOB.needs_qemu_tools("esp32s3", False, False))

    def test_c6_image_build_does_not_install_s3_qemu(self):
        self.assertFalse(TARGET_JOB.needs_qemu_tools("esp32c6", False, False))

    def test_network_emulation_has_qemu_even_when_target_flag_is_c6(self):
        self.assertTrue(TARGET_JOB.needs_qemu_tools("esp32c6", False, True))

    def test_rescue_build_skips_qemu_tools(self):
        self.assertFalse(TARGET_JOB.needs_qemu_tools("esp32s3", True, False))


class ContentFrameReadiness(unittest.TestCase):
    def test_internal_demo_skips_the_sd_content_delay_gate(self):
        self.assertFalse(TARGET_JOB.defer_emulator_probe_for_sd(True, 10))
        self.assertFalse(TARGET_JOB.defer_emulator_probe_for_sd(True, 329))
        self.assertTrue(TARGET_JOB.defer_emulator_probe_for_sd(False, 10))
        self.assertFalse(TARGET_JOB.defer_emulator_probe_for_sd(False, 330))

    def test_navigation_wait_ignores_animation_frames_before_input_dispatch(self):
        class TraceClient:
            def __init__(self):
                self.records = iter([
                    "1 10 frame_scene 0 90", "2 11 frame_submit 1 90",
                    "3 12 frame_complete 0 1", "4 13 input_dispatch 0 0",
                    "5 14 frame_scene 0 91", "6 15 frame_submit 2 91",
                    "7 16 frame_complete 0 2",
                ])

            def request(self, command):
                return next(self.records)

        cursor = TARGET_JOB.wait_after_input(
            TraceClient(), 0, True, 60, "button activation")
        self.assertEqual(cursor, 8)

    def test_expired_navigation_deadline_prevents_an_extra_trace_read(self):
        class TraceClient:
            def request(self, command):
                raise AssertionError("expired frame deadline must not issue another request")

        with self.assertRaisesRegex(TimeoutError, "no completed package frame"):
            TARGET_JOB.wait_for_presented_frame(
                TraceClient(), timeout=10, deadline=time.monotonic() - 1)

    def test_expired_nontraced_navigation_deadline_does_not_sleep(self):
        with self.assertRaisesRegex(TimeoutError, "navigation deadline expired"):
            TARGET_JOB.wait_after_input(
                object(), 0, False, 60, "test", deadline=time.monotonic() - 1)

    def test_frame_timeout_retains_recent_scene_trace_for_diagnosis(self):
        class TraceClient:
            def request(self, command):
                return "1 20 frame_scene 3 91" if command == "log 0" else "end 2"

        with self.assertRaisesRegex(TimeoutError, r"1:frame_scene\(3,91\)"):
            TARGET_JOB.wait_for_presented_frame(TraceClient(), timeout=0.01)

    def test_asset_counter_is_not_a_scene_record(self):
        cursor, record = TARGET_JOB.parse_trace_record("17 8042 frame_assets 0 91")

        self.assertEqual(cursor, 18)
        self.assertEqual(record, (17, "frame_assets", 0, 91))

    def test_scene_record_is_identified_for_startup_trace(self):
        cursor, record = TARGET_JOB.parse_trace_record("18 8090 frame_scene 3 91")

        self.assertEqual(cursor, 19)
        self.assertEqual(record, (18, "frame_scene", 3, 91))

    def test_end_and_ring_loss_records_advance_without_claiming_readiness(self):
        self.assertEqual(TARGET_JOB.parse_trace_record("end 18"), (18, None))
        self.assertEqual(TARGET_JOB.parse_trace_record("lost 24"), (24, None))

    def test_trace_cursor_freezes_a_live_navigation_trace_before_draining(self):
        class TraceClient:
            def __init__(self):
                self.commands = []
                self.tracing = True
                self.sequence = 1

            def request(self, command):
                self.commands.append(command)
                if command == "trace 0":
                    self.tracing = False
                    return "OK"
                if command == "trace navigation":
                    self.tracing = True
                    return "OK"
                if command.startswith("log "):
                    cursor = int(command.split()[1])
                    if cursor < self.sequence:
                        sequence = self.sequence
                        self.sequence += int(self.tracing)
                        return f"{sequence} 20 frame_scene 3 91"
                    return f"end {self.sequence + 1}"
                raise AssertionError(f"unexpected debug command: {command}")

        client = TraceClient()

        cursor = TARGET_JOB.trace_next_cursor(client)

        self.assertEqual(cursor, 2)
        self.assertEqual(client.commands, ["trace 0", "log 0", "log 2", "trace navigation"])
        self.assertTrue(client.tracing)

    def test_startup_wait_requires_a_completed_package_frame(self):
        class TraceClient:
            responses = iter(("end 1", "1 20 frame_scene 3 91",
                              "2 21 frame_assets 0 91", "3 22 frame_submit 44 91",
                              "4 23 frame_complete 2 44"))

            def __init__(self):
                self.commands = []

            def request(self, command):
                self.commands.append(command)
                return next(self.responses)

        client = TraceClient()
        cursor, result = TARGET_JOB.wait_for_content_frame(client)

        self.assertEqual(cursor, 5)
        self.assertEqual(result, "frame_complete presentation=44 revision=91")
        self.assertEqual(client.commands, ["log 0", "log 1", "log 2", "log 3", "log 4"])

    def test_frame_completion_must_match_the_scene_revision(self):
        class TraceClient:
            responses = iter(("1 20 frame_scene 3 92", "2 21 frame_submit 44 91",
                              "3 22 frame_complete 2 44", "4 23 frame_submit 45 92",
                              "5 24 frame_complete 2 45"))

            def request(self, command):
                return next(self.responses)

        cursor, result = TARGET_JOB.wait_for_presented_frame(TraceClient(), timeout=2)

        self.assertEqual(cursor, 6)
        self.assertEqual(result, "frame_complete presentation=45 revision=92")

    def test_ring_loss_discards_partial_frame_correlations(self):
        class TraceClient:
            responses = iter(("1 20 frame_scene 3 91", "2 21 frame_submit 44 91",
                              "lost 4", "4 22 frame_complete 2 44",
                              "5 23 frame_scene 3 91", "6 24 frame_submit 45 91",
                              "7 25 frame_complete 2 45"))

            def request(self, command):
                return next(self.responses)

        cursor, result = TARGET_JOB.wait_for_presented_frame(TraceClient(), timeout=2)

        self.assertEqual(cursor, 8)
        self.assertEqual(result, "frame_complete presentation=45 revision=91")

    def test_initial_screen_waits_for_icons_to_finish_repainting(self):
        class TraceClient:
            responses = iter(("1 20 frame_scene 3 91", "2 21 frame_submit 44 91",
                              "3 22 frame_complete 2 44", "4 23 frame_scene 3 91",
                              "5 24 frame_assets 0 91", "6 25 frame_submit 45 91",
                              "7 26 frame_complete 2 45"))

            def request(self, command):
                return next(self.responses)

        cursor, result = TARGET_JOB.wait_for_content_frame(TraceClient(), timeout=2)

        self.assertEqual(cursor, 8)
        self.assertEqual(result, "frame_complete presentation=45 revision=91")

    def test_malformed_trace_record_fails_closed(self):
        with self.assertRaisesRegex(RuntimeError, "malformed trace record"):
            TARGET_JOB.parse_trace_record("18 8090 frame_scene")
        with self.assertRaisesRegex(RuntimeError, "malformed trace record"):
            TARGET_JOB.parse_trace_record("end 0")


if __name__ == "__main__":
    unittest.main()
