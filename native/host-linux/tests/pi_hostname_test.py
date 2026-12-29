#!/usr/bin/env python3
"""Exercise hostname persistence without changing the build host hostname."""

import importlib.machinery
import importlib.util
import io
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
from types import SimpleNamespace

sys.dont_write_bytecode = True
helper = Path(__file__).resolve().parents[3] / "distribution/pi-image/overlay/usr/libexec/smoothie-pi-hostname"
loader = importlib.machinery.SourceFileLoader("pi_hostname_helper", str(helper))
spec = importlib.util.spec_from_loader(loader.name, loader)
hostname = importlib.util.module_from_spec(spec)
loader.exec_module(hostname)


class HostnameTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.directory = os.open(self.temporary.name, os.O_RDONLY | os.O_DIRECTORY)
        self.addCleanup(os.close, self.directory)
        self.directory_patch = patch.object(hostname, "DIRECTORY", self.temporary.name)
        self.directory_patch.start()
        self.addCleanup(self.directory_patch.stop)

    def test_validation(self):
        for value in ("a", "Panel-9", "a" * 32):
            self.assertTrue(hostname.valid(value), value)
        for value in ("", "-a", "a-", "a_b", "a.b", "a" * 33, "é", None):
            self.assertFalse(hostname.valid(value), value)

    def test_data_mount_identity_and_permissions(self):
        def contents(path, **_kwargs):
            if path.startswith("/proc/self/fdinfo/"):
                return io.StringIO("pos:\t0\nmnt_id:\t42\n")
            return io.StringIO("42 1 8:2 / /data rw - ext4 /dev/vdb rw\n")

        info = SimpleNamespace(st_uid=0, st_mode=0o700)
        with patch.object(hostname.os, "fstat", return_value=info), patch("builtins.open", side_effect=contents):
            hostname.verify_data_mount(self.directory)
        with patch.object(hostname.os, "fstat", return_value=info), \
             patch("builtins.open", side_effect=lambda path, **_kwargs: io.StringIO("mnt_id: 42\n" if "fdinfo" in path else "43 1 8:2 / /data rw - ext4 /dev/vdb rw\n")):
            with self.assertRaisesRegex(hostname.HostnameError, "mounted filesystem"):
                hostname.verify_data_mount(self.directory)
        with patch.object(hostname.os, "fstat", return_value=info), \
             patch("builtins.open", side_effect=lambda path, **_kwargs: io.StringIO("mnt_id:\n" if "fdinfo" in path else "42 1 8:2 / /data rw - ext4 /dev/vdb rw\n")):
            with self.assertRaisesRegex(hostname.HostnameError, "mounted filesystem"):
                hostname.verify_data_mount(self.directory)
        info.st_mode = 0o777
        with patch.object(hostname.os, "fstat", return_value=info):
            with self.assertRaisesRegex(hostname.HostnameError, "permissions"):
                hostname.verify_data_mount(self.directory)

    def test_save_and_readback(self):
        self.assertIsNone(hostname.read_record(self.directory))
        hostname.save_record(self.directory, "panel-one")
        self.assertEqual(hostname.read_record(self.directory), "panel-one")
        hostname.save_record(self.directory, "panel-two")
        self.assertEqual(hostname.read_record(self.directory), "panel-two")

    def test_invalid_or_damaged_record_is_not_overwritten(self):
        path = Path(self.temporary.name) / hostname.RECORD
        path.write_text("damaged value\n")
        with self.assertRaises(hostname.HostnameError):
            hostname.save_record(self.directory, "panel")
        self.assertEqual(path.read_text(), "damaged value\n")
        path.unlink()
        with self.assertRaises(hostname.HostnameError):
            hostname.save_record(self.directory, "bad_name")
        self.assertFalse(path.exists())

    def test_symlink_and_hardlink_are_rejected(self):
        path = Path(self.temporary.name) / hostname.RECORD
        other = Path(self.temporary.name) / "other"
        other.write_text("untouched\n")
        path.symlink_to(other)
        with self.assertRaises(OSError):
            hostname.read_record(self.directory)
        path.unlink()
        os.link(other, path)
        with self.assertRaises(hostname.HostnameError):
            hostname.read_record(self.directory)
        self.assertEqual(other.read_text(), "untouched\n")

    def test_saved_and_active_are_distinct(self):
        with patch.object(hostname.socket, "gethostname", return_value="old-name"), \
             patch.object(hostname, "apply_hostname") as apply:
            result = hostname.execute({"operation": "apply", "hostname": "new-name"}, self.directory)
        apply.assert_called_once_with("new-name")
        self.assertEqual(result, {"saved": "new-name", "active": "old-name"})

    def test_apply_failure_preserves_saved_and_observed_state(self):
        with patch.object(hostname, "apply_hostname", side_effect=hostname.HostnameError("apply failed")):
            with self.assertRaisesRegex(hostname.HostnameError, "apply failed"):
                hostname.execute({"operation": "apply", "hostname": "new-name"}, self.directory)
        self.assertEqual(hostname.read_record(self.directory), "new-name")
        with patch.object(hostname, "apply_hostname", side_effect=OSError("system call failed")):
            with self.assertRaisesRegex(hostname.HostnameError, "saved.*outcome is uncertain.*check again"):
                hostname.execute({"operation": "apply", "hostname": "new-name"}, self.directory)
        self.assertEqual(hostname.read_record(self.directory), "new-name")

    def test_apply_checks_kernel_result_and_readback(self):
        class FakeLibc:
            def __init__(self, result):
                self.result = result
                self.calls = 0

            def sethostname(self, _value, _length):
                self.calls += 1
                return self.result

        libc = FakeLibc(0)
        with patch.object(hostname.ctypes, "CDLL", return_value=libc), \
             patch.object(hostname.socket, "gethostname", return_value="panel-one"):
            hostname.apply_hostname("panel-one")
        self.assertEqual(libc.calls, 1)
        with patch.object(hostname.ctypes, "CDLL", return_value=libc), \
             patch.object(hostname.socket, "gethostname", return_value="other"):
            with self.assertRaisesRegex(hostname.HostnameError, "verified"):
                hostname.apply_hostname("panel-one")
        with patch.object(hostname.ctypes, "CDLL", return_value=libc), \
             patch.object(hostname.socket, "gethostname", side_effect=OSError("readback failed")):
            with self.assertRaisesRegex(hostname.HostnameError, "saved.*verified.*check again"):
                hostname.apply_hostname("panel-one")
        libc.result = -1
        with patch.object(hostname.ctypes, "CDLL", return_value=libc):
            with self.assertRaisesRegex(hostname.HostnameError, "applied"):
                hostname.apply_hostname("panel-one")

    def test_apply_reports_readback_failure_after_save(self):
        with patch.object(hostname, "apply_hostname"), \
             patch.object(hostname.socket, "gethostname", side_effect=OSError("readback failed")):
            with self.assertRaisesRegex(hostname.HostnameError, "saved.*readback failed.*check again"):
                hostname.execute({"operation": "apply", "hostname": "new-name"}, self.directory)
        self.assertEqual(hostname.read_record(self.directory), "new-name")

    def test_restore_does_not_invent_a_default(self):
        with patch.object(hostname.socket, "gethostname", return_value="base-name"), \
             patch.object(hostname, "apply_hostname") as apply:
            result = hostname.execute({"operation": "restore"}, self.directory)
        self.assertEqual(result, {"saved": None, "active": "base-name"})
        apply.assert_not_called()

    def test_restore_applies_saved_value(self):
        hostname.save_record(self.directory, "panel-one")
        with patch.object(hostname.socket, "gethostname", return_value="panel-one"), \
             patch.object(hostname, "apply_hostname") as apply:
            hostname.execute({"operation": "restore"}, self.directory)
        apply.assert_called_once_with("panel-one")

    def test_directory_sync_failure_is_uncertain(self):
        original = os.fsync
        def fail_directory(fd):
            if fd == self.directory:
                raise OSError("sync failure")
            return original(fd)
        with patch.object(hostname.os, "fsync", side_effect=fail_directory):
            with self.assertRaisesRegex(hostname.HostnameError, "uncertain"):
                hostname.save_record(self.directory, "panel-one")
        self.assertEqual(hostname.read_record(self.directory), "panel-one")

    def test_failed_publication_preserves_previous_record(self):
        hostname.save_record(self.directory, "previous")
        with patch.object(hostname.os, "replace", side_effect=OSError("publication failed")):
            with self.assertRaises(OSError):
                hostname.save_record(self.directory, "next")
        self.assertEqual(hostname.read_record(self.directory), "previous")
        self.assertEqual(sorted(path.name for path in Path(self.temporary.name).iterdir()), ["hostname"])

    def test_mount_change_overrides_an_unverified_apply_failure(self):
        request = SimpleNamespace(buffer=io.BytesIO(b'{"operation":"apply","hostname":"panel"}'))
        output = io.StringIO()
        with patch.object(hostname.sys, "argv", ["smoothie-pi-hostname"]), \
             patch.object(hostname.sys, "stdin", request), patch.object(hostname.sys, "stdout", output), \
             patch.object(hostname, "verify_data_mount", side_effect=[None, hostname.HostnameError("changed")]), \
             patch.object(hostname, "execute", side_effect=hostname.HostnameError("could not apply")):
            self.assertEqual(hostname.main(), 1)
        self.assertIn("outcome is uncertain", output.getvalue())


if __name__ == "__main__":
    unittest.main()
