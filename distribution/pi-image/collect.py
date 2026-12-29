#!/usr/bin/env python3
"""Retrieve a compared pair's archive using the dispatcher's local metadata."""
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import shutil
import tempfile
from prepare_update import reference_plugin

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "pi-qemu"))
from qualify_pause import SCENARIOS, validate_scenario
from semantic_frames import (PACK_STEPS, pack_control, PLUGIN_STEPS, plugin_control, valid_boot_id,
                             valid_zone_replay, valid_desktop_return, valid_startup_replay, valid_keyboard_replay)


@contextmanager
def publish_file(target: Path, digest: str):
    """Keep the final name absent until readback succeeds. Never replace a competing file."""
    with tempfile.NamedTemporaryFile(dir=target.parent, prefix=".pi-collect-") as staged:
        yield staged
        staged.flush()
        os.fsync(staged.fileno())
        staged.seek(0)
        if hashlib.file_digest(staged, "sha256").hexdigest() != digest:
            raise ValueError(f"Staged file failed readback: {target.name}")
        os.link(staged.name, target)
    directory = os.open(target.parent, os.O_DIRECTORY)
    try:
        os.fsync(directory)
    finally:
        os.close(directory)


def publish_text(target: Path, text: str, label: str) -> None:
    data = text.encode("utf-8")
    if not target.exists():
        with publish_file(target, hashlib.sha256(data).hexdigest()) as staged:
            staged.write(data)
    if target.is_symlink() or not target.is_file() or target.read_bytes() != data:
        raise ValueError(f"Existing {label} differs. Preserved it unchanged")


def receive(remote: str, scratch: Path, target: Path, digest: str) -> None:
    with tempfile.TemporaryFile(dir=scratch) as incoming:
        subprocess.run(["ssh", "-oBatchMode=yes", "ni-vm", "cat", "--", remote],
                       check=True, stdout=incoming)
        incoming.seek(0)
        if hashlib.file_digest(incoming, "sha256").hexdigest() != digest:
            raise ValueError("Downloaded archive does not match the two builds")
        incoming.seek(0)
        with publish_file(target, digest) as output:
            shutil.copyfileobj(incoming, output, length=1024 * 1024)


def plugin_record(metadata: Path, enabled: int, panel: str, disk: str) -> dict:
    receipt = metadata / "plugin-guest.sha256"
    if type(enabled) is not int or enabled not in (0, 1) or receipt.is_symlink():
        raise ValueError("Invalid plugin runner configuration")
    if not enabled:
        if receipt.exists():
            raise ValueError("Unexpected plugin receipt for standard image")
        return {}
    if not receipt.is_file() or receipt.stat().st_size > 1024:
        raise ValueError("Missing or oversized plugin receipt")
    names = ("packaged-smoothie-control", "packaged-smoothie-plugin-guest",
             "packaged-screen-sources.sha256", "data/screens/src/plugin-hello/plugins/hello.wasm", "disk.img")
    lines = receipt.read_text().splitlines()
    if len(lines) != len(names) or any(
            not re.fullmatch(r"[0-9a-f]{64}  " + re.escape(name), line) for name, line in zip(names, lines)):
        raise ValueError("Malformed plugin receipt")
    owner, helper, manifest, module, image = (line[:64] for line in lines)
    if panel != owner or image != disk:
        raise ValueError("Plugin receipt does not match the disk or panel")
    record = {"reference_plugin": {"helper_sha256": helper, "manifest_sha256": manifest, "module_sha256": module}}
    reference_plugin(record)
    return record


def installation_record(metadata: Path, variant: str, digest: str, panel: str, plugin_runner: int = 0) -> str:
    raw = (metadata / "pi-image.sha256").read_text().split()
    if len(raw) != 2 or not re.fullmatch("[0-9a-f]{64}", raw[0]) or not raw[1].endswith("/out.img"):
        raise ValueError("Invalid raw image digest")
    size = int((metadata / "disk-bytes.txt").read_text())
    data = json.loads((metadata / "scdata-capacity.json").read_text())
    keys = ("total_bytes", "free_bytes", "available_bytes", "free_inodes")
    if (size <= 0 or size % 512 or not isinstance(data, dict) or set(data) != set(keys)
            or any(type(data[k]) is not int or data[k] <= 0 for k in keys)
            or not data["available_bytes"] <= data["free_bytes"] <= data["total_bytes"] < size):
        raise ValueError("Invalid card or operator storage capacity")
    return json.dumps({"variant": variant, "minimum_card_bytes": size, "operator_storage": data,
                       "archive_sha256": digest, "disk_sha256": raw[0], "panel_sha256": panel,
                       **plugin_record(metadata, plugin_runner, panel, raw[0])},
                      sort_keys=True, indent=2) + "\n"


