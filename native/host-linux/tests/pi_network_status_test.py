#!/usr/bin/env python3
"""Check that displayed Wi-Fi status comes from the observed radio state."""
import importlib.machinery
import importlib.util
import contextlib
import fcntl
import io
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import patch

sys.dont_write_bytecode = True
helper = Path(__file__).resolve().parents[3] / "distribution/pi-image/overlay/usr/libexec/smoothie-pi-network"
loader = importlib.machinery.SourceFileLoader("pi_network_helper", str(helper))
spec = importlib.util.spec_from_loader(loader.name, loader)
network = importlib.util.module_from_spec(spec)
loader.exec_module(network)


class TimeZoneTest(unittest.TestCase):
    def test_clock_observation(self):
        for raw, code, expected in ((b"yes\n", 0, True), (b"no\n", 0, False),
                                    (b"yes\nno", 0, None), (b"yes", 1, None), (b"", 0, None)):
            with patch.object(network.subprocess, "run", return_value=SimpleNamespace(
                    stdout=raw, returncode=code)) as command:
                self.assertIs(network.clock_synchronized(), expected)
                self.assertEqual(command.call_args.args[0], [
                    "/usr/bin/timedatectl", "show", "--property=NTPSynchronized", "--value"])
                self.assertEqual(command.call_args.kwargs["timeout"], 2)
        for failure in (FileNotFoundError(), network.subprocess.TimeoutExpired("timedatectl", 2)):
            with patch.object(network.subprocess, "run", side_effect=failure):
                self.assertIsNone(network.clock_synchronized())

    @patch.object(network, "clock_synchronized", return_value=False)
    def test_isolated_zone_storage(self, clock):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            directory = root / "time-zone"
            directory.mkdir()
            local = root / "localtime"
            saved = directory / "localtime"
            local.symlink_to(saved)
            saved.symlink_to(network.ZONE_ROOT / "Etc/UTC")
            with patch.object(network, "ZONE_DIRECTORY", directory), patch.object(network, "LOCALTIME", local), \
                    patch.object(Path, "is_mount", return_value=True), \
                    patch.object(network.os, "fstat", return_value=SimpleNamespace(st_uid=0, st_mode=0o755)):
                def apply(name):
                    return network.dispatch({"operation": "zone-apply", "zone": name})["zone"]
                paris = apply("Europe/Paris")
                self.assertEqual(paris["saved"], "Europe/Paris")
                self.assertIs(paris["synchronized"], False)
                clock.return_value = None
                self.assertIsNone(network.dispatch({"operation": "zone-status"})["zone"]["synchronized"])
                self.assertTrue(local.samefile(network.ZONE_ROOT / "Europe/Paris"))
                for bad in ("", "Europe", "../../etc/passwd", "Europe/Bad", "UTC\n", None):
                    with self.assertRaises(network.NetworkError):
                        apply(bad)
                    self.assertTrue(local.samefile(network.ZONE_ROOT / "Europe/Paris"))
                with patch.object(network.os, "replace", side_effect=OSError("storage full")):
                    with self.assertRaises(network.NetworkError):
                        apply("UTC")
                self.assertEqual(list(directory.iterdir()), [saved])
                self.assertEqual(network.dispatch({"operation": "zone-status"})["zone"]["saved"], "Europe/Paris")
                self.assertTrue(apply("UTC")["active"].endswith(" +0000"))
                with patch.object(Path, "is_mount", return_value=False):
                    with self.assertRaises(network.NetworkError):
                        apply("Europe/Paris")


