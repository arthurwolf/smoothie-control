#!/usr/bin/env python3
"""Linux-like file shell for the ESP32's SD card over the framed debug console (UART or USB).

One-shot commands: ls, stat, df, cat, get, put, push (directory tree), rm, rmdir, mkdir, mv, crc, ota,
ota-status, ota-reboot, shell (interactive prompt with the same commands plus 'help' and 'exit').
Transfers are stop-and-wait (the firmware accepts one request line per scheduler turn), resumable by
offset, and verified with a CRC32 of the stored file. Paths on the card are absolute and contain no spaces.
"""
import argparse, base64, hashlib, json, os, shlex, sys, time, zlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from debug_client import Client  # noqa: E402

MAX_LINE = 256
MAX_CHUNK = 180


class Shell:
    def __init__(self, client):
        self.c = client

    FAST_TIMEOUT = 1.5
    SLOW_TIMEOUT = 30.0
    IDEMPOTENT = ('ls', 'stat', 'df', 'cat', 'put', 'crc', 'close', 'mkdir', 'ota-status')

    def req(self, text, attempts=30):
        """One request line. A lost reply (the firmware drops a half-received line after a scheduler stall of
        more than two seconds) is retried for operations that are safe to repeat; others raise."""
        op = text.split()[0]
        repeat = op in self.IDEMPOTENT
        # Normal replies take ~50 ms; a request the firmware drops during a >2 s scheduler stall never gets one,
        # so quick operations time out fast and are repeated. CRC of a large file and the OTA copy are slow.
        self.c.timeout = self.SLOW_TIMEOUT if op in ('crc', 'ota', 'ota-reboot') else self.FAST_TIMEOUT
        for attempt in range(attempts if repeat else 1):
            try:
                return self.c.request('fs ' + text)
            except TimeoutError:
                if not repeat or attempt == attempts - 1:
                    raise
                self.c.pending.clear()

    def ls(self, path, out=print):
        start = 0
        while True:
            reply = self.req(f'ls {path} {start}' if start else f'ls {path}')
            head, _, body = reply.partition(' ')  # reply starts "total=N [next=K] items"
            fields = reply.split(' ')
            nxt = next((int(f[5:]) for f in fields if f.startswith('next=')), None)
            items = fields[-1] if fields and ':' in fields[-1] else ''
            for item in filter(None, items.split(';')):
                name, kind, size, _mtime = item.rsplit(':', 3)
                out(f'{"d" if kind == "d" else "-"} {size:>10} {name}{"/" if kind == "d" else ""}')
            if nxt is None:
                return
            start = nxt

    def mkdir(self, path):
        self.req(f'mkdir {path}')

    def get(self, path, local):
        size = int(self.req(f'stat {path}').split()[1])
        with open(local, 'wb') as f:
            off = 0
            while off < size:
                reply = self.req(f'cat {path} {off} {min(MAX_CHUNK, size - off)}')
                n, _, b64 = reply.partition(' ')
                data = base64.b64decode(b64)
                if int(n) != len(data) or not data:
                    raise RuntimeError('short read')
                f.write(data)
                off += len(data)
        return size

    def remote_crc(self, path):
        reply = self.req(f'crc {path}')
        return dict(x.split('=') for x in reply.split())

    def put(self, local, path, progress=None, resume=True):
        data = Path(local).read_bytes()
        crc = f'{zlib.crc32(data) & 0xffffffff:08x}'
        try:  # skip identical files
            info = self.remote_crc(path)
            if info['crc'] == crc and int(info['size']) == len(data):
                return 'same'
        except RuntimeError:
            pass
        off = 0
        while off < len(data) or off == 0:
            prefix_len = len(f'{self.c.request_id + 1} fs put {path} {off} ')
            room = (MAX_LINE - prefix_len - 2) // 4 * 3
            n = max(0, min(MAX_CHUNK, room, len(data) - off))
            if n <= 0 and len(data):
                raise RuntimeError('path too long')
            # A request line cut short by a firmware stall can still decode as a valid shorter chunk; the reply
            # names the offset actually reached, so anything but the expected end means resend this chunk.
            for attempt in range(8):
                reached = self.req(f'put {path} {off} {base64.b64encode(data[off:off + n]).decode()}')
                if str(reached).strip() == str(off + n):
                    break
            else:
                raise RuntimeError(f'put {path} at {off}: firmware kept reporting {reached!r}')
            off += n
            if progress:
                progress(off, len(data))
            if off >= len(data):
                break
        self.req('close')
        info = self.remote_crc(path)
        if info['crc'] != crc or int(info['size']) != len(data):
            raise RuntimeError(f'verify failed for {path}: {info} != {crc}/{len(data)}')
        return 'sent'

    def push(self, local_dir, remote_dir, out=print):
        base = Path(local_dir)
        made = set()
        total = sent = same = 0
        started = time.monotonic()
        for p in sorted(base.rglob('*')):
            if not p.is_file():
                continue
            rel = p.relative_to(base).as_posix()
            remote = remote_dir.rstrip('/') + '/' + rel
            parent = remote.rsplit('/', 1)[0] or '/'
            if parent not in made:
                self.mkdir(parent)
                made.add(parent)
            result = self.put(p, remote)
            total += 1
            sent += result == 'sent'
            same += result == 'same'
            out(f'{result:4} {remote}')
        out(json.dumps({'files': total, 'sent': sent, 'unchanged': same, 'seconds': round(time.monotonic() - started, 1)}))