def retrieve_verified(metadata: Path, remote: str, target: Path, digest: str) -> None:
    if target.is_symlink():
        raise ValueError("Expected a regular local archive or emulator file")
    if target.exists():
        if not target.is_file():
            raise ValueError("Expected a regular local archive or emulator file")
        with target.open("rb") as existing:
            if hashlib.file_digest(existing, "sha256").hexdigest() != digest:
                raise ValueError("Local archive differs. Preserved it unchanged")
        return
    scratch = metadata.resolve(strict=True).parent
    if (scratch.parent != Path("/media/arthur/tmp") or not scratch.parent.is_mount()
            or not (scratch / ".scratch-reaper").is_file()):
        raise ValueError("Expected the marked dispatch output folder on the scratch mount")
    receive(remote, scratch, target, digest)


def verify_arm_checks(metadata: Path) -> None:
    binaries = {"read_only_machine_access_test", "display_input_test", "serial_transport_test",
                "network_transport_test", "pi_settings_record_test", "pi_program_record_test", "pi_favorites_test", "pi_pack_install_test"}
    expected = binaries | {"program_intake", "packaged_audio", "pi_settings_persistence_replay",
                           "pi_recovery_setup_replay", "pi_catalogue_replay", "pi_probe_panel_replay"}
    result = json.loads((metadata / "arm-checks.json").read_text())
    if result != {"type": "result", "passed": sorted(expected)}:
        raise ValueError("Incomplete Arm guest checks")
    remaining = set(binaries)
    for line in (metadata / "arm-checks.sha256").read_text().splitlines():
        match = re.fullmatch(r"[0-9a-f]{64}  aarch64-([a-z_]+)", line)
        if not match or match[1] not in remaining:
            raise ValueError("Unexpected Arm test checksum")
        remaining.remove(match[1])
    if remaining:
        raise ValueError("Missing Arm test checksum")


def verify_printer_transfer(metadata: Path, disk_sha256: str) -> None:
    events = [json.loads(line) for line in (metadata / "printer-transfer.jsonl").read_text().splitlines()
              if line.startswith("{")]
    results = [event for event in events if event.get("type") == "result"]
    reviews = [event for event in results if event.get("test") == "printer selection handoff"]
    publications = [event for event in results if event.get("test") == "controller publication readback"]
    if len(reviews) != 1 or len(publications) != 1:
        raise ValueError("Missing or ambiguous printer transfer evidence")
    discovery = [event for event in results if event.get("test") == "printer network discovery"]
    if (len(discovery) != 1 or discovery[0].get("configuration_read") is not True
            or discovery[0].get("returned_home") is not True
            or results.index(discovery[0]) >= results.index(reviews[0])):
        raise ValueError("Printer transfer requires one successful network discovery before review")
    publication = publications[0]
    builds = [event for event in results if event.get("pinned_build_transfer_and_selection") is True]
    version = publication.get("firmware_version")
    if (len(builds) != 1 or results.index(builds[0]) >= results.index(discovery[0])
            or not isinstance(version, str) or not re.fullmatch(r"[a-zA-Z0-9._+-]{1,128}", version)
            or builds[0].get("firmware_version") != version):
        raise ValueError("Printer transfer requires matching simulator firmware before discovery")
    empty = [event for event in results if "empty_player_idle" in event]
    selected = [event for event in results if "selected_player_not_idle" in event]
    if (len(empty) != 1 or empty[0]["empty_player_idle"] is not True or "path" not in empty[0]
            or empty[0]["path"] is not None or len(selected) != 1 or selected[0]["selected_player_not_idle"] is not True
            or not results.index(empty[0]) < results.index(selected[0]) < results.index(builds[0])):
        raise ValueError("Printer transfer requires separate empty and selected player evidence")
    finished = [event for event in results if "comment_fixture_complete_then_idle" in event]
    if (len(finished) != 1 or finished[0]["comment_fixture_complete_then_idle"] is not True
            or not results.index(builds[0]) < results.index(finished[0]) < results.index(discovery[0])):
        raise ValueError("Missing or out-of-order simulator playback completion")
    if publication.get("provisioned_marker_verified") is not True:
        raise ValueError("Printer transfer lacks an intact provisioned installation marker")
    path = publication.get("path")
    fixture = publication.get("fixture_sha256")
    if (not isinstance(path, str) or not re.fullmatch(r"/sd/www/sc-stage-[0-9a-f]{32}\.gcode", path)
            or reviews[0].get("path") != path or publication.get("source_sha256") != disk_sha256
            or not isinstance(fixture, str) or not re.fullmatch("[0-9a-f]{64}", fixture)
            or fixture == disk_sha256 or results.index(reviews[0]) >= results.index(publication)):
        raise ValueError("Printer transfer does not match the reviewed file or disk")
    hashes = (metadata / "printer-simulator.sha256").read_text().splitlines()
    if len(hashes) != 2 or not all(re.fullmatch(r"[0-9a-f]{64}  v2-fixture/" + name, line)
                                   for name, line in zip(("supervisor", "firmware"), hashes)):
        raise ValueError("Missing printer simulator checksums")
    verify_captures(metadata, "printer transfer", "printer-captures.sha256",
                    ("printer-network-discovery.png", "printer-published.png", "printer-selection-review.png"))


