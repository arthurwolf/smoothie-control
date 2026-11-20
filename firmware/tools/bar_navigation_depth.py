#!/usr/bin/env python3
"""Walk the built-in demo with injected navigation and log latency and memory per step (long-bar debug image).

Needs a debug image that records `nav_heap_int`, `nav_heap_psram` and `nav_turn_gap` (any `--debug-usb` build of this
tree) and an exclusive board claim. Each step injects one event (next/activate/back), waits for it to settle, freezes
the trace, and reads the records. Output is JSONL on stdout: one `step` row per event (latency from admission to the
first completed frame, new-screen flag, last heap readings, longest scheduler gap) and a final `summary` row.

The walk is deterministic for a given --seed: weighted random choice of next/activate/back, with back forced after
--max-run consecutive activates so the walk keeps exploring instead of sitting at maximum depth.
"""
import argparse
import json
import random
import sys
import time

from debug_client import Client

PAINT_EVENTS = ("frame_complete", "lcd_complete")


def drain(client, cursor):
    client.request("trace 0")
    records = []
    for _ in range(300):
        reply = client.request(f"log {cursor}")
        if reply.startswith("lost "):
            cursor = int(reply.split()[1])
            records.append({"event": "lost", "at_us": 0, "duration_us": 0, "value": 0})
            continue
        if reply.startswith("end "):
            return int(reply.split()[1]), records
        seq, at, kind, duration, value = reply.split()
        records.append({"sequence": int(seq), "at_us": int(at), "event": kind,
                        "duration_us": int(duration), "value": int(value)})
        cursor = int(seq) + 1
    raise RuntimeError("trace drain exceeded bounded ring")


# Screens that edit saved settings (Wi-Fi SSID/password, display, motion). The walk leaves them at once so a long random
# run never writes random values into the board's stored configuration.
SETTINGS_SCREENS = {"settings", "wifi", "wifi-networks", "display-settings", "motion", "about"}


def current_screen(client):
    # Composite consoles put the boot-health line (with screen=) in `info`; the legacy serial console only in `health`.
    for command in ("info", "health"):
        for token in client.request(command).split():
            if token.startswith("screen="):
                return token[len("screen="):]
    return None


def leave_settings(client, limit=6):
    """Send back until the screen is outside SETTINGS_SCREENS; returns the number of backs sent."""
    sent = 0
    while sent < limit:
        screen = current_screen(client)
        if screen not in SETTINGS_SCREENS:
            break
        client.request("input back")
        time.sleep(0.6)
        sent += 1
        if screen == "settings" and current_screen(client) == "settings":
            # Hardware back is ignored on the settings root screen (measured on the 2.41-inch board). Focus starts on
            # the first row, so `previous` wraps to the last row, the Home button; activating it returns to home.
            # Only used on this screen: on the Wi-Fi network list the last row is a network, which would save an SSID.
            client.request("input previous")
            time.sleep(0.5)
            client.request("input activate")
            time.sleep(0.8)
            sent += 1
    return sent


def request_with_retry(client, command):
    try:
        return client.request(command)
    except Exception:  # first request after a reset often times out; read-only commands are safe to repeat
        return client.request(command)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--steps", type=int, default=150)
    parser.add_argument("--settle-ms", type=int, default=700)
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--max-run", type=int, default=4)
    parser.add_argument("--timeout", type=float, default=5.0)
    # Opt-in: resume each step with `trace navigation` (filtered) instead of `trace 1` (everything). A plain `trace 1`
    # clears the navigation filter, and on boards whose scheduler turns every few milliseconds (polled touch) the
    # unfiltered scheduler records overflow the 256-record ring within the settle time. The filter drops nav_heap_*
    # records, so the heap columns are then null; read RAM with the debug `info` command instead.
    parser.add_argument("--navigation-filter", action="store_true")
    args = parser.parse_args()
    rng = random.Random(args.seed)
    client = Client(args.port, args.timeout)
    seen_scenes = set()
    entries = 0
    failure = None
    rows = []
    try:
        request_with_retry(client, "hello")
        client.request("trace navigation")
        client.request("enable 1")
        cursor, boot_records = drain(client, 0)
        for record in boot_records:  # retained start-up records (frame_*, nav_boot_backlight, heap), oldest first
            print(json.dumps({"type": "boot", **record}), flush=True)
        resume = "trace navigation" if args.navigation_filter else "trace 1"
        client.request(resume)
        run = 0
        for step in range(args.steps):
            roll = rng.random()
            command = "input back" if run >= args.max_run else (
                "input next" if roll < 0.45 else "input activate" if roll < 0.80 else "input back")
            run = run + 1 if command == "input activate" else 0
            started = time.time()
            reply = client.request(command)
            time.sleep(args.settle_ms / 1000)
            cursor, records = drain(client, cursor)
            escaped = leave_settings(client)
            if escaped:
                cursor, _ = drain(client, cursor)  # discard the escape's own records
            client.request(resume)
            admitted = [r for r in records if r["event"] == "input_admitted"]
            scenes = [r for r in records if r["event"] == "frame_scene"]
            new_scene = False
            for scene in scenes:
                if scene["duration_us"] not in seen_scenes:
                    seen_scenes.add(scene["duration_us"])
                    new_scene = True
                    entries += 1
            latency = None
            if admitted:
                later = [r for r in records if r["event"] in PAINT_EVENTS and r["at_us"] >= admitted[0]["at_us"]]
                if later:
                    latency = round((later[0]["at_us"] - admitted[0]["at_us"]) / 1000, 1)
            heap_int = [r for r in records if r["event"] == "nav_heap_int"]
            heap_psram = [r for r in records if r["event"] == "nav_heap_psram"]
            gaps = [r["duration_us"] / 1000 for r in records if r["event"] == "nav_turn_gap"]
            row = {"type": "step", "step": step, "command": command, "reply": reply[:20], "latency_ms": latency,
                   "new_scene": new_scene, "scene_instances_seen": len(seen_scenes),
                   "heap_int_free": heap_int[-1]["duration_us"] if heap_int else None,
                   "heap_int_largest": heap_int[-1]["value"] if heap_int else None,
                   "psram_free": heap_psram[-1]["duration_us"] if heap_psram else None,
                   "max_turn_gap_ms": round(max(gaps), 1) if gaps else 0,
                   "lost": any(r["event"] == "lost" for r in records), "left_settings": escaped, "wall_s": round(time.time() - started, 2)}
            rows.append(row)
            print(json.dumps(row), flush=True)
    except BaseException as error:  # noqa: BLE001 - always report and clean up
        failure = f"{type(error).__name__}: {error}"
        print(json.dumps({"type": "error", "message": failure}), flush=True)
    finally:
        for command in ("trace 0", "enable 0"):
            try:
                client.request(command)
            except Exception:  # noqa: BLE001
                pass
        client.close()
    lat = sorted(r["latency_ms"] for r in rows if r["latency_ms"] is not None)
    print(json.dumps({"type": "summary", "steps": len(rows), "scene_instances": len(seen_scenes), "failure": failure,
                      "median_latency_ms": lat[len(lat) // 2] if lat else None, "max_latency_ms": lat[-1] if lat else None}))
    return 0 if failure is None else 1


if __name__ == "__main__":
    sys.exit(main())
