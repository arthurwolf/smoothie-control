"""Emulated SD handles must stay separate from the guest's flash handles."""
import errno
import os
from pathlib import Path
import socket
import struct
import tempfile
import threading
import unittest

from firmware.tools.emulated_sd_host import (
    GuestStream, SdHost, LIST, SPACE, OPEN, CLOSE, READ, WRITE, UNLINK, RENAME, MKDIR, RMDIR, FETCH, REPLY_PAGE_BYTES,
    F_WRONLY, F_RDWR, F_APPEND, F_CREAT, F_TRUNC,
)


class GuestStreamTests(unittest.TestCase):
    def test_invalid_length_does_not_buffer_an_unbounded_frame(self):
        stream = GuestStream()
        with self.assertRaises(OSError) as caught:
            stream.feed(b'\x03' + struct.pack('<I', 0xffffffff), self.fail)
        self.assertEqual(caught.exception.errno, errno.EMSGSIZE)

    def test_fragmented_card_frames_preserve_debug_bytes_and_request_order(self):
        requests = [b'\x03\x00\x01', bytes(range(256))]
        wire = b'first\x03\0\0\0\0'
        for request in requests:
            wire += b'\x03' + struct.pack('<I', len(request)) + request
        wire += b'last'
        for size in range(1, len(wire) + 1):
            with self.subTest(size=size):
                stream = GuestStream()
                received = []
                debug = b''.join(stream.feed(wire[i:i+size], received.append)
                                 for i in range(0, len(wire), size))
                self.assertEqual(received, requests)
                self.assertEqual(debug, b'firstlast')
                self.assertFalse(stream.pending)


