import importlib.util
from pathlib import Path
import unittest
import json
import io
import os
import contextlib
from unittest.mock import patch,Mock

MODULE=Path(__file__).resolve().parents[2]/"tools/rescue_client.py"
spec=importlib.util.spec_from_file_location("rescue_client",MODULE)
client=importlib.util.module_from_spec(spec)
spec.loader.exec_module(client)

class UploadWithLostAcknowledgement:
    """Device-side writes survive one lost reply; duplicate writes are rejected."""
    def __init__(self, reconciliation=None):
        self.received=bytearray()
        self.offsets=[]
        self.commands=[]
        self.uploading=False
        self.lost=False
        self.reconciliation=reconciliation or {}

    def request(self, command):
        self.commands.append(command.split()[0])
        state={"ok":True,"protocol":"sc-rescue-1","held":True,"boot":"ota_0",
               "uploading":self.uploading,"received":len(self.received)}
        if command=="status":
            return {**state, **(self.reconciliation if self.lost else {})}
        if command.startswith("begin "):
            self.uploading=True
            return {**state,"uploading":True}
        if command.startswith("data "):
            _,offset,data=command.split()
            offset=int(offset)
            if offset!=len(self.received):
                raise AssertionError("A write was replayed or skipped")
            self.offsets.append(offset)
            self.received.extend(bytes.fromhex(data))
            if offset==192:
                self.lost=True
                raise TimeoutError("Reply lost after device committed data")
            return {**state,"received":len(self.received)}
        if command=="finish" and len(self.received)==385:
            self.uploading=False
            return {**state,"uploading":False}
        raise AssertionError("Unexpected command or premature finish")

