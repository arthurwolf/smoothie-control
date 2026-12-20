"""Matched round-panel replay. Run under exclusive custody from the repo root.
Requires the verified local-only build and held rescue. The default tests the
AI edit interface with its catalogue warning. Add --printer-demo BATCH for
one cold boot of the temporary demo, with BATCH in 0, 1, 2. No flashing or
interface changes.
"""

import json
import re
import subprocess
import sys
import time

demo = (len(sys.argv) == 4 and sys.argv[1:3] == ["--round-local-only", "--printer-demo"]
        and sys.argv[3] in ("0", "1", "2"))
if not __debug__ or (not demo and sys.argv[1:] != ["--round-local-only"]):
    raise SystemExit("Require --round-local-only and enabled checks")
client = [sys.executable, "-B", "firmware/tools/rescue_client.py"]
board = ["--serial", "80B54ED7B8E8"]


def report(kind, **data):
    print(json.dumps(dict(type=kind, **data)), flush=True)


def observe(command):
    r = subprocess.run(
        client + [command, *board], capture_output=True, check=True, text=True
    )
    v = json.loads(r.stdout)
    report("result", **{k: x for k, x in v.items() if k != "type"})
    assert v["held"] and v["settings_ready"] and not v["uploading"]
    return v


state = observe("status")
assert state["attempts"] < 3
p = subprocess.Popen(
    client + ["supervise", *board, "--seconds", "0", "--stdio"],
    stdin=subprocess.PIPE,
    stdout=subprocess.PIPE,
    text=True,
)


def req(cmd):
    p.stdin.write(cmd + "\n")
    p.stdin.flush()
    line = p.stdout.readline()
    if not line:
        raise ConnectionError("Panel supervisor closed during " + cmd.split()[0])
    r = json.loads(line)
    if not r["ok"]:
        raise ValueError((cmd, r))
    return r.get("value", "")


def info():
    value = req("info")
    fields = dict(re.findall(r"(\w+)=([^ ]+)", value))
    report(
        "info",
        **{
            k: v
            for k, v in fields.items()
            if k.startswith(
                (
                    "int8",
                    "ext8",
                    "hw_",
                    "screen",
                    "boot_mode",
                    "stage",
                    "trial_health",
                    "sdk_valid",
                    "machine_allowed",
                    "uptime_us",
                )
            )
        },
    )
    assert (
        fields["machine_allowed"] == "0" and fields["boot_mode"] == "s3_usb_local_only"
    )
    return fields


cursor = 0


def collect(label):
    global cursor
    req("trace 0")
    events = []
    for _ in range(260):
        row = req(f"log {cursor}").split()
        if row[0] == "end":
            cursor = int(row[1])
            break
        if row[0] == "lost":
            raise ValueError(("trace loss", cursor, row))
        events.append(row)
        cursor = int(row[0]) + 1
    report("trace", label=label, events=events)


def trial(label, cmd, delay):
    req("trace navigation")
    req("input " + cmd)
    time.sleep(delay)
    collect(label)


def replay_saved():
    req("input next")
    time.sleep(0.4)
    req("input activate")
    time.sleep(1)
    assert info()["screen"] == "home"
    for batch in range(3):
        req("trace navigation")
        time.sleep(2)
        collect(f"idle/{batch}")
        for i in range(-1, 10):
            for cmd in ["next", "previous"]:
                trial(f"{cmd}/{batch}/{i}", cmd, 0.45)
            trial(f"chooser/{batch}/{i}", "back", 0.4)
            if i == -1:
                assert info()["screen_catalogue"] == "1"
            trial(f"home/{batch}/{i}", "back", 0.55)
            if i == -1:
                assert info()["screen_catalogue"] == "0"
            trial(f"press/{batch}/{i}", "down 180 309", 0.24)
            trial(f"cancel/{batch}/{i}", "cancel", 0.45)
        info()
    for trace in ["0", "navigation", "0", "navigation"]:
        req("trace " + trace)
        t = time.monotonic()
        for _ in range(3):
            for command in ["next", "previous"]:
                req("input " + command)
        report("burst", trace=trace, admit_ms=1000 * (time.monotonic() - t))
        time.sleep(1)
        collect("burst" + trace)
    info()


def replay_demo():
    """Exercise the temporary printer demo without writing interface settings."""
    def tap(label, position, screen):
        req("input down " + position)
        time.sleep(0.18)
        trial(label, "up-pointer " + position, 1.55 if label.endswith("/-1") else 1.10)
        state = info()
        assert state["screen"] == screen and state["screen_error"] == "none"
        assert state["screen_pending"] == "0"

    batch = int(sys.argv[3])
    for index in range(-1, 10):
        suffix = f"/{batch}/{index}"
        tap("settings" + suffix, "228 250", "settings")
        if index == -1:
            req("trace navigation")
            time.sleep(1)
            collect("animation" + suffix)
        for step in range(4):
            trial(f"focus{step}" + suffix, "next", 0.39)
        tap("home" + suffix, "137 312", "home")


try:
    line = p.stdout.readline()
    report("progress", supervisor=line)
    assert "Supervising" in line
    report("result", hello=req("hello"))
    time.sleep(43)
    status = info()
    assert status["sdk_valid"] == "1" and status["trial_health"] == "1"
    if demo:
        assert status["screen_builtin"] == "1" and status["screen"] == "home"
    req("enable 1")
    if demo:
        replay_demo()
    else:
        replay_saved()
finally:
    if p.poll() is None:
        try:
            req("trace 0")
            req("enable 0")
        except (BrokenPipeError, ConnectionError):
            report("warning", message="Connection closed before cleanup acknowledgement")
        finally:
            try:
                p.stdin.close()
            except BrokenPipeError:
                pass
    for line in p.stdout:
        print(line, end="", flush=True)
    if p.wait() != 0:
        raise ValueError("supervision failed")
