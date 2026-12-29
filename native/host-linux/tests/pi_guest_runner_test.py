"""Drive the pinned scene-only guest through the real Linux message socket."""
from contextlib import contextmanager
from concurrent.futures import Future
import json
import os
from pathlib import Path
import signal
import socket
import struct
import subprocess
import sys
import threading
import unittest

RUNNER = Path(sys.argv.pop(1)).resolve()
MODULE = (Path(__file__).resolve().parents[3] / "demos/plugin-hello/plugins/hello.wasm").read_bytes()
HEADER = struct.Struct("!6I")
VERSION = 0x53435001


def packet(kind, call, payload=b"", *, version=VERSION, session=17, op=0):
    return HEADER.pack(version, kind, session, call, op, len(payload)) + payload


def init_payload(**overrides):
    data = dict(abi_version=1, entry="main", payload={}, delivery_mode="push",
                capabilities=["scene"], session_id=17, instance_id=17)
    data.update(overrides)
    return json.dumps(data).encode()


def launch(child, inherited=()):
    return subprocess.Popen([RUNNER], stdin=child, stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL, env={}, close_fds=True,
                            pass_fds=inherited)


@contextmanager
def process(*, inherited=()):
    with channel_pair() as pair:
        client, child = pair
        client.settimeout(4)
        with launch(child, inherited) as runner:
            child.close()
            try:
                yield client, runner
            finally:
                client.close()
                if runner.poll() is None:
                    runner.kill()


@contextmanager
def channel_pair():
    a, b = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
    with a, b:
        yield a, b


