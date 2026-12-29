"""Measure serial client work with a synthetic card. Never opens a device.

Run once per process, pointing --tools at the firmware/tools snapshot under
test. Compare request counts, CPU time and traced Python allocations separately.
Results include the simulated peer's work and exclude serial and device delays.
"""
import argparse
import base64
import hashlib
import inspect
import json
from pathlib import Path
import sys
import tempfile
import time
import tracemalloc
import zlib


def emit(operation, **fields):
    print(json.dumps(dict(type='result', operation=operation, **fields)), flush=True)


class Card:
    def __init__(self, content):
        self.content = content
        self.request_id = 100000
        self.checksum = zlib.crc32(content)
        self.received = 0
        self.crc = 0
        self.closed = False
        self.guarded = False

    def request(self, command):
        self.request_id += 1
        assert len(f'{self.request_id} {command}') <= 256
        prefix, operation, *fields = command.split()
        assert prefix == 'fs'
        if operation == 'close':
            assert self.received == len(self.content) and self.crc == self.checksum
            self.closed = True
            return ''
        path, *args = fields
        assert path == '/data'
        if operation == 'stat':
            return f'f {len(self.content)} 0'
        if operation == 'crc':
            if not self.closed:
                raise RuntimeError('missing')
            return f'crc={self.crc:08x} size={self.received}'
        if operation == 'cat':
            offset, length = map(int, args[:2])
            chunk = self.content[offset:offset + length]
            return f'{len(chunk)} ' + base64.b64encode(chunk).decode()
        assert operation == 'put' and not self.closed and int(args[0]) == self.received
        if args[1].startswith('@'):
            assert self.received == 0 and args[1] == f'@{len(self.content)}:{self.checksum}'
            self.guarded = True
        chunk = base64.b64decode(args[-1], validate=True)
        assert self.content.startswith(chunk, self.received) and chunk
        self.received += len(chunk)
        self.crc = zlib.crc32(chunk, self.crc)
        return str(self.received)


def measure(operation, action, *, trace=True):
    if trace:
        tracemalloc.start()
    start = time.process_time_ns()
    try:
        result = action()
        metrics = {'cpu_ns': time.process_time_ns() - start}
        if trace:
            metrics['peak_bytes'] = tracemalloc.get_traced_memory()[1]
    finally:
        if trace:
            tracemalloc.stop()
    emit(operation, **metrics)
    return result


def compare_directories(staging, root):
    staged, card = root / 'staged', root / 'card'
    for folder in (staged, card):
        for index in range(12):
            package = folder / 'data/screens/src' / f'family{index}'
            package.mkdir(parents=True)
            for number in range(16):
                (package / f'{number}.yaml').write_bytes(b'id: fixture\n' * 64)
            (package / 'icon.bin').write_bytes(bytes(range(256)) * 1024)
    def compare():
        counts = {}
        for record in staging.iter_card_comparison(staged, card):
            status = record['status']
            counts[status] = counts.get(status, 0) + 1
        return counts
    counts = measure('compare_card', compare)
    assert counts == {'identical': 204}
    emit('compared', **counts)
    return staged / 'data/screens/src'


def prepare_packages(client, packages):
    pool_supported = 'pool' in inspect.signature(client.prepare_folder).parameters
    def prepare():
        options = {'pool': {}} if pool_supported else {}
        return [client.prepare_folder('shared', folder, **options) for folder in sorted(packages.iterdir())]
    prepared = measure('prepare_folders', prepare)
    for _, members, size in prepared:
        assert len(members) == 17 and size == sum(map(len, members.values()))
        assert members['icon.bin'] == bytes(range(256)) * 1024
    emit('folders', files=sum(len(m) for _, m, _ in prepared), bytes=sum(n for _, _, n in prepared))


def replay(client, data):
    class Session:
        chunks = 0
        received = 0

        def mutate(self, operation, *args):
            if operation == 'chunk':
                offset, last, payload = args
                content = (base64.b64decode(payload[1:], validate=True)
                           if payload.startswith('@') else bytes.fromhex(payload))
                assert int(offset) == self.received and data.startswith(content, self.received)
                self.received += len(content)
                assert (last == '1') == (self.received == len(data))
                self.chunks += 1
    receiver = Session()
    options = {}
    if hasattr(client, '_base64_fragment'):
        options = {'encode': client._base64_fragment, 'chunk_size': 108}
    client._upload_folder(receiver, ('shared', {'data': data}, len(data)), **options)
    assert receiver.received == len(data)
    emit('folder_data', bytes=receiver.received, chunks=receiver.chunks)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tools', type=Path, default=Path(__file__).resolve().parents[2] / 'tools')
    parser.add_argument('--scratch', type=Path, required=True, help='existing temporary workspace')
    args = parser.parse_args()
    if not __debug__:
        parser.error('assertions are required')
    sys.path.insert(0, str(args.tools.resolve(strict=True)))
    import debug_client
    import sd_import_client
    import sd_shell_client
    emit('sources', sha256={name: hashlib.sha256((args.tools / name).read_bytes()).hexdigest()
                            for name in ('debug_client.py', 'sd_import_client.py', 'sd_shell_client.py',
                                         'content_tree.py', 'build_sd_content.py')})
    data = bytes(range(256)) * 4096
    with tempfile.TemporaryDirectory(dir=args.scratch) as work:
        root = Path(work)
        path = root / 'data'
        for operation in ('get', 'put'):
            card = Card(data)
            shell = sd_shell_client.Shell(card)
            if operation == 'get':
                measure('download', lambda: shell.get('/data', path))
                assert path.read_bytes() == data
            else:
                measure('upload', lambda: shell.put(path, '/data'))
                assert card.closed
            emit(operation, bytes=len(data), requests=card.request_id - 100000, guarded=card.guarded)
        raster = measure('bitmap', lambda: debug_client.bitmap(800, 480, data[:768000]), trace=False)
        assert zlib.crc32(raster) == 3340777196
        emit('image', bytes=len(raster), crc32=zlib.crc32(raster))
        replay(sd_import_client, data)
        packages = compare_directories(sd_import_client._staging, root)
        prepare_packages(sd_import_client, packages)


if __name__ == '__main__':
    main()
