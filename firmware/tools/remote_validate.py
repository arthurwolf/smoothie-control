#!/usr/bin/env python3
"""Run firmware validation through ni-build, with a boot-aware Ilium probe.

Use --probe on the same task directory for the cheap monitor command. Output
must be an existing task-owned scratch folder under a mounted scratch disk.
"""
import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys


def write(path, value):
    pending = path.with_suffix(".new")
    pending.write_text(json.dumps(value))
    pending.replace(path)


BOOT_ID = Path("/proc/sys/kernel/random/boot_id")


def process_start(process):
    # Field 22 follows a parenthesized process name that can contain spaces.
    return (process / "stat").read_text().rsplit(")", 1)[1].split()[19]


def runner_alive(task):
    try:
        owner = json.loads((task / "owner.json").read_text())
        if owner["boot"] != BOOT_ID.read_text().strip():
            return False
        process = Path("/proc") / str(owner["pid"])
        if "start_ticks" in owner and process_start(process) != owner["start_ticks"]:
            return False
        return any(arg.endswith(b"remote_validate.py") for arg in (process / "cmdline").read_bytes().split(b"\0"))
    except (OSError, KeyError, ValueError, IndexError, TypeError):
        return False


def receipt_exit(log):
    # The dispatcher publishes this event after verifying the output archive.
    # Its receipt file can still be incomplete when first visible on disk.
    if not log.is_file():
        return None
    submitted = None
    with log.open("rb") as stream:
        for line in stream:
            if not line.endswith(b"\n"):
                break
            try:
                event = json.loads(line)
            except (UnicodeDecodeError, json.JSONDecodeError):
                continue
            if not isinstance(event, dict):
                continue
            job = event.get("job_id")
            if not isinstance(job, str) or not job:
                continue
            if submitted is None and event.get("type") == "progress":
                submitted = job
            if job == submitted and event.get("type") == "receipt" and type(event.get("exit_code")) is int:
                return event["exit_code"]
    return None