def verify_captures(metadata: Path, label: str, manifest: str, names: tuple[str, ...], *,
                    returned_home: str = "") -> None:
    if not (metadata / manifest).is_file() or (metadata / manifest).is_symlink():
        raise ValueError(f"Missing {label} checksums")
    checksums = []
    dimensions = (800).to_bytes(4, "big") + (480).to_bytes(4, "big")
    for capture in names:
        path = metadata / capture
        if not path.is_file() or path.is_symlink() or not 45 <= path.stat().st_size <= 4_000_000:
            raise ValueError(f"Invalid {label} capture")
        with (metadata / capture).open("rb") as image:
            if image.read(16) != b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR" or image.read(8) != dimensions:
                raise ValueError(f"Invalid {label} capture")
            image.seek(-12, os.SEEK_END)
            if image.read() != b"\x00\x00\x00\x00IEND\xaeB\x60\x82":
                raise ValueError(f"Invalid {label} capture")
            image.seek(0)
            checksums.append(hashlib.sha256(image.read()).hexdigest() + "  " + capture)
    distinct = [line[:64] for name, line in zip(names, checksums)
                if name != returned_home or line[:64] != checksums[0][:64]]
    if (len(set(distinct)) != len(distinct)
            or checksums != (metadata / manifest).read_text().splitlines()):
        raise ValueError(f"Duplicate or changed {label} capture")


PACK_DIGEST = "ad3af42e2314b908c238476dff5a56b968e902e659543a653f2afeea5b911e72"
PACK_CAPTURES = ("pack-install.png", "pack-refreshed.png", "pack-restarted.png", "pack-restored.png")


def verify_pack_replay(metadata: Path, disk_sha256: str) -> None:
    report, receipt = metadata / "pack-replay.json", metadata / "pack-fixture.sha256"
    if any(path.is_symlink() or not path.is_file() or path.stat().st_size > 256 * 1024 for path in (report, receipt)):
        raise ValueError("Missing or invalid interface installation evidence")
    record = json.loads(report.read_text())
    fixture = re.fullmatch(r"([0-9a-f]{64})  /data/smoothie-control-pi-qualify-travel-[a-zA-Z0-9]{8}/travel-[a-zA-Z0-9]{8}/disk\.img\n", receipt.read_text())
    if (not fixture or not isinstance(record, dict) or record.get("type") != "result"
            or record.get("test") != "pi-install-pack" or record.get("disk_sha256") != disk_sha256
            or record.get("fixture_sha256") != fixture.group(1) or fixture.group(1) == disk_sha256
            or record.get("pack_sha256") != PACK_DIGEST or not isinstance(record.get("steps"), dict)
            or list(record["steps"]) != list(PACK_STEPS)):
        raise ValueError("Interface replay does not match the installation and disposable disk")
    boot = None
    for phase, frame in record["steps"].items():
        if not isinstance(frame, dict):
            raise ValueError("Invalid interface replay frame")
        if phase in ("open", "restarted"):
            if boot == frame.get("boot"):
                raise ValueError("Missing interface restart")
            boot = frame.get("boot")
        if pack_control(frame, phase, boot, PACK_DIGEST) is None:
            raise ValueError("Invalid interface replay frame: " + phase)
    verify_captures(metadata, "interface installation", "pack-captures.sha256", PACK_CAPTURES)