class RadioStatusTest(unittest.TestCase):
    def check_status(self, radio, wifi_state):
        def links(kind):
            return {"state": wifi_state if kind == "wifi" else "disconnected"}

        def command(*args):
            return radio if args == ("radio", "wifi") else "none"

        with patch.object(network, "link_status", side_effect=links), \
             patch.object(network, "nmcli", side_effect=command), \
             patch.object(network, "login_status", return_value={"enabled": False, "ssh_state": "inactive"}):
            return network.status()

    def test_disabled_reports_off(self):
        self.assertEqual(self.check_status("disabled", "disconnected")["state"], "off")

    def test_enabled_reports_observed_link(self):
        self.assertEqual(self.check_status("enabled", "connected")["state"], "connected")

    def test_missing_device_is_not_reported_as_off(self):
        self.assertEqual(self.check_status("disabled", "unavailable")["state"], "unavailable")

    def test_unknown_radio_state_fails_closed(self):
        with self.assertRaises(network.NetworkError):
            self.check_status("unknown", "disconnected")

    def test_radio_query_failure_is_reported(self):
        with patch.object(network, "link_status", side_effect=lambda kind: {"state": "disconnected"}), \
             patch.object(network, "nmcli", side_effect=network.NetworkError("unavailable")):
            with self.assertRaises(network.NetworkError):
                network.status()

    def test_login_readback_exception_is_unknown_not_disabled(self):
        with patch.object(network, "link_status", side_effect=lambda kind: {"state": "disconnected"}), \
             patch.object(network, "nmcli", side_effect=lambda *args: "enabled" if args == ("radio", "wifi") else "none"), \
             patch.object(network, "login_status", side_effect=OSError("unavailable")):
            login = network.status()["login"]
            self.assertNotIn("enabled", login)
            self.assertEqual(login["ssh_state"], "unknown")
            self.assertIn("account_error", login)


class WifiKeyTest(unittest.TestCase):
    def test_wpa_key_length_and_hex_boundaries(self):
        with patch.object(network, "activate") as activate:
            for password in ("", "p" * 8, "p" * 63, "aB09" * 16):
                with self.subTest(length=len(password)):
                    network.connect("wlan0", {"ssid": "Test network", "password": password})
                    self.assertIn("ssid=", activate.call_args.args[2])
                    if password:
                        self.assertIn("psk=" + password + "\n", activate.call_args.args[2])
            for password in ("p" * 7, "g" * 64, "a" * 65, "é" * 32):
                with self.subTest(invalid=password), self.assertRaises(network.NetworkError):
                    network.connect("wlan0", {"ssid": "Test network", "password": password})
            self.assertEqual(activate.call_count, 4)


