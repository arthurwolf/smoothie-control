"""Run the Pi staging probe against an isolated Smoothie Server board."""

import argparse
import hashlib
import http.client
import json
import os
from pathlib import Path
import re
import runpy
import secrets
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


def disk_digest(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def verify_panel_publication(content, report):
    path = report.get("path")
    if not isinstance(path, str) or not re.fullmatch(r"/sd/www/sc-stage-[0-9a-f]{32}\.gcode", path):
        raise RuntimeError("Unexpected reviewed publication path")
    published = content / Path(path).name
    if (published.is_symlink() or list(content.glob("sc-stage-*")) != [published]
            or published.stat().st_size != 4 or published.read_bytes() != b"G21\n"):
        raise RuntimeError("Reviewed file does not match the only controller publication")


def provision_fixture(card):
    tool = Path(__file__).resolve().parents[3] / "distribution/pi-image/prepare_installation.py"
    return runpy.run_path(str(tool))["provision"](card, card.stat())


def verified_build(events):
    builds = [event.get("firmware_version") for event in events
              if event.get("type") == "result" and event.get("pinned_build_transfer_and_selection") is True]
    if len(builds) != 1 or not isinstance(builds[0], str) or not re.fullmatch(r"[a-zA-Z0-9._+-]{1,128}", builds[0]):
        raise RuntimeError("Missing or ambiguous verified simulator firmware version")
    return builds[0]


def run_panel(image, scratch, port, content, installation, firmware_version):
    tools = Path(__file__).resolve().parents[3] / "distribution/pi-qemu"
    original = disk_digest(image)
    if original != os.environ.get("SC_QEMU_DISK_SHA256"):
        raise RuntimeError("Input image differs from the pinned disk")
    seeded = subprocess.run(["bash", tools / "prepare_travel.sh", image, scratch,
                             "pi-printer-transfer", str(port), installation, firmware_version], stdout=subprocess.PIPE, check=True)
    cache = Path(json.loads(seeded.stdout)["directory"])
    digest = disk_digest(cache / "disk.img")
    env = dict(os.environ, SC_QEMU_DISK_SHA256=digest, SC_QEMU_CACHE=str(cache),
               SC_QEMU_TEST_SCENARIO="local-program-review-printer-transfer")
    result = subprocess.run(["bash", tools / "run.sh", "--ephemeral", "--test-controller-port",
                             str(port), "--test", cache / "results"], env=env, stdout=subprocess.PIPE,
                            text=True)
    print(result.stdout, end="", flush=True)
    result.check_returncode()
    reports = [json.loads(line) for line in result.stdout.splitlines() if line.startswith("{")]
    matches = [r for r in reports if r.get("type") == "result" and r.get("test") == "printer selection handoff"]
    if len(matches) != 1 or disk_digest(cache / "disk.img") != digest:
        raise RuntimeError("Missing or ambiguous printer replay, or modified backing image")
    verify_panel_publication(content, matches[0])
    if (content / "sc-installation-id.txt").read_bytes() != f"sc-installation-v1:{installation}\n".encode():
        raise RuntimeError("Provisioned installation marker changed during transfer")
    print(json.dumps({"type":"result", "test":"controller publication readback",
                      "firmware_version":firmware_version, "provisioned_marker_verified":True, "source_sha256":original, "fixture_sha256":digest, "path":matches[0]["path"],
                      "captures":str(cache / "results")}), flush=True)


def supervisor_tail(log):
    # The supervisor writes arbitrary firmware bytes. A truncated character must
    # never mask the original probe exception.
    end = log.seek(0, os.SEEK_END)
    log.seek(max(0, end - 8000))
    return log.read(8000).decode("utf-8", errors="backslashreplace")


def run(args, root, *, panel=False, firmware_version=None):
    board = root / "board0"
    board.mkdir(mode=0o700)
    (board / "state").mkdir(mode=0o700)
    (board / "state/mac").write_text("02:00:00:02:00:01\n")
    content = board / "sd/www"
    (board / "sd").mkdir(mode=0o700)
    content.mkdir(mode=0o700)
    (board / "sd/config.ini").write_text(CONFIG)
    (content / "fixture-ready.txt").write_bytes(b"staging fixture ready\n")
    if panel:
        installation = provision_fixture(board / "sd")
    else:
        # Bind the comment-only playback test to this temporary simulator.
        nonce = secrets.token_hex(24)
        (content / "playback-fixture.txt").write_bytes(nonce.encode("ascii"))
        (content / "sc-installation-id.txt").write_bytes(b"sc-installation-v1:626f1b82d25d354c2080f7ca681e0855\n")
    library = root / "program-library"
    library.mkdir(mode=0o700)
    (library / "fixture.nc").write_bytes(b"; fixture\n")
    (library / "linked.nc").symlink_to("fixture.nc")
    port = find_port_pair()
    with (root / "supervisor.log").open("w+b") as log:
        process = subprocess.Popen(
            [str(args.supervisor), "--root", str(root), "--firmware", str(args.firmware),
             "--runtime", "/usr/lib", "--user-network-port-base", str(port), "--boards", "1"],
            stdout=log, stderr=subprocess.STDOUT,
        )
        try:
            wait_for_http(process, port)
            # FreeRTOS can briefly reset a new connection after closing the readiness request.
            time.sleep(0.7)
            if panel:
                run_panel(args.panel_image, args.scratch, port, content, installation, firmware_version)
            else:
                result = subprocess.run([str(args.probe), str(port), str(content), nonce], stdout=subprocess.PIPE,
                                        text=True, timeout=160)
                print(result.stdout, end="", flush=True)
                result.check_returncode()
                firmware_version = verified_build(json.loads(line) for line in result.stdout.splitlines()
                                                  if line.startswith("{"))
            process.terminate()
            if process.wait(timeout=15) != 0:
                raise RuntimeError("Firmware supervisor failed to shut down cleanly")
        except BaseException:
            print(json.dumps({"type": "error", "supervisor_tail": supervisor_tail(log)}), flush=True)
            raise
        finally:
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=15)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()
    return firmware_version


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("supervisor", "firmware", "probe", "scratch"):
        parser.add_argument(name, type=lambda value: Path(value).resolve(strict=True))
    parser.add_argument("--panel-image", type=lambda value: Path(value).resolve(strict=True))
    args = parser.parse_args()
    if args.panel_image:
        source = Path(os.environ.get("SC_QEMU_SOURCE", ""))
        if (not os.environ.get("NI_BUILD_REMOTE_JOB") or not source.is_absolute()
                or not all((source / name).is_file() for name in ("vmlinuz", "initrd.img"))
                or not (args.scratch / ".scratch-reaper").is_file() or not args.panel_image.is_file()):
            parser.error("Panel replay requires a remote job, marked scratch, disk and local SC_QEMU_SOURCE boot files")
    for program in (args.supervisor, args.firmware, args.probe):
        if not program.is_file() or not os.access(program, os.X_OK):
            parser.error(f"Fixture input must be executable: {program}")
    with tempfile.TemporaryDirectory(prefix="v2-staging-", dir=args.scratch) as temporary:
        firmware_version = run(args, Path(temporary))
    if args.panel_image:
        with tempfile.TemporaryDirectory(prefix="v2-panel-", dir=args.scratch) as temporary:
            run(args, Path(temporary), panel=True, firmware_version=firmware_version)


if __name__ == "__main__":
    main()