class Runner(unittest.TestCase):
    def load_module(self, sock):
        sock.send(packet(1, 1, MODULE))
        self.assertEqual(sock.recv(512), packet(6, 1))

    def scene(self, sock, call, operation):
        response = sock.recv(HEADER.size + 65536)
        self.assertGreater(len(response), HEADER.size, response)
        self.assertEqual(HEADER.unpack_from(response),
                         (VERSION, 5, 17, call, operation, len(response) - HEADER.size), response)
        request = json.loads(response[HEADER.size:])
        self.assertEqual(request["operation"], "scene.present")
        self.assertEqual(request["request_id"], 0)
        self.assertEqual(sock.recv(512), packet(6, call))
        return request["payload"]["screen"]["root"]["children"][0]["text"]

    def test_denies_edited_bytes(self):
        with process() as (sock, runner):
            sock.send(packet(1, 1, MODULE[:-1] + bytes([MODULE[-1] ^ 1])))
            self.assertEqual(sock.recv(512), packet(7, 1, b"plugin_untrusted"))
            self.assertEqual(runner.wait(timeout=4), 65)

    def test_rejects_bad_packets(self):
        for bad in [b"bad", packet(1, 1, MODULE, version=0), packet(1, 1, MODULE, session=0),
                    packet(1, 1, MODULE, op=1), packet(1, 1, MODULE)[:-1], packet(2, 1, b"{}"),
                    packet(1, 1, b"0"*65537), packet(6, 1), packet(99, 1),
                    packet(1, 1, b"0"*65536) + b"x"]:
            with self.subTest(header=bad[:24]), process() as (sock, runner):
                sock.send(bad)
                self.assertEqual(runner.wait(timeout=4), 65)

    def test_requires_contiguous_calls_in_one_session(self):
        for bad in [packet(1, 1, MODULE), packet(2, 2, init_payload(), session=18),
                    packet(2, 3, init_payload()), packet(3, 2, b"{}"), packet(4, 2)]:
            with self.subTest(header=bad[:24]), process() as (sock, runner):
                self.load_module(sock)
                sock.send(bad)
                self.assertEqual(runner.wait(timeout=4), 65)

    def test_denies_foreign_or_broader_context(self):
        for change in [dict(session_id=18), dict(instance_id=18), dict(abi_version=2),
                       dict(entry="other"), dict(delivery_mode="pull"), dict(payload={"a": 1}),
                       dict(capabilities=["scene", "machine"])]:
            with self.subTest(change=change), process() as (sock, runner):
                self.load_module(sock)
                sock.send(packet(2, 2, init_payload(**change)))
                self.assertEqual(sock.recv(512), packet(7, 2, b"invalid_envelope"))
                self.assertEqual(runner.wait(timeout=4), 65)

    def test_idle_child_retires_when_socket_closes(self):
        with process() as (sock, runner):
            self.load_module(sock)
            sock.close()
            self.assertEqual(runner.wait(timeout=4), 65)

    def test_new_call_cannot_replay_an_old_input(self):
        with process() as (sock, runner):
            self.load_module(sock)
            sock.send(packet(2, 2, init_payload()))
            self.scene(sock, 2, 1)
            event = json.dumps(dict(abi_version=1, request_id=0, event="input", sequence=1,
                                    payload=dict(kind="activate"))).encode()
            sock.send(packet(3, 3, event))
            self.scene(sock, 3, 2)
            # The transport sequence advances, the embedded event does not.
            sock.send(packet(3, 4, event))
            self.assertEqual(sock.recv(512), packet(7, 4, b"guest_error"))
            self.assertEqual(runner.wait(timeout=4), 70)

    def test_owner_thread_exit_terminates_guest(self):
        # Linux attaches the parent-death signal to the creating thread.
        # Keep the socket open in this thread so EOF cannot cause a false pass.
        with channel_pair() as (sock, child):
            sock.settimeout(4)
            started = Future()
            release = threading.Event()

            def owner():
                try:
                    started.set_result(launch(child))
                except OSError as error:
                    started.set_exception(error)
                    return
                release.wait(timeout=15)

            worker = threading.Thread(target=owner)
            worker.start()
            try:
                # The launch handshake precedes guest initialization. Reading
                # two complete replies proves the death signal was installed.
                runner = started.result(timeout=4)
                child.close()
                with runner:
                    try:
                        self.load_module(sock)
                        sock.send(packet(2, 2, init_payload()))
                        self.scene(sock, 2, 1)
                        event = dict(abi_version=1, request_id=0, event="input", sequence=1,
                                     payload=dict(kind="focus_previous"))
                        sock.send(packet(3, 3, json.dumps(event).encode()))
                        release.set()
                        self.assertEqual(runner.wait(timeout=4), -signal.SIGKILL)
                    finally:
                        if runner.poll() is None:
                            runner.kill()
            finally:
                release.set()
                worker.join(timeout=4)
                self.assertFalse(worker.is_alive())

    def test_requires_packet_socket(self):
        result = subprocess.run([RUNNER], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                                stderr=subprocess.DEVNULL, env={}, timeout=4, check=False)
        self.assertEqual(result.returncode, 77)

    def test_closes_inherited_descriptors_before_load(self):
        # An inherited writer holds the read end open even without any data.
        # EOF while the guest is running proves this writer was closed.
        reader, writer = os.pipe()
        with os.fdopen(reader, "rb") as pipe, os.fdopen(writer, "wb") as inherited:
            os.set_blocking(reader, False)
            with process(inherited=(writer,)) as (sock, runner):
                inherited.close()
                self.load_module(sock)
                self.assertEqual(pipe.read(1), b"")
                self.assertIsNone(runner.poll())

    def test_growth_denial_does_not_break_redraws(self):
        with process() as (sock, runner):
            self.load_module(sock)
            sock.send(packet(2, 2, init_payload()))
            label = self.scene(sock, 2, 1)
            self.assertIn("grown:0", label)
            # The allowed memory covers at most 32 pages. Acknowledging every
            # scene also exercises reuse of the 32 pending request slots.
            for sequence in range(1, 38):
                ack = dict(abi_version=1, request_id=sequence, ok=True, result=None)
                sock.send(packet(3, 2 * sequence + 1, json.dumps(ack).encode()))
                self.assertEqual(sock.recv(512), packet(6, 2 * sequence + 1))
                event = dict(abi_version=1, request_id=0, event="input", sequence=sequence,
                             payload=dict(kind="focus_next" if sequence < 37 else "activate"))
                call = 2 * sequence + 2
                sock.send(packet(3, call, json.dumps(event).encode()))
                label = self.scene(sock, call, sequence + 1)
                self.assertIn(f"Plugin inputs: {sequence} sound:e4 machine:e4", label)
            self.assertRegex(label, r"grown:[0-9]+FFF$")
            sock.send(packet(4, call + 1))
            self.assertEqual(sock.recv(512), packet(6, call + 1))
            self.assertEqual(runner.wait(timeout=4), 0)

    def test_scene_and_input(self):
        with process() as (sock, runner):
            self.load_module(sock)
            activate = dict(abi_version=1, request_id=0, event="input", sequence=1,
                            payload=dict(kind="activate"))
            for call, data in [(2, init_payload()), (3, json.dumps(activate).encode())]:
                sock.send(packet(call, call, data))
                label = self.scene(sock, call, call - 1)
                self.assertIn(f"Plugin inputs: {call-2} sound:e4 machine:e4", label)
            sock.send(packet(4, 4))
            self.assertEqual(sock.recv(512), packet(6, 4))
            self.assertEqual(runner.wait(timeout=4), 0)


if __name__ == "__main__":
    unittest.main()
