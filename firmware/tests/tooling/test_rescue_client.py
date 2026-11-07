import importlib.util
from pathlib import Path
import unittest
import json
from unittest.mock import patch,Mock

MODULE=Path(__file__).resolve().parents[2]/"tools/rescue_client.py"
spec=importlib.util.spec_from_file_location("rescue_client",MODULE)
client=importlib.util.module_from_spec(spec)
spec.loader.exec_module(client)

class RescueClientTests(unittest.TestCase):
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

    def test_application_entry_uses_existing_framed_protocol(self):
        self.assertEqual(getattr(client,"APPLICATION_RESCUE_REQUEST",b""),b"\x021 reboot rescue\n")
    def test_rejects_wrong_chip_and_non_app_images(self):
        for data in (b"", b"\xe9"+bytes(31), b"not firmware"*20):
            with self.assertRaises(ValueError): client.validate_image(data)

    def test_accepts_s3_application_and_checks_slot_ceiling(self):
        image=bytearray(320);image[0]=0xe9;image[1]=1
        image[12:14]=(9).to_bytes(2,"little")
        image[32:36]=(0xabcd5432).to_bytes(4,"little")
        client.validate_image(bytes(image))
        with self.assertRaises(ValueError): client.validate_image(bytes(image)+bytes(0x500000))

    def test_serial_identity_is_required_and_normalized(self):
        self.assertEqual(client.normalize_serial("80:B5:4e:d7:b8:e8"),"80B54ED7B8E8")
        with self.assertRaises(ValueError): client.normalize_serial("")

    def test_transfer_stops_on_wrong_acknowledged_offset(self):
        class BrokenLink:
            def request(self,command): return {"ok":True,"received":0}
        with self.assertRaises(ValueError): client.transfer(BrokenLink(),b"abc")

    def test_transfer_finishes_only_after_all_acknowledged_bytes(self):
        class Link:
            commands=[]
            def request(self,command):
                self.commands.append(command)
                if command.startswith("data "):
                    _,offset,data=command.split();return {"ok":True,"received":int(offset)+len(data)//2}
                return {"ok":True,"received":0}
        link=Link();client.transfer(link,bytes(385))
        self.assertEqual([c.split()[0] for c in link.commands],["begin","data","data","data","finish"])

if __name__=="__main__": unittest.main()
