#!/usr/bin/env python3
"""Exercise the Pi panel with a disposable serial endpoint and a forged probe setting."""
import argparse
import json
import os
from pathlib import Path
import pty
import threading

from app_machine_replay import POLL_REQUESTS, controller
from pi_settings_persistence_replay import run

SCREEN = '''schema_version: "0.1"
id: probe-owner-replay
root:
  kind: container
  id: root
  layout: {direction: column}
  children:
    - kind: text
      id: status
      text: "No report"
      bindings:
        text: 'EXPRESSION'
      layout: {height: 64}
    - kind: button
      id: forge_saved
      text: "Try a forged update"
      layout: {height: 60}
      events:
        activate:
          - {kind: set_setting, key: probe.status, value: "Saved"}
          - {kind: set_setting, key: probe.save, value: "forged"}
'''

EXPRESSION = (
    '(live.controller_identity.status ?? "") == "verified" && '
    '(live.controller_identity.device_binding ?? "") == "endpoint_only" && '
    'contains(settings.probe.owner ?? "", "session:") && '
    '(settings.probe.status ?? "") == "Session only · probing unavailable" && '
    '(settings.probe.save ?? "") == "" && !(settings.probe.retry ?? true) '
    '? "Session only" : "No report"'
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--app", type=Path, required=True)
    parser.add_argument("--theme", type=Path, required=True)
    parser.add_argument("--workspace", type=Path, required=True)
    args = parser.parse_args()
    app, theme = args.app.resolve(), args.theme.resolve()
    # Tapping can also paint focus and a rejection message. Compare the
    # complete pixels at each step with an identically exercised control.
    steps = ["--wait", "3000", "--tap-id", "forge_saved"]
    expected = run(app, theme, args.workspace / "expected", False,
                   screen=SCREEN.replace("EXPRESSION", '"Session only"'), steps=steps)
    baseline = run(app, theme, args.workspace / "baseline", False,
                   screen=SCREEN.replace("EXPRESSION", '"No report"'), steps=steps)
    if len(expected) != 3 or len(baseline) != 3 or any(a == b for a, b in zip(expected, baseline)):
        raise AssertionError("Session-only status is not visible in the reference frames")

    root = args.workspace / "endpoint"
    state = root / "state"
    state.mkdir(parents=True)
    master, slave = pty.openpty()
    profile = state / "machine.yaml"
    document = f"version: 1\ngeneration: v1\ntransport: serial\nendpoint: {os.ttyname(slave)}\n"
    profile.write_text(document)
    stop, requests = threading.Event(), []
    endpoint = threading.Thread(target=controller, args=(master, stop, requests, [], b"Smoothieware"))
    semantic = []
    endpoint.start()
    try:
        frames = run(app, theme, root, False, screen=SCREEN.replace("EXPRESSION", EXPRESSION),
                     steps=steps, semantic_frames=semantic, expected_screen="probe-owner-replay")
    finally:
        stop.set()
        endpoint.join()
        os.close(master)
        os.close(slave)
    if not requests or requests[0] != b"M115" or not set(requests) <= POLL_REQUESTS:
        raise AssertionError(f"Unexpected probe settings traffic: {requests!r}")
    labels = [[bytes.fromhex(node["text"]).decode() for node in row["nodes"]
               if bytes.fromhex(node["id"]).decode() == "status"] for row in semantic]
    matches = ["expected" if image == reference else "baseline" if image == empty else "other"
               for image, reference, empty in zip(frames, expected, baseline)]
    if len(frames) != 3 or labels[-2:] != [["Session only"], ["Session only"]] or matches[-2:] != ["expected"] * 2:
        raise AssertionError(f"Session-only forgery replay failed: status={labels!r}, pixels={matches!r}")
    if any(state.glob("probe-*")) or profile.read_text() != document:
        raise AssertionError("An endpoint without tool evidence changed persistent settings")
    print(json.dumps({"type": "result", "test": "Pi unbound probe owner and forged setting",
                      "frames": len(frames), "wire_requests": len(requests), "status": labels, "pixels": matches}))


if __name__ == "__main__":
    main()
