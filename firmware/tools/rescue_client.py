#!/usr/bin/env python3
"""Restricted USB rescue client: application images only, no raw flash route.

Requires pyserial. Always identify the board by its USB serial, never ttyACM
number. Device-side image verification remains authoritative.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import select
import sys
import time

APPLICATION_RESCUE_REQUEST = b"\x021 reboot rescue\n"


def validate_image(data):
    if not 288 <= len(data) <= 0x600000:
        raise ValueError("Application exceeds the largest 6 MiB OTA slot")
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
    status=link.request("status")
    limits={"ota_0":0x500000, "ota_1":0x600000}
    limit=limits.get(status.get("boot"))
    if (status.get("ok") is not True or status.get("protocol") != "sc-rescue-1" or
            status.get("held") is not True or status.get("uploading") is not False or
            limit is None or len(data)>limit):
        raise ValueError("Image does not fit the verified inactive OTA slot or rescue state is unsafe")
    link.request(f"begin {len(data)} {hashlib.sha256(data).hexdigest()}")
    for offset in range(0,len(data),192):
        chunk=data[offset:offset+192]
        try:
            response=link.request(f"data {offset} {chunk.hex()}")
        except TimeoutError as error:
            # A missing reply does not prove the write failed. Reconcile once
            # without replaying data; only the exact committed offset is safe.
            response=link.request("status")
            if (response.get("ok") is not True or response.get("protocol") != "sc-rescue-1" or
                    response.get("held") is not True or response.get("uploading") is not True or
                    response.get("boot") != status["boot"] or response.get("received") != offset+len(chunk)):
                raise TimeoutError("Upload acknowledgement remains uncertain; leave rescue held") from error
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
        try:
            attributes=termios.tcgetattr(port.fileno())
            attributes[2] &= ~termios.HUPCL
            termios.tcsetattr(port.fileno(),termios.TCSANOW,attributes)
        except termios.error as error:
            raise OSError(*error.args) from error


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
        try:
            self.serial.open()
            preserve_control_lines(self.serial)
            self.serial.dtr=True
        except Exception:
            self.serial.close()
            raise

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
        pending=bytearray()
        while time.monotonic()<deadline:
            pending.extend(self.serial.read_until(b"\n",2048-len(pending)))
            if len(pending)>=2048:
                raise ValueError("Application response exceeds protocol limit")
            if not pending.endswith(b"\n"):
                continue
            line=bytes(pending);pending.clear()
            if line.rstrip(b"\r\n")==b"SCDBG1 1 OK" or line.startswith(b"SCDBG1 1 OK "):
                return line.decode("ascii").strip()
            if line.startswith(b"SCDBG1 1 ERR "):
                raise ValueError(line.decode("ascii").strip())
        raise TimeoutError("Application did not acknowledge host supervision")


def supervised_debug_command(application,command,allow_sd_write=False):
    """Forward a bounded debug command without ever returning entered text."""
    allowed={"hello","info","network","settings","enable","input","snapshot","bmp","pixels","trace","log","buttons","asset-status"}
    if not isinstance(command,str) or not command or len(command)>254 or any(ord(c)<32 or ord(c)>126 for c in command):
        raise ValueError("Invalid supervised debug command")
    operation=command.split(" ",1)[0]
    inspection_commands={"storage","storage sd host-readonly","storage sd app",
                         "storage flash host-readonly","storage flash app","maintenance 1","maintenance 0"}
    if allow_sd_write:
        inspection_commands.add("storage sd host")
    if operation not in allowed and command not in inspection_commands:
        raise ValueError("Unsupported supervised debug command")
    reply=application.application_request(command)
    result={"type":"reply","ok":True}
    if operation!="input":
        result["value"]=reply.removeprefix("SCDBG1 1 OK").lstrip()
    return result


def supervise_stdio(application,seconds,allow_sd_write=False):
    """One serial owner renews the lease and forwards commands from stdin."""
    started=time.monotonic();next_heartbeat=started;pending=bytearray()
    while seconds==0 or time.monotonic()-started<seconds:
        now=time.monotonic()
        if now>=next_heartbeat:
            application.application_request("recovery-ping")
            next_heartbeat=time.monotonic()+1
        timeout=max(0,min(1,next_heartbeat-time.monotonic()))
        if seconds:
            timeout=min(timeout,max(0,started+seconds-time.monotonic()))
        if not select.select([sys.stdin.fileno()],[],[],timeout)[0]:
            continue
        byte=os.read(sys.stdin.fileno(),1)
        if not byte:
            return
        if byte!=b"\n":
            pending.extend(byte)
            if len(pending)>254:
                raise ValueError("Supervised debug command too long")
            continue
        command=""
        try:
            command=pending.decode("ascii")
            result=supervised_debug_command(application,command,allow_sd_write)
        except (UnicodeDecodeError,ValueError) as error:
            # Return only fixed protocol codes, never arbitrary device text or input.
            message=str(error)
            prefix="SCDBG1 1 ERR "
            code=message[len(prefix):] if message.startswith(prefix) else ""
            allowed_errors={"busy","disabled","not_ready","range","stale","syntax","unavailable","unsupported"}
            result={"type":"reply","ok":False,"error":code if code in allowed_errors else "Command rejected"}
        pending.clear()
        print(json.dumps(result),flush=True)
        if command in ("maintenance 0","maintenance 1") and result.get("ok") and result.get("value")=="rebooting":
            return True


def available_serial_ports():
    from serial.tools import list_ports
    try:
        return list_ports.comports()
    except TypeError as error:
        # pyserial's Linux sysfs reader can see a USB device disappear between
        # enumeration and reading idVendor/idProduct, then pass None to int().
        # Retry only that observed transient within the caller's deadline.
        if error.args != ("int() can't convert non-string with explicit base",):
            raise
        return ()


def supervise(link,serial_number,seconds,stdio=False,allow_sd_write=False):
    """Run only while the host can renew a lease; always leave held rescue."""
    link.boot(supervised=True)
    link.close()
    application=None
    try:
        deadline=time.monotonic()+30
        while time.monotonic()<deadline:
            ports=[p for p in available_serial_ports() if p.vid==0x303a and p.pid==0x4002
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
        rebooting=False
        if stdio:
            rebooting=supervise_stdio(application,seconds,allow_sd_write)
        else:
            while seconds==0 or time.monotonic()-started<seconds:
                application.application_request("recovery-ping")
                time.sleep(1)
        if not rebooting:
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
    deadline=time.monotonic()+timeout
    entered=False
    reset_native=False
    while time.monotonic()<deadline:
        ports=[]
        for port in available_serial_ports():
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
                    entered=True
                    link.application_request("reboot rescue")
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
    parser.add_argument("--stdio",action="store_true",help="Forward framed debug commands from stdin while renewing the supervision lease")
    parser.add_argument("--allow-sd-write",action="store_true",help="Allow explicit writable SD handoff in supervised stdio mode")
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
    if args.stdio and args.command!="supervise":
        parser.error("stdio applies only to supervise")
    if args.allow_sd_write and (args.command!="supervise" or not args.stdio):
        parser.error("allow-sd-write requires supervise --stdio")
    link=connect(serial_number,args.timeout,args.enter)
    try:
        if args.command=="supervise":
            supervise(link,serial_number,args.seconds,args.stdio,args.allow_sd_write)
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
