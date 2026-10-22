#!/usr/bin/env python3
"""Host side of the emulated SD card (emulation only): serves a directory to the firmware over QEMU's UART1 (shared with the debug protocol).

Wire format (little endian) matches firmware/components/sc_platform/storage/emulated_sd.cpp:
request  op:u8 path_len:u32 a:u32 b:u32 data_len:u32 path data
reply    result:i32 size:u32 payload
"""
import errno, os, socket, struct, threading, time
from pathlib import Path

OPEN, CLOSE, READ, WRITE, SEEK, FSTAT, STAT, UNLINK, RENAME, MKDIR, RMDIR, LIST, FSYNC, SPACE = range(1, 15)
# newlib (ESP-IDF) open flags
F_WRONLY, F_RDWR, F_APPEND, F_CREAT, F_TRUNC, F_EXCL = 1, 2, 0x8, 0x200, 0x400, 0x800


class SdHost:
    def __init__(self, root: Path, capacity_kib: int = 4 * 1024 * 1024):
        self.root = root.resolve()
        self.capacity = capacity_kib
        self.files = {}
        self.next_fd = 3
        self.requests = 0
        self.last_request = time.monotonic()

    def resolve(self, path: str) -> Path:
        target = (self.root / path.lstrip("/")).resolve()
        if target != self.root and self.root not in target.parents:
            raise PermissionError(errno.EACCES, path)
        return target

    def used_kib(self) -> int:
        return sum(f.stat().st_size for f in self.root.rglob("*") if f.is_file()) // 1024

    def handle(self, op, path, a, b, data):
        if op == OPEN:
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
            handle = self.next_fd
            self.next_fd += 1
            self.files[handle] = fd
            return handle, b""
        if op == CLOSE:
            os.close(self.files.pop(a))
            return 0, b""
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
            os.rename(self.resolve(path), self.resolve(data.decode()))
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
        try:
            result, payload = self.handle(op, path, a, b, data)
        except OSError as error:
            result, payload = -(error.errno or errno.EIO), b""
        except KeyError:
            result, payload = -errno.EBADF, b""
        self.requests += 1
        self.last_request = time.monotonic()
        return struct.pack("<iI", result, len(payload)) + payload

    @staticmethod
    def paced_send(qemu: socket.socket, data: bytes):
        """QEMU's UART model has a 128-byte receive FIFO and no flow control: a burst larger than the guest ISR can
        drain is silently dropped, so replies are trickled in small pieces."""
        import time
        for start in range(0, len(data), 64):
            qemu.sendall(data[start:start + 64])
            time.sleep(0.001)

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
                        qemu.sendall(data)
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
                            client.sendall(bytes(passthrough))
                        except OSError:
                            client.close()
                            client = None
        if client:
            client.close()


def connect_and_serve(root: Path, qemu_port: int, stop: threading.Event, host_ref: list, client_port: int):
    """QEMU listens on UART1 (server,nowait); this connects to it, serves SD RPC and relays the debug protocol to
    clients of client_port (the port debug_client.py uses)."""
    import time
    sd = SdHost(root)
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
