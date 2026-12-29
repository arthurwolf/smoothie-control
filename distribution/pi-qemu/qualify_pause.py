"""Run the packaged panel with a disposable USB peer and retain the wire transcript."""
import json
import os
from pathlib import Path
import subprocess
import sys
import threading

HERE = Path(__file__).resolve().parent


def require_playback(commands, require_identity):
    observed = False
    identified = not require_identity
    for command in commands:
        if command == b"M115\n":
            identified = True
            observed = False
        elif command == b"progress\n" and identified:
            observed = True
    if not observed:
        raise ValueError("Missing playback observation for current controller session")


READS = {b"M115\n", b"M105\n", b"$G\n", b"M27\n", b"M27 -b\n", b"progress\n", b"get status\n", b"?\n"}


def checked_commands(events, expected=None, lost=False):
    result = dict(type="result", pause_received=expected == b"M25\n", stop_received=expected == b"M112\n")
    if not events or events[-1] != result:
        raise ValueError("Unexpected peer result")
    commands = []
    withheld = False
    marker = {b"M25\n": "pause_ack_withheld", b"M112\n": "stop_ack_withheld"}.get(expected)
    for index, event in enumerate(events[:-1]):
        if index == 0 and event["type"] == "ready":
            continue
        if (lost and marker and event == {"type": marker} and not withheld and
                index > 0 and events[index - 1].get("type") == "command" and commands[-1:] == [expected]):
            withheld = True
            continue
        if event["type"] != "command":
            raise ValueError("Unexpected peer event")
        commands.append(bytes.fromhex(event["wire_hex"]))
    if withheld != lost:
        raise ValueError("Wrong acknowledgement fixture")
    if [command for command in commands if command not in READS] != ([] if expected is None else [expected]):
        raise ValueError("Unexpected controller write sequence")
    return commands


def validate(events, lost):
    commands = checked_commands(events, b"M25\n", lost)
    split = commands.index(b"M25\n")
    require_playback(commands[:split], True)
    require_playback(commands[split + 1:], lost)


def validate_stop(events, lost=False):
    commands = checked_commands(events, b"M112\n", lost)
    split = commands.index(b"M112\n")
    require_playback(commands[:split], True)
    if lost:
        require_playback(commands[split + 1:], True)


def validate_denial(events, wrong_usb):
    commands = checked_commands(events)
    if wrong_usb and commands:
        raise ValueError("Unexpected traffic to a mismatched controller")
    if not wrong_usb:
        require_playback(commands, True)


def validate_discovery(events):
    if len(events) < 4 or events[0] != {"type": "ready"} or events[2] != {"type": "v2_usb_welcome_sent"}:
        raise ValueError("Missing V2 welcome on the first command")
    read = b"cat /sd/config.ini -d\n"
    commands = checked_commands(events[:2] + events[3:], read)
    if commands[0] != b"M115\n" or commands.count(b"M115\n") != 1:
        raise ValueError("Discovery must use one verified session")
    index = commands.index(read)
    for window in (commands[:index], commands[index + 1:]):
        if not {b"get status\n", b"M27\n"}.issubset(window):
            raise ValueError("Missing motion or playback observations around discovery")


SCENARIOS = {
    "pi-v2-discovery": ("operator-v2-discovery",),
    "pi-pause": ("operator-pause", "operator-pause-lost-ack"),
    "pi-cancel-unverified": ("operator-cancel-unverified",),
    "pi-pause-disabled": ("operator-pause-disabled",),
    "pi-pause-wrong-usb": ("operator-pause-wrong-usb",),
    "pi-software-stop": ("operator-software-stop", "operator-software-stop-lost-ack"),
    "pi-software-stop-disabled": ("operator-software-stop-disabled",),
}


def validate_scenario(scenario, events):
    if (len(events) < 2 or events[0] != {"type": "ready"} or
            any(not isinstance(event, dict) or not isinstance(event.get("type"), str)
                or (event["type"] == "command" and not isinstance(event.get("wire_hex"), str))
                for event in events)):
        raise ValueError(f"Invalid peer transcript for {scenario}")
    if scenario == "operator-v2-discovery":
        validate_discovery(events)
    elif scenario in SCENARIOS["pi-pause"]:
        validate(events, scenario == "operator-pause-lost-ack")
    elif scenario in SCENARIOS["pi-software-stop"]:
        validate_stop(events, scenario == "operator-software-stop-lost-ack")
    elif scenario in ("operator-cancel-unverified", "operator-pause-disabled", "operator-software-stop-disabled", "operator-pause-wrong-usb"):
        validate_denial(events, scenario == "operator-pause-wrong-usb")
    else:
        raise ValueError(f"Unknown peer scenario: {scenario}")


def replay(work, scenario):
    lost = scenario == "operator-pause-lost-ack"
    authorized = scenario == "operator-pause" or lost
    output = work / scenario
    output.mkdir()
    sock = work / "peer.sock"
    args = [sys.executable, "-B", str(HERE / "pause_controller_fixture.py"), str(sock)]
    if scenario == "operator-v2-discovery":
        args.extend(["--idle", "--v2-greeting", "--discovery-marker", str(output / "read-requested")])
    elif authorized:
        args.append("--expect-pause")
    elif scenario in SCENARIOS["pi-software-stop"]:
        args.append("--expect-stop")
        if scenario == "operator-software-stop-lost-ack":
            args.append("--drop-stop-ack")
    if lost:
        args.append("--drop-pause-ack")
    lines = []
    with subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) as peer:
        reader = None
        try:
            lines.append(peer.stdout.readline())
            if json.loads(lines[0]).get("type") != "ready":
                raise RuntimeError("USB fixture did not become ready")
            reader = threading.Thread(target=lines.extend, args=(peer.stdout,))
            reader.start()
            subprocess.run(["bash", str(HERE / "run.sh"), "--ephemeral", "--offline",
                            "--test", str(output), "--test-controller-usb", str(sock)],
                           env=dict(os.environ, SC_QEMU_TEST_SCENARIO=scenario, OMP_THREAD_LIMIT="1"), check=True)
            if peer.wait(timeout=30):
                raise RuntimeError("USB peer rejected the command stream")
        finally:
            if peer.poll() is None:
                peer.terminate()
                peer.wait(timeout=10)
            if reader is not None:
                reader.join()
            (output / "commands.jsonl").write_text("".join(lines))
    events = [json.loads(line) for line in lines]
    validate_scenario(scenario, events)
    print(json.dumps(dict(type="result", scenario=scenario, status="passed")), flush=True)


if __name__ == "__main__":
    if not os.environ.get("NI_BUILD_REMOTE_JOB"):
        sys.exit("Dispatcher required")
    root = Path(sys.argv[1]).resolve(strict=True)
    if not (root / ".scratch-reaper").is_file() or root != Path(os.environ["SC_QEMU_CACHE"]).resolve():
        sys.exit("Expected the disposable guest directory")
    for name in SCENARIOS[sys.argv[2]]:
        replay(root, name)
