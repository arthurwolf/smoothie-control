"""Use synthetic image bytes to exercise transfer verification and collisions."""
import hashlib
import lzma
import os
import subprocess
import json
from pathlib import Path
import tempfile
import unittest
import zlib
from unittest.mock import patch

import collect


class ImageCollection(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.name = "smoothie-control-pi.img.xz"
        self.data = b"synthetic-image"
        self.digest = hashlib.sha256(self.data).hexdigest()
        self.archive = "/data/smoothie-control-pi-reproduce-A1b2c3d4/first/artifacts/images/" + self.name
        (self.root / "image.json").write_text(json.dumps({
            "status": "passed", "copies": 2, "installation_format": 1, "variant": "lite", "archive": self.archive}))
        (self.root / (self.name + ".sha256")).write_text(f"{self.digest}  {self.name}\n")
        for run in ("first", "second"):
            path = self.archive.replace("/first/", "/" + run + "/")
            (self.root / (run + "-hashes.txt")).write_text(
                f"{'a' * 64}  host-output/frame_dump\n{self.digest}  {path}\n")
        (self.root / "pi-image.sha256").write_text(f"{'d' * 64}  /build/out.img\n")
        (self.root / "disk-bytes.txt").write_text("4096\n")
        (self.root / "scdata-capacity.json").write_text(json.dumps({
            "total_bytes": 2048, "free_bytes": 1024, "available_bytes": 512, "free_inodes": 24}))
        self.target = self.root / "dist" / "lite" / self.digest / self.name
        self.target.parent.mkdir(parents=True)
        self.target.write_bytes(self.data)
        module_path = patch.object(collect, "__file__", str(self.root / "collect.py"))
        module_path.start()
        self.addCleanup(module_path.stop)

    def reference_guest_metadata(self):
        image = self.root / "image.json"
        image.write_text(json.dumps(dict(json.loads(image.read_text()), plugin_runner=1)))
        receipt = self.root / "plugin-guest.sha256"
        module = "14764c1da7469a053c305caf2079ef2a0b84d5d4f9b9ee881b460e85f6866442"
        valid = (f"{'a' * 64}  packaged-smoothie-control\n"
                 f"{'b' * 64}  packaged-smoothie-plugin-guest\n"
                 f"{'c' * 64}  packaged-screen-sources.sha256\n"
                 f"{module}  data/screens/src/plugin-hello/plugins/hello.wasm\n"
                 f"{'d' * 64}  disk.img\n")
        return receipt, module, valid

    def test_reference_guest_receipt(self):
        receipt, module, valid = self.reference_guest_metadata()
        with self.assertRaisesRegex(ValueError, "Missing or oversized plugin receipt"):
            collect.collect(self.root)
        for invalid in (valid.replace(module, '0' * 64), valid.replace('a' * 64, '0' * 64),
                        valid.replace('d' * 64, '0' * 64),
                        valid.replace("packaged-smoothie-plugin-guest", "alternate"), valid + valid):
            receipt.write_text(invalid)
            with self.assertRaises(ValueError):
                collect.collect(self.root)
        receipt.write_text(valid)
        with self.assertRaisesRegex(ValueError, "Unexpected plugin receipt"):
            collect.plugin_record(self.root, 0, 'a' * 64, 'd' * 64)
        with self.assertRaisesRegex(ValueError, "Reference plugin requires"):
            collect.collect(self.root, require_plugin_replay=True)
        collect.collect(self.root)
        record = json.loads((self.target.parent / "installation.json").read_text())
        self.assertEqual(record["reference_plugin"], {
            "helper_sha256": 'b' * 64, "manifest_sha256": 'c' * 64, "module_sha256": module})

    def emulator_metadata(self):
        image = self.root / "image.json"
        image.write_text(json.dumps(dict(json.loads(image.read_text()), check="travel-reboot")))
        binaries = ["read_only_machine_access_test", "display_input_test", "serial_transport_test",
                    "network_transport_test", "pi_settings_record_test", "pi_program_record_test", "pi_favorites_test", "pi_pack_install_test"]
        checks = binaries + ["program_intake", "packaged_audio", "pi_settings_persistence_replay",
                             "pi_recovery_setup_replay", "pi_catalogue_replay", "pi_probe_panel_replay"]
        (self.root / "arm-checks.json").write_text(json.dumps({"type": "result", "passed": sorted(checks)}))
        (self.root / "arm-checks.sha256").write_text("".join(
            f"{hashlib.sha256(name.encode()).hexdigest()}  aarch64-{name}\n" for name in binaries))
        for filesystem in ("vfat", "exfat"):
            (self.root / f"intake-{filesystem}.json").write_text(json.dumps({
                "type": "result", "filesystem": filesystem, "removed": True, "reinserted": True,
                "program_sha256": hashlib.sha256(b"G21\nG90\nG0 X1\n").hexdigest()}))
        events = [{"type":"ready"}]
        for command in ("M115", "get status", "M27", "cat /sd/config.ini -d", "get status", "M27"):
            events.append({"type":"command", "wire_hex":(command + "\n").encode().hex()})
            if command == "M115":
                events.append({"type":"v2_usb_welcome_sent"})
        events.append({"type":"result", "pause_received":False, "stop_received":False})
        (self.root / "operator-v2-discovery.jsonl").write_text("\n".join(map(json.dumps,events)))
        for name, commands in {
            "pause": "M115 progress M25 progress",
            "pause-lost-ack": "M115 progress M25 M115 progress",
            "cancel-unverified": "M115 progress",
            "pause-disabled": "M115 progress",
            "pause-wrong-usb": "",
            "software-stop": "M115 progress M112",
            "software-stop-lost-ack": "M115 progress M112 M115 progress",
            "software-stop-disabled": "M115 progress",
        }.items():
            events = [{"type": "ready"}]
            for command in commands.split():
                events.append(dict(type="command", wire_hex=(command + "\n").encode().hex()))
                if name == "pause-lost-ack" and command == "M25":
                    events.append(dict(type="pause_ack_withheld"))
                if name == "software-stop-lost-ack" and command == "M112":
                    events.append(dict(type="stop_ack_withheld"))
            events.append(dict(type="result", pause_received="M25" in commands, stop_received="M112" in commands))
            (self.root / f"operator-{name}.jsonl").write_text("\n".join(map(json.dumps, events)))
        scenarios = ("intake-vfat intake-exfat operator-v2-discovery operator-cancel-unverified operator-pause operator-pause-lost-ack "
                     "operator-pause-disabled operator-pause-wrong-usb pi-serial-scan operator-software-stop operator-software-stop-lost-ack operator-software-stop-disabled "
                     "pi-first-demo pi-first-cnc pi-first-printer pi-first-laser pi-program-recovery "
                     "arm-checks pi-travel pi-version pi-input-loss pi-touch-setup pi-disconnected-setup pi-orientation pi-audio-outputs "
                     "pi-zone pi-startup pi-storage-unavailable pi-install-pack pi-damaged-chooser pi-data-storage pi-data-storage-readonly "
                     "pi-data-storage-diagnostics pi-data-storage-readonly-diagnostics")
        (self.root / "replay.json").write_text(json.dumps({
            "status": "passed", "scenarios": scenarios.split(), "variant": "lite", "disk_sha256": "d" * 64}))
        self.synthetic_captures("cancel-unverified.sha256", ("cancel-unverified.png",))
        self.synthetic_captures("stop-recovery.sha256", ("stop-uncertain.png", "stop-returned.png"))
        self.pack_evidence()
        self.synthetic_captures("pi-damaged-chooser.sha256", ("pi-damaged-chooser.png",))
        self.synthetic_captures("pi-orientation.sha256", ("pi-orientation-preview.png", "pi-orientation-restored.png",
                     "pi-orientation-saved-180.png", "pi-orientation-saved-0.png"))
        (self.root / "pi-zone.json").write_text(json.dumps([
            {"boot": f"00000000-0000-0000-0000-{boot:012d}".encode().hex(),
             "label": zone + " · Last check: 2026-07-14 08:15:00 " + offset,
             "clock": "Clock unsynchronized at last check"}
            for boot, zone, offset in [(1, "Etc/UTC", "+0000"), (1, "Europe/Paris", "+0200"),
                                      (2, "Europe/Paris", "+0200")]]))
        self.synthetic_captures("pi-startup.sha256", ("pi-startup-checked.png",))
        (self.root / "pi-startup.json").write_text(json.dumps(self.startup_frames("lite")))
        keyboard = []
        for index, (boot, layout) in enumerate(((1, "French"), (2, "French"), (2, "US"))):
            nodes = [dict(id=b"pi_keyboard_layout_status".hex(), text=("Keyboard layout · " + layout).encode().hex())]
            if index != 1:
                nodes.append(dict(id=b"pi_keyboard_layout_message".hex(), text=b"Keyboard layout saved".hex()))
            keyboard.append(dict(screen=b"shared-input-capabilities".hex(), nodes=nodes, truncated=False,
                                 boot=f"00000000-0000-0000-0000-{boot:012d}".encode().hex()))
        (self.root / "pi-keyboard.json").write_text(json.dumps(keyboard))
        (self.root / "pi-version.json").write_text(json.dumps({
            "boots": [f"00000000-0000-0000-0000-{i:012d}".encode().hex() for i in range(3)],
            "applied_before_reset":"00000000-0000-0000-0000-000000000000".encode().hex(),
            "kept_before_reset":"00000000-0000-0000-0000-000000000000".encode().hex(),
            "reenabled_before_reset":"00000000-0000-0000-0000-000000000000".encode().hex(),
            "firmware_version":"fixture42", "travel":"X  0 to 125 mm  ·  600 mm/min"}))
        lines = []
        for name in ("vmlinuz", "initrd.img"):
            content = ("synthetic " + name).encode()
            (self.target.parent / name).write_bytes(content)
            remote = Path(self.archive).parent.parent / "qemu" / name
            lines.append(f"{hashlib.sha256(content).hexdigest()}  {remote}\n")
        (self.root / "qemu-bundle.sha256").write_text("".join(lines))

    def synthetic_captures(self, manifest, names):
        def chunk(tag, data):
            return len(data).to_bytes(4, "big") + tag + data + zlib.crc32(tag + data).to_bytes(4, "big")

        checksums = []
        header = (800).to_bytes(4, "big") + (480).to_bytes(4, "big") + bytes([8, 0, 0, 0, 0])
        for value, name in enumerate(names):
            scanlines = (b"\x00" + bytes([value]) * 800) * 480
            image = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                     + chunk(b"IDAT", zlib.compress(scanlines)) + chunk(b"IEND", b""))
            (self.root / name).write_bytes(image)
            checksums.append(hashlib.sha256(image).hexdigest() + "  " + name)
        digest_file = self.root / manifest
        digest_file.write_text("\n".join(checksums))
        return checksums, digest_file

    def pack_evidence(self):
        self.synthetic_captures("pack-captures.sha256", collect.PACK_CAPTURES)
        (self.root / "pack-fixture.sha256").write_text(
            "e"*64 + "  /data/smoothie-control-pi-qualify-travel-01234567/travel-12345678/disk.img\n")
        steps = {}
        for phase, (page, control) in collect.PACK_STEPS.items():
            boot = 2 if phase in ("restarted", "restored") else 1
            owner = "sd:target" if page == "installed" else "sd:replay"
            nodes = [dict(id=control.encode().hex(), button=True, enabled=True, x=42, y=41)]
            if phase in ("cancel", "install"):
                text = "target 0.1.0 · 3 files · 346 bytes · SHA-256 ad3af42e2314"
                nodes.append(dict(id=b"pi_pack_status".hex(), text=text.encode().hex()))
            if phase == "published":
                nodes.append(dict(id=b"pi_pack_status".hex(),
                                  text=b"Installed target. Recheck all screens to refresh the list.".hex()))
            if phase == "refreshed":
                nodes.append(dict(id=b"pi_screen_check_status".hex(),
                                  text=b"6 interfaces. 850 packaged files matched at last check".hex()))
            steps[phase] = dict(boot=f"00000000-0000-0000-0000-{boot:012d}".encode().hex(),
                                screen=page.encode().hex(), interface=owner.encode().hex(), truncated=False, nodes=nodes)
        record = dict(type="result", test="pi-install-pack", disk_sha256="d"*64, fixture_sha256="e"*64,
                      pack_sha256=collect.PACK_DIGEST, steps=steps)
        (self.root / "pack-replay.json").write_text(json.dumps(record))

    def test_pack_replay_requires_confirmation_and_return(self):
        self.pack_evidence()
        report = self.root / "pack-replay.json"
        original = report.read_text()
        collect.verify_pack_replay(self.root, "d"*64)
        for phase in collect.PACK_STEPS:
            record = json.loads(original)
            record["steps"][phase]["nodes"][0]["enabled"] = False
            report.write_text(json.dumps(record))
            with self.subTest(phase=phase), self.assertRaisesRegex(ValueError, "Invalid interface replay"):
                collect.verify_pack_replay(self.root, "d"*64)
        for field in ("fixture_sha256", "disk_sha256", "pack_sha256"):
            record = json.loads(original)
            record[field] = "0"*64
            report.write_text(json.dumps(record))
            with self.assertRaisesRegex(ValueError, "does not match"):
                collect.verify_pack_replay(self.root, "d"*64)
        for phase in ("cancel", "install", "published", "refreshed", "restarted", "restored"):
            record = json.loads(original)
            frame = record["steps"][phase]
            if phase in ("restarted", "restored"):
                frame["boot"] = record["steps"]["selected"]["boot"]
            else:
                frame["nodes"].pop()
            report.write_text(json.dumps(record))
            with self.assertRaises(ValueError):
                collect.verify_pack_replay(self.root, "d"*64)

    def test_reference_plugin_replay_gate(self):
        self.emulator_metadata()
        with self.assertRaisesRegex(ValueError, "Reference plugin requires"):
            collect.collect(self.root, require_plugin_replay=True)
        receipt, _, valid = self.reference_guest_metadata()
        receipt.write_text(valid)
        with self.assertRaisesRegex(ValueError, "Incomplete emulator replay"):
            collect.collect(self.root)
        replay = self.root / "replay.json"
        data = json.loads(replay.read_text())
        data["scenarios"].append("pi-plugin-guest")
        replay.write_text(json.dumps(data))
        with self.assertRaisesRegex(ValueError, "Missing or invalid plugin replay"):
            collect.collect(self.root, require_plugin_replay=True)
        self.plugin_frames()
        self.assertEqual(collect.collect(self.root, require_plugin_replay=True), self.target)

    def plugin_frames(self):
        boot = b"00000000-0000-0000-0000-000000000001".hex()
        start = dict(id=b"start".hex(), enabled=True, button=True, x=42, y=18)
        home = dict(boot=boot, interface=b"sd:plugin-hello".hex(), screen=b"home".hex(),
                    truncated=False, nodes=[start, dict(start, id=b"plugin_interfaces".hex(), y=96)])
        chooser = dict(home, screen=b"shared-interfaces".hex(), nodes=[
            dict(start, id=b"shared_interface_0".hex(), text=b"Laser".hex()),
            dict(start, id=b"shared_interface_1".hex(), text=b"CNC mill / router".hex(), y=96)])
        guest = dict(home, screen=b"hello".hex(), nodes=[
            dict(start, id=b"plugin-back".hex()),
            dict(id=b"plugin-message".hex(), text=b"Plugin inputs: 0 sound:e4 machine:e4".hex())])
        report = self.root / "plugin-replay.json"
        fixture = "/data/smoothie-control-pi-qualify-travel-abcdefgh/travel-12345678/disk.img"
        (self.root / "plugin-fixture.sha256").write_text(f"{'f' * 64}  {fixture}\n")
        names = ("plugin-home.png", "plugin-scene.png", "plugin-returned.png", "plugin-interfaces.png")
        checksums, manifest = self.synthetic_captures("plugin-captures.sha256", names)
        (self.root / names[2]).write_bytes((self.root / names[0]).read_bytes())
        checksums[2] = checksums[0].replace(names[0], names[2])
        manifest.write_text("\n".join(checksums))
        record = dict(type="result", test="pi-plugin-guest", disk_sha256="d" * 64, fixture_sha256="f" * 64,
                      steps=[dict(phase="home", frame=home), dict(phase="scene", frame=guest),
                             dict(phase="returned", frame=home),
                             dict(phase="interfaces", frame=chooser)])
        report.write_text(json.dumps(record))
        return report, record, names, checksums, manifest

    def test_plugin_replay_requires_same_boot_and_distinct_scene(self):
        report, record, names, checksums, manifest = self.plugin_frames()
        home, _, _, chooser = (step["frame"] for step in record["steps"])
        boot = home["boot"]
        record["steps"][2]["frame"] = dict(home, boot=boot[:-1]+"2")
        report.write_text(json.dumps(record))
        with self.assertRaisesRegex(ValueError, "Invalid plugin frame"):
            collect.verify_plugin_replay(self.root, "d" * 64)
        record["steps"][2]["frame"] = home
        record["steps"][3]["frame"] = dict(chooser, boot=boot[:-1]+"2")
        report.write_text(json.dumps(record))
        with self.assertRaisesRegex(ValueError, "Invalid plugin frame"):
            collect.verify_plugin_replay(self.root, "d" * 64)
        record["steps"][3]["frame"] = chooser
        report.write_text(json.dumps(record))
        collect.verify_plugin_replay(self.root, "d" * 64)
        with self.assertRaisesRegex(ValueError, "installation and disposable disk"):
            collect.verify_plugin_replay(self.root, "e" * 64)
        (self.root / names[1]).write_bytes((self.root / names[0]).read_bytes())
        checksums[1] = checksums[0].replace(names[0], names[1])
        manifest.write_text("\n".join(checksums))
        with self.assertRaisesRegex(ValueError, "Duplicate or changed plugin capture"):
            collect.verify_plugin_replay(self.root, "d" * 64)

    def test_orientation_requires_distinct_unchanged_captures(self):
        self.emulator_metadata()
        preview = self.root / "pi-orientation-preview.png"
        restored = self.root / "pi-orientation-restored.png"
        restored.write_bytes(preview.read_bytes())
        with self.assertRaisesRegex(ValueError, "Duplicate or changed orientation capture"):
            collect.collect(self.root)
        restored.unlink()
        with self.assertRaisesRegex(ValueError, "Invalid orientation capture"):
            collect.collect(self.root)

    def test_required_transfer_rejects_build_only_and_plain_replay(self):
        with self.assertRaisesRegex(ValueError, "requires an emulator replay"):
            collect.collect(self.root, require_printer_transfer=True)
        self.emulator_metadata()
        with self.assertRaisesRegex(ValueError, "Incomplete emulator replay"):
            collect.collect(self.root, require_printer_transfer=True)

    def test_printer_transfer_links_review_to_readback(self):
        self.emulator_metadata()
        report = self.root / "replay.json"
        replay = json.loads(report.read_text())
        path = "/sd/www/sc-stage-" + "a" * 32 + ".gcode"
        discovery = dict(type="result", test="printer network discovery",
                         configuration_read=True, returned_home=True)
        review = dict(type="result", test="printer selection handoff", path=path)
        build = dict(type="result", pinned_build_transfer_and_selection=True, firmware_version="fixture42")
        publication = dict(type="result", test="controller publication readback", path=path, firmware_version="fixture42",
                           provisioned_marker_verified=True, source_sha256="d" * 64, fixture_sha256="e" * 64)
        transcript = self.root / "printer-transfer.jsonl"

        empty = dict(type="result", empty_player_idle=True, path=None)
        selected = dict(type="result", selected_player_not_idle=True)

        finished = dict(type="result", comment_fixture_complete_then_idle=True)

        def record(*entries, prefix=(empty, selected, build, finished)):
            entries = (*prefix, *entries)
            transcript.write_text("\n".join(map(json.dumps, entries)))

        record(discovery, review, publication)
        with self.assertRaisesRegex(ValueError, "Unreported printer"):
            collect.collect(self.root)
        replay["scenarios"].append("printer-transfer")
        report.write_text(json.dumps(replay))
        (self.root / "printer-simulator.sha256").write_text(
            "".join("f" * 64 + "  v2-fixture/" + name + "\n" for name in ("supervisor", "firmware")))
        checksums, digest_file = self.synthetic_captures("printer-captures.sha256",
            ("printer-network-discovery.png", "printer-published.png", "printer-selection-review.png"))
        self.assertEqual(collect.collect(self.root, require_printer_transfer=True), self.target)
        for prefix in [(empty, selected, build), (empty, selected, finished, build),
                       (empty, selected, build, finished, finished),
                       (empty, selected, build, dict(finished, comment_fixture_complete_then_idle=1))]:
            record(discovery, review, publication, prefix=prefix)
            with self.subTest(prefix=prefix), self.assertRaisesRegex(ValueError, "playback completion"):
                collect.collect(self.root)
        for prefix in [(build,), (empty, build), (selected, empty, build), (empty, selected, selected, build),
                       (dict(empty, path="/sd/unexpected"), selected, build),
                       (dict(type="result", empty_player_idle=True), selected, build),
                       (empty, dict(selected, selected_player_not_idle=1), build)]:
            record(discovery, review, publication, prefix=prefix)
            with self.subTest(prefix=prefix), self.assertRaisesRegex(ValueError, "player evidence"):
                collect.collect(self.root)
        for prefix in [(), (build, build), (dict(build, firmware_version="other"),),
                       (dict(build, pinned_build_transfer_and_selection=1),)]:
            record(discovery, review, publication, prefix=prefix)
            with self.subTest(prefix=prefix), self.assertRaisesRegex(ValueError, "simulator firmware"):
                collect.collect(self.root)
        record(discovery, build, review, publication, prefix=())
        with self.assertRaisesRegex(ValueError, "simulator firmware"):
            collect.collect(self.root)
        for entries in [(review,), (publication, review), (review, dict(publication, firmware_version=None)), (review, review, publication),
                        (review, dict(publication, path=path.replace("a" * 32, "b" * 32))),
                        (review, dict(publication, provisioned_marker_verified=False)),
                        (review, {k: v for k, v in publication.items() if k != "provisioned_marker_verified"}),
                        (review, dict(publication, source_sha256="c" * 64)),
                        (review, dict(publication, fixture_sha256="d" * 64))]:
            with self.subTest(entries=entries), self.assertRaisesRegex(ValueError, "[Pp]rinter transfer"):
                record(discovery, *entries)
                collect.collect(self.root)
        for entries in [(review,), (review, discovery), (discovery, discovery, review),
                        (dict(discovery, configuration_read=1), review),
                        (dict(discovery, returned_home=False), review)]:
            with self.subTest(entries=entries), self.assertRaisesRegex(ValueError, "network discovery"):
                record(*entries, publication)
                collect.collect(self.root)
        record(discovery, review, publication)
        digest_file.write_text("\n".join(reversed(checksums)))
        with self.assertRaisesRegex(ValueError, "changed printer transfer"):
            collect.collect(self.root)
        (self.root / "printer-selection-review.png").write_bytes((self.root / "printer-published.png").read_bytes())
        digest_file.write_text("\n".join(checksums).replace(checksums[2][:64], checksums[1][:64]))
        with self.assertRaisesRegex(ValueError, "Duplicate"):
            collect.collect(self.root)
        (self.root / "printer-selection-review.png").write_bytes(b"\x89PNG\r\n\x1a\n")
        with self.assertRaisesRegex(ValueError, "Invalid printer transfer capture"):
            collect.collect(self.root)

    def test_cancel_denial_rejects_abort_on_read_only_peer(self):
        self.emulator_metadata()
        for scenario in ("operator-pause-disabled", "operator-cancel-unverified"):
            transcript = self.root / (scenario + ".jsonl")
            original = transcript.read_text()
            events = original.splitlines()
            events.insert(-1, json.dumps(dict(type="command", wire_hex=b"abort\n".hex())))
            transcript.write_text("\n".join(events))
            with self.subTest(scenario=scenario), self.assertRaisesRegex(ValueError, "Unexpected controller write sequence"):
                collect.collect(self.root)
            transcript.write_text(original)

    def test_stop_recovery_rejects_repeated_write_or_capture(self):
        self.emulator_metadata()
        transcript = self.root / "operator-software-stop-lost-ack.jsonl"
        original = transcript.read_text()
        events = original.splitlines()
        events.insert(-1, json.dumps(dict(type="command", wire_hex=b"M112\n".hex())))
        transcript.write_text("\n".join(events))
        with self.assertRaisesRegex(ValueError, "Unexpected controller write sequence"):
            collect.collect(self.root)
        transcript.write_text(original)
        (self.root / "stop-returned.png").write_bytes((self.root / "stop-uncertain.png").read_bytes())
        with self.assertRaisesRegex(ValueError, "Duplicate or changed Stop recovery"):
            collect.collect(self.root)

    def test_unrelated_discovery_read(self):
        self.emulator_metadata()
        transcript = self.root / "operator-v2-discovery.jsonl"
        transcript.write_text(transcript.read_text().replace(b"config.ini".hex(), b"other.ini".hex()))
        with self.assertRaisesRegex(ValueError, "Unexpected controller write"):
            collect.collect(self.root)

    def test_each_peer_transcript_required_and_checked(self):
        self.emulator_metadata()
        for transcript in sorted(self.root.glob("operator-*.jsonl")):
            original = transcript.read_text()
            transcript.unlink()
            with self.subTest(missing=transcript.name), self.assertRaisesRegex(ValueError, "Missing peer"):
                collect.collect(self.root)
            lines = original.splitlines()
            lines.insert(-1, json.dumps(dict(type="command", wire_hex=b"M24\n".hex())))
            transcript.write_text("\n".join(lines))
            with self.subTest(unexpected_start=transcript.name), self.assertRaisesRegex(ValueError, "Unexpected controller"):
                collect.collect(self.root)
            transcript.write_text(original)

    def test_damaged_chooser_requires_capture(self):
        self.emulator_metadata()
        (self.root / "pi-damaged-chooser.png").unlink()
        with self.assertRaisesRegex(ValueError, "Invalid damaged chooser capture"):
            collect.collect(self.root)

    def test_missing_discovery_replay(self):
        self.emulator_metadata()
        report = self.root / "replay.json"
        result = json.loads(report.read_text())
        result["scenarios"].remove("operator-v2-discovery")
        report.write_text(json.dumps(result))
        with self.assertRaisesRegex(ValueError, "Incomplete emulator replay"):
            collect.collect(self.root)

    def test_missing_serial_scan(self):
        self.emulator_metadata()
        report = self.root / "replay.json"
        result = json.loads(report.read_text())
        result["scenarios"].remove("pi-serial-scan")
        report.write_text(json.dumps(result))
        with self.assertRaisesRegex(ValueError, "Incomplete emulator replay"):
            collect.collect(self.root)

    def test_clock_replay_checks_offset_and_boot_boundary(self):
        self.emulator_metadata()
        report = self.root / "pi-zone.json"
        samples = json.loads(report.read_text())
        for change in ({"boot": samples[0]["boot"]}, {"clock": "Clock sync unknown"},
                       {"label": samples[2]["label"].replace("+0200", "+0100")},
                       {"label": samples[2]["label"].replace("07-14", "13-01")}):
            report.write_text(json.dumps([*samples[:2], dict(samples[2], **change)]))
            with self.subTest(change=change), self.assertRaisesRegex(ValueError, "Invalid clock"):
                collect.collect(self.root)

    def test_missing_orientation_preview(self):
        self.emulator_metadata()
        report = self.root / "replay.json"
        result = json.loads(report.read_text())
        result["scenarios"].remove("pi-orientation")
        report.write_text(json.dumps(result))
        with self.assertRaisesRegex(ValueError, "Incomplete emulator replay"):
            collect.collect(self.root)

    def test_version_replay_requires_two_real_restarts_and_matching_values(self):
        self.emulator_metadata()
        report = self.root / "pi-version.json"
        result = json.loads(report.read_text())
        boots = result["boots"]
        for change in ({"boots": boots[:2]}, {"boots": [boots[0]] * 3}, {"boots": boots[:2] + ["00"*36]},
                       {"applied_before_reset": None}, {"applied_before_reset": boots[1]},
                       {"kept_before_reset": None}, {"kept_before_reset": boots[1]},
                       {"reenabled_before_reset": None}, {"reenabled_before_reset": boots[1]},
                       {"firmware_version":"different"}, {"travel":""}):
            report.write_text(json.dumps({**result, **change}))
            with self.subTest(change=change), self.assertRaisesRegex(ValueError, "Incomplete version and travel"):
                collect.collect(self.root)
        report.unlink()
        with self.assertRaisesRegex(ValueError, "Missing version and travel"):
            collect.collect(self.root)

    def test_missing_arm_result(self):
        self.emulator_metadata()
        report = self.root / "arm-checks.json"
        result = json.loads(report.read_text())
        for name in result["passed"]:
            with self.subTest(missing=name), self.assertRaisesRegex(ValueError, "Incomplete Arm guest checks"):
                report.write_text(json.dumps(dict(result, passed=[item for item in result["passed"] if item != name])))
                collect.collect(self.root)

    def test_duplicate_arm_checksum(self):
        self.emulator_metadata()
        checksums = self.root / "arm-checks.sha256"
        lines = checksums.read_text().splitlines()
        lines[-1] = lines[0]
        checksums.write_text("\n".join(lines))
        with self.assertRaisesRegex(ValueError, "Unexpected Arm test checksum"):
            collect.collect(self.root)

    def test_emulator_bundle(self):
        self.emulator_metadata()
        with patch.object(collect.subprocess, "run") as remote:
            collect.collect(self.root)
            remote.assert_not_called()
        lines = (self.target.parent / "qemu.sha256").read_text().splitlines()
        self.assertEqual(lines[0], "d"*64 + "  disk.img")
        self.assertEqual([line.split()[1] for line in lines], ["disk.img", "vmlinuz", "initrd.img"])

    @staticmethod
    def startup_frames(variant):
        boot = b"00000000-0000-0000-0000-000000000002".hex()
        def frame(mode):
            fields = {"pi_startup_mode.label": "Next startup", "pi_startup_mode.value": mode}
            if mode is None:
                fields = {"pi_startup_status": "Leaving requires a live panel with no controller profile or pending task."}
            elif variant == "lite":
                fields["pi_startup_lite"] = "No desktop installed"
            return dict(screen=b"pi-startup".hex(), boot=boot, truncated=False,
                        nodes=[dict(id=k.encode().hex(), text=v.encode().hex()) for k, v in fields.items()])
        modes = ["Smoothie Control", None, "Smoothie Control"]
        if variant == "desktop":
            modes.extend(("Desktop", "Smoothie Control", None))
        return [frame(mode) for mode in modes]

    def test_keyboard_save_requires_restart(self):
        self.emulator_metadata()
        path = self.root / "pi-keyboard.json"
        original = path.read_text()
        for change in ("same boot", "wrong layout", "no save", "different boot", "truncated"):
            frames = json.loads(original)
            if change == "same boot":
                frames[0]["boot"] = frames[1]["boot"]
            elif change == "wrong layout":
                frames[1]["nodes"][0] = frames[2]["nodes"][0]
            elif change == "no save":
                frames[0]["nodes"].pop()
            elif change == "different boot":
                frames[2]["boot"] = frames[0]["boot"]
            else:
                frames[2]["truncated"] = True
            path.write_text(json.dumps(frames))
            with self.subTest(change=change), self.assertRaisesRegex(ValueError, "Invalid keyboard"):
                collect.collect(self.root)

    def test_configured_startup_controls(self):
        self.emulator_metadata()
        boot = self.startup_frames("lite")[0]["boot"]
        for variant in ("desktop", "lite"):
            frames = self.startup_frames(variant)
            self.assertTrue(collect.valid_startup_replay(frames, variant, boot))
            self.assertFalse(collect.valid_startup_replay(frames[:-1], variant, boot))
            for index in range(len(frames)):
                altered = self.startup_frames(variant)
                altered[index]["boot"] = boot[:-1] + "1"
                self.assertFalse(collect.valid_startup_replay(altered, variant, boot))
            for control in ("pi_startup_poweroff", "pi_startup_exit"):
                altered = self.startup_frames(variant)
                altered[1]["nodes"].append(dict(id=control.encode().hex()))
                self.assertFalse(collect.valid_startup_replay(altered, variant, boot))
        (self.root / "pi-startup.json").write_text(json.dumps(self.startup_frames("desktop")))
        with self.assertRaisesRegex(ValueError, "Invalid startup controls"):
            collect.collect(self.root)

    def test_desktop_return_replay(self):
        self.emulator_metadata()
        report = self.root / "desktop-return.json"
        receipt = self.root / "desktop-fixture.sha256"
        path = "/data/smoothie-control-pi-qualify-travel-AbCd1234/desktop/disk.img"
        factory, fixture = "d" * 64, "f" * 64
        steps = ["panel-active", "startup-preserved", "panel-restored", "desktop-active",
                 "desktop-restored", "panel-returned", "profile-lock-refused"]
        record = dict(type="result", test="desktop-return", disk_sha256=factory,
                      fixture_sha256=fixture, steps=steps)
        report.write_text(json.dumps(record))
        with self.assertRaisesRegex(ValueError, "Unexpected desktop return"):
            collect.collect(self.root)
        with self.assertRaisesRegex(ValueError, "Missing or invalid desktop"):
            collect.verify_desktop_return(self.root, factory)
        receipt.write_text(f"{fixture}  {path}\n")
        collect.verify_desktop_return(self.root, factory)
        for index in range(len(steps)):
            report.write_text(json.dumps(dict(record, steps=steps[:index] + steps[index+1:])))
            with self.subTest(step=steps[index]), self.assertRaisesRegex(ValueError, "Incomplete desktop"):
                collect.verify_desktop_return(self.root, factory)
        for change in (dict(steps=steps[::-1]), dict(steps=steps + steps[-1:]),
                       dict(disk_sha256=fixture), dict(fixture_sha256=factory)):
            report.write_text(json.dumps(dict(record, **change)))
            with self.assertRaisesRegex(ValueError, "Incomplete desktop"):
                collect.verify_desktop_return(self.root, factory)
        report.write_text(json.dumps(record))
        receipt.write_text(f"{fixture}  {path.replace('/desktop/', '/other/')}\n")
        with self.assertRaisesRegex(ValueError, "Incomplete desktop"):
            collect.verify_desktop_return(self.root, factory)

    def test_missing_usb_removal_or_reinsertion_blocks_collection(self):
        self.emulator_metadata()
        for filesystem in ("vfat", "exfat"):
            path = self.root / f"intake-{filesystem}.json"
            original = json.loads(path.read_text())
            for field in ("removed", "reinserted", "filesystem", "program_sha256"):
                with self.subTest(filesystem=filesystem, field=field):
                    path.write_text(json.dumps({**original, field: False}))
                    with self.assertRaisesRegex(ValueError, "hotplug replay"):
                        collect.collect(self.root)
            path.write_text(json.dumps(original))

    def test_missing_operator_replay_blocks_collection(self):
        for missing in ("operator-pause", "operator-pause-lost-ack", "operator-pause-disabled", "operator-pause-wrong-usb",
                "operator-software-stop", "operator-software-stop-disabled"):
            with self.subTest(missing=missing):
                self.emulator_metadata()
                path = self.root / "replay.json"
                replay = json.loads(path.read_text())
                replay["scenarios"].remove(missing)
                path.write_text(json.dumps(replay))
                with self.assertRaisesRegex(ValueError, "Incomplete emulator replay"):
                    collect.collect(self.root)
                self.assertFalse((self.target.parent / "installation.json").exists())

    def test_replay_must_identify_the_same_disk_and_variant(self):
        self.emulator_metadata()
        path = self.root / "replay.json"
        original = json.loads(path.read_text())
        for field, value in (("disk_sha256", "e" * 64), ("variant", "desktop"), ("disk_sha256", None)):
            with self.subTest(field=field, value=value):
                path.write_text(json.dumps({**original, field: value}))
                with self.assertRaisesRegex(ValueError, "does not match the installation image"):
                    collect.collect(self.root)
                self.assertFalse((self.target.parent / "qemu.sha256").exists())

    def test_mixed_kernel(self):
        self.emulator_metadata()
        (self.target.parent / "vmlinuz").write_bytes(b"other")
        with self.assertRaises(ValueError):
            collect.collect(self.root)
        self.assertFalse((self.target.parent / "qemu.sha256").exists())

    def test_unrelated_boot_source(self):
        self.emulator_metadata()
        hashes = self.root / "qemu-bundle.sha256"
        hashes.write_text(hashes.read_text().replace("/first/", "/second/"))
        with self.assertRaisesRegex(ValueError, "not from this build"):
            collect.collect(self.root)

    def test_missing_replay(self):
        self.emulator_metadata()
        (self.root / "replay.json").write_text('{"status":"passed","scenarios":["arm-checks"]}')
        with self.assertRaisesRegex(ValueError, "Incomplete emulator replay"):
            collect.collect(self.root)

    def test_offline_bundle_cache(self):
        launcher = Path(__file__).resolve().parents[1] / "pi-qemu/run.sh"
        bundle = self.root / "synthetic-bundle"
        bundle.mkdir()
        archive = lzma.compress(self.data)
        (bundle / self.name).write_bytes(archive)
        checksum = bundle / (self.name + ".sha256")
        checksum.write_text(f"{hashlib.sha256(archive).hexdigest()}  {self.name}\n")
        boot = {"vmlinuz": b"kernel", "initrd.img": b"ramdisk"}
        hashes = [self.digest + "  disk.img"]
        for filename, data in boot.items():
            (bundle / filename).write_bytes(data)
            hashes.append(hashlib.sha256(data).hexdigest() + "  " + filename)
        manifest = bundle / "qemu.sha256"
        manifest.write_text("\n".join(hashes) + "\n")
        cache = self.root / "cache"
        env = dict(os.environ, SC_QEMU_CACHE=str(cache), SC_QEMU_TEST_SCENARIO="", SC_QEMU_DISK_SHA256="")
        def verify():
            return subprocess.run(["bash", str(launcher), "--bundle", str(bundle), "--offline", "--verify-only"],
                                  env=env, text=True, capture_output=True, timeout=60)
        first = verify()
        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertEqual(json.loads(first.stdout)["disk_sha256"], self.digest)
        self.assertFalse((cache / "data.qcow2").exists())
        (bundle / self.name).write_bytes(archive[:-1])
        self.assertIn("Bundle archive checksum mismatch", verify().stderr)
        (bundle / self.name).write_bytes(archive)
        valid = checksum.read_text()
        checksum.write_text(valid + valid)
        self.assertIn("Invalid bundle archive checksum", verify().stderr)
        other = lzma.compress(b"another disk")
        (bundle / self.name).write_bytes(other)
        checksum.write_text(f"{hashlib.sha256(other).hexdigest()}  {self.name}\n")
        self.assertIn("Bundle contains a different raw disk", verify().stderr)
        (bundle / self.name).write_bytes(archive)
        checksum.write_text(valid)
        for filename in boot:
            (bundle / filename).write_bytes(b"wrong")
            self.assertIn("boot file checksum mismatch", verify().stderr)
            (bundle / filename).write_bytes(boot[filename])
            (cache / filename).write_bytes(b"wrong")
            self.assertIn("boot file checksum mismatch", verify().stderr)
            (cache / filename).write_bytes(boot[filename])
        (cache / "disk.img").write_bytes(b"wrong")
        self.assertIn("raw disk does not match", verify().stderr)
        manifest.write_text("\n".join(reversed(hashes)) + "\n")
        self.assertIn("Invalid emulator checksums", verify().stderr)

    def test_incomplete_transfer_never_publishes(self):
        target = self.root / "download.img.xz"
        def truncated(command, *, check, stdout):
            stdout.write(self.data[:4])
        with patch.object(collect.subprocess, "run", side_effect=truncated):
            with self.assertRaises(ValueError):
                collect.receive(self.archive, self.root, target, self.digest)
        self.assertFalse(target.exists())

    def test_storage_full_then_retry(self):
        target = self.root / "download.img.xz"
        def transfer(command, *, check, stdout):
            stdout.write(self.data)
        def full(source, output, length):
            output.write(source.read(3))
            self.assertFalse(target.exists())
            raise OSError("Storage full")
        with patch.object(collect.subprocess, "run", side_effect=transfer):
            with patch.object(collect.shutil, "copyfileobj", side_effect=full):
                with self.assertRaises(OSError):
                    collect.receive(self.archive, self.root, target, self.digest)
            self.assertFalse(target.exists())
            collect.receive(self.archive, self.root, target, self.digest)
        self.assertEqual(target.read_bytes(), self.data)

    def test_short_write_and_competing_file(self):
        target = self.root / "download.img.xz"
        with self.assertRaisesRegex(ValueError, "failed readback"):
            with collect.publish_file(target, self.digest) as output:
                output.write(self.data[:4])
        self.assertFalse(target.exists())
        with self.assertRaises(FileExistsError):
            with collect.publish_file(target, self.digest) as output:
                output.write(self.data)
                target.write_bytes(b"other copy")
        self.assertEqual(target.read_bytes(), b"other copy")
        self.assertFalse(list(self.root.glob(".pi-collect-*")))

    def test_interrupted_metadata_can_be_retried(self):
        sidecar = Path(str(self.target) + ".sha256")
        record = self.target.parent / "installation.json"
        with patch.object(collect.os, "fsync", side_effect=OSError("Write failed")):
            with self.assertRaises(OSError):
                collect.collect(self.root)
        self.assertFalse(sidecar.exists())
        self.assertFalse(record.exists())
        self.assertEqual(collect.collect(self.root), self.target)
        self.assertTrue(sidecar.is_file() and record.is_file())

    def test_existing_link_is_not_a_release_file(self):
        source = self.root / "same-bytes"
        source.write_bytes(self.data)
        self.target.unlink()
        self.target.symlink_to(source)
        with self.assertRaisesRegex(ValueError, "regular local archive"):
            collect.collect(self.root)
        self.assertTrue(self.target.is_symlink())

    def test_missing_archive_digest_blocks_publication(self):
        for checksum in ("", " ", "\n", f"  {self.name}\n"):
            with self.subTest(checksum=checksum):
                (self.root / (self.name + ".sha256")).write_text(checksum)
                with self.assertRaisesRegex(ValueError, "Invalid archive checksum file"):
                    collect.collect(self.root)
                self.assertFalse((self.target.parent / "installation.json").exists())

    def test_existing_copy_is_checked_and_reusable_offline(self):
        with patch.object(collect.subprocess, "run") as remote:
            self.assertEqual(collect.collect(self.root), self.target)
            self.assertEqual(collect.collect(self.root), self.target)
            remote.assert_not_called()
        self.assertEqual(Path(str(self.target) + ".sha256").read_text(), f"{self.digest}  {self.name}\n")

    def test_installation_details(self):
        target = collect.collect(self.root)
        record = target.parent / "installation.json"
        data = json.loads(record.read_text())
        self.assertEqual(data["minimum_card_bytes"], 4096)
        self.assertEqual(data["operator_storage"]["available_bytes"], 512)
        self.assertEqual(data["panel_sha256"], "a" * 64)
        self.assertEqual(data["disk_sha256"], "d" * 64)
        self.assertEqual(data["archive_sha256"], self.digest)
        self.assertNotIn("/build/", record.read_text())
        record.write_text("existing")
        with self.assertRaisesRegex(ValueError, "Existing installation record"):
            collect.collect(self.root)
        self.assertEqual(record.read_text(), "existing")

    def test_prior_metadata_does_not_claim_card_size(self):
        path = self.root / "image.json"
        record = json.loads(path.read_text())
        del record["installation_format"]
        path.write_text(json.dumps(record))
        self.assertEqual(collect.collect(self.root), self.target)
        self.assertFalse((self.target.parent / "installation.json").exists())

    def test_invalid_capacity(self):
        for size in ("4095", "0", "1024"):
            (self.root / "disk-bytes.txt").write_text(size)
            with self.assertRaisesRegex(ValueError, "Invalid card"):
                collect.collect(self.root)
        self.assertFalse((self.target.parent / "installation.json").exists())

    def test_disagreeing_second_build_blocks_collection(self):
        path = self.root / "second-hashes.txt"
        path.write_text(path.read_text().replace(self.digest, 'b' * 64))
        with self.assertRaises(ValueError):
            collect.collect(self.root)

    def test_disagreeing_panel_binary_blocks_collection(self):
        path = self.root / "second-hashes.txt"
        path.write_text(path.read_text().replace('a' * 64, 'b' * 64))
        with self.assertRaisesRegex(ValueError, "Panel binary checksums differ"):
            collect.collect(self.root)

    def test_preserve_different_local_file(self):
        self.target.write_bytes(b"existing")
        with self.assertRaises(ValueError):
            collect.collect(self.root)
        self.assertEqual(self.target.read_bytes(), b"existing")

    def test_existing_checksum_preserved_on_mismatch(self):
        sidecar = Path(str(self.target) + ".sha256")
        sidecar.write_text("different\n")
        with self.assertRaisesRegex(ValueError, "Existing checksum differs"):
            collect.collect(self.root)
        self.assertEqual(sidecar.read_text(), "different\n")

    def test_desktop_archive_has_separate_destination(self):
        name = "smoothie-control-pi-desktop.img.xz"
        for item in ("image.json", "first-hashes.txt", "second-hashes.txt"):
            path = self.root / item
            path.write_text(path.read_text().replace(self.name, name).replace('"lite"', '"desktop"'))
        (self.root / (name + ".sha256")).write_text(f"{self.digest}  {name}\n")
        desktop = self.root / "dist" / "desktop" / self.digest / name
        desktop.parent.mkdir(parents=True)
        desktop.write_bytes(self.data)
        self.assertEqual(collect.collect(self.root), desktop)
        self.assertFalse(Path(str(self.target) + ".sha256").exists())

    def test_unexpected_remote_path_rejected(self):
        path = self.root / "image.json"
        path.write_text(path.read_text().replace("/first/", "/other/"))
        with self.assertRaises(ValueError):
            collect.collect(self.root)


if __name__ == "__main__":
    unittest.main()