def run(sh, argv, out=print):
    op, rest = argv[0], argv[1:]
    if op == 'ls':
        sh.ls(rest[0] if rest else '/', out)
    elif op == 'stat':
        out(sh.req('stat ' + rest[0]))
    elif op == 'df':
        out(sh.req('df'))
    elif op == 'cat':
        tmp = Path(os.environ.get('TMPDIR', '/tmp')) / f'.sdcat-{os.getpid()}'
        sh.get(rest[0], tmp)
        out(tmp.read_text(errors='replace'))
        tmp.unlink()
    elif op == 'get':
        out(f'{sh.get(rest[0], rest[1])} bytes')
    elif op == 'put':
        out(sh.put(rest[0], rest[1], progress=lambda a, b: print(f'\r{a}/{b}', end='', file=sys.stderr, flush=True)))
    elif op == 'push':
        sh.push(rest[0], rest[1], out)
    elif op in ('rm', 'rmdir', 'mkdir', 'crc'):
        out(sh.req(f'{op} {rest[0]}'))
    elif op == 'mv':
        out(sh.req(f'mv {rest[0]} {rest[1]}'))
    elif op == 'ota':
        path, digest = rest[0], rest[1] if len(rest) > 1 else None
        if digest is None:
            raise SystemExit('ota needs PATH and the image SHA-256')
        out(sh.req(f'ota {path} {digest}'))
    elif op in ('ota-status', 'ota-reboot'):
        out(sh.req(op))
    else:
        raise SystemExit(f'unknown command {op}')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--port', required=True)
    ap.add_argument('--baud', type=int, default=460800)
    ap.add_argument('--timeout', type=float, default=4)
    ap.add_argument('words', nargs='+')
    args = ap.parse_args()
    client = Client(args.port, args.timeout, baudrate=args.baud)
    try:
        client.request('hello')
        sh = Shell(client)
        if args.words[0] == 'shell':
            while True:
                try:
                    line = input('sd> ')
                except EOFError:
                    break
                if not line.strip():
                    continue
                if line.strip() in ('exit', 'quit'):
                    break
                try:
                    run(sh, shlex.split(line))
                except (RuntimeError, OSError, IndexError, SystemExit) as e:
                    print('error:', e)
        else:
            run(sh, args.words)
    finally:
        client.close()


if __name__ == '__main__':
    main()
