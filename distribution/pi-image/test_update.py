"""Use an isolated ext4 image and synthetic files, never a Pi or a card device."""
import hashlib
import json
import lzma
import sys
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import prepare_update as update
import verify_image


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


class OfflineUpdate(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(temp.cleanup)
        cls.root = Path(temp.name)
        seed = cls.root / "seed"
        seed.mkdir()
        (seed / "state").mkdir()
        (seed / "state/interface").write_text("v2:sd:printer\n")
        data = cls.root / "data.img"
        subprocess.run(["mkfs.ext4", "-q", "-L", "scdata", "-U",
                        "cb076c2c-cdaa-491c-960c-f569658ffbe8", "-d", seed, str(data), "16M"], check=True)
        cls.offset = 8194 * 512
        header = bytearray(cls.offset)
        header[510:512] = bytes.fromhex("55aa")
        for index, kind, start, size in ((0, 12, 8192, 1), (1, 131, 8193, 1), (2, 131, 8194, 32768)):
            entry = 446 + index * 16
            header[entry + 4] = kind
            header[entry + 8:entry + 16] = start.to_bytes(4, "little") + size.to_bytes(4, "little")
        cls.old = cls.root / "old.img"
        cls.old.write_bytes(header + data.read_bytes() + bytes(1048576))
        header[cls.offset - 1] = 1
        cls.new = cls.root / "new.img"
        cls.new.write_bytes(header + data.read_bytes() + bytes(1048576))
        header[cls.offset - 1] = 0
        program = cls.root / "job.nc"
        program.write_text("G21\n")
        subprocess.run(["debugfs", "-w", "-R", f"write {program} /job.nc", str(data)], check=True)
        cls.card = cls.root / "card.img"
        cls.card.write_bytes(header + data.read_bytes() + bytes(1048576))
        cls.data_hash = digest(data)
        for disk in (cls.old, cls.new):
            disk.with_suffix(".json").write_text(json.dumps({
                "disk_sha256": digest(disk), "minimum_card_bytes": disk.stat().st_size, "variant": "lite"}))

    def setUp(self):
        self.target = self.root / (self._testMethodName + ".img")
        self.previous = self.old, self.old.with_suffix(".json")
        self.replacement = self.new, self.new.with_suffix(".json")

    def build(self, card=None):
        return update.prepare(self.previous, self.replacement, card or self.card, self.target, self.root)

    def test_preflash_check(self):
        raw = self.old.read_bytes()
        archive = lzma.compress(raw, preset=1)
        for variant, name in verify_image.NAMES.items():
            path = self.root / name
            path.write_bytes(archive)
            record = dict(variant=variant, archive_sha256=digest(path), disk_sha256=digest(self.old),
                          minimum_card_bytes=len(raw), operator_storage=dict(
                              available_bytes=1024, free_bytes=2048, total_bytes=4096, free_inodes=10))
            (self.root / "installation.json").write_text(json.dumps(record))
            run = subprocess.run([sys.executable, "-B", verify_image.__file__, str(path),
                                  "--card-bytes", str(len(raw)), "--readback", str(self.old)],
                                 check=True, capture_output=True)
            result = json.loads(run.stdout)
            self.assertEqual(result["readback"]["sha256"], record["disk_sha256"])
            self.assertEqual(result["readback"]["checked_bytes"], len(raw))
            self.assertEqual(result["readback"]["unchecked_tail_bytes"], 0)
            with self.assertRaisesRegex(ValueError, "Card copy differs"):
                verify_image.verify(path, record, readback=self.new)
            self.assertEqual(result["disk_sha256"], record["disk_sha256"])
            self.assertEqual(result["data_partition_bytes"], 16 << 20)
            self.assertEqual(result["card_bytes"], len(raw))
            self.assertFalse(result["reference_plugin_enabled"])
            self.assertIsNone(result["reference_plugin"])
            with self.assertRaisesRegex(ValueError, "Card must hold"):
                verify_image.verify(path, record, len(raw) - 1)
            for change in (dict(variant="invalid"), dict(archive_sha256="0"*64), dict(disk_sha256="0"*64),
                           dict(minimum_card_bytes=len(raw)-512), dict(minimum_card_bytes=True),
                           dict(operator_storage=dict(record["operator_storage"], total_bytes=len(raw)))):
                with self.subTest(variant=variant, change=change), self.assertRaises(ValueError):
                    verify_image.verify(path, {**record, **change})
            for damaged in (archive[:-1], archive + archive, archive + b"extra"):
                path.write_bytes(damaged)
                with self.assertRaises(ValueError):
                    verify_image.verify(path, dict(record, archive_sha256=digest(path)))
            bad_disk = bytes(512) + raw[512:]
            path.write_bytes(lzma.compress(bad_disk, preset=1))
            with self.assertRaisesRegex(ValueError, "three-partition"):
                verify_image.verify(path, dict(record, archive_sha256=digest(path),
                                               disk_sha256=hashlib.sha256(bad_disk).hexdigest()))

    def test_readback_extent_and_tail(self):
        prefix = bytes(range(256)) * 4
        expected = hashlib.sha256(prefix).hexdigest()
        check = verify_image.check_readback
        self.target.write_bytes(prefix + b"x" * 512)
        before = digest(self.target)
        result = check(self.target, len(prefix), expected, 1536)
        self.assertEqual(result["unchecked_tail_bytes"], 512)
        self.assertEqual(result["sha256"], expected)
        self.assertEqual(digest(self.target), before)
        with self.assertRaisesRegex(ValueError, "whole measured card"):
            check(self.target, len(prefix), expected, 2048)
        for contents in (prefix[:512], prefix + b"x", prefix[:-1] + b"x", b"x" + prefix[1:]):
            self.target.write_bytes(contents)
            with self.assertRaises(ValueError):
                check(self.target, len(prefix), expected, None)
        self.target.write_bytes(prefix)
        self.assertEqual(check(self.target, len(prefix), expected, 2048)["file_bytes"], 1024)

    def test_readback_substitution(self):
        self.target.write_bytes(bytes(512))
        alias = self.target.with_suffix(".alias")
        alias.symlink_to(self.target)
        expected = digest(self.target)
        with self.assertRaises(OSError):
            verify_image.check_readback(alias, 512, expected, None)

        def substitute(stream, offset, length):
            value = update.span(stream, offset, length)
            self.target.rename(self.target.with_suffix(".original"))
            self.target.write_bytes(bytes(512))
            return value

        with patch.object(verify_image, "span", side_effect=substitute):
            with self.assertRaisesRegex(ValueError, "stability"):
                verify_image.check_readback(self.target, 512, expected, None)

    def test_record_identity(self):
        path = self.root / "identity.json"
        plugin = dict(module_sha256="14764c1da7469a053c305caf2079ef2a0b84d5d4f9b9ee881b460e85f6866442",
                      manifest_sha256="a"*64, helper_sha256="b"*64)
        for bad in (None, {}, dict(plugin, helper_sha256=True), dict(plugin, module_sha256="0"*64),
                    dict(plugin, manifest_sha256="c"*63), dict(plugin, extra=True)):
            path.write_text(json.dumps(dict(reference_plugin=bad)))
            with self.subTest(bad=bad), self.assertRaisesRegex(ValueError, "plugin identity"):
                update.installation_record(path)
        for bad in ('{"variant":"lite","variant":"desktop"}', '{"x":{"id":1,"id":2}}', ' '*65537):
            path.write_text(bad)
            with self.assertRaises(ValueError):
                update.installation_record(path)
        alias = self.root / "identity-link.json"
        alias.symlink_to(path)
        with self.assertRaises(OSError):
            update.installation_record(alias)
        record = json.loads(self.replacement[1].read_text())
        record["reference_plugin"] = plugin
        path.write_text(json.dumps(record))
        self.assertEqual(update.installation_record(path), record)
        self.replacement = self.new, path
        with self.assertRaisesRegex(ValueError, "Changing reference plugin"):
            self.build()
        self.assertFalse(self.target.exists())

    def test_card_changes_during_copy(self):
        copy = self.root / "changing-card.img"
        def rewrite_tail(_):
            with copy.open("r+b") as stream:
                stream.seek(-1, 2)
                stream.write(b"x")
        def extend(_):
            with copy.open("ab") as stream:
                stream.write(b"x")
        def replace_copy(_):
            alternate = self.root / "alternate.img"
            alternate.write_bytes(copy.read_bytes())
            alternate.replace(copy)
        for change in (rewrite_tail, extend, replace_copy):
            copy.write_bytes(self.card.read_bytes())
            with self.subTest(change=change.__name__), patch.object(update, "check_data", side_effect=change):
                with self.assertRaisesRegex(ValueError, "input stability"):
                    self.build(copy)
            self.assertFalse(self.target.exists())

    def test_changed_installation_record(self):
        path = self.root / "changing.json"
        path.write_bytes(self.previous[1].read_bytes())
        self.previous = self.old, path
        def rewrite(_):
            path.write_text(json.dumps(dict(json.loads(path.read_text()), variant="desktop")))
        with patch.object(update, "check_data", side_effect=rewrite):
            with self.assertRaisesRegex(ValueError, "record changed"):
                self.build()
        self.assertFalse(self.target.exists())

    def test_round_trip(self):
        before = digest(self.card)
        result = self.build()
        self.assertEqual(digest(self.card), before)
        self.assertEqual(result["operator_partition_sha256"], self.data_hash)
        self.assertEqual(result["sha256"], digest(self.target))
        self.assertEqual(self.target.stat().st_mode & 0o777, 0o600)
        with self.target.open("rb") as installed, self.new.open("rb") as factory:
            self.assertEqual(installed.read(self.offset), factory.read(self.offset))
            self.assertEqual(update.span(installed, self.offset, 16 * 1024 * 1024), self.data_hash)
        with self.assertRaises(FileExistsError):
            self.build()
        self.assertEqual(result["sha256"], digest(self.target))

    def verify_existing(self):
        return update.prepare(self.previous, self.replacement, self.card, self.target,
                              self.root, verify_only=True)

    def test_recheck_existing_update(self):
        result = self.build()
        original = self.target.stat()
        checked = self.verify_existing()
        self.assertTrue(checked["verified_existing"])
        self.assertEqual(checked["sha256"], result["sha256"])
        self.assertEqual(checked["operator_partition_sha256"], self.data_hash)
        self.assertEqual(self.target.stat().st_mtime_ns, original.st_mtime_ns)
        self.assertEqual(self.target.stat().st_ino, original.st_ino)
        for offset in (self.offset - 1, self.offset + 10, original.st_size - 1):
            with self.subTest(offset=offset):
                with self.target.open("r+b") as output:
                    output.seek(offset)
                    before = output.read(1)
                    output.seek(offset)
                    output.write(bytes([before[0] ^ 1]))
                damaged = digest(self.target)
                with self.assertRaisesRegex(ValueError, "readback"):
                    self.verify_existing()
                self.assertEqual(damaged, digest(self.target))
                with self.target.open("r+b") as output:
                    output.seek(offset)
                    output.write(before)
        self.assertEqual(digest(self.target), result["sha256"])

    def test_recheck_requires_separate_file(self):
        with self.assertRaises(FileNotFoundError):
            self.verify_existing()
        self.target.hardlink_to(self.new)
        with self.assertRaisesRegex(ValueError, "separate prepared image"):
            self.verify_existing()

    def test_directory_sync_uncertain(self):
        with patch.object(update.os, "fsync", side_effect=[None, OSError("storage failure")]):
            with self.assertRaisesRegex(OSError, "directory sync failed"):
                self.build()
        self.assertTrue(self.target.exists())
        with self.assertRaises(FileExistsError):
            self.build()
        self.assertEqual(self.verify_existing()["sha256"], digest(self.target))

    def test_card_mismatch(self):
        with self.assertRaisesRegex(ValueError, "Card system"):
            self.build(self.new)
        self.assertFalse(self.target.exists())

    def test_incompatible_factory(self):
        record = self.root / "different.json"
        record.write_text(json.dumps({"disk_sha256": digest(self.card),
            "minimum_card_bytes": self.card.stat().st_size, "variant": "lite"}))
        self.replacement = self.card, record
        with self.assertRaisesRegex(ValueError, "Factory data changed"):
            self.build()
        self.assertFalse(self.target.exists())

    def test_wrong_digest(self):
        self.replacement = self.new, self.previous[1]
        with self.assertRaisesRegex(ValueError, "trusted installation record"):
            self.build()
        self.assertFalse(self.target.exists())

    def test_unclean_storage(self):
        for state, features in (("not clean", "has_journal"), ("clean", "has_journal needs_recovery")):
            header = ("Filesystem volume name: scdata\n"
                      "Filesystem UUID: cb076c2c-cdaa-491c-960c-f569658ffbe8\n"
                      f"Filesystem state: {state}\nFilesystem features: {features}\n")
            with patch.object(update.subprocess, "run") as run:
                run.return_value.stdout = header.encode()
                with self.assertRaisesRegex(ValueError, "clean Smoothie Control"):
                    update.check_data(self.card)
                run.assert_called_once()

    def test_failure_before_publish(self):
        with patch.object(update.os, "fsync", side_effect=OSError("storage full")):
            with self.assertRaisesRegex(OSError, "storage full"):
                self.build()
        self.assertFalse(self.target.exists())
        self.assertEqual(list(self.root.glob(".pi-update-*")), [])


if __name__ == "__main__":
    unittest.main()
