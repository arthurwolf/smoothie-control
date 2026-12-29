#!/usr/bin/env python3
"""Bounded POSIX USB Serial/JTAG debugging client (or tcp:HOST:PORT for QEMU UART1); no reset, flash or retries."""
import argparse
import base64
import fcntl
import errno
import json
import os
from pathlib import Path
import secrets
import select
import socket
import struct
import sys
import termios
import time

BMP_CHUNK_BYTES = 1152
UART_BAUD_RATES = {115200: termios.B115200, 460800: termios.B460800}


def parse_reply(line, request_id):
    prefix = f"SCDBG1 {request_id} ".encode()
    # ROM boot output can end without a newline immediately before our frame.
    # The per-request random ID still excludes unrelated or stale replies.
    start = line.find(prefix)
    if start < 0:
        return None
    reply = line[start + len(prefix):].decode('ascii').rstrip('\r\n')
    if reply.startswith('ERR '):
        raise RuntimeError(reply[4:])
    if reply == 'OK':
        return ''
    if reply.startswith('OK '):
        return reply[3:]
    raise RuntimeError('invalid protocol response')


def bitmap(width, height, pixels):
    """RGB565 big-endian hex-decoded values to top-down 24-bit Windows BMP."""
    if not 0 < width <= 1024 or not 0 < height <= 1024 or len(pixels) != width * height * 2:
        raise ValueError('invalid raster size')
    stride = (width * 3 + 3) & ~3
    body = bytearray(stride * height)
    # RGB565 stores red in the high byte, blue in the low one and green
    # across both. Translate rows without allocating a new bytes object per pixel.
    red = bytes((x & 0xf8) | (x >> 5) for x in range(256))
    blue = bytes(((x & 31) << 3) | ((x & 31) >> 2) for x in range(256))
    green = bytes((x << 2) | (x >> 4) for x in range(64))
    for y in range(height):
        start = 2 * y * width
        end = start + 2 * width
        high = bytes(pixels[start:end:2])
        low = bytes(pixels[start + 1:end:2])
        dest = y * stride
        stop = dest + width * 3
        body[dest:stop:3] = low.translate(blue)
        body[dest + 1:stop:3] = bytes(green[((h & 7) << 3) | (l >> 5)] for h, l in zip(high, low))
        body[dest + 2:stop:3] = high.translate(red)
    return (struct.pack('<2sIHHI', b'BM', 54 + len(body), 0, 0, 54)
            + struct.pack('<IiiHHIIiiII', 40, width, -height, 1, 24, 0, len(body), 2835, 2835, 0, 0)
            + body)