def verify_plugin_replay(metadata: Path, disk_sha256: str) -> None:
    report, receipt = metadata / "plugin-replay.json", metadata / "plugin-fixture.sha256"
    if any(path.is_symlink() or not path.is_file() or path.stat().st_size > 65536 for path in (report, receipt)):
        raise ValueError("Missing or invalid plugin replay evidence")
    record = json.loads(report.read_text())
    fixture = re.fullmatch(r"([0-9a-f]{64})  /data/smoothie-control-pi-qualify-travel-[a-zA-Z0-9]{8}/travel-[a-zA-Z0-9]{8}/disk\.img\n", receipt.read_text())
    if (not fixture or not isinstance(record, dict) or record.get("type") != "result"
            or record.get("test") != "pi-plugin-guest" or record.get("disk_sha256") != disk_sha256
            or record.get("fixture_sha256") != fixture.group(1) or fixture.group(1) == disk_sha256
            or not isinstance(record.get("steps"), list) or len(record["steps"]) != len(PLUGIN_STEPS)):
        raise ValueError("Plugin replay does not match the installation and disposable disk")
    boot = None
    for step, phase in zip(record["steps"], PLUGIN_STEPS):
        if not isinstance(step, dict) or step.get("phase") != phase or not isinstance(step.get("frame"), dict):
            raise ValueError("Incomplete plugin replay")
        frame = step["frame"]
        if phase == "home":
            boot = frame.get("boot")
        if plugin_control(frame, phase, 800, 480, boot) is None:
            raise ValueError("Invalid plugin frame")
    verify_captures(metadata, "plugin", "plugin-captures.sha256",
                    tuple(f"plugin-{phase}.png" for phase in PLUGIN_STEPS), returned_home="plugin-returned.png")


def verify_desktop_return(metadata: Path, disk_sha256: str) -> None:
    report, receipt = metadata / "desktop-return.json", metadata / "desktop-fixture.sha256"
    if any(path.is_symlink() or not path.is_file() or path.stat().st_size > 4096 for path in (report, receipt)):
        raise ValueError("Missing or invalid desktop return evidence")
    fixture = re.fullmatch(r"([0-9a-f]{64})  /data/smoothie-control-pi-qualify-travel-[a-zA-Z0-9]{8}/desktop/disk\.img\n",
                           receipt.read_text())
    if not fixture or not valid_desktop_return(json.loads(report.read_text()), disk_sha256, fixture.group(1)):
        raise ValueError("Incomplete desktop return or mismatched installation")