class RescueClientTests(unittest.TestCase):
    def test_supervised_info_can_read_a_full_usb_trace(self):
        reply=b"SCDBG1 1 OK usb_trace="+b"x"*2500+b" catalogue="+b"y"*2000+b" sdk_valid=1 machine_allowed=0\n"
        link=client.Link.__new__(client.Link)
        link.serial=Mock()
        link.serial.read_until.side_effect=lambda _separator, size: reply[:size]
        self.assertTrue(link.application_request("info").endswith("sdk_valid=1 machine_allowed=0"))
        with self.assertRaisesRegex(ValueError, "protocol limit"):
            link.application_request("hello")
        link.serial.read_until.side_effect=lambda _separator, size: b"x"*size
        with self.assertRaisesRegex(ValueError, "protocol limit"):
            link.application_request("info")

    def test_lost_data_acknowledgement_reconciles_without_replaying_write(self):
        link=UploadWithLostAcknowledgement()
        try:
            result=client.transfer(link,b"p"*385)
        except TimeoutError as error:
            self.fail(f"Committed data was abandoned instead of reconciled: {error}")
        self.assertFalse(result["uploading"])
        self.assertEqual(bytes(link.received),b"p"*385)
        self.assertEqual(link.offsets,[0,192,384])
        self.assertEqual(link.commands,["status","begin","data","data","status","data","finish"])

    def test_uncertain_data_acknowledgement_never_replays_or_finishes(self):
        for change in ({"ok":False},{"protocol":"other"},{"held":False},
                       {"uploading":False},{"boot":"ota_1"},
                       {"received":192},{"received":385}):
            with self.subTest(change=change):
                link=UploadWithLostAcknowledgement(change)
                with self.assertRaises((TimeoutError,ValueError)):
                    client.transfer(link,b"p"*385)
                self.assertEqual(link.offsets,[0,192])
                self.assertNotIn("finish",link.commands)

    def test_supervised_storage_measurement_was_removed(self):
        # The firmware no longer implements storage-measure (plan Task 1.7).
        application=Mock()
        with self.assertRaises(ValueError):
            client.supervised_debug_command(application,"storage-measure status")
        application.application_request.assert_not_called()

    def test_supervised_trace_records_are_readable(self):
        application=Mock();application.application_request.return_value="SCDBG1 1 OK 1 123 nav_storage_read 42 7"
        self.assertEqual(client.supervised_debug_command(application,"log 1"),
                         {"type":"reply","ok":True,"value":"1 123 nav_storage_read 42 7"})
        application.application_request.assert_called_once_with("log 1")

    def test_supervised_storage_status_and_maintenance_are_allowed(self):
        application=Mock();application.application_request.return_value="SCDBG1 1 OK accepted"
        for command in ("storage", "maintenance 1", "maintenance 0"):
            with self.subTest(command=command):
                self.assertTrue(client.supervised_debug_command(application,command)["ok"])

    def test_mass_storage_handoff_commands_were_removed(self):
        # USB file access is MTP (plan Task 7.4): there is no host handoff of a volume left to request.
        application=Mock();application.application_request.return_value="SCDBG1 1 OK accepted"
        for command in ("storage sd host", "storage sd host-readonly", "storage sd app", "storage flash host",
                        "storage flash host-readonly", "storage flash app", "maintenance 2", "maintenance 1 extra"):
            with self.subTest(command=command),self.assertRaises(ValueError):
                client.supervised_debug_command(application,command)
        application.application_request.assert_not_called()

    def test_allow_sd_write_option_was_removed(self):
        with patch.object(client.sys,"argv",["rescue_client.py","supervise","--serial","80B54ED7B8E8","--stdio","--allow-sd-write"]), \
             contextlib.redirect_stderr(io.StringIO()),self.assertRaises(SystemExit):
            client.main()

    def test_supervised_maintenance_acknowledgement_ends_session_for_rescue(self):
        read_fd,write_fd=os.pipe();os.write(write_fd,b"maintenance 1\n");os.close(write_fd)
        application=Mock();application.application_request.side_effect=lambda command: (
            "SCDBG1 1 OK rebooting" if command=="maintenance 1" else "SCDBG1 1 OK")
        with os.fdopen(read_fd,"r") as source,patch.object(client.sys,"stdin",source),contextlib.redirect_stdout(io.StringIO()):
            rebooting=client.supervise_stdio(application,0)
        self.assertTrue(rebooting)
        self.assertEqual([call.args[0] for call in application.application_request.call_args_list],
                         ["recovery-ping","maintenance 1"])

    def test_supervisor_does_not_send_second_reboot_after_maintenance(self):
        from types import SimpleNamespace
        port=SimpleNamespace(vid=0x303a,pid=0x4002,serial_number="80B54ED7B8E8",device="/dev/test")
        application=Mock();rescue=Mock();rescue.request.return_value={"ok":True,"held":True}
        with patch("serial.tools.list_ports.comports",return_value=[port]), \
             patch.object(client,"Link",return_value=application), \
             patch.object(client,"connect",return_value=rescue), \
             patch.object(client,"supervise_stdio",return_value=True):
            client.supervise(Mock(),"80B54ED7B8E8",0,True)
        application.application_request.assert_called_once_with("recovery-ping")
        rescue.request.assert_called_once_with("status")

    def test_supervised_debug_control_does_not_echo_input_text(self):
        application=Mock();application.application_request.return_value="SCDBG1 1 OK accepted"
        response=client.supervised_debug_command(application,"input text private-test-value")
        self.assertEqual(response,{"type":"reply","ok":True})
        application.application_request.assert_called_once_with("input text private-test-value")
        self.assertNotIn("private-test-value",json.dumps(response))

    def test_supervised_debug_control_returns_capture_and_rejects_unsafe_commands(self):
        application=Mock();application.application_request.return_value="SCDBG1 1 OK 7 360 360"
        self.assertEqual(client.supervised_debug_command(application,"snapshot"),
                         {"type":"reply","ok":True,"value":"7 360 360"})
        for command in ("reboot download","input text bad\nline","x"*257,""):
            with self.subTest(command=command),self.assertRaises(ValueError):
                client.supervised_debug_command(application,command)

    def test_supervised_stdio_renews_lease_and_never_echoes_text(self):
        read_fd,write_fd=os.pipe()
        os.write(write_fd,b"input text private-test-value\nsnapshot\n");os.close(write_fd)
        application=Mock()
        application.application_request.side_effect=lambda command: (
            "SCDBG1 1 OK 7 360 360" if command=="snapshot" else "SCDBG1 1 OK")
        output=io.StringIO()
        with os.fdopen(read_fd,"r") as source,patch.object(client.sys,"stdin",source),contextlib.redirect_stdout(output):
            client.supervise_stdio(application,0)
        self.assertEqual(application.application_request.call_args_list[0].args,("recovery-ping",))
        replies=[json.loads(line) for line in output.getvalue().splitlines()]
        self.assertEqual(replies,[{"type":"reply","ok":True},{"type":"reply","ok":True,"value":"7 360 360"}])
        self.assertNotIn("private-test-value",output.getvalue())

    def test_supervised_stdio_exposes_safe_protocol_error_code(self):
        read_fd,write_fd=os.pipe();os.write(write_fd,b"bmp 1 0 1152\n");os.close(write_fd)
        application=Mock();application.application_request.side_effect=lambda command: (
            "SCDBG1 1 OK" if command=="recovery-ping" else (_ for _ in ()).throw(ValueError("SCDBG1 1 ERR stale")))
        output=io.StringIO()
        with os.fdopen(read_fd,"r") as source,patch.object(client.sys,"stdin",source),contextlib.redirect_stdout(output):
            client.supervise_stdio(application,0)
        self.assertEqual(json.loads(output.getvalue()),{"type":"reply","ok":False,"error":"stale"})

    def test_supervision_retries_application_udev_access_race(self):
        from types import SimpleNamespace
        port=SimpleNamespace(vid=0x303a,pid=0x4002,serial_number="80B54ED7B8E8",device="/dev/test")
        application=Mock();rescue=Mock();rescue.request.return_value={"ok":True,"held":True}
        with patch("serial.tools.list_ports.comports",return_value=[port]), \
             patch.object(client,"Link",side_effect=[PermissionError("udev access pending"),application]), \
             patch.object(client,"connect",return_value=rescue), \
             patch.object(client.time,"sleep"), \
             patch.object(client.time,"monotonic",side_effect=[0,1,2,3,4]):
            client.supervise(Mock(),"80B54ED7B8E8",0.01)
        application.application_request.assert_any_call("recovery-ping")
        application.application_request.assert_any_call("reboot rescue")

    def test_reconnect_retries_disappearing_sysfs_entry(self):
        from types import SimpleNamespace
        port=SimpleNamespace(vid=0x303a,pid=0x1001,serial_number="80B54ED7B8E8",device="/dev/test")
        rescue=Mock();rescue.request.return_value={"protocol":"sc-rescue-1","held":True}
        with patch("serial.tools.list_ports.comports",side_effect=[TypeError("int() can't convert non-string with explicit base"),[port]]), \
             patch.object(client,"Link",return_value=rescue),patch.object(client.time,"sleep"), \
             patch.object(client.time,"monotonic",return_value=0):
            try:
                connected=client.connect("80B54ED7B8E8",1,False)
            except TypeError as error:
                self.fail(f"Transient USB enumeration was not retried: {error}")
            self.assertIs(connected,rescue)
        rescue.request.assert_called_once_with("hold")

    def test_supervision_retries_disappearing_sysfs_entry(self):
        from types import SimpleNamespace
        port=SimpleNamespace(vid=0x303a,pid=0x4002,serial_number="80B54ED7B8E8",device="/dev/test")
        application=Mock();rescue=Mock();rescue.request.return_value={"ok":True,"held":True}
        with patch("serial.tools.list_ports.comports",side_effect=[TypeError("int() can't convert non-string with explicit base"),[port]]), \
             patch.object(client,"Link",return_value=application),patch.object(client,"connect",return_value=rescue), \
             patch.object(client,"supervise_stdio",return_value=True),patch.object(client.time,"sleep"), \
             patch.object(client.time,"monotonic",return_value=0):
            try:
                client.supervise(Mock(),"80B54ED7B8E8",0,True)
            except TypeError as error:
                self.fail(f"Transient USB enumeration was not retried: {error}")
        application.application_request.assert_called_once_with("recovery-ping")
        rescue.request.assert_called_once_with("status")

    def test_unrelated_enumeration_type_error_is_not_hidden(self):
        with patch("serial.tools.list_ports.comports",side_effect=TypeError("unexpected programming error")):
            with self.assertRaisesRegex(TypeError,"unexpected programming error"):
                client.connect("80B54ED7B8E8",1,False)

    def test_boot_keeps_control_lines_stable_until_usb_handoff(self):
        link=client.Link.__new__(client.Link);link.serial=Mock()
        link.serial.read_until.side_effect=[b"boot log",OSError("USB disconnected")]
        link.request=Mock(return_value={"ok":True,"launching":True})
        with patch.object(client.time,"monotonic",side_effect=[0,0.1,0.2]):
            self.assertTrue(link.boot(supervised=True)["launching"])
        link.request.assert_called_once_with("boot supervised")
        self.assertEqual(link.serial.read_until.call_count,2)
        link.serial.close.assert_not_called()

    def test_boot_handoff_has_a_bounded_deadline(self):
        link=client.Link.__new__(client.Link);link.serial=Mock()
        link.request=Mock(return_value={"ok":True,"launching":True})
        with patch.object(client.time,"monotonic",side_effect=[0,4]):
            self.assertTrue(link.boot()["launching"])
        link.request.assert_called_once_with("boot")
        link.serial.read_until.assert_not_called()

    def test_begin_allows_flash_erase_beyond_five_seconds(self):
        class Serial:
            def reset_input_buffer(self): pass
            def write(self,data): pass
            def read_until(self,*args):
                return b'{"ok":true,"protocol":"sc-rescue-1","uploading":true,"received":0}\n'
        link=client.Link.__new__(client.Link);link.serial=Serial()
        with patch.object(client.time,"monotonic",side_effect=[0,6]):
            self.assertTrue(link.request("begin 5070032 abc")["uploading"])

    def test_native_usb_reset_releases_boot_before_reset(self):
        class Serial:
            def __setattr__(self,name,value): events.append((name,value))
        events=[];link=client.Link.__new__(client.Link);link.serial=Serial()
        with patch.object(client.time,"sleep"):
            link.reset_to_rescue()
        self.assertEqual(events,[("dtr",False),("rts",True),("rts",False)])

    def test_linux_close_does_not_drop_usb_control_lines(self):
        import termios
        from types import SimpleNamespace
        attributes=[0,0,termios.HUPCL | termios.CLOCAL,0,0,0,[]]
        with patch.object(termios,"tcgetattr",return_value=attributes), patch.object(termios,"tcsetattr") as apply:
            client.preserve_control_lines(SimpleNamespace(fileno=lambda:42))
        self.assertFalse(apply.call_args.args[2][2] & termios.HUPCL)
        self.assertTrue(apply.call_args.args[2][2] & termios.CLOCAL)

    def test_disconnect_during_control_line_setup_closes_port_and_is_retryable(self):
        import termios
        port=Mock();port.fileno.return_value=42
        with patch("serial.Serial",return_value=port), \
             patch.object(termios,"tcgetattr",side_effect=termios.error(5,"Input/output error")):
            with self.assertRaises(OSError):
                client.Link("/dev/test")
        port.close.assert_called_once_with()

    def test_commands_ignore_unsolicited_startup_status(self):
        status={"ok":True,"protocol":"sc-rescue-1","held":False,"uploading":False,"received":0}
        cases=[("hold",dict(status,held=True)),
               ("begin 192 abc",dict(status,held=True,uploading=True)),
               ("data 0 "+"00"*192,dict(status,held=True,uploading=True,received=192)),
               ("finish",dict(status,held=True,received=192)),
               ("boot supervised",{"ok":True,"launching":True})]
        for command,expected in cases:
            with self.subTest(command=command.split()[0]):
                class Serial:
                    sent=[]
                    lines=iter([(json.dumps(status)+"\n").encode(),(json.dumps(expected)+"\n").encode()])
                    def reset_input_buffer(self): pass
                    def write(self,data): self.sent.append(data)
                    def read_until(self,*args): return next(self.lines)
                link=client.Link.__new__(client.Link);link.serial=Serial()
                self.assertEqual(link.request(command),expected)
                self.assertEqual(link.serial.sent,[("SC_RESCUE "+command+"\n").encode()])

    def test_rescue_refusal_remains_fatal(self):
        class Serial:
            def reset_input_buffer(self): pass
            def write(self,data): pass
            def read_until(self,*args): return b'{"ok":false,"error":"invalid image"}\n'
        link=client.Link.__new__(client.Link);link.serial=Serial()
        with self.assertRaisesRegex(ValueError,"invalid image"):
            link.request("finish")

    def test_heartbeat_uses_application_frame_and_checks_reply(self):
        class Serial:
            sent=[]
            lines=iter([b"noise\n",b"SCDBG1 1 OK recovery_lease_renewed\n"])
            def reset_input_buffer(self): pass
            def write(self,data): self.sent.append(data)
            def read_until(self,*args): return next(self.lines)
        link=client.Link.__new__(client.Link);link.serial=Serial()
        self.assertEqual(link.application_request("recovery-ping"),"SCDBG1 1 OK recovery_lease_renewed")
        self.assertEqual(link.serial.sent,[b"\x021 recovery-ping\n"])

    def test_heartbeat_does_not_accept_application_refusal(self):
        class Serial:
            def reset_input_buffer(self): pass
            def write(self,data): pass
            def read_until(self,*args): return b"SCDBG1 1 ERR unavailable\n"
        link=client.Link.__new__(client.Link);link.serial=Serial()
        with self.assertRaisesRegex(ValueError,"unavailable"):
            link.application_request("recovery-ping")

    def test_application_request_accepts_empty_success(self):
        class Serial:
            def reset_input_buffer(self): pass
            def write(self,data): pass
            def read_until(self,*args): return b"SCDBG1 1 OK\n"
        link=client.Link.__new__(client.Link);link.serial=Serial()
        self.assertEqual(link.application_request("enable 1"),"SCDBG1 1 OK")

    def test_application_request_accepts_full_screenshot_chunk(self):
        class Serial:
            def reset_input_buffer(self): pass
            def write(self,data): pass
            def read_until(self,terminator,maximum):
                response=b"SCDBG1 1 OK "+b"A"*1536+b"\n"
                self_test.assertGreaterEqual(maximum,len(response))
                return response
        self_test=self;link=client.Link.__new__(client.Link);link.serial=Serial()
        self.assertEqual(len(link.application_request("bmp 1 0 1152").split()[-1]),1536)

    def test_application_request_assembles_slow_split_reply(self):
        class Serial:
            chunks=iter([b"SCDBG1 1 OK ",b"payload",b"\n"])
            def reset_input_buffer(self): pass
            def write(self,data): pass
            def read_until(self,*args): return next(self.chunks)
        link=client.Link.__new__(client.Link);link.serial=Serial()
        self.assertEqual(link.application_request("snapshot"),"SCDBG1 1 OK payload")

    def test_application_entry_uses_existing_framed_protocol(self):
        self.assertEqual(getattr(client,"APPLICATION_RESCUE_REQUEST",b""),b"\x021 reboot rescue\n")

    def test_entry_waits_for_application_ack_before_seeking_rescue(self):
        from types import SimpleNamespace
        application_port=SimpleNamespace(vid=0x303a,pid=0x4002,serial_number="80B54ED7B8E8",device="app")
        rescue_port=SimpleNamespace(vid=0x303a,pid=0x1001,serial_number="80B54ED7B8E8",device="rescue")
        application=Mock();application.application_request.return_value="SCDBG1 1 OK entering_rescue"
        rescue=Mock();rescue.request.return_value={"protocol":"sc-rescue-1","held":True}
        with patch.object(client,"available_serial_ports",side_effect=[[application_port],[rescue_port]]), \
             patch.object(client,"Link",side_effect=[application,rescue]),patch.object(client.time,"sleep"):
            self.assertIs(client.connect("80B54ED7B8E8",5,True),rescue)
        application.application_request.assert_called_once_with("reboot rescue")
        application.serial.write.assert_not_called()
        application.close.assert_called_once()

    def test_rejects_wrong_chip_and_non_app_images(self):
        for data in (b"", b"\xe9"+bytes(31), b"not firmware"*20):
            with self.assertRaises(ValueError): client.validate_image(data)

    def test_accepts_s3_application_and_checks_slot_ceiling(self):
        image=bytearray(320);image[0]=0xe9;image[1]=1
        image[12:14]=(9).to_bytes(2,"little")
        image[32:36]=(0xabcd5432).to_bytes(4,"little")
        client.validate_image(bytes(image))
        client.validate_image(bytes(image)+bytes(0x500000))
        with self.assertRaises(ValueError): client.validate_image(bytes(image)+bytes(0x600000))

    def test_serial_identity_is_required_and_normalized(self):
        self.assertEqual(client.normalize_serial("80:B5:4e:d7:b8:e8"),"80B54ED7B8E8")
        with self.assertRaises(ValueError): client.normalize_serial("")

    def test_oversized_upload_fails_closed_when_small_or_unknown_slot_is_targeted(self):
        class Link:
            def __init__(self, boot): self.boot, self.commands = boot, []
            def request(self, command):
                self.commands.append(command)
                if command == "status": return {"ok": True, "protocol": "sc-rescue-1", "held": True, "boot": self.boot, "uploading": False}
                return {"ok": True, "received": 0}
        for boot in ("ota_0", "unknown"):
            link = Link(boot)
            with self.assertRaises(ValueError): client.transfer(link, bytes(0x500001))
            self.assertNotIn("begin", [command.split()[0] for command in link.commands])

    def test_transfer_stops_on_wrong_acknowledged_offset(self):
        class BrokenLink:
            def request(self,command):
                if command == "status": return {"ok":True,"protocol":"sc-rescue-1","held":True,"boot":"ota_1","uploading":False}
                return {"ok":True,"received":0}
        with self.assertRaises(ValueError): client.transfer(BrokenLink(),b"abc")

    def test_transfer_finishes_only_after_all_acknowledged_bytes(self):
        class Link:
            commands=[]
            def request(self,command):
                self.commands.append(command)
                if command == "status": return {"ok":True,"protocol":"sc-rescue-1","held":True,"boot":"ota_1","uploading":False}
                if command.startswith("data "):
                    _,offset,data=command.split();return {"ok":True,"received":int(offset)+len(data)//2}
                return {"ok":True,"received":0}
        link=Link();client.transfer(link,bytes(385))
        self.assertEqual([c.split()[0] for c in link.commands],["status","begin","data","data","data","finish"])

    def test_large_image_can_begin_only_when_larger_slot_is_inactive(self):
        class Link:
            def request(self, command):
                if command == "status": return {"ok":True,"protocol":"sc-rescue-1","held":True,"boot":"ota_1","uploading":False}
                if command.startswith("begin "): raise RuntimeError("begin reached")
        with self.assertRaisesRegex(RuntimeError, "begin reached"): client.transfer(Link(), bytes(0x500001))

    def test_slot_limits_include_exact_boundary_and_reject_one_byte_more(self):
        class Link:
            def __init__(self, boot): self.boot, self.commands = boot, []
            def request(self, command):
                self.commands.append(command)
                if command == "status": return {"ok":True,"protocol":"sc-rescue-1","held":True,"boot":self.boot,"uploading":False}
                raise RuntimeError("begin reached")
        for boot, limit in (("ota_0", 0x500000), ("ota_1", 0x600000), ("none", 0x600000)):
            with self.subTest(boot=boot, size=limit):
                with self.assertRaisesRegex(RuntimeError, "begin reached"): client.transfer(Link(boot), bytes(limit))
            with self.subTest(boot=boot, size=limit+1):
                link=Link(boot)
                with self.assertRaises(ValueError): client.transfer(link, bytes(limit+1))
                self.assertEqual(link.commands, ["status"])

    def test_unsafe_or_incomplete_rescue_status_never_begins_transfer(self):
        valid={"ok":True,"protocol":"sc-rescue-1","held":True,"boot":"ota_1","uploading":False}
        class Link:
            def __init__(self, status): self.status, self.commands = status, []
            def request(self, command): self.commands.append(command); return self.status
        for change in ({"ok":False}, {"protocol":"unknown"}, {"held":False},
                       {"uploading":True}, {"boot":None}, {"uploading":None}):
            with self.subTest(change=change):
                link=Link({**valid, **change})
                with self.assertRaises(ValueError): client.transfer(link, b"app")
                self.assertEqual(link.commands, ["status"])

if __name__=="__main__": unittest.main()
