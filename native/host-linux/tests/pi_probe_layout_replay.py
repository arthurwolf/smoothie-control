#!/usr/bin/env python3
"""Replay all authored Probe and reference layouts with a synthetic serial endpoint."""
import argparse
import json
import os
from pathlib import Path
import pty
import shutil
import subprocess
import threading

from app_machine_replay import POLL_REQUESTS, controller

# The seven rows enter each distinct authored body. Every physical Pi machine
# family also enters from its own alias on a full-size panel.
LAYOUTS = (
    ("cnc", 480, 320, "rect"),
    ("cnc", 800, 480, "rect"),
    ("cnc", 480, 480, "round"),
    ("cnc", 300, 320, "rect"),
    ("cnc", 480, 128, "rect"),
    ("cnc", 400, 240, "rect"),
    ("cnc", 640, 172, "rect"),
    ("printer", 800, 480, "rect"),
    ("laser", 800, 480, "rect"),
)
ICONS = ("arrow-bar-to-down", "arrow-left", "player-stop", "grid-3x3", "refresh", "target", "home")
HOME = '''schema_version: "0.1"
id: probe-replay-home
root:
  kind: container
  id: root
  layout: {justify: center, align: center}
  children:
    - kind: button
      id: open_probe
      text: Probe
      layout: {width: 120, height: 48}
      events:
        activate:
          - {kind: navigate, target: probe.yaml, mode: push}
'''


def stage(root, examples, family):
    sources = root / "data/screens/src"
    interface = sources / family
    interface.mkdir(parents=True)
    (interface / "interface.yaml").write_text(
        f'schema_version: "0.1"\nid: {family}\ntitle: Replay\ndescription: Probe test\n')
    (interface / "package.yaml").write_text(
        f'schema_version: "0.1"\npackage_id: {family}\npackage_version: "0.1.0"\nentry_screen: home.yaml\n')
    (interface / "home.yaml").write_text(HOME)
    shutil.copyfile(examples / "interface-sets" / family / "probe.yaml", interface / "probe.yaml")
    shared = sources / "shared"
    common = shared / "machine-v1/common"
    common.mkdir(parents=True)
    shutil.copyfile(examples / "shared-screens/machine-v1/common/probe.yaml", common / "probe.yaml")
    (shared / "icons").mkdir()
    for icon in ICONS:
        shutil.copyfile(examples / "shared-screens/icons" / (icon + ".png"),
                        shared / "icons" / (icon + ".png"))


