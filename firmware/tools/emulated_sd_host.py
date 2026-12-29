#!/usr/bin/env python3
"""Host side of the emulated SD card (emulation only): serves a directory to the firmware over QEMU's UART1 (shared with the debug protocol).

Wire format (little endian) matches firmware/components/sc_platform/storage/emulated_sd.cpp:
request  op:u8 path_len:u32 a:u32 b:u32 data_len:u32 path data
reply    result:i32 size:u32 payload
"""
import ctypes, errno, os, socket, stat, struct, threading, time
from collections import deque
from pathlib import Path

OPEN, CLOSE, READ, WRITE, SEEK, FSTAT, STAT, UNLINK, RENAME, MKDIR, RMDIR, LIST, FSYNC, SPACE, FCNTL, FETCH = range(1, 17)
REPLY_PAGE_BYTES = 96
MAX_REQUEST_BYTES = 17 + 2 * 4096  # header, guest path and data
MAX_LIST_BYTES = 8192 * 257
# newlib (ESP-IDF) open flags
F_WRONLY, F_RDWR, F_APPEND, F_CREAT, F_TRUNC, F_EXCL = 1, 2, 0x8, 0x200, 0x400, 0x800


def rename_without_replacement(source: Path, destination: Path):
    # Linux renameat2 supplies the atomic FAT-like no-replace behavior; if it
    # is unavailable, fail closed instead of risking an existing card file.
    libc = ctypes.CDLL(None, use_errno=True)
    renameat2 = getattr(libc, "renameat2", None)
    if renameat2 is None:
        raise OSError(errno.ENOTSUP, "atomic no-replace rename unavailable")
    renameat2.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_int, ctypes.c_char_p, ctypes.c_uint]
    renameat2.restype = ctypes.c_int
    if renameat2(-100, os.fsencode(source), -100, os.fsencode(destination), 1) != 0:
        error = ctypes.get_errno()
        raise OSError(error, os.strerror(error), str(destination))


class GuestStream:
    """Split UART reads at card frame boundaries, retaining only an incomplete frame."""

    def __init__(self):
        self.pending = bytearray()
        self.needed = 0

    def feed(self, data, on_request):
        if not self.pending and b"\x03" not in data:
            return data
        buf = self.pending
        buf.extend(data)
        # A partial payload cannot contain a new frame boundary.
        if len(buf) < self.needed:
            return b""
        self.needed = 0
        debug = bytearray()
        cursor = 0
        while cursor < len(buf):
            marker = buf.find(b"\x03", cursor)
            if marker < 0:
                debug.extend(buf[cursor:])
                cursor = len(buf)
                break
            if marker > cursor:
                debug.extend(buf[cursor:marker])
            cursor = marker
            if len(buf) - cursor < 5:
                self.needed = 5
                break
            size = struct.unpack_from("<I", buf, cursor + 1)[0]
            if size > MAX_REQUEST_BYTES:
                # The stream has no escaping. A corrupt length cannot be safely
                # resynchronized by treating payload bytes as commands.
                raise OSError(errno.EMSGSIZE, 'oversized guest card frame')
            end = cursor + 5 + size
            if end > len(buf):
                self.needed = size + 5
                break
            if size:
                on_request(bytes(buf[cursor + 5:end]))
            cursor = end
        del buf[:cursor]
        return bytes(debug)


