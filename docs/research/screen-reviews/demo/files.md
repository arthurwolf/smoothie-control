# Printer demo — Print from media

Historical browser comparison for `demos/3d-printer/files.yaml`. The browser bundle was already present from 2026-11-26. Open the printer demo in an isolated browser profile, choose the exact route in Screen graph, close the dialog, collapse Controls, and use 100% scale. Each screenshot is the settled runtime scene at device pixel ratio 1. The demo leaves machine commands disabled.

| Geometry | Scene PNG SHA-256 |
| --- | --- |
| 360×360 round | `93d1fd33873f27a34c32a65b37df83d86c30d51f0c4618f136ad440a61412d93` |
| 256×144 rectangular | `c86f95b3d811da5e78f6b670c30f25aecb0ed330e2c57cda79f16cdea76f00c2` |
| 800×480 rectangular | `a01b97b7204cd1e0627c8a08f6e892e0b5b55247cd21473c7145df0a08732aa3` |

At 360×360, the heading visually reads “Print from” and the rest of the heading is clipped next to the demo subtitle. All three file choices fit, but the footer still says “Swipe / scroll for more.” At 256×144 the scroll indicator overlaps the next partially visible choice. At 800×480 the full title, description, three rows and navigation are legible.

Scroll interaction, keyboard and physical focus, alternate themes, other contents and sizes, and hardware/native checks remain pending. Compare the indicator across all three routes before deciding which viewport or host layer owns its placement.

The recovered browser qualification bundle (build receipt `020f89be09d54c0d97697edf9e28c7b7`) reproduced these observations using the same steps.

| Geometry | Recovered build scene PNG SHA-256 |
| --- | --- |
| 360×360 round | `93d1fd33873f27a34c32a65b37df83d86c30d51f0c4618f136ad440a61412d93` |
| 256×144 rectangular | `74399e38af2f3034148eecd946ddf65d88bee6f7ce1e13c0ae3d143fd38225a4` |
| 800×480 rectangular | `a01b97b7204cd1e0627c8a08f6e892e0b5b55247cd21473c7145df0a08732aa3` |

## Native renderer comparison

At 172×640 all three file choices are reachable in the initial frame. The long Calibration cube label wraps to two legible lines, while Benchy and Bracket fit in single lines. The 600×450, 800×480, and 1024×600 canvases also show all three choices. This used the older Linux headless renderer at the specified scene dimensions. See the [compact scroll instruction repair](compact-scroll-instruction.md) for provenance and scope.

| Native geometry | Initial PNG SHA-256 before the repair |
| --- | --- |
| 172x640 | `37b8c9fa463629ff97940d5fd60c479ba68095c62c36ca9acad205909ef9aa75` |
| 600x450 | `c3084a3e76bb2273399ef9107da4eace0581b5a926cd7b43fb538810192bd73b` |
| 800x480 | `4061ffdd9d64c425255382b49646e4f413d530f8716e5f8ca3f08aa588aecc7c` |
| 1024x600 | `d8b62625d3bc5fcf22ebf1196f2f1ae5f401c5bbbacee66d1a12ac39f9a8b7aa` |

## Initial 256×144 native software frame

The first file fits, and the next file is only partly visible. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `3081bbd0afe7976f8f33a2a4af36aed0b910d32a1e7dc6d63e9b393c167fb643`.

## Round firmware emulator

See [embedded printer demo navigation](round-emulated-navigation.md) for the current 360×360 no-SD framebuffer replay.

## Current compact and round frames

Current source SHA-256 `0b269e20cd3638465c5e1e60386dc4fa2c64201c005541f60ff3d6e75abd53c6`. At 256 × 144 the first file, demo context and navigation are visible; the continuous list contains the other files. At 240 × 240 round the first two files and navigation are visible, and at 360 × 360 all three fit. These are initial synthetic Chromium frames; selecting a file, restoring focus, alternate states and physical input remain open.

| Geometry | PNG SHA-256 |
| --- | --- |
| 256 × 144 | `9a371903a98ebd501e29b3ff6a6bc564587430c35dd9ae10b41403962adc975c` |
| 240 × 240 round | `dae17b9512d4f4dffffb8fce2dbd9852edd53738d6b686582d6cb7ed2e78a556` |
| 360 × 360 round | `bc803e55d2cb49f5b6709e7087e2a1fac70c76920c7f7ffe3d4557ffddcee018` |
