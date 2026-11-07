"""Remote-only fixtures and actual-firmware network acceptance in Espressif QEMU.

Private keys and test CA exist only in the isolated ni-build job. The test CA
is added only to the standalone test application's trust bundle, never product
firmware. All listeners bind host loopback and are closed on every exit.
"""
import contextlib
import http.server
import json
import os
from pathlib import Path
import signal
import socket
import ssl
import subprocess
import threading
import time


EXPECTED_CASES = (
    "shared_loop", "idle_start", "idle_disconnected", "idle_scan", "idle_shutdown", "start", "dhcp", "dns", "dns_failure", "http", "http_status", "https",
    "tls_rejection", "tls_identity", "https_oversized", "https_truncated", "refused", "internet_https", "disconnect", "disconnected_request", "reconnect",
    "new_address_event", "recovered_http", "shutdown", "shutdown_idempotent",
    "restart", "restart_https", "final_shutdown", "shared_loop_preserved", "owned_loop_start", "owned_loop_shutdown", "owned_loop_deleted",
)


def validate_transcript(text):
    for name in EXPECTED_CASES:
        if text.splitlines().count(f"SC_NET_CASE {name} PASS") != 1:
            raise RuntimeError("Network case missing, duplicated or failed: " + name)
    if text.splitlines().count("SC_NET_FINISHED PASS") != 1 or "SC_NET_FINISHED FAIL" in text:
        raise RuntimeError("Network terminal result is missing or failed")
    if "Guru Meditation" in text or "abort()" in text:
        raise RuntimeError("Network firmware panicked")


class FixtureHandler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        body = b"smoothie-network-fixture" if self.path == "/ok" else b"fixture-missing"
        code = 200 if self.path != "/missing" else 404
        self.send_response(code)
        self.send_header("Content-Length", str(20000 if self.path == "/oversized" else 500 if self.path == "/truncated" else len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_args):
        pass


def run_network_tests(python, sdk, env, out, source):
    if not os.environ.get("NI_BUILD_REMOTE_JOB"):
        raise RuntimeError("Network firmware acceptance must run through ni-build")
    project = source / "firmware/tests/network"
    scratch = source.parent / "network-private"
    scratch.mkdir()
    def openssl(*args):
        subprocess.run(["openssl", *map(str, args)], check=True, stdout=subprocess.DEVNULL,
                       stderr=subprocess.PIPE, cwd=scratch)
    for name in ("fixture", "untrusted", "wrong-identity"):
        openssl("req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "2",
                "-keyout", name + ".key", "-out", name + "-ca.pem", "-subj", "/CN=Smoothie isolated " + name,
                "-addext", "basicConstraints=critical,CA:TRUE",
                "-addext", "keyUsage=critical,keyCertSign,cRLSign")
        openssl("req", "-newkey", "rsa:2048", "-nodes", "-keyout", name + "-leaf.key",
                "-out", name + ".csr", "-subj", "/CN=10.0.2.2")
        (scratch / "extensions.cnf").write_text(
            "basicConstraints=critical,CA:FALSE\nkeyUsage=critical,digitalSignature,keyEncipherment\n"
            "extendedKeyUsage=serverAuth\nsubjectAltName=IP:" + ("127.0.0.2" if name == "wrong-identity" else "10.0.2.2") + "\n")
        issuer = "fixture" if name == "wrong-identity" else name
        openssl("x509", "-req", "-in", name + ".csr", "-CA", issuer + "-ca.pem", "-CAkey", issuer + ".key",
                "-CAcreateserial", "-out", name + "-leaf.pem", "-days", "2", "-extfile", "extensions.cnf")
    (project / "fixture-ca.pem").write_bytes((scratch / "fixture-ca.pem").read_bytes())
    servers = []
    with contextlib.ExitStack() as cleanup:
        for name in (None, "fixture", "untrusted", "wrong-identity"):
            server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), FixtureHandler)
            cleanup.callback(server.server_close)
            if name:
                context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
                context.load_cert_chain(scratch / (name + "-leaf.pem"), scratch / (name + "-leaf.key"))
                server.socket = context.wrap_socket(server.socket, server_side=True)
            threading.Thread(target=server.serve_forever, daemon=True).start()
            cleanup.callback(server.shutdown)
            servers.append(server)
        # Reserve a bound, non-listening port so unrelated jobs cannot acquire it.
        refused = socket.socket()
        refused.bind(("127.0.0.1", 0))
        cleanup.callback(refused.close)
        ports = [server.server_port for server in servers] + [refused.getsockname()[1]]
        settings = dict(zip(("HTTP", "HTTPS", "UNTRUSTED", "WRONG_IDENTITY", "REFUSED"), ports))
        header = "#pragma once\n#define SC_NET_EPOCH " + str(int(time.time())) + "\n"
        for name, port in settings.items():
            scheme = "https" if name in ("HTTPS", "UNTRUSTED", "WRONG_IDENTITY") else "http"
            header += f'#define SC_NET_{name} "{scheme}://10.0.2.2:{port}"\n'
        (project / "main/fixture.generated.hpp").write_text(header)
        build = source.parent / "idf-network-build"
        subprocess.run([str(python), str(sdk / "tools/idf.py"), "-G", "Ninja", "-C", str(project),
                        "-B", str(build), "build"], env=env, check=True)
        # QEMU's 10.0.2.2 is the host loopback alias; DHCP/DNS use its user-mode backend.
        command = [str(python), str(sdk / "tools/idf.py"), "-C", str(project), "-B", str(build),
                   "qemu", "--qemu-extra-args", "-nic user,model=open_eth"]
        process = subprocess.Popen(command, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                   text=True, bufsize=1, start_new_session=True)
        def stop():
            try:
                os.killpg(process.pid, signal.SIGTERM)
            except ProcessLookupError:
                pass
        deadline = threading.Timer(240, stop)
        deadline.start()
        transcript = []
        try:
            for line in process.stdout:
                transcript.append(line)
                print(line, end="", flush=True)
                if line.startswith("SC_NET_FINISHED"):
                    break
        finally:
            deadline.cancel()
            stop()
            try:
                process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                os.killpg(process.pid, signal.SIGKILL)
                process.wait()
            process.stdout.close()
        text = "".join(transcript)
        (out / "network-tests.log").write_text(text)
        # Preserve symbols and public fixture metadata, never private test keys.
        import shutil
        for suffix in ("elf", "map"):
            shutil.copy2(build / ("smoothie_control_network_tests." + suffix), out / ("network-tests." + suffix))
        (out / "network-fixtures.json").write_text(json.dumps({"loopback_ports": settings,
            "time_source": "host UTC at build", "trust": "test-only CA plus standard certificate bundle"}, indent=2))
        validate_transcript(text)
        print(json.dumps({"type": "result", "step": "network_qemu_acceptance", "cases": len(EXPECTED_CASES),
                          "passed": True, "hardware": False}), flush=True)