class SdHost:
    def __init__(self, root: Path, capacity_kib: int = 4 * 1024 * 1024, *, read_only: bool = False):
        self.root = root.resolve()
        self.capacity = capacity_kib
        self.read_only = read_only
        self.files = {}
        self.file_flags = {}
        self.pending_reply = b''
        self.reply_offset = 0
        self.requests = 0
        self.recent_requests = deque(maxlen=32)
        self.recent_debug = deque(maxlen=64)
        self.last_request = time.monotonic()

    def disconnect(self):
        """A reconnected guest starts with no stale handles or pending pages."""
        self.pending_reply = b''
        self.reply_offset = 0
        self.file_flags.clear()
        while self.files:
            _, descriptor = self.files.popitem()
            try:
                os.close(descriptor)
            except OSError:
                continue  # Still release all other guest descriptors.

    def resolve(self, path: str) -> Path:
        target = (self.root / path.lstrip("/")).resolve()
        if target != self.root and self.root not in target.parents:
            raise PermissionError(errno.EACCES, path)
        return target

    def used_kib(self) -> int:
        # Keep external changes visible without paying for two stats per file.
        pending = [self.root]
        total = 0
        while pending:
            with os.scandir(pending.pop()) as entries:
                for entry in entries:
                    if entry.is_dir(follow_symlinks=False):
                        pending.append(entry.path)
                        continue
                    try:
                        info = entry.stat()
                    except FileNotFoundError:
                        continue
                    if stat.S_ISREG(info.st_mode):
                        total += info.st_size
        return total // 1024

    def handle(self, op, path, a, b, data):
        if self.read_only and (
            op in (WRITE, UNLINK, RENAME, MKDIR, RMDIR)
            or (op == OPEN and a & (F_WRONLY | F_RDWR | F_APPEND | F_CREAT | F_TRUNC))
        ):
            raise OSError(errno.EROFS, "Emulated SD card is read-only")
        if op == OPEN:
            # The guest VFS reserves 128..255 for the flash overlay. Reuse
            # closed handles and fail before opening anything when full.
            handle = next((number for number in range(3, 128) if number not in self.files), None)
            if handle is None:
                raise OSError(errno.EMFILE, "emulated SD handle table full")
            flags = a
            mode = os.O_RDONLY
            if flags & F_RDWR:
                mode = os.O_RDWR
            elif flags & F_WRONLY:
                mode = os.O_WRONLY
            for bit, host in ((F_CREAT, os.O_CREAT), (F_TRUNC, os.O_TRUNC), (F_EXCL, os.O_EXCL), (F_APPEND, os.O_APPEND)):
                if flags & bit:
                    mode |= host
            fd = os.open(self.resolve(path), mode, 0o644)
            self.files[handle] = fd
            self.file_flags[handle] = flags & (F_WRONLY | F_RDWR | F_APPEND)
            return handle, b""
        if op == CLOSE:
            os.close(self.files.pop(a))
            del self.file_flags[a]
            return 0, b""
        if op == FCNTL:
            if b != 3:  # ESP-IDF newlib F_GETFL
                raise OSError(errno.EINVAL, "unsupported file control")
            return self.file_flags[a], b""
        if op == READ:
            if b > 4096:
                raise OSError(errno.EINVAL, "read exceeds guest block size")
            return 0, os.read(self.files[a], b)
        if op == WRITE:
            return os.write(self.files[a], data), b""
        if op == SEEK:
            if len(data) != 1 or data[0] not in (os.SEEK_SET, os.SEEK_CUR, os.SEEK_END):
                raise OSError(errno.EINVAL, "invalid seek mode")
            offset = struct.unpack("<i", struct.pack("<I", b))[0]
            return os.lseek(self.files[a], offset, data[0]), b""
        if op in (FSTAT, STAT):
            st = os.fstat(self.files[a]) if op == FSTAT else os.stat(self.resolve(path))
            if not (0 <= st.st_size <= 0xffffffff and 0 <= int(st.st_mtime) <= 0xffffffff):
                raise OSError(errno.EOVERFLOW, "metadata exceeds guest fields")
            is_dir = stat.S_ISDIR(st.st_mode)
            return 0, struct.pack("<III", st.st_size, int(st.st_mtime), 1 if is_dir else 0)
        if op == UNLINK:
            os.unlink(self.resolve(path))
            return 0, b""
        if op == RENAME:
            rename_without_replacement(self.resolve(path), self.resolve(data.decode()))
            return 0, b""
        if op == MKDIR:
            os.mkdir(self.resolve(path))
            return 0, b""
        if op == RMDIR:
            os.rmdir(self.resolve(path))
            return 0, b""
        if op == LIST:
            payload = bytearray()
            with os.scandir(self.resolve(path)) as entries:
                for entry in sorted(entries, key=lambda item: item.name):
                    payload.append(int(entry.is_dir()))
                    payload.extend(entry.name.encode())
                    payload.append(0)
                    if len(payload) > MAX_LIST_BYTES:
                        raise OSError(errno.EOVERFLOW, "directory exceeds guest buffer")
            return 0, bytes(payload)
        if op == FSYNC:
            os.fsync(self.files[a])
            return 0, b""
        if op == SPACE:
            used = self.used_kib()
            return 0, struct.pack("<II", self.capacity, max(self.capacity - used, 0))
        return -errno.ENOSYS, b""

    def respond(self, request: bytes) -> bytes:
        """One SD request frame (op, lengths, path, data) to its reply (result, size, payload)."""
        if not 17 <= len(request) <= MAX_REQUEST_BYTES:
            return struct.pack("<iI", -errno.EINVAL, 0)
        op, path_len, a, b, data_len = struct.unpack_from("<BIIII", request)
        if path_len + data_len != len(request) - 17:
            return struct.pack("<iI", -errno.EINVAL, 0)
        path = ""
        if op == FETCH:
            result = 0 if self.pending_reply else -errno.EINVAL
            start = self.reply_offset
            payload = self.pending_reply[start:start + REPLY_PAGE_BYTES]
            total = len(payload)
            self.reply_offset += total
            if self.reply_offset >= len(self.pending_reply):
                self.pending_reply = b''
                self.reply_offset = 0
        else:
            self.pending_reply = b''
            self.reply_offset = 0
            data = request[17 + path_len:17 + path_len + data_len]
            try:
                if path_len:
                    path = request[17:17 + path_len].decode()
                result, payload = self.handle(op, path, a, b, data)
                if not -(1 << 31) < result < (1 << 31):
                    result, payload = -errno.EOVERFLOW, b""
            except ValueError:
                result, payload = -errno.EINVAL, b""
            except OSError as error:
                result, payload = -(error.errno or errno.EIO), b""
            except KeyError:
                result, payload = -errno.EBADF, b""
            total = len(payload)
            # Keep one immutable reply. Copying its remaining tail on each
            # 96-byte fetch made large reads quadratic.
            if total > REPLY_PAGE_BYTES:
                self.pending_reply = payload
                self.reply_offset = REPLY_PAGE_BYTES
                payload = payload[:REPLY_PAGE_BYTES]
        self.recent_requests.append({"operation": op, "path": path, "argument": a,
                                     "offset": b, "data_length": data_len, "result": result,
                                     "reply_length": len(payload)})
        self.requests += 1
        self.last_request = time.monotonic()
        return struct.pack("<iI", result, total) + payload

    @staticmethod
    def paced_send(qemu: socket.socket, data: bytes):
        """QEMU's UART model has a 128-byte receive FIFO and no flow control: a burst larger than the guest ISR can
        drain is silently dropped, so replies are trickled in small pieces."""
        import time
        if len(data) <= 128:
            qemu.sendall(data)
            return
        for start in range(0, len(data), 64):
            qemu.sendall(data[start:start + 64])
            time.sleep(0.001)

    @staticmethod
    def send_debug(qemu: socket.socket, data: bytes):
        # A complete short command fits the virtual FIFO; do not split it at
        # the guest scheduler's 64-byte read boundary.
        if len(data) <= 128:
            qemu.sendall(data)
        else:
            SdHost.paced_send(qemu, data)

    def serve(self, qemu: socket.socket, listener: socket.socket, stop: threading.Event):
        """Multiplex QEMU UART1: 0x03 + u32 length frames are SD RPC; every other byte is the debug protocol,
        relayed to whichever debug client is connected to the listener."""
        import select
        client = None
        stream = GuestStream()

        def respond(request):
            reply = self.respond(request)
            self.paced_send(qemu, b"\x03" + struct.pack("<I", len(reply)) + reply)

        try:
            while not stop.is_set():
                watched = [qemu, listener] + ([client] if client else [])
                ready, _, _ = select.select(watched, [], [], 0.5)
                for sock in ready:
                    if sock is listener:
                        if client:
                            client.close()
                        client, _ = listener.accept()
                    elif sock is client:
                        try:
                            data = client.recv(65536)
                        except ConnectionError:
                            data = b''
                        if not data:
                            client.close()
                            client = None
                        else:
                            self.recent_debug.append({"direction": "to_guest", "bytes": len(data), "time": time.monotonic(),
                                                      "sample": data[:256].decode('ascii', errors='replace')})
                            self.send_debug(qemu, data)
                    elif sock is qemu:
                        # A listener accept can replace a client that also
                        # appeared in this ready list. Never read a different
                        # socket just because the old client was readable.
                        data = qemu.recv(65536)
                        if not data:
                            return
                        passthrough = stream.feed(data, respond)
                        if passthrough and client:
                            try:
                                self.recent_debug.append({"direction": "from_guest", "bytes": len(passthrough), "time": time.monotonic(),
                                                          "sample": passthrough[:256].decode('ascii', errors='replace')})
                                client.sendall(passthrough)
                            except OSError:
                                client.close()
                                client = None
        finally:
            self.disconnect()
            if client:
                client.close()


def connect_and_serve(root: Path, qemu_port: int, stop: threading.Event, host_ref: list, client_port: int,
                      *, read_only: bool = False):
    """QEMU listens on UART1 (server,nowait); this connects to it, serves SD RPC and relays the debug protocol to
    clients of client_port (the port debug_client.py uses)."""
    import time
    sd = SdHost(root, read_only=read_only)
    host_ref.append(sd)
    listener = socket.socket()
    listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    listener.bind(("127.0.0.1", client_port))
    listener.listen(1)
    while not stop.is_set():
        try:
            qemu = socket.create_connection(("127.0.0.1", qemu_port), timeout=5)
        except OSError:
            stop.wait(0.5)
            continue
        qemu.settimeout(None)
        print(f"emulated_sd_host: connected to QEMU UART1 socket at {time.monotonic():.1f}", flush=True)
        try:
            sd.serve(qemu, listener, stop)
        except OSError:
            pass
        finally:
            qemu.close()
    listener.close()
