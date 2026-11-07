#!/usr/bin/env python3
"""Run firmware validation through ni-build, with a boot-aware Ilium probe.

Use --probe on the same task directory for the cheap monitor command. Output
must be an existing task-owned scratch folder under a mounted scratch disk.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys


def write(path, value):
    pending = path.with_suffix(".new")
    pending.write_text(json.dumps(value))
    pending.replace(path)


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
    parser.add_argument("--internal-demo", action="store_true")
    parser.add_argument("--extra-config", action="append", default=[], metavar="CONFIG_NAME=VALUE", help="Diagnostic Kconfig override appended to a confirmed-profile target build (repeatable)")
    parser.add_argument("--suite", choices=("all", "background", "profiles", "recovery", "executor", "interactions", "transport", "display", "inputs", "entry", "settings", "latency", "interfaces", "debug", "themeprobe"), default="all")
    parser.add_argument("--confirmed-board-profile", choices=("waveshare-original-touch-185","elecrow-crowpanel-advance-50","waveshare-349-bar","waveshare-241-amoled"))
    args = parser.parse_args()
    if args.recovery_fixture and not args.rescue_only:
        parser.error("Fault fixture requires rescue-only")
    if args.internal_demo and args.mode != "emulate":
        parser.error("Internal-demo qualification applies only to emulation")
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
    if args.confirmed_board_profile and args.mode != "target":
        parser.error("Confirmed hardware profile applies only to target builds")
    import re as _re
    for item in args.extra_config:
        if not _re.fullmatch(r"CONFIG_[A-Z0-9_]+=[A-Za-z0-9_\"\.\-]+", item):
            parser.error("Invalid --extra-config: " + item)
    if args.extra_config and (args.mode != "target" or not args.confirmed_board_profile):
        parser.error("--extra-config needs a confirmed-profile target build")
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
        value = json.loads(state_file.read_text())
        if value["status"] == "running":
            owner = json.loads((task / "owner.json").read_text())
            process = Path("/proc") / str(owner["pid"])
            try:
                command_line = (process / "cmdline").read_bytes().decode(errors="replace")
            except FileNotFoundError:
                command_line = ""
            if Path("/proc/sys/kernel/random/boot_id").read_text().strip() != owner["boot"] or "remote_validate.py" not in command_line:
                value.update(status="error", message="ESP32 validation process vanished without a result", error="Process identity or boot changed")
        if value["status"] == "running":
            # Only Ilium polls this cheap, local structured evidence. The
            # dispatcher writes its verified receipt before acquiring cleanup.
            log = task / "dispatcher.jsonl"
            if log.exists():
                with log.open() as stream:
                    for line in stream:
                        try:
                            record = json.loads(line)
                        except json.JSONDecodeError:
                            continue
                        if record.get("type") != "progress" or not record.get("job_id"):
                            continue
                        receipt_path = Path("/media/arthur/build/ni-build-receipts") / record["job_id"] / "receipt.json"
                        if receipt_path.exists():
                            receipt = json.loads(receipt_path.read_text())
                            code = receipt.get("exit_code")
                            if isinstance(code, int):
                                value.update(percent=80, message="ESP32 " + ({"host":"host tests", "target":"target build", "qemu":"SDK QEMU tests", "emulate":"emulated display run", "network":"real network QEMU tests"}[args.mode]) + " finished; dispatcher cleanup pending",
                                    details="What: Smoothie Control ESP32 validation\nWhy: Qualify authored firmware\nNow: Verified compiler/test receipt exit " + str(code) + "\nNext: Dispatcher must finish owned cleanup\nWatch: Do not interrupt unrelated cleanup-lock owner")
                                if code:
                                    value.update(status="error", error="Compiler/test receipt exit " + str(code) + "; dispatcher cleanup still pending")
                                else:
                                    # This monitor tracks compiler/test execution.
                                    # Preserve the live dispatcher and distinguish
                                    # its cleanup from the verified test outcome.
                                    value.update(status="done", percent=100)
                        break
        print(json.dumps(value))
        return
    if state_file.exists():
        parser.error("Refuse to overwrite another attempt; use a fresh marked directory")
    write(task / "owner.json", {"pid": os.getpid(), "boot": Path("/proc/sys/kernel/random/boot_id").read_text().strip()})
    subject = {"host":"host regression tests", "target":"ESP-IDF target compilation", "qemu":"SDK execution in QEMU", "emulate":"full app in QEMU with emulated display", "network":"real network QEMU acceptance"}[args.mode]
    value = {"job_id": "smoothie-control-esp32-" + task.name, "status": "running", "percent": 10,
             "message": "ESP32 " + subject + " - remote job submitted (step 1 of 2)",
             "details": "What: Smoothie Control ESP32 firmware validation\nWhy: Qualify authored firmware source\nNow: Submission is stage 1 of 2; no pass inferred\nNext: Retrieve verified remote result\nWatch: No flashing or machine connection"}
    write(state_file, value)
    source = Path(__file__).resolve().parents[2]
    output = task / "outputs"
    output.mkdir()
    includes = ["firmware/tests/host", "firmware/components/sc_platform/include/sc_platform/base.hpp", "firmware/components/sc_platform/system/allocation.cpp", "firmware/components/sc_platform/system/executor.cpp", "contracts/native/include", "firmware/components/sc_platform/include", "firmware/components/sc_platform/update/content.cpp", "firmware/components/sc_platform/update/firmware.cpp", "firmware/components/sc_platform/update/trust.cpp", "firmware/components/sc_platform/storage/revisions.cpp", "firmware/components/sc_platform/storage/settings.cpp", "firmware/components/sc_platform/storage/gesture_preferences.cpp", "firmware/components/sc_platform/board/profiles.cpp", "firmware/components/sc_platform/input/inputs.cpp", "firmware/components/sc_platform/input/button_edges.cpp", "firmware/components/sc_platform/display/editor.cpp", "firmware/components/sc_platform/display/dialog.cpp", "firmware/components/sc_platform/display/entry_model.cpp", "firmware/components/sc_platform/transport/endpoint.cpp", "firmware/components/sc_platform/transport/network.cpp", "firmware/components/sc_platform/transport/online.cpp", "firmware/components/sc_platform/transport/http_get.cpp", "firmware/components/sc_platform/system/settings_store.cpp", "native/core/include", "native/core/src/content.cpp", "native/core/src/content_decode.cpp", "native/core/src/internal.hpp"] if args.mode == "host" else ["firmware", "contracts/native", "native/core/CMakeLists.txt", "native/core/include", "native/core/src", "native/machine", "native/plugins"]
    if args.mode == "host":
        includes.append("firmware/components/sc_platform/storage/screen_edit.cpp")
        includes.append("firmware/components/sc_platform/storage/interface_catalogue.cpp")
        includes.append("native/core")
        includes.append("contracts/fixtures")
    includes.append("demos/3d-printer")
    if args.mode == "host":
        includes.append("firmware/recovery/include/sc_recovery_policy.h")
    includes.append("demos/c6-compact")
    includes.append("themes")
    if args.mode in ("target", "host"):
        includes.append("examples/shared-screens")  # embed_demo.py resolves the demo's shared/ members from here (host run.sh and the C6 target embed the demo)
    if args.mode == "host" and args.suite == "debug":
        includes.extend(["firmware/components/sc_platform/system/debug.cpp", "firmware/tools/debug_client.py"])
    if args.mode == "emulate":
        includes.extend(["firmware/tools/debug_client.py", "firmware/tools/emulated_sd_host.py", "firmware/tools/build_sd_content.py",
                         "firmware/tools/generate_sd_fonts.py", "examples/interface-sets", "examples/shared-screens"])
    if args.mode=="host":
        includes.extend(["native/core", "contracts/fixtures"])
    includes.append("firmware/components/sc_platform/storage/builtin_demo.cpp")
    includes.extend(["firmware/sdkconfig.crowpanel-advance-50.defaults", "firmware/Kconfig.projbuild"])  # crowpanel_memory_budget.test.py reads them in host mode
    includes.append("firmware/tools/embed_demo.py")
    if args.mode == "host":
        includes.append("firmware/components/sc_platform/system/configuration.cpp")
        includes.append("firmware/components/sc_platform/transport/transport.cpp")
        includes.append("firmware/components/sc_platform/display/panel.cpp")
        includes.append("firmware/components/sc_platform/display/st77916_original.hpp")
        includes.extend(["firmware/tools/build_sd_content.py", "examples/interface-sets"])  # stage_interface_fixture.py stages the first-party SD tree
        includes.append("firmware/components/sc_platform/storage/interface_catalogue.cpp")  # host interfaces suite compiles it
        includes.append("firmware/components/sc_platform/display/sh8601.hpp")  # panel.cpp includes it unconditionally (only declarations; the C6 code path is not compiled on host)
        includes.append("firmware/components/sc_platform/display/present.cpp")
        includes.extend(["firmware/tools/target_job.py", "firmware/tools/prepare_host_sdk.py"])
    command = ["ni-build", "arm", "--root", str(source), "--out", str(output)]
    for include in includes:
        command += ["--include", include]
    command += ["--", "bash", "firmware/tests/host/run.sh", args.suite] if args.mode == "host" else ["--", "bash", "-c", "exec python3 firmware/tools/target_job.py" + (" --sdk-tests-only" if args.mode == "qemu" else "") + (" --network-tests-only" if args.mode == "network" else "") + (" --emulate-display" if args.mode == "emulate" else "") + (" --emulate-internal-content" if args.internal_demo else "") + (" --debug-usb" if args.debug_usb else "") + (" --s3-usb-local-only" if args.s3_usb_local_only else "") + (" --target " + args.target if args.target != "esp32s3" else "") + (" --size-optimized" if args.size_optimized else "") + (" --confirmed-board-profile " + args.confirmed_board_profile if args.confirmed_board_profile else "") + "".join(" --extra-config " + item for item in args.extra_config)]
    if args.rescue_only:
        command[-1] += " --rescue-only"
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
