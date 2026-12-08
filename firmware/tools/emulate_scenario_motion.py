"""Replay the round, machine-disabled demo motion journey in full-app emulation."""

import struct
import time
from hashlib import sha256


def run(ctx, argument):
    """Verify simulated movement and preparation detours through normal entry points."""
    width, signed_height = struct.unpack_from("<ii", ctx.initial_frame, 18)
    if argument not in ("", "keypad") or ctx.sd_root is not None or (width, abs(signed_height)) != (360, 360):
        raise ValueError("Motion replay requires the round embedded demo")

    client = ctx.client
    client.timeout = max(client.timeout, 120)

    def wait_for_screen(expected):
        deadline = time.monotonic() + 120
        health = ""
        while time.monotonic() < deadline:
            health = client.request("health", deadline=deadline)
            fields = set(health.split())
            if "machine_allowed=0" not in fields:
                raise RuntimeError(f"Motion replay requires machine-disabled operation: {health}")
            if {f"screen={expected}", "screen_builtin=1", "screen_interface_trial=0"} <= fields:
                return
            time.sleep(0.5)
        raise RuntimeError(f"Expected {expected}, got {health}")

    def tap(x, y):
        client.request(f"input down {x} {y}")
        client.request(f"input up-pointer {x} {y}")

    def swipe_up(start_y, distance):
        end_y = start_y - distance
        client.request(f"input down 180 {start_y}")
        client.request(f"input move 180 {end_y}")
        client.request(f"input up-pointer 180 {end_y}")

    def capture(stage):
        # Allow the traced emulator more time to transfer a full keypad frame.
        transfer_seconds = 600 if argument == "keypad" else 180
        frame = ctx.capture_bmp(client, deadline=time.monotonic() + transfer_seconds)
        ctx.bmp_to_png(frame, ctx.out / f"motion-{stage}.png")
        ctx.event("motion_capture", stage=stage, sha256=sha256(frame).hexdigest())
        return frame

    def changed(before, stage):
        for _ in range(2):
            frame = capture(stage)
            if frame != before:
                return frame
        raise RuntimeError(f"The frame did not change after {stage}")

    def replay_keypad(map_frame):
        # The round demo puts the XY shortcut below the map and its fields
        # directly below the resized work area.
        tap(222, 312)
        fields = changed(map_frame, "map-fields")
        tap(105, 266)
        changed(fields, "map-keypad")
        for _ in range(3):
            client.request("input key Backspace")
        client.request("input right")
        client.request("input activate")
        client.request("input key Enter")
        wait_for_screen("absolute-move")
        draft = changed(fields, "map-keypad-draft")
        tap(285, 266)
        changed(draft, "map-keypad-moved")
        # The first repaint can still show the pre-move telemetry sample.
        capture("map-keypad-settled")
        client.request("input back")
        wait_for_screen("demo-move-axis")
        capture("map-keypad-return")

    wait_for_screen("home")
    client.request("enable 1")
    try:
        tap(235, 203)
        wait_for_screen("prepare")
        tap(180, 203)
        wait_for_screen("move")
        capture("axes")
        tap(87, 97)
        wait_for_screen("demo-move-axis")
        before_jog = capture("jog-before")
        tap(247, 126)
        changed(before_jog, "jog-after")
        tap(238, 310)
        wait_for_screen("absolute-move")
        before_target = capture("map-before")
        if argument == "keypad":
            replay_keypad(before_target)
            return client
        tap(180, 190)
        changed(before_target, "map-target")
        client.request("input back")
        wait_for_screen("demo-move-axis")
        capture("return-to-axis")
        client.request("input back")
        wait_for_screen("move")
        tap(180, 197)
        wait_for_screen("filament")
        capture("filament-setup")
        client.request("input back")
        wait_for_screen("move")
        capture("return-from-filament")
        tap(180, 147)
        wait_for_screen("homing")
        capture("homing-from-move")
        tap(137, 311)
        wait_for_screen("move")
        client.request("input back")
        wait_for_screen("prepare")
        capture("return-to-prepare")
        tap(180, 253)
        wait_for_screen("homing")
        client.request("input back")
        wait_for_screen("prepare")
        tap(180, 153)
        wait_for_screen("temperature")
        capture("temperature-from-prepare")
        swipe_up(205, 52)
        tap(180, 255)
        wait_for_screen("preheat")
        capture("material-presets")
        # Traverse from initial focus to Custom targets. This also checks the
        # panel-button path to an action below the initial viewport.
        for _ in range(4):
            client.request("input next")
        capture("custom-targets-focus")
        client.request("input activate")
        wait_for_screen("temperature")
        tap(137, 311)
        wait_for_screen("prepare")
        capture("return-from-temperature")
        swipe_up(253, 100)
        tap(180, 255)
        wait_for_screen("leveling")
        tap(111, 119)
        wait_for_screen("level-point")
        swipe_up(230, 24)
        tap(180, 255)
        wait_for_screen("mesh")
        capture("bed-mesh")
        tap(137, 311)
        wait_for_screen("level-point")
        capture("return-to-bed-corner")
        tap(180, 205)
        wait_for_screen("leveling")
        client.request("input back")
        wait_for_screen("prepare")
        capture("return-from-leveling")
    finally:
        client.request("enable 0")
    return client
