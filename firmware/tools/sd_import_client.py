"""Bounded serial import operations; uncertain outcomes are never replayed."""
import time
import base64
import importlib.util
import hashlib
import secrets
import re
import argparse
import json
import os
import stat
from pathlib import Path

_spec = importlib.util.spec_from_file_location('sd_content_staging', Path(__file__).with_name('build_sd_content.py'))
_staging = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_staging)


_TOKEN = re.compile(r'[!-~]+')
_RESULT = re.compile(r'[a-z0-9_]+')


class UploadOutcomeUnknown(RuntimeError):
    """The device may have acted; do not repeat the operation automatically."""


class UploadRejected(RuntimeError):
    def __init__(self, code):
        super().__init__(code)
        self.code = code


class UploadSession:
    def __init__(self, link, transfer, *, timeout=60, poll_delay=0.05):
        if not isinstance(transfer, int) or not 0 < transfer < 2**64:
            raise ValueError('transfer must be a nonzero 64-bit integer')
        if timeout <= 0 or poll_delay < 0:
            raise ValueError('invalid timeout or poll delay')
        self.link = link
        self.transfer = transfer
        self.timeout = timeout
        self.poll_delay = poll_delay
        self.sequence = 0
        self.unknown = False

    def enable(self):
        if self.unknown:
            raise UploadOutcomeUnknown('previous operation outcome is unknown')
        if self.link.request('sd-import enable', deadline=time.monotonic() + self.timeout) != 'enabled':
            raise UploadRejected('enable_failed')

    def state(self):
        """Read volatile session watermarks; these do not survive a device reboot."""
        reply = self.link.request('sd-import state', deadline=time.monotonic() + self.timeout)
        match = re.fullmatch(r'last=([0-9]{1,20}) active=([0-9]{1,20})', reply)
        if not match:
            raise ValueError('invalid import state response')
        last, active = (int(value) for value in match.groups())
        if last >= 2**64 or active >= 2**64 or (active and active <= last):
            raise ValueError('invalid import state identities')
        return last, active

    def mutate(self, operation, *arguments):
        if self.unknown:
            raise UploadOutcomeUnknown('previous operation outcome is unknown')
        if operation not in ('begin', 'path-begin', 'path-fragment', 'chunk', 'font-begin', 'font-chunk', 'publish', 'abort'):
            raise ValueError('invalid import operation')
        tokens = (operation, *(str(value) for value in arguments))
        if any(not _TOKEN.fullmatch(value) for value in tokens):
            raise ValueError('invalid import argument')
        self.sequence += 1
        identity = f'{self.transfer} {self.sequence}'
        deadline = time.monotonic() + self.timeout
        try:
            reply = self.link.request(f'sd-import {operation} {identity}' + ''.join(' ' + value for value in tokens[1:]), deadline=deadline)
            result = self._finish(identity, reply, deadline)
        except Exception as error:
            self.unknown = True
            raise UploadOutcomeUnknown('import operation or acknowledgement outcome is unknown') from error
        if result != 'ok':
            raise UploadRejected(result)

    def resolve_unknown(self):
        """Query the retained result on the same device session; never resend the mutation."""
        if not self.unknown:
            raise ValueError('no unknown operation to resolve')
        identity = f'{self.transfer} {self.sequence}'
        deadline = time.monotonic() + self.timeout
        try:
            reply = self.link.request(f'sd-import status {identity}', deadline=deadline)
            result = self._finish(identity, reply, deadline)
        except Exception as error:
            raise UploadOutcomeUnknown('import result or acknowledgement remains unknown') from error
        self.unknown = False
        if result != 'ok':
            raise UploadRejected(result)

    def _finish(self, identity, reply, deadline):
        queried = False
        while reply == 'pending':
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise TimeoutError('import operation deadline expired')
            if queried and self.poll_delay:
                time.sleep(min(self.poll_delay, remaining))
                if time.monotonic() >= deadline:
                    raise TimeoutError('import operation deadline expired')
            reply = self.link.request(f'sd-import status {identity}', deadline=deadline)
            queried = True
        if not reply.startswith('complete result='):
            raise RuntimeError('unrecognized import operation response')
        result = reply[len('complete result='):]
        if not _RESULT.fullmatch(result):
            raise RuntimeError('invalid import operation result')
        if self.link.request(f'sd-import ack {identity}', deadline=deadline) != 'acknowledged':
            raise RuntimeError('import acknowledgement not confirmed')
        return result


