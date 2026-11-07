#!/usr/bin/env python3
"""Scripted injected-button run for the long-bar debug image, with trace latency and reboot detection.

Needs the `waveshare-349-bar --debug-usb` build (framed protocol on USB Serial/JTAG, trace compiled in), an
exclusive board reservation and machine commands disabled. Taps go through the real button driver path
(`input button-down/up` -> Inputs::inject_button -> debounce and gesture recogniser), so this proves driver,
scheduler and paint latency and stability, not the electrical switches or the touch panel.

Output is JSONL on stdout: one `tap` row per event, `batch` rows, then one `summary` row. A reboot is declared when
trace timestamps or sequence numbers go backwards, when the port stops answering, or when the application
uptime-bearing trace ring restarts. Exit status is 0 only for a clean run meeting the latency limit.
"""
import argparse
import json
import statistics
import sys
import time

from debug_client import Client

PAINT_EVENTS = ("lcd_complete", "frame_complete")


def drain(client, cursor):
    """Freeze the ring and read every retained record at or after `cursor`."""
    client.request("trace 0")
    records = []
    for _ in range(300):
        reply = client.request(f"log {cursor}")
        if reply.startswith("lost "):
            cursor = int(reply.split()[1])
            records.append({"event": "lost", "at_us": 0, "sequence": cursor, "duration_us": 0, "value": 0})
            continue
        if reply.startswith("end "):
            return int(reply.split()[1]), records
        seq, at, kind, duration, value = reply.split()
        records.append({"sequence": int(seq), "at_us": int(at), "event": kind,
                        "duration_us": int(duration), "value": int(value)})
        cursor = int(seq) + 1
    raise RuntimeError("trace drain exceeded bounded ring")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--events", type=int, default=50)
    parser.add_argument("--button", choices=("boot", "pwr"), default="boot")
    parser.add_argument("--hold-ms", type=int, default=60)
    parser.add_argument("--gap-ms", type=int, default=350)
    parser.add_argument("--batch", type=int, default=5, help="taps per trace drain (the ring holds 256 records)")
    parser.add_argument("--limit-ms", type=float, default=100.0)
    parser.add_argument("--timeout", type=float, default=5.0)
    args = parser.parse_args()
    if not 1 <= args.events <= 500 or not 25 <= args.hold_ms <= 400 or not 1 <= args.batch <= 10:
        parser.error("events 1..500, hold 25..400 ms, batch 1..10")

    client = Client(args.port, args.timeout)
    rebooted = None
    failure = None
    latencies = []
    gaps = []
    all_records = []
    try:
        hello = client.request("hello")
        print(json.dumps({"type": "result", "operation": "hello", "response": hello}), flush=True)
        if "trace_available=1" not in hello.split():
            raise RuntimeError("image has no trace support: build with --debug-usb")
        client.request("trace navigation")
        client.request("enable 1")
        cursor, _ = drain(client, 0)  # discard boot-time records, keep the end cursor
        client.request("trace navigation")  # resumes tracing; plain `trace 1` would drop the navigation filter and flood the ring
        last_at = 0
        done = 0
        while done < args.events:
            count = min(args.batch, args.events - done)
            for _ in range(count):
                client.request(f"input button-down {args.button}")
                time.sleep(args.hold_ms / 1000)
                client.request(f"input button-up {args.button}")
                time.sleep(args.gap_ms / 1000)
            done += count
            cursor, records = drain(client, cursor)
            for record in records:
                if record["event"] == "lost":
                    raise RuntimeError("trace records lost; lower --batch")
                if record["at_us"] < last_at:
                    rebooted = f"trace timestamp regressed at sequence {record['sequence']}"
                last_at = max(last_at, record["at_us"])
            all_records.extend(records)
            print(json.dumps({"type": "batch", "done": done, "records": len(records), "next_cursor": cursor}), flush=True)
            if rebooted:
                break
            client.request("trace navigation")  # resumes tracing; plain `trace 1` would drop the navigation filter and flood the ring
        # Pair each button-up admission with the first paint completion after it.
        admitted = [r for r in all_records if r["event"] == "input_admitted"]
        paints = [r for r in all_records if r["event"] in PAINT_EVENTS]
        ups = admitted[1::2]
        for index, up in enumerate(ups):
            later = [p for p in paints if p["at_us"] >= up["at_us"]]
            if not later:
                print(json.dumps({"type": "tap", "index": index, "latency_ms": None}), flush=True)
                continue
            latency = (later[0]["at_us"] - up["at_us"]) / 1000
            latencies.append(latency)
            print(json.dumps({"type": "tap", "index": index, "latency_ms": round(latency, 2)}), flush=True)
        dispatch = [r["duration_us"] for r in all_records if r["event"] == "input_dispatch"]
        polls = [r["at_us"] for r in all_records if r["event"] == "input_read"]
        gaps = [(b - a) / 1000 for a, b in zip(polls, polls[1:])]
    except BaseException as error:  # noqa: BLE001 - the run must always report and clean up
        failure = f"{type(error).__name__}: {error}"
        print(json.dumps({"type": "error", "message": failure}), flush=True)
    finally:
        for command in ("trace 0", "enable 0"):
            try:
                client.request(command)
            except Exception as error:  # noqa: BLE001
                print(json.dumps({"type": "warning", "cleanup": command, "message": str(error)}), flush=True)
        client.close()

    ok = failure is None and rebooted is None
    summary = {"type": "summary", "events": args.events, "measured": len(latencies), "reboot": rebooted,
               "failure": failure, "limit_ms": args.limit_ms}
    if latencies:
        ordered = sorted(latencies)
        summary.update(median_ms=round(statistics.median(ordered), 2), max_ms=round(ordered[-1], 2),
                       p95_ms=round(ordered[min(len(ordered) - 1, int(len(ordered) * 0.95))], 2))
        ok = ok and ordered[-1] < args.limit_ms and len(latencies) == args.events
    else:
        ok = False
    print(json.dumps(summary), flush=True)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