class ForgetWifiTest(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.profiles = Path(self.directory.name)
        self.ssid = "Workshop"
        self.identity = network.profile_id("wifi:" + self.ssid)
        self.path = self.profiles / (self.identity + ".nmconnection")
        self.path.write_text("[connection]\nuuid=" + self.identity + "\ntype=wifi\n"
                             "[wifi]\nssid=" + "".join(f"{b};" for b in self.ssid.encode()) + "\n")
        self.profile_row = [self.identity, "wifi", str(self.path)]

    def test_removes_matching_profile_and_verifies_readback(self):
        unrelated = self.profiles / "unrelated.nmconnection"
        unrelated.write_text("untouched")
        def delete(*args):
            self.assertEqual(args, ("connection", "delete", "uuid", self.identity))
            self.path.unlink()
        with patch.object(network, "PROFILES", self.profiles), \
             patch.object(network, "rows", side_effect=[[self.profile_row], []]), \
             patch.object(network, "nmcli", side_effect=delete):
            network.forget_wifi({"ssid": self.ssid})
        self.assertEqual(unrelated.read_text(), "untouched")

    def test_rejects_mismatched_networkmanager_identity_or_filename(self):
        for rows in ([], [[self.identity, "wifi", "/elsewhere"]], [[self.identity]],
                     [self.profile_row, self.profile_row], [[self.identity, "ethernet", str(self.path)]]):
            with self.subTest(rows=rows), patch.object(network, "PROFILES", self.profiles), \
                 patch.object(network, "rows", return_value=rows), patch.object(network, "nmcli") as delete:
                with self.assertRaises(network.NetworkError):
                    network.forget_wifi({"ssid": self.ssid})
                delete.assert_not_called()
                self.assertTrue(self.path.exists())

    def test_rejects_unmatched_contents_and_symbolic_link(self):
        self.path.write_text("[connection]\nuuid=" + self.identity + "\ntype=wifi\n[wifi]\nssid=1;\n")
        with patch.object(network, "PROFILES", self.profiles), patch.object(network, "nmcli") as delete:
            with self.assertRaises(network.NetworkError):
                network.forget_wifi({"ssid": self.ssid})
            self.path.unlink()
            self.path.symlink_to(self.profiles / "other")
            with self.assertRaises(network.NetworkError):
                network.forget_wifi({"ssid": self.ssid})
            self.path.unlink()
            other = self.profiles / "hardlinked"
            other.write_text("unrelated")
            os.link(other, self.path)
            with self.assertRaises(network.NetworkError):
                network.forget_wifi({"ssid": self.ssid})
            delete.assert_not_called()

    def test_reports_unverified_removal(self):
        with patch.object(network, "PROFILES", self.profiles), \
             patch.object(network, "rows", return_value=[self.profile_row]), patch.object(network, "nmcli"):
            with self.assertRaisesRegex(network.NetworkError, "could not be verified"):
                network.forget_wifi({"ssid": self.ssid})

    def test_failed_delete_preserves_profile(self):
        with patch.object(network, "PROFILES", self.profiles), \
             patch.object(network, "rows", return_value=[self.profile_row]), \
             patch.object(network, "nmcli", side_effect=network.NetworkError("rejected")):
            with self.assertRaisesRegex(network.NetworkError, "outcome unknown"):
                network.forget_wifi({"ssid": self.ssid})
        self.assertTrue(self.path.is_file())

    def test_profile_changed_during_lookup_is_not_deleted(self):
        def changed_listing(*_args):
            self.path.write_text(self.path.read_text() + "# changed\n")
            return [self.profile_row]
        with patch.object(network, "PROFILES", self.profiles), \
             patch.object(network, "rows", side_effect=changed_listing), patch.object(network, "nmcli") as delete:
            with self.assertRaisesRegex(network.NetworkError, "changed before removal"):
                network.forget_wifi({"ssid": self.ssid})
            delete.assert_not_called()

    def test_readback_failure_reports_unknown_outcome(self):
        def delete(*_args):
            self.path.unlink()
        with patch.object(network, "PROFILES", self.profiles), \
             patch.object(network, "rows", side_effect=[[self.profile_row], network.NetworkError("unavailable")]), \
             patch.object(network, "nmcli", side_effect=delete):
            with self.assertRaisesRegex(network.NetworkError, "outcome unknown"):
                network.forget_wifi({"ssid": self.ssid})
        self.assertFalse(self.path.exists())

    def test_sync_failure_reports_uncertain_persistence(self):
        def delete(*_args):
            self.path.unlink()
        with patch.object(network, "PROFILES", self.profiles), \
             patch.object(network, "rows", side_effect=[[self.profile_row], []]), \
             patch.object(network, "nmcli", side_effect=delete), \
             patch.object(network.os, "fsync", side_effect=OSError("failed")):
            with self.assertRaisesRegex(network.NetworkError, "persistence.*uncertain"):
                network.forget_wifi({"ssid": self.ssid})

    def test_removed_profile_with_failed_status_is_reported_separately(self):
        with patch.object(network, "forget_wifi") as forget, \
             patch.object(network, "status", side_effect=network.NetworkError("unavailable")):
            with self.assertRaisesRegex(network.NetworkError, "removed.*status could not be verified"):
                network.dispatch({"operation": "forget", "ssid": self.ssid})
            forget.assert_called_once()


class EthernetModeTest(unittest.TestCase):
    def test_applied_mode_requires_matching_current_connection(self):
        device = {"type": "o", "data": ["/org/freedesktop/NetworkManager/Devices/4"]}
        applied = {"type": "a{sa{sv}}t", "data": [{
            "connection": {"uuid": {"type": "s", "data": "identity"}},
            "ipv4": {"method": {"type": "s", "data": "shared"}},
        }, 12]}

        def replies(*_args, **_kwargs):
            return SimpleNamespace(returncode=0, stdout=json.dumps(next(responses)))

        responses = iter((device, applied))
        with patch.object(network.subprocess, "run", side_effect=replies), \
             patch.object(network, "nmcli", return_value="identity"):
            self.assertEqual(network.applied_ethernet_mode("eth0", "identity"), "router")
        applied["data"][0]["ipv4"]["method"]["data"] = "auto"
        responses = iter((device, applied))
        with patch.object(network.subprocess, "run", side_effect=replies), \
             patch.object(network, "nmcli", return_value="identity"):
            self.assertEqual(network.applied_ethernet_mode("eth0", "identity"), "client")
        applied["data"][0]["ipv4"]["method"]["data"] = "manual"
        responses = iter((device, applied))
        with patch.object(network.subprocess, "run", side_effect=replies), \
             patch.object(network, "nmcli", return_value="identity"):
            self.assertEqual(network.applied_ethernet_mode("eth0", "identity"), "unknown")
        responses = iter((device, applied))
        with patch.object(network.subprocess, "run", side_effect=replies), \
             patch.object(network, "nmcli", return_value="replacement"):
            self.assertEqual(network.applied_ethernet_mode("eth0", "identity"), "unknown")
        applied["data"][0]["connection"]["uuid"]["data"] = "replacement"
        responses = iter((device, applied))
        with patch.object(network.subprocess, "run", side_effect=replies), \
             patch.object(network, "nmcli", return_value="identity"):
            self.assertEqual(network.applied_ethernet_mode("eth0", "identity"), "unknown")

    def test_applied_mode_failures_do_not_invent_a_mode(self):
        with patch.object(network.subprocess, "run", side_effect=OSError("unavailable")):
            self.assertEqual(network.applied_ethernet_mode("eth0", "identity"), "unknown")
        with patch.object(network.subprocess, "run", return_value=SimpleNamespace(returncode=0, stdout="[]")):
            self.assertEqual(network.applied_ethernet_mode("eth0", "identity"), "unknown")
        invalid_path = json.dumps({"type": "o", "data": ["/org/freedesktop/NetworkManager/Devices/4/extra"]})
        with patch.object(network.subprocess, "run", return_value=SimpleNamespace(returncode=0, stdout=invalid_path)):
            self.assertEqual(network.applied_ethernet_mode("eth0", "identity"), "unknown")

    def test_link_status_never_reports_applied_mode_without_a_connection(self):
        class Profile:
            def exists(self):
                return False

        class Profiles:
            def __truediv__(self, _name):
                return Profile()

        with patch.object(network, "PROFILES", Profiles()), \
             patch.object(network, "device", return_value="eth0"), \
             patch.object(network, "rows", return_value=[("GENERAL.STATE", "30 (disconnected)")]), \
             patch.object(network, "carrier", return_value=False), \
             patch.object(network, "applied_ethernet_mode") as applied:
            self.assertEqual(network.link_status("ethernet")["applied_mode"], "unknown")
            applied.assert_not_called()

    def mode_for(self, content):
        class Profile:
            def exists(self):
                return content is not None

            def read_text(self):
                return content

        class Profiles:
            def __truediv__(self, _name):
                return Profile()

        with patch.object(network, "PROFILES", Profiles()), \
             patch.object(network, "device", return_value="eth0"), \
             patch.object(network, "rows", return_value=[]), \
             patch.object(network, "carrier", return_value=False):
            return network.link_status("ethernet")["mode"]

    def test_only_the_ipv4_method_identifies_mode(self):
        self.assertEqual(self.mode_for(None), "unknown")
        self.assertEqual(self.mode_for("[ipv4]\nmethod=auto\n"), "client")
        self.assertEqual(self.mode_for("[ipv4]\nmethod=shared\n"), "router")
        self.assertEqual(self.mode_for("[ipv4]\nmethod=manual\n[ipv6]\nmethod=auto\n"), "unknown")
        self.assertEqual(self.mode_for("not a profile"), "unknown")

    def test_unreadable_saved_profile_does_not_hide_link_state(self):
        class Profile:
            def exists(self):
                return True

            def read_text(self):
                raise OSError("read failed")

        class Profiles:
            def __truediv__(self, _name):
                return Profile()

        with patch.object(network, "PROFILES", Profiles()), \
             patch.object(network, "device", return_value="eth0"), \
             patch.object(network, "rows", return_value=[("GENERAL.STATE", "30 (disconnected)")]), \
             patch.object(network, "carrier", return_value=False):
            result = network.link_status("ethernet")
        self.assertEqual(result["state"], "disconnected")
        self.assertEqual(result["mode"], "unknown")


class LoginStatusTest(unittest.TestCase):
    def test_only_known_locked_or_sha512_records_have_a_known_state(self):
        for password, expected in (("!", False), ("!$6$salt$hash", False),
                                   ("*", False), ("$6$salt$hash", True)):
            with self.subTest(password=password), \
                 patch.object(network, "login_record", return_value=([], 0, ["smoothie", password])):
                self.assertEqual(network.login_enabled(), expected)
        for password in ("", "$y$other-hash", "invalid"):
            with self.subTest(password=password), \
                 patch.object(network, "login_record", return_value=([], 0, ["smoothie", password])):
                with self.assertRaises(network.NetworkError):
                    network.login_enabled()

    def test_login_readback_does_not_require_network_manager(self):
        with patch.object(network, "login_enabled", return_value=True), \
             patch.object(network, "nmcli", side_effect=AssertionError("unexpected NetworkManager request")), \
             patch.object(network.subprocess, "run", return_value=SimpleNamespace(
                 returncode=0, stdout="LoadState=loaded\nActiveState=active\n")):
            self.assertEqual(network.dispatch({"operation": "login-status"}),
                             {"login": {"enabled": True, "ssh_state": "active"}})

    def test_login_service_readback_is_distinct_from_account_state(self):
        for state in ("active", "inactive", "failed", "activating", "deactivating"):
            with self.subTest(state=state), patch.object(network, "login_enabled", return_value=True), \
                 patch.object(network.subprocess, "run", return_value=SimpleNamespace(
                     returncode=0, stdout=f"LoadState=loaded\nActiveState={state}\n")):
                self.assertEqual(network.login_status(), {"enabled": True, "ssh_state": state})
        with patch.object(network, "login_enabled", return_value=True), \
             patch.object(network.subprocess, "run", side_effect=OSError("unavailable")):
            self.assertEqual(network.login_status(), {"enabled": True, "ssh_state": "unknown"})
        with patch.object(network, "login_enabled", return_value=False), \
             patch.object(network.subprocess, "run", return_value=SimpleNamespace(
                 returncode=0, stdout="LoadState=not-found\nActiveState=inactive\n")):
            self.assertEqual(network.login_status(), {"enabled": False, "ssh_state": "unknown"})

    def test_unavailable_login_record_is_not_reported_as_disabled(self):
        with patch.object(network, "login_enabled", side_effect=network.NetworkError("record unavailable")), \
             patch.object(network.subprocess, "run", return_value=SimpleNamespace(
                 returncode=0, stdout="LoadState=loaded\nActiveState=active\n")):
            result = network.dispatch({"operation": "login-status"})["login"]
            self.assertNotIn("enabled", result)
            self.assertEqual(result["ssh_state"], "active")
            self.assertIn("account_error", result)
        with patch.object(network, "login_enabled", side_effect=UnicodeError("unreadable")), \
             patch.object(network.subprocess, "run", side_effect=OSError("unavailable")):
            result = network.dispatch({"operation": "login-status"})["login"]
            self.assertNotIn("enabled", result)
            self.assertEqual(result["ssh_state"], "unknown")
            self.assertIn("account_error", result)


class DurableProfileTest(unittest.TestCase):
    def test_write_syncs_file_and_directory(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "profile"
            with patch.object(network.os, "fsync", wraps=os.fsync) as sync:
                network.write_profile(path, b"new data")
            self.assertEqual(path.read_bytes(), b"new data")
            self.assertEqual(sync.call_count, 2)

    def test_file_sync_failure_preserves_previous_profile(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "profile"
            path.write_bytes(b"old data")
            with patch.object(network.os, "fsync", side_effect=OSError("file sync failed")):
                with self.assertRaises(OSError):
                    network.write_profile(path, b"new data")
            self.assertEqual(path.read_bytes(), b"old data")
            self.assertEqual(list(Path(directory).iterdir()), [path])

    def test_directory_sync_failure_reports_published_but_uncertain(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "profile"
            path.write_bytes(b"old data")
            real_sync = os.fsync
            calls = 0

            def fail_directory(fd):
                nonlocal calls
                calls += 1
                if calls == 2:
                    raise OSError("directory sync failed")
                real_sync(fd)

            with patch.object(network.os, "fsync", side_effect=fail_directory):
                with self.assertRaisesRegex(network.NetworkError, "written.*uncertain"):
                    network.write_profile(path, b"new data")
            self.assertEqual(path.read_bytes(), b"new data")


class HostnameOperationTest(unittest.TestCase):
    def test_hostname_remains_available_while_network_lock_is_held(self):
        with tempfile.TemporaryDirectory() as directory:
            profiles = Path(directory)
            with (profiles / ".smoothie-lock").open("a") as lock:
                fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
                for operation in ("hostname-status", "hostname-apply"):
                    with self.subTest(operation=operation):
                        stdin = SimpleNamespace(buffer=io.BytesIO(json.dumps({"operation": operation}).encode()))
                        output = io.StringIO()
                        with patch.object(network, "PROFILES", profiles), patch.object(network.sys, "stdin", stdin), \
                             patch.object(network, "hostname_operation", return_value={"active": "panel", "saved": None}), \
                             contextlib.redirect_stdout(output):
                            network.main()
                        self.assertEqual(json.loads(output.getvalue())["hostname"]["active"], "panel")
                stdin = SimpleNamespace(buffer=io.BytesIO(b'{"operation":"status"}'))
                output = io.StringIO()
                with patch.object(network, "PROFILES", profiles), patch.object(network.sys, "stdin", stdin), \
                     contextlib.redirect_stdout(output):
                    network.main()
                self.assertFalse(json.loads(output.getvalue())["ok"])

    def test_status_returns_only_the_observed_names(self):
        reply = SimpleNamespace(returncode=0, stdout=json.dumps({"ok": True, "active": "panel", "saved": None}))
        with patch.object(network.subprocess, "run", return_value=reply) as child:
            self.assertEqual(network.dispatch({"operation": "hostname-status"}),
                             {"hostname": {"active": "panel", "saved": None}})
        self.assertEqual(json.loads(child.call_args.kwargs["input"]), {"operation": "status"})

    def test_apply_forwards_a_value_without_network_actions(self):
        reply = SimpleNamespace(returncode=0, stdout=json.dumps({"ok": True, "active": "new", "saved": "new"}))
        with patch.object(network.subprocess, "run", return_value=reply) as child, patch.object(network, "nmcli") as nmcli:
            network.dispatch({"operation": "hostname-apply", "hostname": "new"})
        self.assertEqual(json.loads(child.call_args.kwargs["input"]), {"operation": "apply", "hostname": "new"})
        nmcli.assert_not_called()

    def test_apply_timeout_or_bad_reply_has_uncertain_outcome(self):
        for reply in (SimpleNamespace(returncode=0, stdout="invalid"),
                      SimpleNamespace(returncode=0, stdout='{"ok":true,"active":"new"}'),
                      SimpleNamespace(returncode=1, stdout='{"ok":true,"active":"new","saved":"new"}')):
            with self.subTest(reply=reply), patch.object(network.subprocess, "run", return_value=reply):
                with self.assertRaisesRegex(network.NetworkError, "outcome is uncertain"):
                    network.dispatch({"operation": "hostname-apply", "hostname": "new"})
        with patch.object(network.subprocess, "run", side_effect=network.subprocess.TimeoutExpired("helper", 10)):
            with self.assertRaisesRegex(network.NetworkError, "outcome is uncertain"):
                network.dispatch({"operation": "hostname-apply", "hostname": "new"})

    def test_helper_error_is_preserved(self):
        reply = SimpleNamespace(returncode=1, stdout='{"ok":false,"error":"Hostname saved, but not applied"}')
        with patch.object(network.subprocess, "run", return_value=reply):
            with self.assertRaisesRegex(network.NetworkError, "saved, but not applied"):
                network.dispatch({"operation": "hostname-apply", "hostname": "new"})


if __name__ == "__main__":
    unittest.main()