FOLDER_PATTERN = re.compile(r'[a-z][a-z0-9_-]{0,47}')
MAX_FOLDER_FILES = 512
MAX_FOLDER_BYTES = 64 * 1024 * 1024


def _valid_member(relative):
    parts = relative.split('/')
    return (len(relative.encode('utf-8')) <= 512 and
            all(part not in ('', '.', '..') and not part.startswith('.') and not part.endswith((' ', '.')) and
                all(32 <= ord(c) < 127 and c not in '\\:*?"<>|' for c in part) for part in parts))


def _inventory(source):
    """Check folder limits and card names before allocating any file bodies."""
    pending = [(source, '')]
    files = {}
    total = 0
    while pending:
        directory, prefix = pending.pop()
        names = set()
        with os.scandir(directory) as entries:
            for entry in entries:
                if entry.name.startswith('.'):
                    continue
                relative = prefix + entry.name
                if entry.is_symlink():
                    raise ValueError(f'{entry.path} is a symbolic link')
                if not _valid_member(relative):
                    raise ValueError(f'unsupported member {relative!r}')
                folded = entry.name.lower()  # _valid_member accepts ASCII only.
                if folded in names:
                    raise ValueError(f'case collision in {relative!r}')
                names.add(folded)
                if entry.is_dir(follow_symlinks=False):
                    pending.append((entry.path, relative + '/'))
                    continue
                info = entry.stat(follow_symlinks=False)
                if not stat.S_ISREG(info.st_mode):
                    raise ValueError(f'unsupported member {relative!r}')
                total += info.st_size
                if len(files) >= MAX_FOLDER_FILES or total > MAX_FOLDER_BYTES:
                    raise ValueError(f'{source} exceeds {MAX_FOLDER_FILES} files or {MAX_FOLDER_BYTES} bytes')
                files[relative] = info
    return files, total


def prepare_folder(folder, source, *, pool=None):
    """Read one interface folder (or the shared library) completely before anything is sent.

    Returns (folder, {relative path: bytes}, total bytes). Interface folders need package.yaml
    and interface.yaml; the firmware checks their content again before publishing."""
    if not isinstance(folder, str) or not FOLDER_PATTERN.fullmatch(folder):
        raise ValueError(f'invalid folder name {folder!r}: [a-z][a-z0-9_-]{{0,47}}')
    source = Path(source)
    if source.is_symlink() or not source.is_dir():
        raise ValueError(f'{source} must be a non-symlink directory')
    files, total = _inventory(source)
    if folder != 'shared':
        for required in ('package.yaml', 'interface.yaml'):
            if required not in files:
                raise ValueError(f'{source} has no {required}')
    members = {}
    # Preserve component-wise Path ordering even for siblings such as a/ and a.yaml.
    for relative in sorted(files, key=lambda name: name.split('/')):
        data = _staging.content_tree.read_snapshot(source / relative, files[relative])
        members[relative] = data if pool is None else pool.setdefault(data, data)
    return folder, members, total


def upload_folder(session, folder, source, *, chunk_size=72):
    """Upload a local folder as data/screens/src/<folder>; publish replaces any existing copy."""
    if type(chunk_size) is not int or not 1 <= chunk_size <= 72:
        raise ValueError('chunk size must be between 1 and 72 bytes')
    return _upload_folder(session, prepare_folder(folder, source), chunk_size=chunk_size)


def _base64_fragment(data):
    return '@' + base64.b64encode(data).decode('ascii')


def _payload_size(payload):
    if payload == '-':
        return 0
    if payload.startswith('@'):
        return (len(payload) - 1) // 4 * 3 - (len(payload) - len(payload.rstrip('=')))
    return len(payload) // 2