class Client:
    def __init__(self, port, timeout=5, *, baudrate=115200):
        if type(baudrate) is not int or baudrate not in UART_BAUD_RATES:
            raise ValueError('baud rate must be 115200 or 460800')
        self.timeout = timeout
        self.request_id = secrets.randbelow(2**31) + 1
        self.pending = bytearray()
        self.original = None
        self.closed = False
        self.is_socket = port.startswith('tcp:')
        if self.is_socket:
            # QEMU emulation: the same byte protocol over a TCP-served virtual UART.
            host, _, number = port[4:].rpartition(':')
            link = socket.create_connection((host or '127.0.0.1', int(number)), timeout=timeout)
            link.setblocking(False)
            self.fd = link.detach()
            return
        self.fd = os.open(port, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        try:
            fcntl.flock(self.fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
            fcntl.ioctl(self.fd, termios.TIOCEXCL)
            self.original = termios.tcgetattr(self.fd)
            attrs = termios.tcgetattr(self.fd)
            attrs[0] = attrs[1] = attrs[3] = 0
            attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
            attrs[4] = attrs[5] = UART_BAUD_RATES[baudrate]
            attrs[6][termios.VMIN] = attrs[6][termios.VTIME] = 0
            termios.tcsetattr(self.fd, termios.TCSANOW, attrs)
        except BaseException:
            os.close(self.fd)
            raise

    def close(self):
        # A reconnect failure may leave the caller holding the previous client.
        # Release each descriptor once, even when cleanup runs through two paths.
        if self.closed:
            return
        self.closed = True
        if self.is_socket:
            os.close(self.fd)
            return
        try:
            try:
                if self.original is not None:
                    termios.tcsetattr(self.fd, termios.TCSANOW, self.original)
                fcntl.ioctl(self.fd, termios.TIOCNXCL)
            except (OSError, termios.error) as error:
                # A reset removes the terminal; preserve the original request failure.
                if error.args[0] not in (errno.EIO, errno.ENODEV, errno.ENXIO):
                    raise
        finally:
            os.close(self.fd)

    def press_button(self, name, hold_ms=100):
        """Bounded virtual tap/hold/chord; always cancel unfinished gestures on exit."""
        if name not in ('boot', 'pwr', 'both') or not 25 <= hold_ms <= 5000:
            raise ValueError('button must be boot, pwr or both; hold must be 25..5000 ms')
        names = ('boot', 'pwr') if name == 'both' else (name,)
        self.request('enable 1')
        try:
            for button in names:
                self.request(f'input button-down {button}')
            time.sleep(hold_ms / 1000)
            for button in names:
                self.request(f'input button-up {button}')
            # Let release debounce complete before disabling admission.
            time.sleep(0.05)
        finally:
            self.request('enable 0')

    def request(self, command, deadline=None):
        self.request_id += 1
        if not isinstance(command, str) or not command.isascii() or not command.isprintable():
            raise ValueError('command must contain printable ASCII only')
        payload = f'{self.request_id} {command}'.encode('ascii')
        if len(payload) > 256:
            raise ValueError('command exceeds the 256-byte request payload')
        message = b'\x02' + payload + b'\n'
        request_deadline = time.monotonic() + self.timeout
        if deadline is not None:
            request_deadline = min(request_deadline, deadline)
        sent = 0
        while sent < len(message):
            remaining = request_deadline - time.monotonic()
            if remaining <= 0 or not select.select([], [self.fd], [], remaining)[1]:
                raise TimeoutError('write timeout; input outcome may be unknown, do not retry automatically')
            try:
                written = os.write(self.fd, message[sent:])
                if not written:
                    raise ConnectionError('serial write made no progress')
                sent += written
            except BlockingIOError:
                continue
        limit = 8192 if command == 'info' else 4096
        while True:
            end = self.pending.find(b'\n')
            if end >= 0:
                if end >= limit:
                    raise RuntimeError('oversized response; reconnect and query hello')
                line = self.pending[:end]
                del self.pending[:end + 1]
                reply = parse_reply(line, self.request_id)
                if reply is not None:
                    return reply
                continue
            if len(self.pending) >= limit:
                raise RuntimeError('oversized response; reconnect and query hello')
            remaining = request_deadline - time.monotonic()
            if remaining <= 0 or not select.select([self.fd], [], [], remaining)[0]:
                raise TimeoutError('reply timeout; input outcome may be unknown, do not retry automatically')
            try:
                chunk = os.read(self.fd, min(2048, limit - len(self.pending)))
            except BlockingIOError:
                continue
            if not chunk:
                raise ConnectionError('serial device disconnected')
            self.pending.extend(chunk)


def save_new(path, data):
    # Never silently overwrite a prior capture. The caller owns the destination.
    with path.open('xb') as stream:
        stream.write(data)
    print(json.dumps({'type': 'artifact', 'path': str(path.resolve()), 'bytes': len(data)}))


def capture_bmp(client, deadline=None, timeout=900):
    transfer_deadline = time.monotonic() + timeout
    if deadline is not None:
        transfer_deadline = min(transfer_deadline, deadline)
    if transfer_deadline <= time.monotonic():
        raise TimeoutError('screenshot transfer deadline already expired')
    release_needed = True  # An uncertain acquire may already own device memory.
    primary_error = None
    try:
        try:
            client.request('capture 1', deadline=transfer_deadline)
        except RuntimeError as error:
            if str(error) != 'unsupported':
                raise
            release_needed = False
        ready_deadline = min(transfer_deadline, time.monotonic() + 3)
        while True:
            try:
                metadata = client.request('snapshot', deadline=ready_deadline if release_needed else transfer_deadline)
                break
            except RuntimeError as error:
                if not release_needed or str(error) != 'not_ready':
                    raise
                if time.monotonic() >= ready_deadline:
                    raise TimeoutError('screenshot repaint did not complete') from error
                time.sleep(0.05)
        fields = metadata.split()
        if len(fields) != 3 or not all(field.isdecimal() and len(field) <= 20 for field in fields):
            raise RuntimeError('invalid screenshot metadata')
        generation, width, height = map(int, fields)
        if not 0 < generation < 2**64 or not 0 < width <= 1024 or not 0 < height <= 1024:
            raise RuntimeError('invalid screenshot metadata')
        size = 54 + ((width * 3 + 3) & ~3) * height
        image = bytearray(size)
        for offset in range(0, size, BMP_CHUNK_BYTES):
            count = min(BMP_CHUNK_BYTES, size - offset)
            chunk = base64.b64decode(client.request(f'bmp {generation} {offset} {count}', deadline=transfer_deadline), validate=True)
            if len(chunk) != count:
                raise RuntimeError('truncated BMP chunk')
            if offset == 0:
                # Reject a mismatched raster before receiving any further chunks.
                header = struct.unpack_from('<2sI4xIIiiHHI', chunk)
                if header != (b'BM', size, 54, 40, width, -height, 1, 24, 0):
                    raise RuntimeError('invalid BMP header')
            image[offset:offset + count] = chunk
        return image
    except BaseException as error:
        primary_error = error
        raise
    finally:
        if release_needed:
            try:
                client.request('capture 0')
            except Exception as error:
                if primary_error is None:
                    raise
                primary_error.add_note('Screenshot memory release failed: ' + str(error))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', required=True)
    parser.add_argument('--timeout', type=float, default=5)
    parser.add_argument('--baud', type=int, choices=UART_BAUD_RATES, default=115200,
                        help='UART baud rate; must match firmware (nominal for native USB)')
    sub = parser.add_subparsers(dest='operation', required=True)
    command = sub.add_parser('command')
    command.add_argument('tokens', nargs='+')
    sequence = sub.add_parser('sequence', help='run quoted commands on one connection; stop on the first error')
    sequence.add_argument('commands', nargs='+', help='each quoted argument is one complete command')
    button = sub.add_parser('button', help='virtual BOOT/PWR tap, hold or both-button chord')
    button.add_argument('name', choices=('boot', 'pwr', 'both'))
    button.add_argument('--hold-ms', type=int, default=100)
    shot = sub.add_parser('screenshot')
    shot.add_argument('--out', required=True, type=Path)
    log = sub.add_parser('log')
    log.add_argument('--out', required=True, type=Path)
    log.add_argument('--cursor', type=int, default=0)
    args = parser.parse_args()
    if not 0 < args.timeout <= 120:
        parser.error('timeout must be within (0,120] seconds')
    client = Client(args.port, args.timeout, baudrate=args.baud)
    try:
        hello = client.request('hello')
        if not hello.startswith('1 '):
            raise RuntimeError('unsupported protocol version')
        if args.operation == 'command':
            print(json.dumps({'type': 'result', 'response': client.request(' '.join(args.tokens))}))
        elif args.operation == 'sequence':
            for command in args.commands:
                try:
                    response = client.request(command)
                except (OSError, ValueError, RuntimeError) as error:
                    raise RuntimeError(f'sequence stopped at request {client.request_id} ({command}): {error}') from error
                print(json.dumps({'type': 'result', 'request_id': client.request_id,
                                  'command': command, 'response': response}), flush=True)
        elif args.operation == 'button':
            client.press_button(args.name, args.hold_ms)
            print(json.dumps({'type': 'result', 'button': args.name, 'hold_ms': args.hold_ms,
                              'input_enabled': False, 'status': 'released'}))
        elif args.operation == 'screenshot':
            save_new(args.out, capture_bmp(client))
        else:
            # Freeze before export: stable ring, finite download, no hidden loss.
            client.request('trace 0')
            cursor = args.cursor
            if cursor < 0:
                raise ValueError('cursor must be nonnegative')
            records = []
            for _ in range(258):
                reply = client.request(f'log {cursor}')
                if reply.startswith('lost '):
                    records.append({'type': 'warning', 'lost_before': int(reply.split()[1])})
                    cursor = int(reply.split()[1])
                    continue
                if reply.startswith('end '):
                    records.append({'type': 'summary', 'next_cursor': int(reply.split()[1]), 'trace_enabled': False})
                    break
                seq, at, kind, duration, value = reply.split()
                records.append({'type': 'event', 'sequence': int(seq), 'at_us': int(at),
                                'event': kind, 'duration_us': int(duration), 'value': int(value)})
                cursor = int(seq) + 1
            else:
                raise RuntimeError('log exceeded bounded ring')
            save_new(args.out, ''.join(json.dumps(record) + '\n' for record in records).encode())
    finally:
        client.close()


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, RuntimeError) as error:
        print(json.dumps({'type': 'error', 'message': str(error)}), file=sys.stderr)
        sys.exit(1)