def probe_state(task, mode):
    state = task / "progress.json"
    value = json.loads(state.read_text())
    if value["status"] != "running":
        return value
    alive = runner_alive(task)
    code = receipt_exit(task / "dispatcher.jsonl")
    if not alive:
        value = json.loads(state.read_text())
        if value["status"] != "running":
            return value
        if code is None:
            value.update(status="error", message="ESP32 validation owner unavailable, outcome unknown",
                         error="Missing or changed process identity without a result")
            return value
    if code is not None:
        # This monitor covers execution. The dispatcher owns subsequent cleanup.
        value.update(status="error" if code else "done", percent=100,
                     message=f"ESP32 {mode} receipt exit {code}, dispatcher cleanup unconfirmed",
                     details="What: Smoothie Control firmware validation\nWhy: Check the requested build or tests"
                             f"\nNow: Verified receipt exit {code}\nNext: Inspect output and confirm cleanup")
        if code:
            value["error"] = f"Remote validation receipt exit {code}"
    return value


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=("host", "target", "qemu", "emulate", "network"))
    parser.add_argument("--task-dir", required=True, type=Path)
    parser.add_argument("--probe", action="store_true")
    parser.add_argument("--debug-usb", action="store_true")
    parser.add_argument("--s3-usb-local-only", action="store_true")
    parser.add_argument("--rescue-only", action="store_true")
    parser.add_argument("--recovery-fixture", action="store_true")
    parser.add_argument("--target", choices=("esp32s3", "esp32c6"), default="esp32s3")
    parser.add_argument("--size-optimized", action="store_true")
    parser.add_argument("--reuse-emulator-toolchain", action="store_true",
                        help="Use the separately locked, pinned emulator toolchain cache for a target build")
    parser.add_argument("--diagnostic-image-only", action="store_true")
    parser.add_argument("--internal-demo", action="store_true")
    parser.add_argument("--emulate-sd-import", action="store_true")
    parser.add_argument("--emulate-scenario", metavar="PATH[:ARGS]", help="emulate only: repository-relative scenario script run after Home (see target_job.py)")
    parser.add_argument("--extra-config", action="append", default=[], metavar="CONFIG_NAME=VALUE", help="Diagnostic Kconfig override appended to a confirmed-profile target build (repeatable)")
    parser.add_argument("--suite", choices=("all", "storage", "storage-embedded", "storage-benchmark", "checked-set", "pack-loader", "screen-source", "screen-packs", "compile-service", "background-checker", "sd-select", "content-files", "mtp", "catalogue", "sd-writes", "volume", "target-job", "profiles", "recovery", "rescue-client", "folder-import-client", "folder-import-command", "emulated-sd", "font-import", "font-files", "font-staging", "font-validation", "import-wire", "sd-shell", "http-file", "import-controller", "import-worker-syntax", "browser-catalogue", "boot-trace", "executor", "executor-stress", "interactions", "transport", "display", "inputs", "entry", "settings", "settings-core", "settings-store", "online", "latency", "interfaces", "debug", "themeprobe"), default="all")
    parser.add_argument("--confirmed-board-profile", choices=("waveshare-original-touch-185","elecrow-crowpanel-advance-50","waveshare-349-bar","waveshare-241-amoled"))
    args = parser.parse_args()
    if args.diagnostic_image_only and (args.mode != "target" or not args.debug_usb or not args.confirmed_board_profile or args.rescue_only):
        parser.error("Diagnostic image export requires a confirmed physical application profile and debug USB")
    if args.recovery_fixture and not args.rescue_only:
        parser.error("Fault fixture requires rescue-only")
    if args.internal_demo and args.mode != "emulate":
        parser.error("Internal-demo qualification applies only to emulation")
    if args.emulate_sd_import and (args.mode != "emulate" or args.internal_demo):
        parser.error("SD import qualification requires emulation with SD")
    if args.emulate_scenario and (args.mode != "emulate" or args.emulate_scenario.startswith("/") or ".." in args.emulate_scenario.partition(":")[0]):
        parser.error("--emulate-scenario takes a repository-relative script path and applies only to emulation")
    if args.rescue_only and (args.mode != "target" or args.target != "esp32s3"):
        parser.error("Rescue applies only to S3 target builds")
    if args.debug_usb and args.mode != "target":
        parser.error("Debug USB option applies only to target builds")
    if args.debug_usb and args.target == "esp32c6":
        parser.error("C6 does not support framed USB debug; use its serial console")
    if args.s3_usb_local_only and (args.mode != "target" or args.target != "esp32s3" or
                                   args.confirmed_board_profile != "waveshare-original-touch-185" or
                                   not args.debug_usb or args.rescue_only):
        parser.error("USB-only health needs confirmed S3 target with debug USB")
    if args.target != "esp32s3" and args.mode != "target":
        parser.error("The esp32c6 target applies only to target builds")
    if args.size_optimized and args.mode != "target":
        parser.error("Size optimization option applies only to target builds")
    if args.reuse_emulator_toolchain and (args.mode != "target" or args.target != "esp32s3"):
        parser.error("Emulator toolchain cache reuse applies only to S3 target builds")
    if args.confirmed_board_profile and args.mode != "target":
        parser.error("Confirmed hardware profile applies only to target builds")
    import re as _re
    for item in args.extra_config:
        if not _re.fullmatch(r"CONFIG_[A-Z0-9_]+=[A-Za-z0-9_\"\./:\-]+", item):
            parser.error("Invalid --extra-config: " + item)
    if args.extra_config and not ((args.mode == "target" and args.confirmed_board_profile) or args.mode == "emulate"):
        parser.error("--extra-config needs a confirmed-profile target build or an emulate run")
    task = args.task_dir.resolve(strict=True)
    if not any(task.is_relative_to(Path(root)) for root in ("/media/arthur/build", "/media/arthur/tmp")) or not (task / ".scratch-reaper").is_file():
        parser.error("Use an explicitly marked task-owned scratch directory")
    state_file = task / "progress.json"
    if args.probe:
        if not state_file.exists():
            print(json.dumps({"job_id": "smoothie-control-esp32-" + task.name,
                "status": "error", "percent": 0,
                "message": "ESP32 validation state is missing; outcome unknown",
                "error": "Runner has not recorded its boot/process identity or progress"}))
            return
        value = probe_state(task, args.mode)
        print(json.dumps(value))
        return
    if state_file.exists():
        parser.error("Refuse to overwrite another attempt; use a fresh marked directory")
    write(task / "owner.json", {"pid": os.getpid(), "boot": BOOT_ID.read_text().strip(),
                                "start_ticks": process_start(Path("/proc/self"))})
    subject = {"host":"host regression tests", "target":"ESP-IDF target compilation", "qemu":"SDK execution in QEMU", "emulate":"full app in QEMU with emulated display", "network":"real network QEMU acceptance"}[args.mode]
    value = {"job_id": "smoothie-control-esp32-" + task.name, "status": "running", "percent": 10,
             "message": "ESP32 " + subject + " - remote job submitted (step 1 of 2)",
             "details": "What: Smoothie Control ESP32 firmware validation\nWhy: Qualify authored firmware source\nNow: Submission is stage 1 of 2; no pass inferred\nNext: Retrieve verified remote result\nWatch: No flashing or machine connection"}
    write(state_file, value)
    source = Path(__file__).resolve().parents[2]
    output = task / "outputs"
    output.mkdir()
    includes = ["firmware/tests/host", "firmware/components/sc_platform/include/sc_platform/base.hpp", "firmware/components/sc_platform/system/allocation.cpp", "firmware/components/sc_platform/system/executor.cpp", "contracts/native/include", "firmware/components/sc_platform/include", "firmware/components/sc_platform/update/content.cpp", "firmware/components/sc_platform/update/firmware.cpp", "firmware/components/sc_platform/update/trust.cpp", "firmware/components/sc_platform/storage/volume.cpp", "firmware/components/sc_platform/storage/content_files.cpp", "firmware/components/sc_platform/storage/mtp_responder.cpp", "firmware/components/sc_platform/storage/settings.cpp", "firmware/components/sc_platform/storage/gesture_preferences.cpp", "firmware/components/sc_platform/storage/favorite_editor.cpp", "firmware/components/sc_platform/storage/gesture_editor.cpp", "firmware/components/sc_platform/board/profiles.cpp", "firmware/components/sc_platform/input/inputs.cpp", "firmware/components/sc_platform/input/button_edges.cpp", "firmware/components/sc_platform/display/editor.cpp", "firmware/components/sc_platform/display/dialog.cpp", "firmware/components/sc_platform/display/entry_model.cpp", "firmware/components/sc_platform/transport/endpoint.cpp", "firmware/components/sc_platform/transport/network.cpp", "firmware/components/sc_platform/transport/online.cpp", "firmware/components/sc_platform/transport/http_get.cpp", "firmware/components/sc_platform/system/settings_store.cpp", "native/core/include", "native/core/src/content.cpp", "native/core/src/content_decode.cpp", "native/core/src/internal.hpp"] if args.mode == "host" else ["firmware", "contracts/native", "native/core/CMakeLists.txt", "native/core/include", "native/core/src", "native/machine", "native/plugins"]
    if args.mode == "host":
        includes.extend([
                         "firmware/components/sc_platform/system/wifi_preferences.cpp",
                         "firmware/components/sc_platform/transport/network_time.cpp",
                         "firmware/components/sc_platform/storage/interface_flash.cpp",
                         "firmware/components/sc_platform/storage/sd_select.cpp"])
        includes.append("firmware/components/sc_platform/storage/screen_edit.cpp")
        includes.append("firmware/components/sc_platform/storage/interface_folders.cpp")
        includes.append("native/core")
        includes.append("contracts/fixtures")
        includes.append("tools/screen-compiler/targets.txt")  # screen_compiler_cases.cpp compiles the demo for every board target
    else:
        # sc_plugins hosts the screen compiler module (compiler_job.hpp); sc_platform hashes data/system/ into
        # compiler_digest.hpp (plan Tasks 6.2-6.3).
        includes.extend(["native/compiler-wasm/include", "data/system"])
    if args.mode == "qemu":
        includes.append("examples/shared-screens/machine-v1/probing/review.yaml")
    includes.append("demos/3d-printer")
    if args.mode == "host":
        includes.append("firmware/recovery/include/sc_recovery_policy.h")
    includes.append("demos/c6-compact")
    includes.append("themes")
    if args.mode in ("target", "host"):
        includes.append("examples/shared-screens")  # embed_demo.py resolves the demo's shared/ members from here (host run.sh and the C6 target embed the demo)
    if args.mode == "host" and args.suite in ("all", "inputs"):
        includes.append("examples/control-settings")
    if args.mode == "host" and args.suite == "debug":
        includes.extend(["firmware/components/sc_platform/system/debug.cpp", "firmware/tools/debug_client.py"])
    if args.mode == "host" and args.suite == "all":
        includes.append("firmware/components/sc_platform/system/boot_trace.cpp")
    if args.mode == "host" and args.suite in ("all", "recovery"):
        includes.append("firmware/components/sc_platform/system/recovery_boot.cpp")
    if args.mode == "host" and args.suite in ("all", "sd-writes"):
        # The single-writer scan needs every firmware source it audits, not only compiled ones.
        includes.extend(["firmware/tests/tooling/check_sd_writes.py", "firmware/tests/tooling/sd_write_allowlist.txt",
                         "firmware/tests/tooling/test_check_sd_writes.py", "firmware/components", "firmware/main"])
    if args.mode == "host" and args.suite == "rescue-client":
        includes.extend(["firmware/tools/rescue_client.py", "firmware/tests/tooling/test_rescue_client.py"])
    if args.mode == "host" and args.suite == "target-job":
        includes.extend(["firmware/tools/target_job.py", "firmware/tests/tooling/test_target_job.py"])
    if args.mode == "emulate" and args.emulate_scenario:
        includes.append(args.emulate_scenario.partition(":")[0])
        if "emulate_scenario_plugin_hello" in args.emulate_scenario:
            includes.append("demos/plugin-hello")
    if args.mode == "emulate":
        includes.extend(["firmware/tools/debug_client.py", "firmware/tools/emulated_sd_host.py", "firmware/tools/build_sd_content.py", "firmware/tools/content_tree.py",
                         "firmware/tools/generate_sd_fonts.py", "examples/interface-sets", "examples/shared-screens"])
    if args.mode=="host":
        includes.extend(["native/core", "contracts/fixtures"])
    includes.append("firmware/components/sc_platform/storage/builtin_demo.cpp")
    includes.append("firmware/components/sc_platform/storage/builtin_content.cpp")
    includes.extend(["firmware/sdkconfig.crowpanel-advance-50.defaults", "firmware/Kconfig.projbuild"])  # crowpanel_memory_budget.test.py reads them in host mode
    includes.extend(["firmware/tools/embed_demo.py", "firmware/tools/content_tree.py"])  # embed_demo.py imports content_tree.py
    # Compiled packs (plan Phase 4): the host suites and the firmware build compile sc-compile and the system screens.
    includes.extend(["tools/screen-compiler", "firmware/content", "firmware/tools/list_targets.py"])
    if args.mode == "host":
        includes.extend(["firmware/components/sc_platform/storage/compile_service.cpp",
                         "firmware/components/sc_platform/storage/native_compiler_backend.cpp",
                         "firmware/components/sc_platform/storage/pack_loader.cpp",
                         "firmware/components/sc_platform/storage/pack_read_ahead.cpp",
                         "firmware/components/sc_platform/storage/screen_source.cpp",
                         "firmware/components/sc_platform/storage/background_checker.cpp",
                         "firmware/components/sc_platform/update/system_files.cpp"])  # firmware_update.test.cpp (plan Task 6.7)
    if args.mode == "host" and args.suite in ("all", "settings", "settings-core"):
        includes.append("firmware/tests/tooling/test_diagnostic_configuration.py")
    if args.mode == "host":
        includes.append("firmware/components/sc_platform/system/configuration.cpp")
        includes.append("firmware/components/sc_platform/transport/transport.cpp")
        includes.append("firmware/components/sc_platform/display/panel.cpp")
        includes.append("firmware/components/sc_platform/display")  # panel.cpp includes board-driver headers beside it
        includes.extend(["firmware/tools/build_sd_content.py", "firmware/tools/content_tree.py", "examples/interface-sets"])
        includes.append("firmware/components/sc_platform/display/present.cpp")
        includes.extend(["firmware/tools/target_job.py", "firmware/tools/prepare_host_sdk.py"])
    if args.mode == "host" and args.suite == "rescue-client":
        # This Python-only suite does not consume the firmware tree; keeping its
        # snapshot narrow avoids unrelated concurrent source changes invalidating it.
        includes = ["firmware/tests/host/run.sh", "firmware/tests/tooling/test_rescue_client.py", "firmware/tools/rescue_client.py"]
    if args.mode == "host" and args.suite in ("folder-import-client", "folder-import-command"):
        includes = ["firmware/tests/host/run.sh", "firmware/tests/tooling/test_sd_import_client.py", "firmware/tests/tooling/test_shared_screen_staging.py", "firmware/tools/build_sd_content.py", "firmware/tools/content_tree.py"]
        if (source / "firmware/tools/sd_import_client.py").exists():
            includes.append("firmware/tools/sd_import_client.py")
    if args.mode == "host" and args.suite == "font-staging":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/tooling/test_shared_screen_staging.py", "firmware/tests/tooling/test_audit_sd_links.py", "firmware/tools/audit_sd_links.py", "firmware/tools/build_sd_content.py", "firmware/tools/content_tree.py", "firmware/tools/generate_sd_fonts.py"]
    if args.mode == "host" and args.suite == "emulated-sd":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/tooling/test_emulated_sd_host.py", "firmware/tools/emulated_sd_host.py",
                    "firmware/tests/tooling/test_pack_emulated_content.py", "firmware/tools/pack_emulated_content.py",
                    "firmware/tools/content_tree.py", "firmware/tests/host/emulated_overlay.test.cpp",
                    "firmware/components/sc_platform/include/sc_platform/emulated_overlay.hpp",
                    "firmware/components/sc_platform/include/sc_platform/emulated_link.hpp",
                    "firmware/partitions/qemu-16mb.csv"]
    if args.mode == "host" and args.suite == "http-file":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/http_file.test.cpp", "firmware/tests/host/include", "firmware/components/sc_platform/include/sc_platform", "contracts/native/include"]
    if args.mode == "host" and args.suite == "sd-shell":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/sd_shell.test.cpp", "firmware/tests/host/include", "firmware/components/sc_platform/include/sc_platform", "contracts/native/include",
                    "firmware/components/sc_platform/storage/content_files.cpp"]
    if args.mode == "host" and args.suite in ("sd-shell", "all"):
        includes.extend(["firmware/tests/tooling/test_sd_shell_status.py", "firmware/tools/debug_client.py",
                         "firmware/tools/sd_shell_client.py"])
    if args.mode == "host" and args.suite == "import-wire":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/import_wire.test.cpp", "firmware/components/sc_platform/include/sc_platform"]
    if args.mode == "host" and args.suite == "import-controller":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/import_controller.test.cpp", "firmware/components/sc_platform/include/sc_platform"]
    if args.mode == "host" and args.suite == "content-files":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/content_files.test.cpp", "firmware/tests/host/include", "firmware/components/sc_platform/include/sc_platform", "firmware/components/sc_platform/storage/content_files.cpp", "contracts/native/include", "native/core/include"]
    if args.mode == "host" and args.suite == "mtp":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/mtp_responder.test.cpp", "firmware/tests/host/include", "firmware/components/sc_platform/include/sc_platform", "firmware/components/sc_platform/storage/content_files.cpp", "firmware/components/sc_platform/storage/mtp_responder.cpp", "contracts/native/include"]
    if args.mode == "host" and args.suite == "sd-select":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/sd_select.test.cpp", "firmware/tests/host/include", "firmware/components/sc_platform/include/sc_platform", "firmware/components/sc_platform/storage/sd_select.cpp", "contracts/native/include"]
    if args.mode == "host" and args.suite == "import-worker-syntax":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/folder_import.test.cpp", "firmware/tests/host/include", "firmware/components/sc_platform/include/sc_platform", "contracts/native/include", "native/core/include"]
    if args.mode == "host" and args.suite == "font-import":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/sd_font_import.test.cpp", "firmware/tests/host/include",
                    "firmware/components/sc_platform/include/sc_platform/base.hpp", "firmware/components/sc_platform/include/sc_platform/sd_font_import.hpp", "firmware/components/sc_platform/include/sc_platform/sd_font_descriptor.hpp",
                    "contracts/native/include"]
        for header in ("sd_font_transfer.hpp", "import_wire.hpp", "transfer_base64.hpp"):
            relative = "firmware/components/sc_platform/include/sc_platform/" + header
            if (source / relative).exists():
                includes.append(relative)
    if args.mode == "host" and args.suite == "settings-store":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/include",
                    "firmware/tests/host/settings_store.test.cpp", "contracts/native/include",
                    "firmware/components/sc_platform/include", "firmware/components/sc_platform/system/settings_store.cpp"]
    if args.mode == "host" and args.suite in ("executor", "executor-stress", "transport"):
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/include",
                    "firmware/tests/host/crowpanel_memory_budget.test.py", "firmware/Kconfig.projbuild",
                    "firmware/sdkconfig.crowpanel-advance-50.defaults", "contracts/native/include",
                    "firmware/components/sc_platform/include", "firmware/components/sc_platform/system/executor.cpp",
                    "firmware/components/sc_platform/system/allocation.cpp"]
        if args.suite == "transport":
            includes.extend(["firmware/tests/host/transport.test.cpp", "firmware/tools/target_job.py",
                             "firmware/tools/prepare_host_sdk.py", "firmware/components/sc_platform/transport/transport.cpp",
                             "firmware/components/sc_platform/transport/endpoint.cpp",
                             "firmware/components/sc_platform/transport/network.cpp"])
        else:
            includes.extend(["firmware/tests/host/executor.test.cpp", "firmware/tests/host/executor_optional.test.cpp",
                             "firmware/tests/host/platform_primitives.test.cpp"])
    if args.mode == "host" and args.suite in ("storage", "storage-embedded", "storage-benchmark", "catalogue", "screen-packs", "compile-service", "pack-loader", "screen-source", "background-checker", "checked-set"):
        # These tests create their own screens. Avoid snapshotting unrelated
        # demo assets and the generated visual fixture archive.
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/include",
                    "firmware/components/sc_platform/include", "contracts/native/include",
                    "firmware/components/sc_platform/storage/content_files.cpp"]
        if args.suite in ("storage", "storage-embedded", "screen-packs"):
            includes.extend(["firmware/tests/host/checked_set.test.cpp", "firmware/tests/host/content_files.test.cpp"])
        if args.suite == "checked-set":
            includes.append("firmware/tests/host/checked_set.test.cpp")
        else:
            includes.extend(["native/core/include", "native/core/src", "firmware/tests/host/screen_packs.mk"])
        if args.suite in ("storage", "storage-embedded", "catalogue", "storage-benchmark"):
            includes.append("firmware/components/sc_platform/storage/interface_folders.cpp")
        if args.suite == "storage-embedded":
            includes.extend(["firmware/tests/host/builtin_demo.test.cpp", "native/core/CMakeLists.txt",
                             "firmware/tests/tooling/test_embedded_shared_screens.py",
                             "firmware/tests/tooling/test_embedded_console.py", "firmware/tools/embed_console.py",
                             "firmware/tools/embed_demo.py", "firmware/tools/content_tree.py",
                             "firmware/components/sc_platform/web/console.html", "tools/screen-compiler",
                             "firmware/content/system", "demos/3d-printer", "themes/material-dark.yaml",
                             "examples/shared-screens"])
            includes.extend(f"firmware/components/sc_platform/storage/{name}.cpp"
                            for name in ("builtin_demo", "builtin_content", "volume"))
        if args.suite == "storage-benchmark":
            includes.append("firmware/tests/host/storage_benchmark.cpp")
        if args.suite in ("storage", "storage-embedded", "catalogue"):
            includes.extend(["firmware/tests/host/interface_catalogue.test.cpp", "firmware/tests/host/folder_import.test.cpp",
                             "firmware/tests/host/preference_targets.test.cpp", "firmware/components/sc_platform/storage/preference_targets.cpp",
                             "firmware/components/sc_platform/storage/screen_edit.cpp", "firmware/components/sc_platform/update/content.cpp"])
        if args.suite not in ("catalogue", "storage-benchmark", "checked-set"):
            includes.extend(["themes/light.yaml", "firmware/tests/host/content_store_fakes.hpp"])
            for name in ("compile_service", "pack_loader", "screen_source", "background_checker"):
                includes.extend([f"firmware/tests/host/{name}.test.cpp",
                                 f"firmware/components/sc_platform/storage/{name}.cpp"])
            includes.extend(["firmware/components/sc_platform/storage/native_compiler_backend.cpp",
                             "firmware/components/sc_platform/storage/pack_read_ahead.cpp"])
    if args.mode == "host" and args.suite == "font-files":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/sd_font_files.test.cpp", "firmware/tests/host/include",
                    "firmware/components/sc_platform/include/sc_platform",
                    "firmware/tools/generate_sd_fonts.py", "contracts/native/include"]
        if (source / "firmware/components/sc_platform/storage/sd_font_files.cpp").exists():
            includes.append("firmware/components/sc_platform/storage/sd_font_files.cpp")
        includes.append("firmware/components/sc_platform/storage/content_files.cpp")
    if args.mode == "host" and args.suite == "browser-catalogue":
        includes = ["firmware/tests/host/run.sh", "packages/contracts", "packages/core", "packages/browser-platform/src/content", "packages/browser-platform/src/result.ts", "packages/browser-platform/src/test/186-sd-interface-catalogue-unit.test.ts"]
    if args.mode == "host" and args.suite == "boot-trace":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/boot_trace.test.cpp", "firmware/tests/host/boot_trace_fakes", "firmware/components/sc_platform/include/sc_platform/boot_trace.hpp", "firmware/components/sc_platform/system/boot_trace.cpp"]
    if args.mode == "host" and args.suite == "font-validation":
        includes = ["firmware/tests/host/run.sh", "firmware/tests/host/sd_font_validation.test.cpp",
                    "firmware/tests/host/sd_font_decoder.test.cpp", "firmware/tests/host/font_decoder_fakes",
                    "firmware/components/sc_platform/display/sd_font_decoder.hpp",
                    "firmware/components/sc_platform/include/sc_platform/sd_font_validation.hpp",
                    "firmware/tools/generate_sd_fonts.py"]
    command = ["ni-build", "arm", "--root", str(source), "--out", str(output)]
    for include in includes:
        command += ["--include", include]
    command += ["--", "bash", "firmware/tests/host/run.sh", args.suite] if args.mode == "host" else ["--", "bash", "-c", "exec python3 firmware/tools/target_job.py" + (" --sdk-tests-only" if args.mode == "qemu" else "") + (" --network-tests-only" if args.mode == "network" else "") + (" --emulate-display" if args.mode == "emulate" else "") + (" --emulate-internal-content" if args.internal_demo else "") + (" --debug-usb" if args.debug_usb else "") + (" --s3-usb-local-only" if args.s3_usb_local_only else "") + (" --target " + args.target if args.target != "esp32s3" else "") + (" --size-optimized" if args.size_optimized else "") + (" --confirmed-board-profile " + args.confirmed_board_profile if args.confirmed_board_profile else "") + "".join(" --extra-config " + shlex.quote(item) for item in args.extra_config)]
    if args.rescue_only:
        command[-1] += " --rescue-only"
    if args.reuse_emulator_toolchain:
        command[-1] += " --reuse-emulator-toolchain"
    if args.diagnostic_image_only:
        command[-1] += " --diagnostic-image-only"
    if args.emulate_sd_import:
        command[-1] += " --emulate-sd-import"
    if args.emulate_scenario:
        command[-1] += " --emulate-scenario " + shlex.quote(args.emulate_scenario)
    if args.recovery_fixture:
        command[-1] += " --recovery-fixture"
    with (task / "dispatcher.jsonl").open("wb") as log:
        result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
    write(task / "result.json", {"exit_code": result.returncode, "mode": args.mode})
    value.update(status="done" if result.returncode == 0 else "error", percent=100,
                 message="ESP32 " + subject + (" passed" if result.returncode == 0 else " failed; inspect receipt"),
                 details="What: Smoothie Control ESP32 firmware validation\nWhy: Qualify authored firmware source\nNow: Remote dispatcher returned a terminal result (stage 2 of 2)\nNext: Inspect the verified receipt and fix failures\nWatch: Hardware behavior remains unqualified")
    if result.returncode:
        value["error"] = "Remote dispatcher exit " + str(result.returncode)
    write(state_file, value)
    return result.returncode


if __name__ == "__main__":
    sys.exit(main())
