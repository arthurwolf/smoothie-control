#!/usr/bin/env python3
"""Live view of every physical button edge and the UI action it caused, until Ctrl-C.

Polls the firmware `buttons` debug reply (about 25 times a second) and prints each new entry of the on-device event
log once. Sources: i = GPIO interrupt edge, p = edge injected by the 5 ms level poller (the interrupt missed or
misread it), e = edge consumed by the UI (lat = ms from the physical edge to consumption), a = UI action delivered
(value = input kind number). Device times are the firmware's millisecond clock; the host time is printed as well.
Needs the exclusive USB lease on the board (claim it first) and a build with the button event log.
"""
import argparse
import re
import sys
import time

from debug_client import Client

NAMES = {0: 'BOOT(GPIO0)', 16: 'PWR(GPIO16)', -1: 'ui'}


def parse(reply):
    """Returns (log_total, [(seq, at_ms, source, pin, level, value)]) from a `buttons` reply."""
    match = re.search(r'log_total=(\d+) log=(\S*)', reply)
    if not match:
        raise RuntimeError('reply has no event log; the firmware predates the button log')
    entries = []
    for item in filter(None, match.group(2).split(';')):
        seq, at, source, pin, level, value = item.split(',')
        entries.append((int(seq), int(at), source, int(pin), int(level), int(value)))
    return int(match.group(1)), entries


def describe(entry):
    seq, at, source, pin, level, value = entry
    name = NAMES.get(pin, f'GPIO{pin}')
    if source in 'ip':
        what = 'released' if level else 'PRESSED '
        return f'{name} {what} ({"interrupt" if source == "i" else "LEVEL-POLLER correction"})'
    if source == 'e':
        what = 'released' if level else 'pressed'
        return f'{name} {what} consumed by UI, latency {value} ms'
    if source == 't':
        return 'Touch down' if level else 'Touch released'
    if source == 'm':
        return f'Touch moved {value} px since previous point'
    if source == 'c':
        return f'Touch cancelled, consecutive read errors {value}'
    if source == 'f':
        return 'Ignored stale touch point'
    if source == 'r':
        status = 'accepted' if level else 'ignored'
        return f'Touch report {status}, gesture={value >> 10:#04x} count={(value >> 2) & 255} event={value & 3}'
    return f'UI action kind {value}'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', default='/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_28:84:85:8D:5B:08-if00')
    parser.add_argument('--interval', type=float, default=0.04)
    args = parser.parse_args()
    client = Client(args.port, 3)
    last = 0
    start = time.monotonic()
    try:
        client.request('hello')
        print('Watching buttons; press BOOT and PWR. Ctrl-C to stop.', flush=True)
        while True:
            try:
                total, entries = parse(client.request('buttons'))
            except TimeoutError:
                continue
            if total < last:
                last = 0  # the firmware restarted
            for entry in entries:
                if entry[0] > last:
                    print(f'host +{time.monotonic() - start:8.3f}s  dev {entry[1]:>10} ms  {describe(entry)}', flush=True)
                    last = entry[0]
            time.sleep(args.interval)
    except KeyboardInterrupt:
        pass
    finally:
        client.close()


if __name__ == '__main__':
    try:
        main()
    except (OSError, RuntimeError) as error:
        print(error, file=sys.stderr)
        sys.exit(1)
