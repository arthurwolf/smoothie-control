"""Exercise the Pi replay fixtures on an offline, synthetic scdata filesystem."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

import yaml

PROJECT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(PROJECT / "distribution/pi-image"))
from collect import PACK_DIGEST
from prepare_interface import inspect


SCREENS = "/sd/data/screens"
CHOOSER = SCREENS + "/src/shared/device-v1/responsive/pi-first-boot.yaml"
FIRST_BOOT = b"pi:choose-interface\n"
SELECTION = "/state/interface"
OWNER = 2209
GROUP = 3317
CONTROLLER = "sc-pi-test-controller"
V1 = dict(version=1, transport="serial", generation="v1", endpoint="/dev/ttyUSB0", baud_rate=115200,
          usb_serial=CONTROLLER, allow_job_pause=False, allow_software_stop=False)


def ownership(path):
    # Pin a selection owned by a different account from both parent folders.
    # This catches tests that accidentally reuse the state or SD tree owner.
    if path == SELECTION:
        return OWNER + 1, GROUP + 1
    if path == "/programs" or path.startswith("/programs/"):
        return OWNER + 2, GROUP + 2
    return OWNER, GROUP


class InterfaceFixture(unittest.TestCase):
    def setUp(self):
        area = tempfile.TemporaryDirectory()
        self.addCleanup(area.cleanup)
        self.root = Path(area.name)
        (self.root / ".scratch-reaper").touch()
        self.data = self.root / "data.ext4"
        seed = self.root / "seed"
        chooser = seed / CHOOSER[1:]
        chooser.parent.mkdir(parents=True)
        self.original = (PROJECT / "examples/shared-screens/device-v1/responsive/pi-first-boot.yaml").read_bytes()
        chooser.write_bytes(self.original)
        chooser.chmod(0o644)
        selection = seed / SELECTION[1:]
        selection.parent.mkdir()
        selection.write_bytes(FIRST_BOOT)
        selection.chmod(0o600)
        (seed / "programs").mkdir(mode=0o700)
        plugin = seed / "sd/data/screens/src/plugin-hello/plugins/hello.wasm"
        plugin.parent.mkdir(parents=True)
        plugin.write_bytes((PROJECT / "demos/plugin-hello/plugins/hello.wasm").read_bytes())
        self.run_tool("mkfs.ext4", "-q", "-F", "-L", "scdata", "-d", seed, self.data, "8M")
        # Unlike a typical build worker, the fixture's owner and group differ.
        edit = self.root / "owners"
        edit.write_text("".join(
            f"set_inode_field {path} uid {ownership(path)[0]}\nset_inode_field {path} gid {ownership(path)[1]}\n"
            for path in (SCREENS, SCREENS + "/src", CHOOSER, "/state", SELECTION, "/programs")))
        self.run_tool("debugfs", "-w", "-f", edit, self.data)

    def run_tool(self, *args, check=True):
        result = subprocess.run(args, cwd=PROJECT, capture_output=True, timeout=60,
                                env=dict(os.environ, LC_ALL="C", PYTHONDONTWRITEBYTECODE="1"))
        if check:
            self.assertEqual(result.returncode, 0, (args, result.stderr[-2048:]))
        return result

    def editor(self, command, write=False):
        return self.run_tool("debugfs", *(["-w"] if write else []), "-R", command, self.data).stdout

    def inode(self, path, mode):
        parent, name = path.rsplit("/", 1)
        rows = [line.split("/") for line in self.editor(f"ls -p {parent}").decode().splitlines() if line]
        found = [row for row in rows if row[5] == name]
        self.assertEqual(len(found), 1, (path, rows))
        _, inode, actual_mode, user, group, *_ = found[0]
        self.assertEqual((int(actual_mode, 8), int(user), int(group)), (mode, *ownership(path)), path)
        return inode

    def prepare(self, fixture, *args, check=True):
        result = self.run_tool("bash", "-ec",
                               'source distribution/pi-qemu/prepare_travel.sh; prepare_travel_data "$@"',
                               "offline", self.root, fixture, *args, check=check)
        self.run_tool("e2fsck", "-fn", self.data)
        return result

    def selection(self, name, mode=0o100600):
        self.inode(SELECTION, mode)
        self.assertEqual(self.editor("cat " + SELECTION), f"v2:sd:{name}\n".encode())

    def profile(self, fixture, expected, *args):
        self.prepare(fixture, *args)
        self.selection("printer")
        self.inode("/state/machine.yaml", 0o100600)
        self.assertEqual(yaml.safe_load(self.editor("cat /state/machine.yaml")), expected)

    def test_cancel_unverified(self):
        self.profile("pi-cancel-unverified", dict(V1, allow_job_cancel=True))

    def test_pause(self):
        self.profile("pi-pause", dict(V1, allow_job_pause=True))

    def test_pause_disabled(self):
        self.profile("pi-pause-disabled", V1)

    def test_pause_wrong_usb(self):
        self.profile("pi-pause-wrong-usb", dict(V1, allow_job_pause=True, usb_serial="sc-other-controller"))

    def test_stop(self):
        self.profile("pi-software-stop", dict(V1, allow_software_stop=True))

    def test_stop_disabled(self):
        self.profile("pi-software-stop-disabled", V1)

    def test_v2_discovery(self):
        self.profile("pi-v2-discovery", dict(version=1, transport="serial", generation="v2",
                     endpoint="/dev/ttyUSB0", baud_rate=115200, usb_serial=CONTROLLER))

    def test_printer_transfer(self):
        self.profile("pi-printer-transfer", dict(version=1, transport="http", generation="v2",
                     endpoint="http://10.0.2.100:9123", installation_id="fd" * 16, firmware_version="fixture42"),
                     "9123", "fd" * 16, "fixture42")
        self.inode("/programs/review.gcode", 0o100600)
        self.assertEqual(self.editor("cat /programs/review.gcode"), b"G21\n")

    def test_program_recovery(self):
        self.prepare("pi-program-recovery")
        self.selection("demo")
        self.inode("/state/program-request", 0o100600)
        self.assertEqual(self.editor("cat /state/program-request"),
                         b"select " + b"0" * 64 + b" 00000000-0000-4000-8000-000000000001\n")

    def test_travel(self):
        self.profile("pi-travel", dict(version=1, transport="serial", generation="v1", endpoint="/dev/ttyFake",
                     usb_serial="simulated-travel-fixture", axes="X", observe_endstops=True))

    def test_plugin_guest(self):
        self.editor(f"set_inode_field {SELECTION} mode 0100644", write=True)
        self.prepare("pi-plugin-guest")
        self.selection("plugin-hello", 0o100644)
        self.assertNotIn(b"/machine.yaml/", self.editor("ls -p /state"))

    def test_existing_profile_refused(self):
        (self.root / "prior").write_bytes(b"synthetic prior profile\n")
        self.editor(f"write {self.root}/prior /state/machine.yaml", write=True)
        result = self.prepare("pi-cancel-unverified", check=False)
        self.assertEqual(result.returncode, 65)
        self.assertEqual(self.editor("cat /state/machine.yaml"), b"synthetic prior profile\n")
        self.assertEqual(self.editor("cat " + SELECTION), FIRST_BOOT)

    def test_existing_program_refused(self):
        (self.root / "prior").write_bytes(b"synthetic prior program\n")
        self.editor(f"write {self.root}/prior /programs/review.gcode", write=True)
        result = self.prepare("pi-printer-transfer", "9123", "fd" * 16, "fixture42", check=False)
        self.assertEqual(result.returncode, 65)
        self.assertEqual(self.editor("cat /programs/review.gcode"), b"synthetic prior program\n")
        self.assertEqual(self.editor("cat " + SELECTION), FIRST_BOOT)
        self.assertNotIn(b"/machine.yaml/", self.editor("ls -p /state"))

    def test_missing_plugin_refused(self):
        self.editor("rm " + SCREENS + "/src/plugin-hello/plugins/hello.wasm", write=True)
        result = self.prepare("pi-plugin-guest", check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(self.editor("cat " + SELECTION), FIRST_BOOT)

    def test_invalid_transfer_inputs(self):
        for port, identity, version in (("1000", "fd" * 16, "fixture42"), ("65535", "fd" * 16, "fixture42"),
                                        ("9123", "aa", "fixture42"), ("9123", "fd" * 16, "bad build")):
            with self.subTest(port=port, identity=identity, version=version):
                result = self.prepare("pi-printer-transfer", port, identity, version, check=False)
                self.assertEqual(result.returncode, 64)
        self.assertEqual(self.editor("cat " + SELECTION), FIRST_BOOT)
        self.assertNotIn(b"/review.gcode/", self.editor("ls -p /programs"))

    def test_incoming_pack(self):
        self.prepare("pi-install-pack")
        self.assertEqual(self.editor("cat " + SELECTION), b"v2:sd:replay\n")
        self.inode(SELECTION, 0o100600)
        self.assertEqual(self.editor("cat " + CHOOSER), self.original)
        self.inode(SCREENS + "/incoming", 0o40755)
        for subdir, source, screen in (("src/replay", "fixture/data/screens/src/replay", "catalogue-replay"),
                                       ("incoming/target", "target", "installed")):
            directory = f"{SCREENS}/{subdir}"
            self.inode(directory, 0o40755)
            output = self.root / "readback" / subdir
            output.mkdir(parents=True)
            for name in ("package.yaml", "interface.yaml", "home.yaml"):
                self.inode(f"{directory}/{name}", 0o100644)
                data = self.editor(f"cat {directory}/{name}")
                self.assertEqual(data, (self.root / source / name).read_bytes())
                (output / name).write_bytes(data)
            self.assertEqual(yaml.safe_load((output / "home.yaml").read_bytes())["id"], screen)
        record = json.loads((self.root / "incoming.json").read_text())
        actual = inspect(self.root / "readback/incoming/target")
        self.assertEqual(actual["id"], "target")
        self.assertEqual(actual["files"], 3)
        self.assertEqual((actual["version"], actual["bytes"]), ("0.1.0", 346))
        self.assertEqual(actual["sha256"], PACK_DIGEST)
        self.assertEqual({key: record[key] for key in actual}, actual)
        self.assertEqual(record["panel_digest"], actual["sha256"][:12])
        self.assertNotIn(b"/target/", self.editor("ls -p " + SCREENS + "/src"))

    def test_damaged_chooser_preserves_selection(self):
        selection = self.inode(SELECTION, 0o100600)
        self.prepare("pi-damaged-chooser")
        self.assertEqual(self.inode(SELECTION, 0o100600), selection)
        self.assertEqual(self.editor("cat " + SELECTION), FIRST_BOOT)
        self.inode(CHOOSER, 0o100644)
        damaged = self.editor("cat " + CHOOSER)
        self.assertEqual(damaged, b"root: [\n")
        with self.assertRaises(yaml.YAMLError):
            yaml.safe_load(damaged)

    def test_preexisting_target_rejected_before_publication(self):
        self.editor("mkdir " + SCREENS + "/src/target", write=True)
        result = self.prepare("pi-install-pack", check=False)
        self.assertEqual(result.returncode, 65)
        self.assertIn(b"already contains", result.stderr)
        self.assertEqual(self.editor("cat " + SELECTION), FIRST_BOOT)
        self.assertNotIn(b"/replay/", self.editor("ls -p " + SCREENS + "/src"))
        self.assertNotIn(b"/incoming/", self.editor("ls -p " + SCREENS))


if __name__ == "__main__":
    unittest.main()
