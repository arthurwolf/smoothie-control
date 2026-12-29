"""Target-job protocol and emulator readiness regression tests."""
import importlib.util
import hashlib
import io
from pathlib import Path
import tarfile
import tempfile
import time
from types import SimpleNamespace
import unittest
import zipfile
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[3]
SPEC = importlib.util.spec_from_file_location("target_job", ROOT / "firmware/tools/target_job.py")
TARGET_JOB = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(TARGET_JOB)


class VerifiedDependencyReuse(unittest.TestCase):
    def test_private_extraction_publishes_only_an_intact_release(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            archive = root / "sdk.zip"
            for bad in ("sdk/../escape", "/absolute", "another/tools/idf.py", "sdk/path\\file"):
                with zipfile.ZipFile(archive, "w") as fixture:
                    fixture.writestr("sdk/tools/idf.py", b"fixture")
                    fixture.writestr(bad, b"wrong")
                with self.assertRaises(ValueError):
                    TARGET_JOB.extract_sdk(archive, root)
                self.assertEqual(list(root.iterdir()), [archive])
            with zipfile.ZipFile(archive, "w") as fixture:
                fixture.writestr("sdk/tools/idf.py", b"fixture")
            TARGET_JOB.extract_sdk(archive, root)
            with patch.object(zipfile, "ZipFile", side_effect=AssertionError("unexpected second extraction")):
                TARGET_JOB.extract_sdk(archive, root)
            self.assertEqual((root / "sdk/tools/idf.py").read_bytes(), b"fixture")

    def test_extraction_preserves_an_existing_unmarked_directory(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "sdk").mkdir()
            (root / "sdk/original").write_bytes(b"preserve")
            with self.assertRaises(FileExistsError):
                TARGET_JOB.extract_sdk(root / "sdk.zip", root)
            self.assertEqual((root / "sdk/original").read_bytes(), b"preserve")

    def test_cold_and_warm_runtime_sources_preserve_active_build_inputs(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            old = root / "wasm-micro-runtime-WAMR-2.4.4"
            old.mkdir()
            (old / "active").write_bytes(b"untouched")
            archive = root / "runtime.tar.gz"
            with tarfile.open(archive, "w:gz") as bundle:
                item = tarfile.TarInfo(old.name + "/build-scripts/runtime_lib.cmake")
                item.size = 7
                bundle.addfile(item, io.BytesIO(b"fixture"))
            digest = hashlib.sha256(archive.read_bytes()).hexdigest()
            runtime = TARGET_JOB.prepare_wamr(archive, digest)
            self.assertNotEqual(runtime, old)
            entry = runtime / "build-scripts/runtime_lib.cmake"
            self.assertEqual(entry.read_bytes(), b"fixture")
            with patch.object(tarfile, "open", side_effect=AssertionError("unexpected second extraction")):
                self.assertEqual(TARGET_JOB.prepare_wamr(archive, digest), runtime)
            self.assertEqual((old / "active").read_bytes(), b"untouched")
            entry.unlink()
            with self.assertRaises(FileExistsError):
                TARGET_JOB.prepare_wamr(archive, digest)

    def test_incomplete_runtime_bundle_is_not_published(self):
        with tempfile.TemporaryDirectory() as folder:
            archive = Path(folder) / "runtime.tar.gz"
            with tarfile.open(archive, "w:gz") as bundle:
                bundle.addfile(tarfile.TarInfo("runtime/readme"))
            with self.assertRaisesRegex(ValueError, "runtime source tree"):
                TARGET_JOB.prepare_wamr(archive, hashlib.sha256(archive.read_bytes()).hexdigest())
            self.assertEqual(list(Path(folder).iterdir()), [archive])

    def test_bad_download_never_becomes_a_cached_archive(self):
        body = bytes(range(256)) * 1025
        expected = hashlib.sha256(body).hexdigest()
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            path = root / "toolchain.zip"
            with patch.object(TARGET_JOB.urllib.request, "urlopen", side_effect=[io.BytesIO(body[:-1]), io.BytesIO(body)]):
                with self.assertRaisesRegex(ValueError, "checksum mismatch"):
                    TARGET_JOB.download("test-only://archive", path, expected)
                self.assertEqual(list(root.iterdir()), [])
                TARGET_JOB.download("test-only://archive", path, expected)
            self.assertEqual(path.read_bytes(), body)
            with patch.object(TARGET_JOB.urllib.request, "urlopen", side_effect=AssertionError("unexpected network")):
                TARGET_JOB.download("test-only://archive", path, expected)
                with self.assertRaisesRegex(ValueError, "checksum mismatch"):
                    TARGET_JOB.download("test-only://archive", path, "0" * 64)

    def test_concurrent_publication_checks_the_winning_bytes(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "sdk.zip"
            def open_fixture(*args, **kwargs):
                path.write_bytes(b"other writer")
                return io.BytesIO(b"fixture")
            with patch.object(TARGET_JOB.urllib.request, "urlopen", side_effect=open_fixture):
                with self.assertRaisesRegex(ValueError, "checksum mismatch"):
                    TARGET_JOB.download("test-only://archive", path, hashlib.sha256(b"fixture").hexdigest())
            self.assertEqual(path.read_bytes(), b"other writer")
            self.assertEqual(list(path.parent.iterdir()), [path])

    def test_matching_archive_is_copied_without_altering_source(self):
        reuse = getattr(TARGET_JOB, "reuse_verified_archive", None)
        self.assertIsNotNone(reuse, "verified dependency reuse is unavailable")
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            source, destination = root / "existing", root / "candidate"
            source.write_bytes(b"verified fixture")
            digest = hashlib.sha256(b"verified fixture").hexdigest()
            self.assertTrue(reuse(source, destination, digest))
            self.assertEqual(destination.read_bytes(), b"verified fixture")
            self.assertEqual(source.read_bytes(), b"verified fixture")

    def test_mismatch_or_existing_destination_never_overwrites_data(self):
        reuse = getattr(TARGET_JOB, "reuse_verified_archive", None)
        self.assertIsNotNone(reuse, "verified dependency reuse is unavailable")
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            source, destination = root / "existing", root / "candidate"
            source.write_bytes(b"wrong")
            digest = hashlib.sha256(b"expected").hexdigest()
            self.assertFalse(reuse(source, destination, digest))
            self.assertFalse(destination.exists())
            destination.write_bytes(b"preserve")
            self.assertFalse(reuse(source, destination, digest))
            self.assertEqual(destination.read_bytes(), b"preserve")


class DiagnosticEndpointConfiguration(unittest.TestCase):
    def test_https_screen_editor_url_reaches_both_defaults(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "firmware").mkdir()
            primary = root / "firmware/sdkconfig.defaults"
            latency = root / "firmware/sdkconfig.latency.defaults"
            primary.touch()
            latency.touch()
            setting = 'CONFIG_SC_SCREEN_AI_PRIMARY_URL="https://screen-edit.invalid:443/api/edit"'
            args = SimpleNamespace(confirmed_board_profile=None, debug_usb=False, size_optimized=False,
                                   emulate_display=True, s3_usb_local_only=False, extra_config=[setting])
            with patch.object(TARGET_JOB, "board_defaults", return_value=primary):
                TARGET_JOB.board_defaults_with_extra(root, args)
                self.assertIn(setting, primary.read_text().splitlines())
                self.assertIn(setting, latency.read_text().splitlines())
                args.extra_config = [setting + "\nCONFIG_SC_MACHINE_ENABLED=y"]
                with self.assertRaises(ValueError):
                    TARGET_JOB.board_defaults_with_extra(root, args)


class SharedToolSelection(unittest.TestCase):
    def test_sdk_only_uses_separate_emulator_dependency_cache(self):
        physical = SimpleNamespace(sdk_tests_only=False, network_tests_only=False, emulate_display=False, reuse_emulator_toolchain=False)
        self.assertFalse(TARGET_JOB.uses_emulator_dependency_cache(physical))
        physical.sdk_tests_only = True
        self.assertTrue(TARGET_JOB.uses_emulator_dependency_cache(physical))

    def test_s3_application_prepares_qemu_before_releasing_shared_lock(self):
        self.assertTrue(TARGET_JOB.needs_qemu_tools("esp32s3", False, False))

    def test_c6_image_build_does_not_install_s3_qemu(self):
        self.assertFalse(TARGET_JOB.needs_qemu_tools("esp32c6", False, False))

    def test_network_emulation_has_qemu_even_when_target_flag_is_c6(self):
        self.assertTrue(TARGET_JOB.needs_qemu_tools("esp32c6", False, True))

    def test_rescue_build_skips_qemu_tools(self):
        self.assertFalse(TARGET_JOB.needs_qemu_tools("esp32s3", True, False))


class ContentFrameReadiness(unittest.TestCase):
    def test_screen_wait_accepts_a_later_screen_after_an_intermediate_frame(self):
        class Client:
            responses = iter(["screen=settings", "screen=shared-interfaces"])
            def request(self, command):
                self.assert_command = command
                return next(self.responses)
        client = Client()
        TARGET_JOB.wait_for_screen_identity(client, "shared-interfaces", attempts=2, pause=lambda: None)
        self.assertEqual(client.assert_command, "health")

    def test_screen_wait_fails_if_navigation_never_reaches_expected_screen(self):
        class Client:
            def request(self, command):
                return "screen=settings"
        with self.assertRaisesRegex(RuntimeError, "screen=settings"):
            TARGET_JOB.wait_for_screen_identity(Client(), "shared-interfaces", attempts=2, pause=lambda: None)

    def test_screen_identity_requires_exact_reported_screen(self):
        TARGET_JOB.require_screen_identity("ready=1 screen=shared-interfaces mode=local", "shared-interfaces")
        for response in ("ready=1", "screen=shared-interfaces-old", "screen=other"):
            with self.assertRaises(RuntimeError):
                TARGET_JOB.require_screen_identity(response, "shared-interfaces")

    def test_navigation_wait_drains_a_stable_snapshot_of_a_busy_trace(self):
        class BusyTraceClient:
            def __init__(self):
                self.commands = []

            def request(self, command):
                self.commands.append(command)
                if command != "log-batch 1":
                    raise RuntimeError("the live trace advanced past the initial snapshot")
                return "1 10 input_dispatch 0 0|2 11 frame_scene 3 91|3 12 frame_submit 44 91|4 13 frame_complete 2 44"

        client = BusyTraceClient()
        self.assertEqual(TARGET_JOB.wait_after_input(client, 1, True, 1, "busy animation"), 5)
        self.assertEqual(client.commands, ["log-batch 1"])

    def test_navigation_wait_correlates_frame_across_snapshots(self):
        class TraceClient:
            def request(self, command):
                return {"log-batch 1": "1 10 input_dispatch 0 0|2 11 frame_scene 3 91",
                        "log-batch 3": "3 12 frame_submit 44 91|4 13 frame_complete 2 44"}[command]

        self.assertEqual(TARGET_JOB.wait_after_input(TraceClient(), 1, True, 1, "split frame"), 5)

    def test_trace_window_rejects_gaps_and_mixed_replies(self):
        for response in ("2 11 frame_scene 3 91", "lost 2|2 11 frame_scene 3 91", "bad", "|" * 16):
            with self.assertRaises(RuntimeError):
                TARGET_JOB.TraceWindow(SimpleNamespace(request=lambda command: response)).request("log 1")

    def test_internal_demo_skips_the_sd_content_delay_gate(self):
        self.assertFalse(TARGET_JOB.defer_emulator_probe_for_sd(True, 10, 0))
        self.assertTrue(TARGET_JOB.defer_emulator_probe_for_sd(False, 10, 20))
        self.assertTrue(TARGET_JOB.defer_emulator_probe_for_sd(False, 330, 0))
        self.assertTrue(TARGET_JOB.defer_emulator_probe_for_sd(False, 400, 14))
        self.assertFalse(TARGET_JOB.defer_emulator_probe_for_sd(False, 330, 15))
        self.assertFalse(TARGET_JOB.defer_emulator_probe_for_sd(False, 450, 0))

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
                if command in ("trace 0", "trace navigation"):
                    return ""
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

    def test_trace_request_timeout_retains_recent_records_and_original_error(self):
        class TraceClient:
            def request(self, command):
                if command == "log 0":
                    return "1 20 frame_scene 3 91"
                raise TimeoutError("reply timeout; input outcome may be unknown")

        with self.assertRaises(TimeoutError) as failure:
            TARGET_JOB.wait_for_presented_frame(TraceClient(), timeout=5)
        self.assertIn("reply timeout; input outcome may be unknown", str(failure.exception))
        self.assertIn("1:frame_scene(3,91)", str(failure.exception))

    def test_navigation_timeout_identifies_missing_input_and_trace_loss(self):
        class TraceClient:
            def request(self, command):
                if command == "log 0":
                    return "lost 24"
                raise TimeoutError("reply timeout")

        with self.assertRaises(TimeoutError) as failure:
            TARGET_JOB.wait_for_presented_frame(TraceClient(), timeout=5, require_input=True)
        self.assertIn("input_dispatch_seen=false", str(failure.exception))
        self.assertIn("trace_loss_events=1", str(failure.exception))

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

    def test_trace_cursor_reads_one_boundary_without_draining_the_ring(self):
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
        self.assertEqual(client.commands, ["trace 0", "log 18446744073709551615", "trace navigation"])
        self.assertTrue(client.tracing)

    def test_trace_boundary_rejects_lost_reset_and_non_end_replies(self):
        for reply in ("lost 22", "end 3", "50 1 frame_scene 3 2", "end invalid"):
            commands = []

            def request(command):
                commands.append(command)
                return reply

            with self.assertRaises(RuntimeError):
                TARGET_JOB.trace_next_cursor(SimpleNamespace(request=request), 40)
            self.assertEqual(commands[-1], "trace navigation")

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


class DiagnosticArtifactExport(unittest.TestCase):
    def test_export_retains_image_and_configuration_without_symbol_files(self):
        export = getattr(TARGET_JOB, "export_diagnostic_image", None)
        self.assertIsNotNone(export, "diagnostic image export is unavailable")
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            build, output = root / "build", root / "output"
            (build / "config").mkdir(parents=True)
            output.mkdir()
            (build / "smoothie_control_panel.bin").write_bytes(b"test application")
            (build / "smoothie_control_panel.elf").write_bytes(b"large debug symbols")
            (build / "config/sdkconfig.json").write_text('{"CONFIG_TEST": true}')
            export(build, output, "smoothie_control_panel")
            self.assertEqual((output / "smoothie_control_panel.bin").read_bytes(), b"test application")
            self.assertEqual((output / "sdkconfig.json").read_text(), '{"CONFIG_TEST": true}')
            self.assertEqual(sorted(p.name for p in output.iterdir()), ["sdkconfig.json", "smoothie_control_panel.bin"])
            self.assertEqual((build / "smoothie_control_panel.elf").read_bytes(), b"large debug symbols")

    def test_missing_image_is_an_error_not_an_empty_success(self):
        export = getattr(TARGET_JOB, "export_diagnostic_image", None)
        self.assertIsNotNone(export, "diagnostic image export is unavailable")
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            build, output = root / "build", root / "output"
            (build / "config").mkdir(parents=True)
            output.mkdir()
            (build / "config/sdkconfig.json").write_text("{}")
            with self.assertRaises(FileNotFoundError):
                export(build, output, "smoothie_control_panel")
            self.assertFalse(any(output.iterdir()))


if __name__ == "__main__":
    unittest.main()