def _upload_folder(session, prepared, *, chunk_size=72, encode=bytes.hex):
    folder, members, total = prepared
    try:
        session.mutate('begin', folder, str(total))
        for path, data in members.items():
            encoded = path.encode('utf-8')
            session.mutate('path-begin', str(len(encoded)))
            for offset in range(0, len(encoded), chunk_size):
                session.mutate('path-fragment', str(offset), encode(encoded[offset:offset + chunk_size]))
            if not data:
                session.mutate('chunk', '0', '1', '-')
            for offset in range(0, len(data), chunk_size):
                chunk = data[offset:offset + chunk_size]
                session.mutate('chunk', str(offset), '1' if offset + len(chunk) == len(data) else '0', encode(chunk))
        session.mutate('publish')
    except UploadOutcomeUnknown as error:
        failure = UploadOutcomeUnknown(f'{error}; interface folder={folder}')
        failure.folder = folder
        raise failure from error
    except UploadRejected as error:
        failure = UploadRejected(error.code)
        failure.folder = folder
        failure.args = (f'{error}; interface folder={folder}',)
        raise failure from error
    return folder


def upload_font(session, source, size, *, staging_id=None):
    """Validate a font, send it once, and report that a restart is required."""
    source = Path(source)
    if type(size) is not int or size not in _staging.REQUIRED_FONT_SIZES or source.is_symlink() or not source.is_file():
        raise ValueError('invalid font size or source')
    data = _staging.validate_font_tables(source, size)
    return _upload_font_bytes(session, data, size, staging_id=staging_id)


def _upload_font_bytes(session, data, size, *, staging_id=None):
    if staging_id is None:
        staging_id = secrets.token_hex(16)
    if not isinstance(staging_id, str) or len(staging_id) != 32 or any(c not in '0123456789abcdef' for c in staging_id):
        raise ValueError('invalid font staging identity')
    digest = hashlib.sha256(data).hexdigest()
    try:
        session.mutate('font-begin', str(size), str(len(data)), digest, staging_id)
        for offset in range(0, len(data), 72):
            session.mutate('font-chunk', str(offset), data[offset:offset + 72].hex())
        session.mutate('publish')
    except UploadOutcomeUnknown as error:
        # The card may contain this staging file even if the reply was lost.
        failure = UploadOutcomeUnknown(f'{error}; font staging identity={staging_id}')
        failure.staging_id = staging_id
        raise failure from error
    except UploadRejected as error:
        # A failed write can still have created or partially filled the file.
        failure = UploadRejected(error.code)
        failure.staging_id = staging_id
        failure.args = (f'{error}; font staging identity={staging_id}',)
        raise failure from error
    return {'sha256': digest, 'restart_required': True}


class ImportJournal:
    """Create-only host evidence; never a device restart or replay authority."""
    def __init__(self, path):
        descriptor = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600)
        self.stream = os.fdopen(descriptor, 'w', encoding='utf-8')

    def record(self, kind, **fields):
        self.stream.write(json.dumps({'type': kind, **fields}) + '\n')
        self.stream.flush()
        os.fsync(self.stream.fileno())

    def close(self):
        self.stream.close()


class JournaledSession(UploadSession):
    def __init__(self, link, transfer, journal, on_complete=None, **options):
        super().__init__(link, transfer, **options)
        self.journal = journal
        self.on_complete = on_complete

    def mutate(self, operation, *arguments):
        if self.unknown:
            raise UploadOutcomeUnknown('previous operation outcome is unknown')
        identity = {'transfer': self.transfer, 'sequence': self.sequence + 1, 'operation': operation}
        if operation == 'begin': identity['folder'] = arguments[0]
        if operation == 'font-begin': identity['staging_id'] = arguments[3]
        self.journal.record('intent', **identity)
        try:
            super().mutate(operation, *arguments)
        except UploadOutcomeUnknown:
            try: self.journal.record('unknown', **identity)
            except OSError: pass  # The durable intent still identifies the uncertain operation.
            raise
        except UploadRejected as error:
            self.journal.record('rejected', code=error.code, **identity)
            raise
        try:
            self.journal.record('complete', **identity)
        except OSError as error:
            self.unknown = True
            raise UploadOutcomeUnknown('device completed operation but host journal write failed') from error
        if self.on_complete:
            self.on_complete(operation, arguments, self.transfer)


