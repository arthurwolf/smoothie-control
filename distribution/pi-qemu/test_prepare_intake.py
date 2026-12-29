"""Use synthetic filesystems only. No mounts, guest boot, devices or downloads."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest


HERE = Path(__file__).resolve().parent


class Fixture(unittest.TestCase):
    def setUp(self):
        area = tempfile.TemporaryDirectory()
        self.addCleanup(area.cleanup)
        self.root = Path(area.name)
        (self.root / ".scratch-reaper").touch()

    def tool(self, *args, check=True):
        result = subprocess.run(args, cwd=HERE, capture_output=True, timeout=60, env=dict(os.environ, LC_ALL="C"))
        if check:
            self.assertEqual(result.returncode, 0, (args, result.stderr[-2048:]))
        return result


class UsbPartition(Fixture):
    def format_partition(self, filesystem):
        partition = self.root / "partition.img"
        with partition.open("xb") as stream:
            stream.truncate(63 << 20)
        if filesystem == "exfat":
            self.tool("mkfs.exfat", "-L", "SCINTAKE", partition)
        elif "SC_MTOOLS_BIN" in os.environ:
            self.tool(Path(os.environ["SC_MTOOLS_BIN"]) / "mformat", "-i", partition, "-F", "::")
        else:
            self.tool("mkfs.vfat", "-F", "32", partition)
        return partition

    def assemble(self, filesystem, check=True):
        return self.tool("bash", "-ec", 'source prepare_intake_usb.sh; assemble_intake_usb "$@"',
                         "offline", self.root, filesystem, check=check)

    def check_disk(self, filesystem, mbr_type):
        partition = self.format_partition(filesystem)
        self.assemble(filesystem)
        disk = self.root / "assembled.img"
        with disk.open("rb") as stream:
            mbr = stream.read(512)
            self.assertEqual(mbr[510:], b"\x55\xaa")
            self.assertEqual(mbr[450], mbr_type)
            self.assertEqual(mbr[462:510], bytes(48))
            start = int.from_bytes(mbr[454:458], "little") * 512
            length = int.from_bytes(mbr[458:462], "little") * 512
            self.assertEqual((start, length), (1 << 20, 63 << 20))
            stream.seek(start)
            with partition.open("rb") as expected:
                while block := expected.read(1 << 20):
                    self.assertTrue(stream.read(len(block)) == block, "USB partition bytes changed")
            self.assertEqual(stream.read(1), b"")
        kind = self.tool("blkid", "-p", "-O", str(start), "-s", "TYPE", "-o", "value", disk)
        self.assertEqual(kind.stdout.strip(), filesystem.encode())
        self.assertNotEqual(self.assemble(filesystem, check=False).returncode, 0)

    def test_vfat(self):
        self.check_disk("vfat", 12)

    def test_exfat(self):
        self.check_disk("exfat", 7)

    def test_invalid_partition(self):
        partition = self.format_partition("vfat")
        self.assertNotEqual(self.assemble("exfat", check=False).returncode, 0)
        with partition.open("r+b") as output:
            output.truncate(53 << 20)
        self.assertNotEqual(self.assemble("vfat", check=False).returncode, 0)
        self.assertFalse((self.root / "assembled.img").exists())

    def test_linked_partition_rejected(self):
        original = self.root / "original"
        original.write_bytes(b"untouched")
        (self.root / "partition.img").symlink_to(original)
        self.assertEqual(self.assemble("vfat", check=False).returncode, 64)
        self.assertEqual(original.read_bytes(), b"untouched")


class RootExtent(Fixture):
    def setUp(self):
        super().setUp()
        self.disk = self.root / "source.img"
        self.sector = bytearray(512)
        self.sector[510:] = b"\x55\xaa"
        for i, kind in enumerate((12, 131, 131)):
            self.sector[450 + 16 * i] = kind
            struct.pack_into("<II", self.sector, 454 + 16 * i, 8192 + 2048 * i, 2048)
        with self.disk.open("xb") as writer:
            writer.write(self.sector)
            writer.truncate(16384 * 512)

    def extent(self, check=True):
        return self.tool("bash", "-ec", 'source prepare_program_intake.sh; intake_root_extent "$1"',
                         "offline", self.disk, check=check)

    def test_exact_extent(self):
        self.assertEqual(self.extent().stdout.strip(), b"5242880 1048576")

    def test_only_root_changes(self):
        destination = self.root / "disk.img"
        with self.disk.open("r+b") as seed:
            seed.seek(4 << 20)
            seed.write(b"unchanged boot")
            seed.seek(6 << 20)
            seed.write(b"unchanged operator data")
        original = self.disk.read_bytes()
        destination.write_bytes(original)
        patch = self.root / "root.ext4"
        patch.write_bytes(b"short")
        command = ("bash", "-ec", 'source prepare_program_intake.sh; write_intake_root "$1"',
                   "offline", self.root)
        self.assertNotEqual(self.tool(*command, check=False).returncode, 0)
        self.assertTrue(destination.read_bytes() == original)
        patch.write_bytes(b"x" * (1 << 20))
        self.tool(*command)
        changed = destination.read_bytes()
        self.assertTrue(changed == original[:5 << 20] + patch.read_bytes() + original[6 << 20:])
        self.assertTrue(self.disk.read_bytes() == original)

    def test_wrong_type_gap_overlap_or_truncation(self):
        for field, value in ((466, 12), (470, 0), (470, 10241)):
            changed = self.sector.copy()
            struct.pack_into("<I", changed, field, value)
            with self.disk.open("r+b") as writer:
                writer.write(changed)
            self.assertNotEqual(self.extent(check=False).returncode, 0)
        with self.disk.open("r+b") as writer:
            writer.write(self.sector)
            writer.truncate(16384 * 512 - 1)
        self.assertNotEqual(self.extent(check=False).returncode, 0)


class RootOverlay(Fixture):
    system = "/etc/systemd/system"
    unit = "smoothie-program-intake-test.service"
    script = "/usr/libexec/smoothie-program-intake-test"

    def setUp(self):
        super().setUp()
        self.rootfs = self.root / "root.ext4"
        self.binaries = self.root / "paired"
        self.binaries.mkdir()
        seed = self.root / "seed"
        (seed / "usr/libexec").mkdir(parents=True)
        (seed / "etc/systemd/system/multi-user.target.wants").mkdir(parents=True)
        (seed / "usr/libexec/original").write_bytes(b"untouched")
        self.tool("mkfs.ext4", "-F", "-q", "-L", "rootfs", "-d", seed, self.rootfs, "8M")

    def prepare(self, scenario, check=True):
        result = self.tool("env", "SC_QEMU_TEST_SCENARIO=" + scenario,
                           "SC_PI_TEST_BINARIES=" + str(self.binaries), "bash", "-ec",
                           'source prepare_program_intake.sh; prepare_intake_root "$@"', "offline",
                           self.root, HERE, check=check)
        self.tool("e2fsck", "-fn", self.rootfs)
        self.assertEqual(self.read("/usr/libexec/original"), b"untouched")
        return result

    def read(self, path):
        return self.tool("debugfs", "-R", "cat " + path, self.rootfs).stdout

    def root_owned(self, path, mode):
        text = self.tool("debugfs", "-R", "stat " + path, self.rootfs).stdout.decode()
        self.assertRegex(text, rf"Mode:\s+{mode}\s")
        self.assertRegex(text, r"User:\s+0\s+Group:\s+0\s")

    def common(self, scenario, script):
        self.prepare(scenario)
        self.root_owned(self.script, "0644")
        self.assertEqual(self.read(self.script), (HERE / script).read_bytes())
        unit = self.system + "/" + self.unit
        self.root_owned(unit, "0644")
        content = self.read(unit)
        self.assertIn(b"\nUser=smoothie\n", content)
        self.assertIn(b"\nConditionKernelCommandLine=smoothie_control.emulated=1\n", content)
        self.assertIn(f"\nExecStart=/bin/bash {self.script}\n".encode(), content)
        self.root_owned(self.system + "/multi-user.target.wants/" + self.unit, "0777")
        self.root_owned(self.system + "/boot-firmware.mount.d", "0755")
        self.assertEqual(self.read(self.system + "/boot-firmware.mount.d/intake-mount-timeout.conf"),
                         b"[Mount]\nTimeoutSec=180s\n")

    def test_program_intake(self):
        self.common("program-intake", "test_program_intake.sh")
        self.assertIn(b"ConditionPathExists=/run/smoothie-intake-start-kiosk",
                      self.read(self.system + "/smoothie-control.service.d/intake-kiosk.conf"))

    def test_desktop(self):
        self.common("desktop-return", "test_desktop_return.sh")
        self.assertIn(b"WLR_BACKENDS=headless", self.read(self.system + "/desktop.service.d/qualification.conf"))
        self.assertIn(b"!/run/smoothie-display-mode/test-skip-panel",
                      self.read(self.system + "/smoothie-control.service.d/intake-kiosk.conf"))

    def test_audio(self):
        self.common("audio", "test_packaged_audio.sh")

    def test_arm_payloads(self):
        names = ("read_only_machine_access_test", "display_input_test", "serial_transport_test",
                 "network_transport_test", "pi_favorites_test", "pi_pack_install_test",
                 "pi_settings_record_test", "pi_program_record_test")
        for name in names:
            source = self.binaries / ("aarch64-" + name)
            source.write_bytes(b"synthetic executable bytes\x00" + name.encode())
            source.chmod(0o700)
        self.common("arm-checks", "test_arm_checks.sh")
        for name in names:
            path = "/usr/libexec/sc-test-" + name
            self.root_owned(path, "0755")
            self.assertEqual(self.read(path), (self.binaries / ("aarch64-" + name)).read_bytes())
        for name in ("pi_settings_persistence_replay", "pi_recovery_setup_replay", "pi_catalogue_replay", "pi_probe_panel_replay", "app_machine_replay"):
            self.root_owned(f"/usr/libexec/{name}.py", "0644")
        for name in ("program_intake", "packaged_audio"):
            self.assertEqual(self.read("/usr/libexec/sc-test-" + name), (HERE / f"test_{name}.sh").read_bytes())

    def test_missing_arm_input_leaves_root_unchanged(self):
        before = self.rootfs.read_bytes()
        self.assertNotEqual(self.prepare("arm-checks", check=False).returncode, 0)
        self.assertTrue(self.rootfs.read_bytes() == before)

    def test_existing_guest_script_is_not_replaced(self):
        existing = self.root / "existing"
        existing.write_bytes(b"unrelated guest script")
        self.tool("debugfs", "-w", "-R", f"write {existing} {self.script}", self.rootfs)
        result = self.prepare("program-intake", check=False)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn(b"Refusing to overwrite", result.stderr)
        self.assertEqual(self.read(self.script), existing.read_bytes())


if __name__ == "__main__":
    unittest.main()