class EmulatedSdHandles(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory(dir=os.environ['SC_VALIDATION_SCRATCH'])
        self.addCleanup(self.directory.cleanup)
        self.root = Path(self.directory.name)
        (self.root / 'fixture').write_bytes(b'card')
        self.host = SdHost(self.root)
        self.addCleanup(self.host.disconnect)

    def test_disconnect_releases_file_handles_and_unread_pages(self):
        (self.root / 'file').write_bytes(bytes(1024))
        handle, _ = self.host.handle(OPEN, '/file', 0, 0, b'')
        descriptor = self.host.files[handle]
        self.host.respond(struct.pack('<BIIII', READ, 0, handle, 1024, 0))
        self.assertTrue(self.host.pending_reply)
        self.host.disconnect()
        self.assertFalse(self.host.pending_reply)
        self.assertFalse(self.host.files)
        self.assertFalse(self.host.file_flags)
        with self.assertRaises(OSError) as caught:
            os.fstat(descriptor)
        self.assertEqual(caught.exception.errno, errno.EBADF)

    def test_invalid_frame_never_changes_the_card(self):
        for request in (
            bytes(16),
            struct.pack('<BIIII', UNLINK, 12, 0, 0, 0) + b'/fixture',
            struct.pack('<BIIII', OPEN, 2, F_CREAT, 0, 0) + b'/\xff',
            struct.pack('<BIIII', READ, 0, 0, 0xffffffff, 0),
        ):
            self.assertEqual(self.host.respond(request), struct.pack('<iI', -errno.EINVAL, 0))
        self.assertEqual((self.root / 'fixture').read_bytes(), b'card')
        self.assertEqual(len(list(self.root.iterdir())), 1)

    def test_listing_and_free_space_follow_external_edits(self):
        nested = self.root / 'a'
        nested.mkdir()
        (nested / 'file').write_bytes(bytes(1020))
        (self.root / 'é').write_bytes(b'')
        (self.root / 'loop').symlink_to(nested, target_is_directory=True)
        self.assertEqual(self.host.handle(LIST, '/', 0, 0, b''),
                         (0, b'\x01a\0\x00fixture\0\x01loop\0\x00\xc3\xa9\0'))
        self.assertEqual(self.host.handle(SPACE, '/', 0, 0, b''),
                         (0, struct.pack('<II', self.host.capacity, self.host.capacity - 1)))
        (nested / 'file').unlink()
        self.assertEqual(self.host.used_kib(), 0)
        self.assertEqual(self.host.handle(LIST, '/a', 0, 0, b''), (0, b''))

    def test_sequential_opens_remain_readable_after_handle_range_wraps(self):
        for _ in range(200):
            handle, _ = self.host.handle(OPEN, '/fixture', 0, 0, b'')
            self.assertLess(handle, 128, 'guest treats handles >= 128 as flash')
            self.assertEqual(self.host.handle(READ, '', handle, 4, b'')[1], b'card')
            self.host.handle(CLOSE, '', handle, 0, b'')

    def test_exhaustion_does_not_open_or_replace_an_existing_handle(self):
        handles = [self.host.handle(OPEN, '/fixture', 0, 0, b'')[0] for _ in range(125)]
        self.addCleanup(lambda: [self.host.handle(CLOSE, '', handle, 0, b'') for handle in handles])
        with self.assertRaises(OSError) as error:
            self.host.handle(OPEN, '/fixture', F_WRONLY | F_TRUNC, 0, b'')
        self.assertEqual(error.exception.errno, errno.EMFILE)
        self.assertEqual(self.host.handle(READ, '', handles[0], 4, b'')[1], b'card')
        released = handles.pop()
        self.host.handle(CLOSE, '', released, 0, b'')
        replacement, _ = self.host.handle(OPEN, '/fixture', 0, 0, b'')
        handles.append(replacement)
        self.assertEqual(self.host.handle(READ, '', replacement, 4, b'')[1], b'card')

    def test_file_status_flags_follow_live_handle_and_reuse(self):
        # Operation 15 is the emulated guest's file-control query; command 3
        # is the ESP-IDF F_GETFL used by its C library's fdopen.
        handle, _ = self.host.handle(OPEN, '/fixture', F_WRONLY, 0, b'')
        self.assertEqual(self.host.handle(15, '', handle, 3, b'')[0] & 3, F_WRONLY)
        self.host.handle(CLOSE, '', handle, 0, b'')
        with self.assertRaises(KeyError):
            self.host.handle(15, '', handle, 3, b'')
        handle, _ = self.host.handle(OPEN, '/other', F_RDWR | F_CREAT, 0, b'')
        self.addCleanup(lambda: self.host.handle(CLOSE, '', handle, 0, b''))
        self.assertEqual(self.host.handle(15, '', handle, 3, b'')[0] & 3, F_RDWR)

    def test_rename_preserves_an_existing_destination(self):
        (self.root / 'incoming').write_bytes(b'incoming')
        with self.assertRaises(OSError) as error:
            self.host.handle(RENAME, '/incoming', 0, 0, b'/fixture')
        self.assertEqual(error.exception.errno, errno.EEXIST)
        self.assertEqual((self.root / 'fixture').read_bytes(), b'card')
        self.assertEqual((self.root / 'incoming').read_bytes(), b'incoming')
        self.host.handle(RENAME, '/incoming', 0, 0, b'/published')
        self.assertEqual((self.root / 'published').read_bytes(), b'incoming')

    def test_write_protected_card_preserves_contents_and_allows_reads(self):
        host = SdHost(self.root, read_only=True)
        handle, _ = host.handle(OPEN, '/fixture', 0, 0, b'')
        self.addCleanup(host.handle, CLOSE, '', handle, 0, b'')
        mutations = [
            *((OPEN, flags, b'') for flags in (F_WRONLY, F_RDWR, F_APPEND, F_CREAT, F_TRUNC)),
            (WRITE, handle, b'damaged'),
            (UNLINK, 0, b''),
            (RENAME, 0, b'/renamed'),
            (MKDIR, 0, b''),
            (RMDIR, 0, b''),
        ]
        path = b'/fixture'
        for operation, argument, payload in mutations:
            with self.subTest(operation=operation, argument=argument):
                request = struct.pack("<BIIII", operation, len(path), argument, 0, len(payload))
                reply = host.respond(request + path + payload)
                self.assertEqual(struct.unpack("<iI", reply), (-errno.EROFS, 0))
        self.assertEqual(host.handle(READ, '', handle, 4, b'')[1], b'card')
        self.assertEqual(sorted(entry.name for entry in self.root.iterdir()), ['fixture'])

    def test_debug_command_survives_bounded_guest_receive_fifo(self):
        host_socket, guest_socket = socket.socketpair()
        listener = socket.socket()
        listener.bind(('127.0.0.1', 0))
        listener.listen(1)
        stop = threading.Event()

        class LimitedGuestSocket:
            def fileno(self):
                return host_socket.fileno()
            def recv(self, size):
                return host_socket.recv(size)
            def sendall(self, data):
                # Model the virtual UART dropping excess bytes in a burst.
                host_socket.sendall(data[:128])

        worker = threading.Thread(target=self.host.serve, args=(LimitedGuestSocket(), listener, stop))
        worker.start()
        client = socket.create_connection(listener.getsockname(), timeout=2)
        guest_socket.settimeout(1)
        try:
            command = b'\x02' + b'x' * 200 + b'\n'
            client.sendall(command)
            received = bytearray()
            while len(received) < len(command):
                try:
                    received.extend(guest_socket.recv(len(command) - len(received)))
                except socket.timeout:
                    break
            self.assertEqual(received, command)
        finally:
            stop.set()
            client.close()
            worker.join(timeout=3)
            host_socket.close()
            guest_socket.close()
            listener.close()
        self.assertFalse(worker.is_alive())

    def test_short_command_survives_a_stalled_guest_between_writes(self):
        class StalledGuest:
            def __init__(self): self.received = bytearray()
            def sendall(self, data):
                # The guest does not drain again between host writes; bytes in
                # the initial transfer fit its 128-byte FIFO.
                if not self.received: self.received.extend(data[:128])
        guest = StalledGuest()
        command = b'\x02' + b'x' * 68 + b'\n'
        self.host.send_debug(guest, command)
        self.assertEqual(guest.received, command)

    def test_large_read_reply_is_fetched_in_bounded_pages(self):
        content = bytes(range(256))
        (self.root / 'large').write_bytes(content)
        handle, _ = self.host.handle(OPEN, '/large', 0, 0, b'')
        self.addCleanup(lambda: self.host.handle(CLOSE, '', handle, 0, b''))

        def request(op, a=0, b=0):
            return struct.pack('<BIIII', op, 0, a, b, 0)

        first = self.host.respond(request(READ, handle, len(content)))
        result, total = struct.unpack('<iI', first[:8])
        self.assertEqual((result, total), (0, len(content)))
        self.assertEqual(first[8:], content[:96])
        second = self.host.respond(request(16))
        self.assertEqual(struct.unpack('<iI', second[:8]), (0, 96))
        self.assertEqual(second[8:], content[96:192])
        third = self.host.respond(request(16))
        self.assertEqual(struct.unpack('<iI', third[:8]), (0, 64))
        self.assertEqual(third[8:], content[192:])
        self.assertEqual(self.host.respond(request(16)), struct.pack('<iI', -errno.EINVAL, 0))

    def test_card_pages_restart_and_release_the_buffer_at_the_boundary(self):
        for size in (96, 97, 192, 193, 4096):
            with self.subTest(size=size):
                data = bytes(index % 251 for index in range(size))
                (self.root / 'pages').write_bytes(data)
                handle, _ = self.host.handle(OPEN, '/pages', 0, 0, b'')
                try:
                    first = struct.pack('<BIIII', READ, 0, handle, size, 0)
                    fetch = struct.pack('<BIIII', FETCH, 0, 0, 0, 0)
                    for start in range(0, size, REPLY_PAGE_BYTES):
                        part = data[start:start + REPLY_PAGE_BYTES]
                        reply = self.host.respond(fetch if start else first)
                        length = len(part) if start else size
                        self.assertEqual(reply, struct.pack('<iI', 0, length) + part)
                    self.assertFalse(self.host.pending_reply)
                    self.assertEqual(self.host.respond(fetch), struct.pack('<iI', -errno.EINVAL, 0))
                finally:
                    self.host.handle(CLOSE, '', handle, 0, b'')

    def test_new_operation_discards_unfinished_reply(self):
        (self.root / 'large').write_bytes(bytes(range(256)))
        handle, _ = self.host.handle(OPEN, '/large', 0, 0, b'')
        self.addCleanup(lambda: self.host.handle(CLOSE, '', handle, 0, b''))
        request = lambda op, a=0, b=0: struct.pack('<BIIII', op, 0, a, b, 0)
        self.host.respond(request(READ, handle, 256))
        self.host.respond(request(READ, handle, 1))
        self.assertEqual(self.host.respond(request(16)), struct.pack('<iI', -errno.EINVAL, 0))
