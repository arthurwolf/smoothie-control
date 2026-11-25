"""Run the Pi staging probe against an isolated Smoothie Server board."""

import argparse
import http.client
import json
import os
from pathlib import Path
import socket
import subprocess
import tempfile
import time


CONFIG = """[motion control]
arm_solution = cartesian
default_acceleration = 100
[actuator]
alpha.driver = external
alpha.step_pin = PA0
alpha.dir_pin = PA1
alpha.steps_per_mm = 80
beta.driver = external
beta.step_pin = PB0
beta.dir_pin = PB1
beta.steps_per_mm = 80
gamma.driver = external
gamma.step_pin = PC0
gamma.dir_pin = PC1
gamma.steps_per_mm = 80
[network]
enable = true
ntp_enable = false
webserver_enable = true
"""


def find_port_pair():
    for _ in range(16):
        with socket.socket() as first, socket.socket() as second:
            first.bind(("127.0.0.1", 0))
            port = first.getsockname()[1]
            if port < 65535:
                try:
                    second.bind(("127.0.0.1", port + 1))
                    return port
                except OSError:
                    pass
    raise RuntimeError("No free loopback port pair for the firmware fixture")


def wait_for_http(process, port):
    deadline = time.monotonic() + 40
    while process.poll() is None and time.monotonic() < deadline:
        connection = http.client.HTTPConnection("127.0.0.1", port, timeout=1)
        try:
            connection.request("GET", "/fixture-ready.txt")
            response = connection.getresponse()
            if response.status == 200 and response.read(64) == b"staging fixture ready\n":
                return
        except (OSError, http.client.HTTPException):
            pass
        finally:
            connection.close()
        time.sleep(0.7)
    raise RuntimeError("The disposable firmware HTTP listener never became ready")


def run(args, root):
    board = root / "board0"
    board.mkdir(mode=0o700)
    (board / "state").mkdir(mode=0o700)
    (board / "state/mac").write_text("02:00:00:02:00:01\n")
    content = board / "sd/www"
    (board / "sd").mkdir(mode=0o700)
    content.mkdir(mode=0o700)
    (board / "sd/config.ini").write_text(CONFIG)
    (content / "fixture-ready.txt").write_bytes(b"staging fixture ready\n")
    (content / "sc-installation-id.txt").write_bytes(b"sc-installation-v1:626f1b82d25d354c2080f7ca681e0855\n")
    library = root / "program-library"
    library.mkdir(mode=0o700)
    (library / "fixture.nc").write_bytes(b"; fixture\n")
    (library / "linked.nc").symlink_to("fixture.nc")
    port = find_port_pair()
    with (root / "supervisor.log").open("w+") as log:
        process = subprocess.Popen(
            [str(args.supervisor), "--root", str(root), "--firmware", str(args.firmware),
             "--runtime", "/usr/lib", "--user-network-port-base", str(port), "--boards", "1"],
            stdout=log, stderr=subprocess.STDOUT,
        )
        try:
            wait_for_http(process, port)
            # FreeRTOS can briefly reset a new connection after closing the readiness request.
            time.sleep(0.7)
            subprocess.run([str(args.probe), str(port), str(content)], check=True, timeout=160)
            process.terminate()
            if process.wait(timeout=15) != 0:
                raise RuntimeError("Firmware supervisor failed to shut down cleanly")
        except BaseException:
            log.seek(0, 2)
            log.seek(max(0, log.tell() - 8000))
            print(json.dumps({"type": "error", "supervisor_tail": log.read()}), flush=True)
            raise
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=15)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("supervisor", "firmware", "probe", "scratch"):
        parser.add_argument(name, type=lambda value: Path(value).resolve(strict=True))
    args = parser.parse_args()
    for program in (args.supervisor, args.firmware, args.probe):
        if not program.is_file() or not os.access(program, os.X_OK):
            parser.error(f"Fixture input must be executable: {program}")
    with tempfile.TemporaryDirectory(prefix="v2-staging-", dir=args.scratch) as temporary:
        run(args, Path(temporary))


if __name__ == "__main__":
    main()