def replay(args, family, width, height, shape, pi, probe_signal=None, generation="v1"):
    label = f"{family}-{width}x{height}-{shape}-{'pi' if pi else 'host'}"
    if probe_signal is not None:
        label += f"-{generation}-probe-{probe_signal}"
    root = args.workspace / label
    stage(root, args.examples, family)
    out, state = root / "frames", root / "state"
    out.mkdir()
    state.mkdir()
    back, stop = ("n14", "n15") if height < 160 else ("n15", "n16")
    env = os.environ.copy()
    for key in ("SC_MACHINE_SERIAL", "SC_MACHINE_HTTP_ORIGIN", "SC_MACHINE_GENERATION", "SC_HOST_TARGET"):
        env.pop(key, None)
    if pi:
        env["SC_HOST_TARGET"] = "pi"
    env.update(SC_HOST_EMULATED="1", SC_PI_TEST_SEMANTICS="1")
    master, slave = pty.openpty()
    profile = state / "machine.yaml"
    observations = 'axes: "XYZ"\nobserve_endstops: true\n'
    profile.write_text(f"version: 1\ngeneration: {generation}\ntransport: serial\nendpoint: {os.ttyname(slave)}\n" + observations)
    done, requests = threading.Event(), []
    firmware = b"Smoothieware2" if generation == "v2" else b"Smoothieware"
    transitions = probe_signal == "interrupt"
    contact_history = []

    def contact_after_frame():
        # Change only the probe field of M119 after each captured frame.
        # Other endstops and ordinary status polling stay live throughout.
        for index, value in ((5, 1), (4, 2), (3, 0), (2, None), (-1, 1)):
            if index < 0 or (out / f"frame-{index:02}.png").exists():
                if not contact_history or value != contact_history[-1]:
                    contact_history.append(value)
                return value

    # Give a missing reading more than the three-second stale interval.
    steps = ["--wait", "5000", "--wait", "3900", "--wait", "3900", "--wait", "3900"] if transitions else []
    # A running file keeps software Stop visible on all seven variants.
    # Never activate the stop or offer probe cycles in this read-only replay.
    endpoint = threading.Thread(target=controller, args=(master, done, requests, [], firmware),
                                kwargs={"probe_signal": contact_after_frame if transitions else probe_signal,
                                        "playing": True})
    endpoint.start()
    try:
        result = subprocess.run([args.app, "--sd", root, state, out, str(width), str(height),
                                 "--theme", args.theme, "--shape", shape, "--wait", "3900",
                                 "--tap-id", "open_probe", *steps, *(["--tap-id", back] if pi else [])],
                                env=env, text=True, capture_output=True, timeout=90)
    finally:
        done.set()
        endpoint.join()
        os.close(master)
        os.close(slave)
    if result.returncode:
        painted = [json.loads(line.partition(" ")[2]) for line in result.stdout.splitlines()
                   if line.startswith("SC_TEST_FRAME ")]
        displayed = [(bytes.fromhex(row["screen"]).decode(),
                      [bytes.fromhex(node["id"]).decode() for node in row["nodes"]])
                     for row in painted[-2:]]
        raise AssertionError(f"{label} exited {result.returncode}: {result.stderr[-700:]} frames={displayed!r}")
    extra = {b"G28.6", b"M119"}
    if not requests or requests[0] != b"M115" or not extra <= set(requests) <= POLL_REQUESTS | extra:
        raise AssertionError(f"{label} unexpected serial requests {requests!r}")
    reports = [json.loads(line) for line in result.stdout.splitlines() if line.startswith("{")]
    frames = [json.loads(line.partition(" ")[2]) for line in result.stdout.splitlines()
              if line.startswith("SC_TEST_FRAME ")]
    if not reports or len(reports) != len(frames) or any(row["failed_reads"] or row["missing_assets"] for row in reports):
        raise AssertionError(f"{label} incomplete frame evidence {reports!r}")
    if any(row["truncated"] for row in frames):
        raise AssertionError(f"{label} truncated semantic frame")
    routes = [bytes.fromhex(row["screen"]).decode() for row in frames]
    if any(state.glob("probe-*")):
        raise AssertionError(f"{label} persisted settings for an unbound controller")
    if not pi:
        # Endstop observation alone only qualifies this page on a Pi. An
        # ordinary host still needs its own configured probe profile.
        ids = {bytes.fromhex(node["id"]).decode() for node in frames[-1]["nodes"]}
        if "capability_discovery" not in ids or ids & {"probe_catalogue", "pi_probe_storage"}:
            raise AssertionError(f"{label} leaked the Pi-only route: {routes!r} {ids!r}")
        print(json.dumps({"type": "result", "case": label, "routes": routes,
                          "wire_requests": len(requests)}), flush=True)
        return
    if routes[-2:] != ["machine-v1-common-probe", "probe-replay-home"]:
        raise AssertionError(f"{label} unexpected route {routes}")
    signal_id = "n5" if height < 160 else "n6"
    signals = []
    if transitions and contact_history != [1, None, 0, 2, 1]:
        raise AssertionError(f"{label} incomplete contact changes {contact_history!r}")
    expected = contact_history if transitions else [probe_signal]
    if len(frames) != len(expected) + 3 or routes[2:-1] != ["machine-v1-common-probe"] * len(expected):
        raise AssertionError(f"{label} lost a probe observation: {routes}")
    for frame, contact in zip(frames[2:-1], expected):
        nodes = {bytes.fromhex(node["id"]).decode(): node for node in frame["nodes"]}
        for key in (back, stop):
            if key not in nodes or not nodes[key]["button"] or not nodes[key]["enabled"]:
                raise AssertionError(f"{label} missing exit {key}: {list(nodes)}")
        if "probe_catalogue" in nodes:
            raise AssertionError(f"{label} offered cycles without a feedback provider")
        signal = bytes.fromhex(nodes.get(signal_id, {}).get("text", "")).decode()
        signals.append(signal)
        if contact in (0, 1) and signal != ("Probe open", "Probe triggered")[contact]:
            raise AssertionError(f"{label} incorrect contact indication {signals!r}")
        if contact not in (0, 1) and signal not in ("", "Probe signal unavailable"):
            raise AssertionError(f"{label} invented contact state {signals!r}")
        if transitions and contact is None and signal != "Probe signal unavailable":
            raise AssertionError(f"{label} stale probe signal was not identified: {signals!r}")
        status = bytes.fromhex(nodes.get("pi_probe_storage", {}).get("text", "")).decode()
        if status != "Settings · Session only · probing unavailable":
            raise AssertionError(f"{label} unexpected probe storage status {status!r}: {list(nodes)}")
    print(json.dumps({"type": "result", "case": label, "status": status, "routes": routes,
                      "signal": signals if transitions else signals[0], "wire_requests": len(requests)}), flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("app", "workspace", "examples", "theme"):
        parser.add_argument("--" + key, type=Path, required=True)
    args = parser.parse_args()
    cases = [(*layout, True) for layout in LAYOUTS]
    cases.append((*LAYOUTS[1], False))
    cases.extend((*LAYOUTS[1], True, signal, generation)
                 for generation in ("v1", "v2") for signal in (0, 1, 2, "interrupt"))
    failures = 0
    for case in cases:
        try:
            replay(args, *case)
        except (AssertionError, subprocess.TimeoutExpired) as error:
            failures += 1
            print(json.dumps({"type": "error", "fixture": case, "reason": str(error)}), flush=True)
    if failures:
        raise SystemExit(f"{failures} of {len(cases)} probe replays failed")


if __name__ == "__main__":
    main()
