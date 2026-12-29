#!/usr/bin/env python3
"""Linux-like file shell for the ESP32's SD card over the framed debug console (UART or USB).

One-shot commands: ls, stat, df, cat, get, put, push (directory tree), rm, rmdir, mkdir, mv, crc, ota,
ota-status, ota-reboot, shell (interactive prompt with the same commands plus 'help' and 'exit').
Transfers are stop-and-wait (the firmware accepts one request line per scheduler turn), retry lost
chunk replies, and are verified with a CRC32 of the stored file. Paths on the card are absolute and contain no spaces.
"""
import argparse, base64, codecs, io, json, os, re, shlex, sys, tempfile, time, zlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from debug_client import BMP_CHUNK_BYTES, Client  # noqa: E402

MAX_LINE = 256
MAX_CHUNK = 180
# Bound local buffering independently of the serial protocol's frame sizes.
# The buffered stream still combines many frames into one local file access.
FILE_BUFFER_BYTES = 64 * 1024


def _push_plan(base, remote_dir):
    """Check all card names, aliases and local file types before changing the card."""
    if base.is_symlink() or not base.is_dir():
        raise ValueError(f'not an ordinary directory: {base}')
    pending = [base]
    files = []
    while pending:
        parent = pending.pop()
        seen = set()
        with os.scandir(parent) as entries:
            for entry in entries:
                path = Path(entry.path)
                relative = path.relative_to(base).as_posix()
                remote = remote_dir.rstrip('/') + '/' + relative
                if (len(remote) > 120 or not re.fullmatch(r'/[A-Za-z0-9._+~-]+(?:/[A-Za-z0-9._+~-]+)*', remote)
                        or any(name in ('.', '..') for name in remote.split('/'))):
                    raise ValueError(f'unsupported card path: {remote}')
                if entry.name.lower() in seen:
                    raise ValueError(f'case collision on card: {remote}')
                seen.add(entry.name.lower())
                if entry.is_dir(follow_symlinks=False):
                    pending.append(path)
                elif entry.is_file(follow_symlinks=False):
                    files.append((path, remote))
                else:
                    raise ValueError(f'unsupported local entry: {path}')
    return sorted(files)


def _checksum(source):
    checksum = 0
    buffer = memoryview(bytearray(FILE_BUFFER_BYTES))
    while length := source.readinto(buffer):
        checksum = zlib.crc32(buffer[:length], checksum)
    return checksum


