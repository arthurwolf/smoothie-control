#!/usr/bin/env python3
"""Restricted USB rescue client: application images only, no raw flash route.

Requires pyserial. Always identify the board by its USB serial, never ttyACM
number. Device-side image verification remains authoritative.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys
import time

APPLICATION_RESCUE_REQUEST = b"\x021 reboot rescue\n"


def validate_image(data):
    if not 288 <= len(data) <= 0x500000:
        raise ValueError("Application must fit the smaller 5 MiB OTA slot")
    if data[0] != 0xe9 or not 1 <= data[1] <= 16 or int.from_bytes(data[12:14], "little") != 9:
        raise ValueError("Expected an ESP32-S3 application image")
    if data[32:36] != bytes.fromhex("3254cdab"):
        raise ValueError("Application descriptor missing; bootloader/raw flash images are forbidden")


def normalize_serial(value):
    normalized=value.replace(":", "").upper()
    if not re.fullmatch(r"[0-9A-F]{12}",normalized):
        raise ValueError("Specify the board's twelve-hex-digit USB serial")
    return normalized


def transfer(link,data,progress=None):
    link.request(f"begin {len(data)} {hashlib.sha256(data).hexdigest()}")
    for offset in range(0,len(data),192):
        chunk=data[offset:offset+192]
        response=link.request(f"data {offset} {chunk.hex()}")
        if response.get("received") != offset+len(chunk):
            raise ValueError("Upload acknowledgement offset differs; leave rescue held and restart upload")
        if progress and (offset//65536 != (offset+len(chunk))//65536 or offset+len(chunk)==len(data)):
            progress(offset+len(chunk),len(data))
    return link.request("finish")


def reply_matches(command,value):
    """Startup status is unsolicited; require the requested state transition."""
    parts=command.split()
    operation=parts[0]
    if operation=="boot":
        return value.get("launching") is True
    if value.get("protocol")!="sc-rescue-1":
        return False
    if operation=="hold":
        return value.get("held") is True
    if operation=="begin":
        return value.get("uploading") is True and value.get("received")==0
    if operation=="data":
        expected=int(parts[1])+len(parts[2])//2
        return value.get("uploading") is True and value.get("received")==expected
    if operation=="finish":
        return value.get("uploading") is False and value.get("received",0)>0
    if operation=="abort":
        return value.get("uploading") is False
    return operation=="status"


def preserve_control_lines(port):
    # Linux tty hangup can pulse RTS at close and reset native USB Serial/JTAG,
    # interrupting a software launch ticket before the application starts.
    if sys.platform.startswith("linux"):
        import termios
        attributes=termios.tcgetattr(port.fileno())
        attributes[2] &= ~termios.HUPCL
        termios.tcsetattr(port.fileno(),termios.TCSANOW,attributes)


class Link:
    def __init__(self,port):
        import serial
        self.serial=serial.Serial()
        self.serial.port=port
        self.serial.baudrate=115200
        self.serial.timeout=0.25
        self.serial.write_timeout=3
        self.serial.exclusive=True
        # Do not accidentally toggle the hardware USB download/reset sequence.
        self.serial.dtr=False
        self.serial.rts=False
        self.serial.open()
        preserve_control_lines(self.serial)
        self.serial.dtr=True

    def close(self):
        # Leave both lines deasserted: a later Linux open may assert them
        # together; leaving DTR asserted can instead form a download sequence.
        if self.serial.is_open:
            try:
                self.serial.dtr=False
            except OSError:
                pass # USB may already have disappeared during application boot.
        self.serial.close()

    def reset_to_rescue(self):
        # Native USB Serial/JTAG hard-reset sequence, with BOOT released.
        # No ROM flash command is sent and no flash region is changed.
        self.serial.dtr=False
        self.serial.rts=True
        time.sleep(0.2)
        self.serial.rts=False
        time.sleep(0.2)

    def request(self,command):
        self.serial.reset_input_buffer()
        self.serial.write(("SC_RESCUE "+command+"\n").encode("ascii"))
        # Begin erases the inactive image range before acknowledging it. A
        # multi-megabyte erase is slower than a chunk or status transaction.
        deadline=time.monotonic()+(60 if command.startswith("begin ") else 5)
        while time.monotonic()<deadline:
            line=self.serial.read_until(b"\n",1024)
            if not line:
                continue
            try:
                value=json.loads(line)
            except (UnicodeDecodeError,json.JSONDecodeError):
                continue
            if not isinstance(value,dict) or "ok" not in value:
                continue
            if not value["ok"]:
                raise ValueError("Rescue refused command: "+str(value.get("error")))
            if reply_matches(command,value):
                return value
        raise TimeoutError("No rescue acknowledgement; normal application may own USB")

    def boot(self,supervised=False):
        response=self.request("boot supervised" if supervised else "boot")
        # Closing native USB immediately can change DTR while the launch ticket
        # is being consumed. Keep its control lines stable through USB handoff.
        deadline=time.monotonic()+3
        while time.monotonic()<deadline:
            try:
                self.serial.read_until(b"\n",2048)
            except OSError:
                break
        return response

    def application_request(self,command):
        self.serial.reset_input_buffer()
        self.serial.write(b"\x021 "+command.encode("ascii")+b"\n")
        deadline=time.monotonic()+5
        while time.monotonic()<deadline:
            line=self.serial.read_until(b"\n",1024)
            if line.startswith(b"SCDBG1 1 OK "):
                return line.decode("ascii").strip()
            if line.startswith(b"SCDBG1 1 ERR "):
                raise ValueError(line.decode("ascii").strip())
        raise TimeoutError("Application did not acknowledge host supervision")


def supervise(link,serial_number,seconds):
    """Run only while the host can renew a lease; always leave held rescue."""
    from serial.tools import list_ports
    link.boot(supervised=True)
    link.close()
    application=None
    try:
        deadline=time.monotonic()+30
        while time.monotonic()<deadline:
            ports=[p for p in list_ports.comports() if p.vid==0x303a and p.pid==0x4002
                   and p.serial_number and normalize_serial(p.serial_number)==serial_number]
            if len(ports)>1:
                raise ValueError("Ambiguous application USB identity")
            if ports:
                try:
                    application=Link(ports[0].device)
                    application.application_request("recovery-ping")
                    break
                except (OSError,TimeoutError):
                    # Enumeration precedes udev ACLs and application readiness.
                    # Retain the same startup deadline while waiting for both.
                    if application:
                        application.close()
                    application=None
            time.sleep(0.2)
        if application is None:
            raise TimeoutError("Supervised application did not enumerate")
        started=time.monotonic()
        print(json.dumps({"type":"progress","message":"Supervising application USB; missed heartbeats return to held rescue"}),flush=True)
        while seconds==0 or time.monotonic()-started<seconds:
            application.application_request("recovery-ping")
            time.sleep(1)
        application.application_request("reboot rescue")
    finally:
        if application:
            application.close()
        # This also verifies recovery when USB stops answering or the host exits
        # its supervision period. The durable hold was set before app launch.
        rescued=connect(serial_number,90,False)
        try:
            print(json.dumps({"type":"result","command":"supervise","serial":serial_number,**rescued.request("status")}),flush=True)
        finally:
            rescued.close()


def connect(serial_number,timeout,enter):
    import serial
    from serial.tools import list_ports
    deadline=time.monotonic()+timeout
    entered=False
    reset_native=False
    while time.monotonic()<deadline:
        ports=[]
        for port in list_ports.comports():
            if port.vid!=0x303a or not port.serial_number:
                continue
            try:
                if normalize_serial(port.serial_number)==serial_number:
                    ports.append(port)
            except ValueError:
                continue
        if len(ports)>1:
            raise ValueError("Ambiguous USB identity; refusing board access")
        # Waiting for lease expiry must not repeatedly open/toggle an active
        # application's USB port. Open only the protocol we intend to use.
        if ports and (ports[0].pid==0x1001 or (ports[0].pid==0x4002 and enter and not entered)):
            link=None
            accepted=False
            try:
                link=Link(ports[0].device)
                # Composite application identity has its own protocol. Request
                # a safe reset once; never send esptool/raw ROM commands.
                if ports[0].pid==0x4002 and enter and not entered:
                    link.serial.write(APPLICATION_RESCUE_REQUEST)
                    entered=True
                elif ports[0].pid==0x1001:
                    response=link.request("hold")
                    if response.get("protocol")!="sc-rescue-1" or not response.get("held"):
                        raise ValueError("USB device did not acknowledge the rescue protocol/hold")
                    accepted=True
                    return link
            except TimeoutError:
                # Linux control-line transitions can leave this exact native
                # USB device in ROM download mode. Recover it once, then
                # require the real rescue protocol/hold acknowledgement.
                if link and ports[0].pid==0x1001 and not reset_native:
                    reset_native=True
                    try:
                        link.reset_to_rescue()
                    except (serial.SerialException,OSError):
                        pass
            except (serial.SerialException,OSError):
                pass
            finally:
                if link and not accepted:
                    link.close()
        # Bounded reconnect backoff is part of the device client, not a job monitor.
        time.sleep(0.1)
    raise TimeoutError("Board did not enter rescue before the connection deadline")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command",choices=("status","hold","boot","update","abort","supervise"))
    parser.add_argument("--serial",required=True)
    parser.add_argument("--enter",action="store_true",help="Ask a responsive application to reboot into rescue")
    parser.add_argument("--timeout",type=float,default=60)
    parser.add_argument("--image",type=Path)
    parser.add_argument("--sha256",help="Required trusted SHA256 for an update")
    parser.add_argument("--seconds",type=float,default=60,help="Supervision duration; zero runs until interrupted")
    args=parser.parse_args()
    data=None
    if args.command=="update":
        if not args.image or not args.sha256 or not re.fullmatch(r"[a-f0-9]{64}",args.sha256):
            parser.error("update requires --image and a trusted lowercase --sha256")
        data=args.image.read_bytes()
        validate_image(data)
        if hashlib.sha256(data).hexdigest()!=args.sha256:
            parser.error("Application SHA256 differs; board has not been opened")
    elif args.image or args.sha256:
        parser.error("image/hash apply only to update")
    serial_number=normalize_serial(args.serial)
    if not 0<args.timeout<=600:
        parser.error("timeout must be positive and at most 600 seconds")
    if not 0<=args.seconds<=86400:
        parser.error("seconds must be between zero and 86400")
    link=connect(serial_number,args.timeout,args.enter)
    try:
        if args.command=="supervise":
            supervise(link,serial_number,args.seconds)
            return
        def progress(received,total):
            print(json.dumps({"type":"progress","message":"Writing verified application to inactive OTA slot","received":received,"total":total}),flush=True)
        response=transfer(link,data,progress) if data is not None else (link.boot() if args.command=="boot" else link.request(args.command))
        print(json.dumps({"type":"result","serial":serial_number,"command":args.command,**response}))
    finally:
        link.close()


if __name__=="__main__":
    try:
        main()
    except (OSError,ValueError,TimeoutError) as error:
        print(json.dumps({"type":"error","message":str(error)}),file=sys.stderr)
        sys.exit(1)