def emulator_files(metadata: Path, remote: str, variant: str, disk_sha256: str, *,
                   require_printer_transfer: bool, plugin_runner: bool = False) -> dict[str, tuple[str, str]]:
    """Only collect the kernel pair from this image's own completed replay."""
    replay = json.loads((metadata / "replay.json").read_text())
    peer_scenarios = {name for group in SCENARIOS.values() for name in group}
    required = {"intake-vfat", "intake-exfat", "pi-serial-scan", *peer_scenarios,
                "pi-first-demo", "pi-first-cnc", "pi-first-printer", "pi-first-laser",
                "pi-program-recovery", "arm-checks", "pi-travel", "pi-version", "pi-input-loss", "pi-touch-setup",
                "pi-disconnected-setup", "pi-orientation", "pi-audio-outputs", "pi-zone", "pi-startup",
                "pi-storage-unavailable", "pi-install-pack", "pi-damaged-chooser", "pi-data-storage", "pi-data-storage-readonly",
                "pi-data-storage-diagnostics", "pi-data-storage-readonly-diagnostics"}
    if variant == "desktop":
        required.add("desktop-return")
    if require_printer_transfer:
        required.add("printer-transfer")
    if plugin_runner:
        required.add("pi-plugin-guest")
    if (not isinstance(replay, dict) or replay.get("status") != "passed"
            or not isinstance(replay.get("scenarios"), list)
            or not all(isinstance(item, str) for item in replay["scenarios"])
            or len(set(replay["scenarios"])) != len(replay["scenarios"])
            or not required.issubset(replay["scenarios"])):
        raise ValueError("Incomplete emulator replay")
    if replay.get("variant") != variant or replay.get("disk_sha256") != disk_sha256:
        raise ValueError("Emulator replay does not match the installation image")
    if variant == "desktop":
        verify_desktop_return(metadata, disk_sha256)
    elif "desktop-return" in replay["scenarios"] or (metadata / "desktop-return.json").exists():
        raise ValueError("Unexpected desktop return on Lite")
    if plugin_runner:
        verify_plugin_replay(metadata, disk_sha256)
    elif "pi-plugin-guest" in replay["scenarios"] or (metadata / "plugin-replay.json").exists():
        raise ValueError("Unexpected plugin replay for standard image")
    verify_arm_checks(metadata)
    verify_pack_replay(metadata, disk_sha256)
    verify_captures(metadata, "unverified file", "cancel-unverified.sha256", ("cancel-unverified.png",))
    verify_captures(metadata, "Stop recovery", "stop-recovery.sha256", ("stop-uncertain.png", "stop-returned.png"))
    verify_captures(metadata, "damaged chooser", "pi-damaged-chooser.sha256", ("pi-damaged-chooser.png",))
    verify_captures(metadata, "orientation", "pi-orientation.sha256",
                    ("pi-orientation-preview.png", "pi-orientation-restored.png",
                     "pi-orientation-saved-180.png", "pi-orientation-saved-0.png"))
    zone_path = metadata / "pi-zone.json"
    if not zone_path.is_file() or zone_path.is_symlink():
        raise ValueError("Invalid clock and time zone replay")
    readings = json.loads(zone_path.read_text())
    if not valid_zone_replay(readings):
        raise ValueError("Invalid clock and time zone replay")
    startup = metadata / "pi-startup.json"
    if (not startup.is_file() or startup.is_symlink() or startup.stat().st_size > 256 * 1024 or
            not valid_startup_replay(json.loads(startup.read_text()), variant, readings[-1]["boot"])):
        raise ValueError("Invalid startup controls or guest boot")
    verify_captures(metadata, "startup", "pi-startup.sha256", ("pi-startup-checked.png",))
    keyboard = metadata / "pi-keyboard.json"
    if (not keyboard.is_file() or keyboard.is_symlink() or keyboard.stat().st_size > 65536 or
            not valid_keyboard_replay(json.loads(keyboard.read_text()))):
        raise ValueError("Invalid keyboard save or restart evidence")
    version_path = metadata / "pi-version.json"
    if not version_path.is_file() or version_path.is_symlink():
        raise ValueError("Missing version and travel replay")
    version = json.loads(version_path.read_text())
    boots = version.get("boots") if isinstance(version, dict) else None
    if (not isinstance(boots, list) or len(boots) != 3 or
            not all(valid_boot_id(boot) for boot in boots) or len(set(boots)) != 3 or
            version.get("applied_before_reset") != boots[0] or
            version.get("kept_before_reset") != boots[0] or
            version.get("reenabled_before_reset") != boots[0] or
            version.get("firmware_version") != "fixture42" or version.get("travel") != "X  0 to 125 mm  ·  600 mm/min"):
        raise ValueError("Incomplete version and travel replay")
    for name in sorted(peer_scenarios):
        transcript = metadata / (name + ".jsonl")
        if not transcript.is_file() or transcript.is_symlink():
            raise ValueError(f"Missing peer transcript for {name}")
        validate_scenario(name, [json.loads(line) for line in transcript.read_text().splitlines()])
    if "printer-transfer" in replay["scenarios"]:
        verify_printer_transfer(metadata, disk_sha256)
    elif (metadata / "printer-transfer.jsonl").exists():
        raise ValueError("Unreported printer transfer replay")
    for filesystem in ("vfat", "exfat"):
        intake = json.loads((metadata / f"intake-{filesystem}.json").read_text())
        if (not isinstance(intake, dict) or intake.get("type") != "result" or intake.get("filesystem") != filesystem
                or intake.get("program_sha256") != hashlib.sha256(b"G21\nG90\nG0 X1\n").hexdigest()
                or intake.get("removed") is not True or intake.get("reinserted") is not True):
            raise ValueError(f"Incomplete {filesystem} hotplug replay")
    lines = (metadata / "qemu-bundle.sha256").read_text().splitlines()
    if len(lines) != 2:
        raise ValueError("Incomplete emulator checksums")
    files = {}
    for name, line in zip(("vmlinuz", "initrd.img"), lines):
        path = str(Path(remote).parent.parent / "qemu" / name)
        if not re.fullmatch(r"[0-9a-f]{64}  " + re.escape(path), line):
            raise ValueError("Emulator file is not from this build")
        files[name] = (path, line[:64])
    return files