class Shell:
    def __init__(self, client):
        self.c = client
        self.read_limit = BMP_CHUNK_BYTES

    FAST_TIMEOUT = 1.5
    SLOW_TIMEOUT = 30.0
    IDEMPOTENT = ('ls', 'stat', 'df', 'cat', 'put', 'crc', 'close', 'mkdir', 'ota-status')

    def req(self, text, attempts=30):
        """One request line. A lost reply (the firmware drops a half-received line after a scheduler stall of
        more than two seconds) is retried for operations that are safe to repeat; others raise."""
        op = text.partition(' ')[0]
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
        total = None
        while True:
            reply = self.req(f'ls {path} {start}' if start else f'ls {path}')
            header, _, items = reply.partition(' ')
            if not header.startswith('total=') or not header[6:].isdecimal():
                raise RuntimeError('invalid directory listing')
            count = int(header[6:])
            if total is not None and count != total:
                raise RuntimeError('directory changed during listing')
            total = count
            end = total
            field, _, tail = items.partition(' ')
            if field.startswith('next=') and field[5:].isdecimal():
                end = int(field[5:])
                items = tail
                if not start < end < total:
                    raise RuntimeError(f'invalid directory cursor at entry {start}')
            # Validate the page before printing it or requesting the next one.
            if items.count(';') != end - start or (items and not items.endswith(';')):
                raise RuntimeError(f'incomplete directory page at entry {start}')
            rows = []
            for item in items.split(';')[:-1]:
                fields = item.rsplit(':', 3)
                if len(fields) != 4 or not fields[0] or fields[1] not in ('d', 'f') or not fields[2].isdecimal():
                    raise RuntimeError('invalid directory entry')
                name, kind, size, _mtime = fields
                rows.append(f'{"d" if kind == "d" else "-"} {size:>10} {name}{"/" if kind == "d" else ""}')
            for row in rows:
                out(row)
            if end == total:
                return
            start = end

    def mkdir(self, path):
        self.req(f'mkdir {path}')

    def read_chunks(self, path):
        """Read one file, keeping each response within the console BMP reply budget."""
        stamp = self.req(f'stat {path}')
        fields = stamp.split()
        if len(fields) < 2 or fields[0] != 'f' or not fields[1].isdecimal():
            raise RuntimeError(f'not a file or invalid stat reply for {path}')
        size = int(fields[1])
        offset = 0
        while offset < size:
            count = min(self.read_limit, size - offset)
            try:
                reply = self.req(f'cat {path} {offset} {count}')
            except RuntimeError as error:
                # Older shells reject the larger read before accessing the file.
                if str(error) != 'syntax' or count <= MAX_CHUNK:
                    raise
                self.read_limit = MAX_CHUNK
                continue
            length, _, encoded = reply.partition(' ')
            try:
                data = base64.b64decode(encoded, validate=True)
            except ValueError as error:
                raise RuntimeError(f'invalid file data at {offset}') from error
            if length != str(len(data)) or not 0 < len(data) <= count:
                raise RuntimeError(f'invalid read length at {offset}')
            yield data
            offset += len(data)
        if size > self.read_limit and self.req(f'stat {path}') != stamp:
            raise RuntimeError(f'file changed during download: {path}')

    def get(self, path, local):
        """Publish the complete download by rename, leaving prior bytes intact on failure."""
        target = Path(local)
        if target.is_symlink() or (target.exists() and not target.is_file()):
            raise RuntimeError(f'expected an ordinary destination file: {target}')
        with tempfile.NamedTemporaryFile(dir=target.parent, delete=False, buffering=FILE_BUFFER_BYTES) as output:
            temporary = Path(output.name)
            try:
                for chunk in self.read_chunks(path):
                    output.write(chunk)
                size = output.tell()
                output.close()
                if target.exists():
                    temporary.chmod(target.stat().st_mode & 0o777)
                temporary.replace(target)
            finally:
                temporary.unlink(missing_ok=True)
        return size

    def remote_crc(self, path):
        fields = self.req(f'crc {path}').split()
        if len(fields) != 2 or not fields[0].startswith('crc=') or not fields[1].startswith('size='):
            raise RuntimeError('invalid card checksum reply')
        crc, size = fields[0][4:], fields[1][5:]
        if len(crc) != 8 or any(c not in '0123456789abcdef' for c in crc) or not size.isdecimal():
            raise RuntimeError('invalid card checksum reply')
        return {'crc': crc, 'size': size}

    def put(self, local, path, progress=None, resume=True):
        """Stream a checked upload. Reuse an identical file, never resume a stale offset."""
        with Path(local).open('rb', buffering=FILE_BUFFER_BYTES) as source:
            checksum = _checksum(source)
            size = source.tell()
            expected = {'crc': f'{checksum:08x}', 'size': str(size)}
            try:
                if self.remote_crc(path) == expected:
                    return 'same'
            except RuntimeError as error:
                if str(error) != 'missing':
                    raise
            source.seek(0)
            self._send_file(source, path, size, checksum, progress)
        self.req('close')
        info = self.remote_crc(path)
        if info != expected:
            raise RuntimeError(f'verify failed for {path}: {info} != {expected}')
        return 'sent'

    def _send_file(self, source, path, size, checksum, progress):
        offset = 0
        while True:
            # Leave room for request IDs to grow on a retry at a decimal boundary.
            guard = f'@{size}:{checksum} ' if offset == 0 else ''
            prefix = f'put {path} {offset} '
            room = MAX_LINE - len(f'{self.c.request_id + 240} fs {prefix}{guard}')
            count = min(MAX_CHUNK, room // 4 * 3, size - offset)
            if count <= 0 and size:
                raise RuntimeError('path too long')
            data = source.read(count)
            if len(data) != count:
                raise RuntimeError('upload source shortened')
            encoded = base64.b64encode(data).decode() if data else '-'
            end = offset + count
            for attempt in range(8):
                try:
                    reached = self.req(prefix + guard + encoded)
                except RuntimeError as error:
                    if not guard or str(error) != 'syntax' or not size:
                        raise
                    # Old firmware rejects the six-token form before opening a file.
                    # Retain the old immutable snapshot guarantee on that path.
                    source.seek(0)
                    snapshot = source.read(size + 1)
                    if len(snapshot) != size or zlib.crc32(snapshot) != checksum:
                        raise RuntimeError('upload source changed') from error
                    source = io.BytesIO(snapshot)
                    source.seek(count)
                    guard = ''
                    continue
                if reached.strip() == str(end):
                    break
            else:
                raise RuntimeError(f'put {path} at {offset}: unexpected offset from firmware')
            offset = end
            if progress:
                progress(offset, size)
            if offset == size:
                return

    def push(self, local_dir, remote_dir, out=print):
        base = Path(local_dir)
        made = set()
        total = sent = same = 0
        started = time.monotonic()
        for p, remote in _push_plan(base, remote_dir):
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
        chunks = sh.read_chunks(rest[0])
        if out is print:
            decoder = codecs.getincrementaldecoder('utf-8')(errors='replace')
            for chunk in chunks:
                print(decoder.decode(chunk), end='')
            print(decoder.decode(b'', final=True))
        else:
            out(b''.join(chunks).decode(errors='replace'))
    elif op == 'get':
        out(f'{sh.get(rest[0], rest[1])} bytes')
    elif op == 'put':
        last_report = 0.0
        def report(sent, total):
            nonlocal last_report
            now = time.monotonic()
            if sent == total or now - last_report >= 0.2:
                print(f'\r{sent}/{total}', end='\n' if sent == total else '', file=sys.stderr, flush=True)
                last_report = now
        out(sh.put(rest[0], rest[1], progress=report))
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
                except (RuntimeError, ValueError, OSError, IndexError, SystemExit) as e:
                    print('error:', e)
        else:
            run(sh, args.words)
    finally:
        client.close()


if __name__ == '__main__':
    main()
