#!/usr/bin/env python3
"""Single-use Smoothieware serial peer for offline packaged operator tests."""
import argparse
import json
import os
from pathlib import Path
import socket
import tty
import time


def serve(connection, expect_pause, *, expect_stop=False, drop_pause_ack=False, drop_stop_ack=False, idle=False, v2_greeting=False, discovery=None):
    with connection.makefile("rb") as incoming:
        serve_serial(incoming, connection.sendall, expect_pause,
                     expect_stop=expect_stop, drop_pause_ack=drop_pause_ack, drop_stop_ack=drop_stop_ack, idle=idle, v2_greeting=v2_greeting, discovery=discovery)


def serve_serial(incoming, send, expect_pause, *, expect_stop=False, drop_pause_ack=False, drop_stop_ack=False, idle=False,
                 select_review=False, v2_greeting=False, discovery=None):
    replies = {
        b"M115\n": b"FIRMWARE_NAME:Smoothieware, FIRMWARE_VERSION:replay, PROTOCOL_VERSION:1.0\nok\n",
        b"M105\n": b"ok T:21.5 /0 @0\n",
        b"$G\n": b"[GC:G0 G54 G17 G21 G90 G94 M5 M9 T0 F0 S0]\nok\n",
    }
    paused = False
    stopped = False
    selected = False
    welcomed = False
    config_sent = False
    while command := incoming.readline(256):
        print(json.dumps({"type": "command", "wire_hex": command.hex()}), flush=True)
        if v2_greeting and not welcomed:
            send(b"Welcome to Smoothie\nok\n")
            welcomed = True
            print(json.dumps({"type": "v2_usb_welcome_sent"}), flush=True)
        if command == b"cat /sd/config.ini -d\n" and discovery and not config_sent:
            if not discovery.is_file() or not idle or not v2_greeting:
                raise ValueError("Unexpected configuration read before operator activation")
            config_sent = True
            send(b"you have 5 seconds to initiate the upload command on the host...\n")
            time.sleep(5)
            response = b"[extruder]\nhotend.enable = true\n[temperature control]\nbed.enable = true\n\x1a"
        elif command == b"M25\n" and expect_pause and not paused:
            paused = True
            if drop_pause_ack:
                print(json.dumps({"type": "pause_ack_withheld"}), flush=True)
                continue
            response = b"ok\n"
        elif command == b"M112\n" and expect_stop and not stopped:
            stopped = True
            if drop_stop_ack:
                # Model a received write with no reply or observed change.
                print(json.dumps({"type": "stop_ack_withheld"}), flush=True)
                continue
            response = b"ok Emergency Stop Requested - reset or M999 required to exit HALT state\n"
        elif command == b"M23 review.gcode\n" and select_review and not selected:
            selected = True
            response = b"File opened:/sd/review.gcode Size:4\nFile selected\nok\n"
        elif command in {b"M27\n", b"M27 -b\n", b"progress\n"}:
            # V1 M27 uses the byte format even for a paused file.
            if idle:
                response = b"Not currently playing\nok\n" if v2_greeting or command == b"progress\n" else b"Not SD printing\nok\n"
            elif paused and command == b"progress\n":
                response = b"SD print is paused at 25/100\nok\n"
            elif command == b"progress\n":
                response = b"file: /sd/part.gcode, 25 % complete, elapsed time: 00:01:02\nok\n"
            else:
                response = b"SD printing byte 25/100\nok\n"
        elif command in {b"get status\n", b"?\n"}:
            state = b"Idle" if paused or idle else b"Run"
            if v2_greeting:
                response = state + b"|WPos:1,2,3|MPos:1,2,3\nok\n"
            else:
                response = b"<" + state + b"|WPos:1,2,3|MPos:1,2,3>\n"
        elif command == b"M115\n" and v2_greeting:
            response = b"FIRMWARE_NAME:Smoothieware2, FIRMWARE_VERSION:replay, PROTOCOL_VERSION:1.0\nok\n"
        elif command in replies:
            response = replies[command]
        else:
            raise ValueError(f"Unexpected controller bytes: {command!r}")
        send(response)
    if paused != expect_pause:
        raise ValueError("Peer disconnected before receiving the expected Pause command.")
    if stopped != expect_stop:
        raise ValueError("Peer disconnected before receiving the expected software Stop command.")
    print(json.dumps({"type": "result", "pause_received": paused, "stop_received": stopped}), flush=True)


def serve_composite_fixture(device):
    if device != Path("/dev/ttyGS0"):
        raise ValueError("Composite fixture requires /dev/ttyGS0")
    if "smoothie_control.emulated=1" not in Path("/proc/cmdline").read_text().split():
        raise ValueError("Composite fixture requires the disposable emulator guest")
    fd = os.open(device, os.O_RDWR | os.O_NOCTTY)
    with os.fdopen(fd, "r+b", buffering=0) as serial:
        tty.setraw(serial)

        def send(response):
            while response:
                written = serial.write(response)
                if not written:
                    raise OSError("Composite fixture could not write its response")
                response = response[written:]

        serve_serial(serial, send, False, idle=True, select_review=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("socket_path", type=Path, nargs="?")
    parser.add_argument("--composite-tty", type=Path)
    parser.add_argument("--expect-pause", action="store_true")
    parser.add_argument("--expect-stop", action="store_true")
    parser.add_argument("--drop-stop-ack", action="store_true")
    parser.add_argument("--drop-pause-ack", action="store_true")
    parser.add_argument("--idle", action="store_true", help="Report idle and reject all mutations")
    parser.add_argument("--v2-greeting", action="store_true", help="Send the V2 USB welcome before the first command response")
    parser.add_argument("--discovery-marker", type=Path)
    args = parser.parse_args()
    if args.discovery_marker and not (args.idle and args.v2_greeting):
        parser.error("Configuration read requires idle V2 serial")
    if args.drop_stop_ack and not args.expect_stop:
        parser.error("--drop-stop-ack requires --expect-stop")
    if args.expect_stop and args.expect_pause:
        parser.error("Use a separate peer for each operator action")
    if args.composite_tty:
        if args.socket_path or args.expect_pause or args.expect_stop or args.drop_pause_ack or args.idle or args.v2_greeting:
            parser.error("--composite-tty is a standalone selection fixture")
        serve_composite_fixture(args.composite_tty)
        return
    if not args.socket_path:
        parser.error("socket_path or --composite-tty is required")
    if args.drop_pause_ack and not args.expect_pause:
        parser.error("--drop-pause-ack requires --expect-pause")
    if args.idle and (args.expect_pause or args.expect_stop):
        parser.error("--idle cannot be combined with an expected mutation")
    with socket.socket(socket.AF_UNIX) as listener:
        listener.bind(str(args.socket_path))
        try:
            listener.listen(1)
            listener.settimeout(120)
            print(json.dumps({"type": "ready"}), flush=True)
            connection, _ = listener.accept()
            with connection:
                # The adapter connects before the guest boots and opens the tty.
                connection.settimeout(900)
                serve(connection, args.expect_pause, expect_stop=args.expect_stop, drop_pause_ack=args.drop_pause_ack, drop_stop_ack=args.drop_stop_ack, idle=args.idle, v2_greeting=args.v2_greeting, discovery=args.discovery_marker)
        finally:
            args.socket_path.unlink()


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as error:
        print(json.dumps({"type": "error", "message": str(error)}), flush=True)
        raise SystemExit(1) from None