def collect(metadata: Path, *, require_printer_transfer: bool = False, require_plugin_replay: bool = False) -> Path:
    record = json.loads((metadata / "image.json").read_text())
    if not isinstance(record, dict) or record.get("status") != "passed" or record.get("copies") != 2:
        raise ValueError("Missing successful two-build comparison")
    variant = record["variant"]
    name = {"lite": "smoothie-control-pi.img.xz", "desktop": "smoothie-control-pi-desktop.img.xz"}[variant]
    remote = record["archive"]
    if not re.fullmatch(r"/data/smoothie-control-pi-reproduce-[a-zA-Z0-9]{8}/first/artifacts/images/" + re.escape(name), remote):
        raise ValueError("Unexpected image archive location")
    checksum = (metadata / (name + ".sha256")).read_text()
    digest = checksum.partition(" ")[0]
    if not re.fullmatch("[0-9a-f]{64}", digest) or checksum != f"{digest}  {name}\n":
        raise ValueError("Invalid archive checksum file")
    panel = None
    for run in ("first", "second"):
        lines = (metadata / (run + "-hashes.txt")).read_text().splitlines()
        if len(lines) != 2 or lines[1] != digest + "  " + remote.replace("/first/", "/" + run + "/"):
            raise ValueError(f"{run} archive digest or location mismatch")
        if not re.fullmatch(r"[0-9a-f]{64}  host-output/frame_dump", lines[0]):
            raise ValueError(f"Invalid {run} panel binary checksum")
        if panel is not None and panel != lines[0]:
            raise ValueError("Panel binary checksums differ")
        panel = lines[0]
    # Older compared builds have no capacity record. Never invent one.
    version = record.get("installation_format")
    if version is not None and (type(version) is not int or version != 1):
        raise ValueError("Unsupported installation record format")
    if not version and ("plugin_runner" in record or (metadata / "plugin-guest.sha256").exists()):
        raise ValueError("Plugin image requires an installation record")
    plugin_runner = record.get("plugin_runner", 0)
    details = installation_record(metadata, variant, digest, panel.split()[0], plugin_runner) if version else None
    mode = record.get("check", "compare")
    if mode not in ("compare", "travel-reboot"):
        raise ValueError("Unknown image check")
    if require_printer_transfer and mode != "travel-reboot":
        raise ValueError("Printer transfer requires an emulator replay")
    if require_plugin_replay and (mode != "travel-reboot" or not plugin_runner):
        raise ValueError("Reference plugin requires an emulator replay with the guest enabled")
    bundle = {}
    if mode == "travel-reboot":
        if not details:
            raise ValueError("Missing installation record for emulator")
        bundle = emulator_files(metadata, remote, variant, json.loads(details)["disk_sha256"],
                                require_printer_transfer=require_printer_transfer,
                                plugin_runner=bool(plugin_runner))
    destination = Path(__file__).resolve().parent / "dist" / variant / digest
    destination.mkdir(parents=True, exist_ok=True)
    target = destination / name
    retrieve_verified(metadata, remote, target, digest)
    publish_text(destination / (name + ".sha256"), checksum, "checksum")
    if details is not None:
        publish_text(destination / "installation.json", details, "installation record")
    if bundle:
        checksums = [json.loads(details)["disk_sha256"] + "  disk.img"]
        for filename, (path, checksum) in bundle.items():
            retrieve_verified(metadata, path, destination / filename, checksum)
            checksums.append(checksum + "  " + filename)
        publish_text(destination / "qemu.sha256", "\n".join(checksums) + "\n", "emulator checksums")
    return target


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("metadata", type=Path, help="host-output directory from dispatch.sh")
    parser.add_argument("--require-printer-transfer", action="store_true",
                        help="Require a printer replay with verified controller readback")
    parser.add_argument("--require-plugin-replay", action="store_true",
                        help="Require a reference plugin replay through Back and the installed interface chooser")
    args = parser.parse_args()
    try:
        image = collect(args.metadata, require_printer_transfer=args.require_printer_transfer,
                        require_plugin_replay=args.require_plugin_replay)
        print(json.dumps({"type": "artifact", "image": str(image)}))
    except (OSError, ValueError, KeyError, TypeError, IndexError, subprocess.CalledProcessError) as error:
        print(json.dumps({"type": "error", "message": str(error)}), file=sys.stderr)
        sys.exit(1)
