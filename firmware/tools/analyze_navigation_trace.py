#!/usr/bin/env python3
"""Read-only navigation timing analysis for identity-bearing device traces.

Required diagnostic contract (not provided by legacy focus traces):
frame_scene: duration_us=screen instance, value=frame revision.
frame_assets: duration_us=pending asset count, value=frame revision.
frame_submit: duration_us=presentation identity, value=revision, first chunk only.
frame_complete: value=presentation identity captured at first-flush submission.
nav_origin: duration_us=navigation request id, value=console input request id.
The collector must supply verified source/target instances and trace_complete
only after the transition has settled. This tool cannot establish optical
response or infer those identities from screenshot snapshot generations.
"""
import argparse
import json
import statistics
from pathlib import Path


def analyze_trial(trial):
    source = trial["source_screen_instance_id"]
    target = trial["target_screen_instance_id"]
    if source == target:
        raise ValueError("same screen is not a navigation sample")
    if trial.get("trace_complete") is not True:
        raise ValueError("collector has not established transition completion")
    events = trial["events"]
    if not events or len(events) > 8192:
        raise ValueError("empty or oversized event collection")
    previous = None
    for event in events:
        if event.get("type") == "warning" or "lost_before" in event:
            raise ValueError("trace records lost")
        if previous is not None:
            if event["sequence"] != previous["sequence"] + 1:
                raise ValueError("trace sequence gap or duplicate")
            if event["at_us"] < previous["at_us"]:
                raise ValueError("trace timestamp regressed")
        previous = event
    admitted = [event for event in events if event["event"] == "input_admitted"
                and event["value"] == trial["input_request_id"]]
    if len(admitted) != 1:
        raise ValueError("missing or ambiguous exact input admission")
    admission = admitted[0]
    current = [event for event in events if event["sequence"] >= admission["sequence"]]
    if sum(event["event"] == "input_admitted" for event in current) != 1:
        raise ValueError("overlapping input admissions")
    if any(event["event"] in ("frame_failed", "flush_failed", "asset_failed") for event in current):
        raise ValueError("frame, flush or asset failure during navigation")
    origins = [event for event in current if event["event"] == "nav_origin"
               and event["value"] == trial["input_request_id"]]
    if len(origins) != 1 or not origins[0]["duration_us"]:
        raise ValueError("missing or ambiguous navigation origin")
    navigation = origins[0]["duration_us"]
    activated = [event for event in current if event["event"] == "nav_activate"
                 and event["value"] == navigation]
    presented = [event for event in current if event["event"] == "nav_present"
                 and event["value"] == navigation]
    if (len(activated) != 1 or len(presented) != 1
            or not origins[0]["sequence"] < activated[0]["sequence"] < presented[0]["sequence"]):
        raise ValueError("missing or ambiguous matching navigation stages")
    # Composition emits frame_scene directly before ScreenChangeTrace::presented.
    # Bind the request to that scene; merely finding a later target is insufficient.
    scene = current[current.index(presented[0]) - 1]
    if scene["event"] != "frame_scene" or scene["duration_us"] != target:
        raise ValueError("navigation presentation is not bound to target instance")
    frames = [event for event in current if event["event"] == "frame_scene"
              and event["duration_us"] == target]
    if not frames:
        raise ValueError("no identified target-screen frame")
    if frames[0]["sequence"] <= origins[0]["sequence"]:
        raise ValueError("target frame precedes navigation origin")
    final = frames[-1]
    revision = final["value"]
    assets = [event for event in current if event["event"] == "frame_assets"
              and event["value"] == revision and event["sequence"] > final["sequence"]]
    if len(assets) != 1 or assets[0]["duration_us"] != 0:
        raise ValueError("final target frame is not unambiguously asset-ready")
    submissions = [event for event in current if event["event"] == "frame_submit"
                   and event["value"] == revision and event["sequence"] > assets[0]["sequence"]]
    if len(submissions) != 1:
        raise ValueError("missing or ambiguous asset-ready frame submission")
    submission = submissions[0]
    complete = [event for event in current if event["event"] == "frame_complete"
                and event["value"] == submission["duration_us"]
                and event["sequence"] > submission["sequence"]]
    if len(complete) != 1:
        raise ValueError("missing or ambiguous final-frame completion")
    completed = complete[0]
    heap_samples = [event for event in current
                    if event["event"] == "nav_heap_int" and event["sequence"] <= completed["sequence"]]
    return {"input_request_id": trial["input_request_id"],
            "navigation_request_id": origins[0]["duration_us"],
            "source_screen_instance_id": source, "target_screen_instance_id": target,
            "final_revision": revision,
            "first_target_frame_ms": (frames[0]["at_us"] - admission["at_us"]) / 1000,
            "lcd_complete_ms": (completed["at_us"] - admission["at_us"]) / 1000,
            "navigation_to_lcd_complete_ms": (completed["at_us"] - origins[0]["at_us"]) / 1000,
            "activation_to_lcd_complete_ms": (completed["at_us"] - activated[0]["at_us"]) / 1000,
            "sampled_min_internal_free_bytes": min((event["duration_us"] for event in heap_samples), default=None),
            "sampled_min_internal_largest_block_bytes": min((event["value"] for event in heap_samples), default=None),
            "target_frames": len(frames)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    args = parser.parse_args()
    if args.trace.stat().st_size > 32 * 1024 * 1024:
        raise ValueError("trace file exceeds 32 MiB")
    trials = json.loads(args.trace.read_text())
    if not isinstance(trials, list) or not 1 <= len(trials) <= 100:
        raise ValueError("expected 1 to 100 trial objects")
    rows = [analyze_trial(trial) for trial in trials]
    print(json.dumps({"type": "summary", "trials": rows,
                      "measurement": "identified asset-ready target frame; scheduler-observed, not optical",
                      "median_lcd_complete_ms": statistics.median(row["lcd_complete_ms"] for row in rows),
                      "maximum_lcd_complete_ms": max(row["lcd_complete_ms"] for row in rows)}))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError) as error:
        print(json.dumps({"type": "error", "message": str(error)}))
        raise SystemExit(1)
