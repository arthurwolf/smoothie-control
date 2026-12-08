"""Emulation-only fixture for the authored platform dialog on the built-in Home screen."""

import json
import struct
import time

from emulate_scenario_screens import Scenario


def stage_builtin(work):
    # Only the dispatcher's private build copy receives this machine-free Home.
    (work / "demos/3d-printer/home.yaml").write_text(
        """schema_version: "0.1"
id: "home"
title: "Runtime dialog fixture"
root:
  id: "root"
  kind: "container"
  layout:
    direction: "column"
    justify: "center"
    align: "center"
    width: {percent: 100}
    height: {percent: 100}
  children:
    - id: "open"
      kind: "button"
      text: "Open dialog"
      layout: {width: 110, height: 40}
      events:
        activate:
          - kind: "show_dialog"
            dialog:
              id: "dialog-geometry-fixture"
              text: "Review the proposed changes."
              cancelable: true
              choices:
                - {id: "apply", label: "Apply"}
                - {id: "cancel", label: "Keep editing"}
""",
        encoding="utf-8",
    )


def run(ctx, argument):
    if argument:
        raise ValueError("The runtime dialog scenario takes no arguments")
    width, height = struct.unpack_from("<ii", ctx.initial_frame, 18)
    height = abs(height)
    scenario = Scenario(ctx, [])
    verdict = {"width": width, "height": height, "passed": False}

    def capture(name):
        bitmap = ctx.capture_bmp(scenario.client, deadline=time.monotonic() + 180)
        ctx.bmp_to_png(bitmap, ctx.out / f"runtime-dialog-{name}.png")
        return bitmap

    def choice_row(bitmap):
        # Ignore the focused outline left on the opener after a touch. This
        # strip crosses the dialog below the centered 40 px Home button.
        stride = (width * 3 + 3) & ~3
        offset = 54 + (height // 2 + 29) * stride + (width // 2 - 20) * 3
        return bitmap[offset : offset + 120]

    try:
        initial = capture("closed")
        scenario.tap(width // 2, height // 2)
        opened = capture("open")
        if choice_row(initial) == choice_row(opened):
            raise RuntimeError("Tapping Open dialog did not change the framebuffer")
        # Check the first visible choice, around 29 px below center for this
        # two-choice fixture on the supported emulated panel geometries.
        scenario.tap(width // 2, height // 2 + 29)
        dismissed = capture("after-choice")
        if choice_row(dismissed) != choice_row(initial):
            raise RuntimeError("Tapping the first choice did not restore Home")
        verdict["passed"] = True
    finally:
        (ctx.out / "runtime-dialog-result.json").write_text(json.dumps(verdict), encoding="utf-8")
        scenario.trace_file.close()
    return scenario.client
