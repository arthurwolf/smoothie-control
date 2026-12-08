#!/usr/bin/env python3
"""Host side of the emulated SD card (emulation only): serves a directory to the firmware over QEMU's UART1 (shared with the debug protocol).

Wire format (little endian) matches firmware/components/sc_platform/storage/emulated_sd.cpp:
request  op:u8 path_len:u32 a:u32 b:u32 data_len:u32 path data
reply    result:i32 size:u32 payload
"""
import ctypes, errno, os, socket, struct, threading, time
from collections import deque
from pathlib import Path

OPEN, CLOSE, READ, WRITE, SEEK, FSTAT, STAT, UNLINK, RENAME, MKDIR, RMDIR, LIST, FSYNC, SPACE, FCNTL, FETCH = range(1, 17)
REPLY_PAGE_BYTES = 96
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


class SdHost:
    def __init__(self, root: Path, capacity_kib: int = 4 * 1024 * 1024, *, read_only: bool = False):
        self.root = root.resolve()
        self.capacity = capacity_kib
        self.read_only = read_only
        self.files = {}
        self.file_flags = {}
        self.pending_reply = b''
        self.requests = 0
        self.recent_requests = deque(maxlen=32)
        self.recent_debug = deque(maxlen=64)
        self.last_request = time.monotonic()

    def resolve(self, path: str) -> Path:
        target = (self.root / path.lstrip("/")).resolve()
        if target != self.root and self.root not in target.parents:
            raise PermissionError(errno.EACCES, path)
        return target

    def used_kib(self) -> int:
        return sum(f.stat().st_size for f in self.root.rglob("*") if f.is_file()) // 1024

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
            return 0, os.read(self.files[a], b)
        if op == WRITE:
            return os.write(self.files[a], data), b""
        if op == SEEK:
            offset = struct.unpack("<i", struct.pack("<I", b))[0]
            return os.lseek(self.files[a], offset, data[0]), b""
        if op in (FSTAT, STAT):
            st = os.fstat(self.files[a]) if op == FSTAT else os.stat(self.resolve(path))
            is_dir = (st.st_mode & 0o170000) == 0o040000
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
            payload = b""
            for entry in sorted(self.resolve(path).iterdir()):
                payload += (b"\x01" if entry.is_dir() else b"\x00") + entry.name.encode() + b"\x00"
            return 0, payload
        if op == FSYNC:
            os.fsync(self.files[a])
            return 0, b""
        if op == SPACE:
            used = self.used_kib()
            return 0, struct.pack("<II", self.capacity, max(self.capacity - used, 0))
        return -errno.ENOSYS, b""

    def respond(self, request: bytes) -> bytes:
        """One SD request frame (op, lengths, path, data) to its reply (result, size, payload)."""
        import time
        op, path_len, a, b, data_len = struct.unpack("<BIIII", request[:17])
        path = request[17:17 + path_len].decode(errors="replace")
        data = request[17 + path_len:17 + path_len + data_len]
        if op == FETCH:
            result = 0 if self.pending_reply else -errno.EINVAL
            payload, self.pending_reply = self.pending_reply[:REPLY_PAGE_BYTES], self.pending_reply[REPLY_PAGE_BYTES:]
            total = len(payload)
        else:
            self.pending_reply = b''
            try:
                result, payload = self.handle(op, path, a, b, data)
            except OSError as error:
                result, payload = -(error.errno or errno.EIO), b""
            except KeyError:
                result, payload = -errno.EBADF, b""
            total = len(payload)
            payload, self.pending_reply = payload[:REPLY_PAGE_BYTES], payload[REPLY_PAGE_BYTES:]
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
        state, need, length, frame = 0, 0, b"", bytearray()
        while not stop.is_set():
            watched = [qemu, listener] + ([client] if client else [])
            ready, _, _ = select.select(watched, [], [], 0.5)
            for sock in ready:
                if sock is listener:
                    if client:
                        client.close()
                    client, _ = listener.accept()
                elif sock is client:
                    data = client.recv(65536)
                    if not data:
                        client.close()
                        client = None
                    else:
                        self.recent_debug.append({"direction": "to_guest", "bytes": len(data), "time": time.monotonic(),
                                                  "sample": data[:256].decode('ascii', errors='replace')})
                        self.send_debug(qemu, data)
                else:
                    data = qemu.recv(65536)
                    if not data:
                        return
                    passthrough = bytearray()
                    for byte in data:
                        if state == 0:
                            if byte == 3:
                                state, length = 1, b""
                            else:
                                passthrough.append(byte)
                        elif state == 1:
                            length += bytes([byte])
                            if len(length) == 4:
                                need = struct.unpack("<I", length)[0]
                                frame = bytearray()
                                state = 2 if need else 0
                        else:
                            frame.append(byte)
                            if len(frame) == need:
                                state = 0
                                reply = self.respond(bytes(frame))
                                self.paced_send(qemu, b"\x03" + struct.pack("<I", len(reply)) + reply)
                    if passthrough and client:
                        try:
                            self.recent_debug.append({"direction": "from_guest", "bytes": len(passthrough), "time": time.monotonic(),
                                                      "sample": passthrough[:256].decode('ascii', errors='replace')})
                            client.sendall(bytes(passthrough))
                        except OSError:
                            client.close()
                            client = None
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
            time.sleep(0.5)
            continue
        qemu.settimeout(None)
        print(f"emulated_sd_host: connected to QEMU UART1 socket at {time.monotonic():.1f}", flush=True)
        try:
            sd.serve(qemu, listener, stop)
        except OSError:
            pass
        qemu.close()
    listener.close()