def main(argv=None, *, connector=None):
    parser = argparse.ArgumentParser(description='Serial SD uploads of interface folders and fonts; no selection change, reboot, blind retries or automatic abort.')
    parser.add_argument('--port', required=True, help='Exact stable serial path, preferably /dev/serial/by-id/...')
    parser.add_argument('--baud', type=int, choices=(115200, 460800), default=115200,
                        help='Match the firmware debug UART rate; nominal for native USB')
    parser.add_argument('--timeout', type=float, default=60, help='Seconds per import operation')
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('state', help='Read session-local last and active transfer IDs')
    status = commands.add_parser('status', help='Read a retained operation without acknowledgement or replay')
    status.add_argument('--transfer', type=int, required=True)
    status.add_argument('--sequence', type=int, required=True)
    upload = commands.add_parser('upload', help='Publish interface folders and/or all nine fonts; never change selection')
    upload.add_argument('--folder', action='append', default=[], metavar='NAME=DIR',
                        help='Upload DIR as data/screens/src/NAME (NAME "shared" is the shared library); repeatable')
    upload.add_argument('--staged-root', type=Path, help='Tree produced by build_sd_content.py: every data/screens/src/* folder and data/fonts')
    upload.add_argument('--fonts', type=Path, help='Directory containing all nine generated Montserrat binaries')
    upload.add_argument('--transfer-base', type=int, required=True, help='Fresh explicit first ID; must exceed this session watermark')
    upload.add_argument('--journal', type=Path, required=True, help='New JSONL file; existing files are never replaced')
    args = parser.parse_args(argv)
    link = journal = session = None
    def emit(event_type, **fields):
        print(json.dumps({'type': event_type, **fields}), flush=True)
    try:
        if not 0 < args.timeout < float('inf'):
            raise ValueError('timeout must be finite and positive')
        if args.command == 'status' and not all(0 < number < 2**64 for number in (args.transfer, args.sequence)):
            raise ValueError('transfer and sequence must be nonzero 64-bit integers')
        packages = []
        fonts = []
        if args.command == 'upload':
            folders = []
            for item in args.folder:
                name, separator, directory = item.partition('=')
                if not separator or not directory: raise ValueError('--folder takes NAME=DIR')
                folders.append((name, Path(directory)))
            font_root = args.fonts
            if args.staged_root:
                if args.staged_root.is_symlink() or not args.staged_root.is_dir():
                    raise ValueError('staged root must be a non-symlink directory')
                sources = _staging.safe_member(args.staged_root, 'data/screens/src')
                if not sources.is_dir(): raise ValueError('staged root has no data/screens/src')
                folders.extend((entry.name, entry) for entry in sorted(sources.iterdir())
                               if entry.is_dir() and not entry.name.startswith('.'))
                if font_root is not None: raise ValueError('use --fonts or --staged-root, not both')
                font_root = _staging.safe_member(args.staged_root, 'data/fonts')
                if not font_root.is_dir(): font_root = None
            if len(folders) > 65: raise ValueError('at most 64 interface folders plus shared are supported')
            if len({name for name, _ in folders}) != len(folders): raise ValueError('a folder name is given twice')
            # Repeated assets share immutable bytes only within this upload.
            pool = {} if len(folders) > 1 else None
            for name, directory in folders:
                packages.append((directory, prepare_folder(name, directory, pool=pool)))
            del pool
            if font_root:
                if font_root.is_symlink() or not font_root.is_dir(): raise ValueError('invalid font directory')
                for size in _staging.REQUIRED_FONT_SIZES:
                    path = font_root / f'montserrat-{size}.bin'
                    if path.is_symlink() or not path.is_file():
                        raise ValueError('font must be a non-symlink regular file')
                    data = _staging.validate_font_tables(path, size)
                    fonts.append((path, size, data))
            count = len(packages) + len(fonts)
            if not count or not 0 < args.transfer_base < 2**64 or args.transfer_base + count > 2**64:
                raise ValueError('provide folders or nine fonts and enough nonzero 64-bit transfer IDs')
            journal = ImportJournal(args.journal)
            journal.record('session', port=args.port, baudrate=args.baud, transfer_base=args.transfer_base, transfers=count,
                           session_local=True, restart_safe_allocation=False)
        if connector is None:
            from debug_client import Client
            connector = Client
        link = connector(args.port, args.timeout, baudrate=args.baud)
        hello = link.request('hello')
        emit('progress', operation='connected', port=args.port, baudrate=args.baud, hello=hello)
        session = UploadSession(link, args.transfer if args.command == 'status' else 1, timeout=args.timeout)
        session.enable()
        if args.command == 'status':
            reply = link.request(f'sd-import status {args.transfer} {args.sequence}')
            if reply != 'pending' and not re.fullmatch(r'complete result=[a-z0-9_]+', reply):
                raise ValueError('invalid retained import result')
            emit('result', transfer=args.transfer, sequence=args.sequence, reply=reply, session_local=True)
            return 0
        last, active = session.state()
        if args.command == 'state':
            emit('result', last=last, active=active, session_local=True)
            return 0
        if active: raise UploadRejected('active_transfer')
        if args.transfer_base <= last: raise UploadRejected('reused_transfer')
        total_bytes = sum(prepared[2] for _, prepared in packages) + sum(len(data) for _, _, data in fonts)
        progress = {'completed_bytes': 0, 'completed_mutations': 0, 'completed_files': 0}
        reported_at = time.monotonic()
        def report(operation, arguments, identity):
            nonlocal reported_at
            progress['completed_mutations'] += 1
            if operation in ('chunk', 'font-chunk'):
                payload = arguments[2] if operation == 'chunk' else arguments[1]
                progress['completed_bytes'] += _payload_size(payload)
            file_complete = operation == 'chunk' and arguments[1] == '1'
            if file_complete: progress['completed_files'] += 1
            if file_complete or progress['completed_mutations'] % 1000 == 0 or time.monotonic() - reported_at >= 5:
                emit('progress', operation='upload', transfer=identity, total_bytes=total_bytes, **progress)
                reported_at = time.monotonic()
        emit('progress', operation='upload', total_bytes=total_bytes, **progress)
        transfer = args.transfer_base
        for directory, prepared in packages:
            folder, _, total = prepared
            journal.record('folder', transfer=transfer, source=str(directory), folder=folder, bytes=total)
            session = JournaledSession(link, transfer, journal, on_complete=report, timeout=args.timeout)
            # Negotiate before the first mutation. Never retry a rejected or
            # uncertain write with another encoding.
            if 'folder_b64=108' in hello.split():
                _upload_folder(session, prepared, chunk_size=108, encode=_base64_fragment)
            else:
                _upload_folder(session, prepared)
            emit('artifact', kind='folder', transfer=transfer, folder=folder, path=f'data/screens/src/{folder}', bytes=total,
                 activated=False)
            transfer += 1
        for path, size, data in fonts:
            staging_id = secrets.token_hex(16)
            digest = hashlib.sha256(data).hexdigest()
            journal.record('font', transfer=transfer, source=str(path), size=size, sha256=digest, staging_id=staging_id)
            session = JournaledSession(link, transfer, journal, on_complete=report, timeout=args.timeout)
            result = _upload_font_bytes(session, data, size, staging_id=staging_id)
            emit('artifact', kind='font', transfer=transfer, size=size, **result)
            transfer += 1
        journal.record('summary', published=count, activated=False, restart_required=bool(fonts))
        emit('summary', published=count, activated=False, restart_required=bool(fonts), journal=str(args.journal),
             session_local=True, total_bytes=total_bytes, **progress)
        return 0
    except (OSError, ValueError, RuntimeError, TimeoutError) as error:
        unknown = isinstance(error, UploadOutcomeUnknown) or (session is not None and session.unknown)
        fields = {'code': 'outcome_unknown' if unknown else getattr(error, 'code', 'failed'), 'message': str(error)}
        if session is not None and session.sequence:
            fields.update(transfer=session.transfer, sequence=session.sequence)
        for name in ('folder', 'staging_id'):
            if hasattr(error, name): fields[name] = getattr(error, name)
        emit('error', **fields)
        return 3 if unknown else 2
    finally:
        if link is not None: link.close()
        if journal is not None: journal.close()


if __name__ == '__main__':
    raise SystemExit(main())
