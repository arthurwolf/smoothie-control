# Printer demo — Printer settings

Historical browser comparison for `demos/3d-printer/settings.yaml`. The browser bundle was already present from 2026-11-26. Open the printer demo in an isolated browser profile, choose the exact route in Screen graph, close the dialog, collapse Controls, and use 100% scale. Each screenshot is the settled runtime scene at device pixel ratio 1. The demo leaves machine commands disabled.

| Geometry | Scene PNG SHA-256 |
| --- | --- |
| 360×360 round | `85845033f3177ac04b6ef0d88b757adb65d7e9a0745240657f3c0c14f98993b6` |
| 256×144 rectangular | `22d90936e2c9ef0c4b58edc039578188df240a219248382da9ff5584624453ba` |
| 800×480 rectangular | `24ea133caabd26b39f5a2c24c81ea2d9d81b091315aa34c50f213a6dfdfa958e` |

At 360×360 and 256×144, the downward scroll indicator intrudes into the last visible choice. At 800×480 the indicator has clear space under the choices. The visible settings cards and footer are aligned in the landscape capture.

Scroll interaction, keyboard and physical focus, alternate themes, other contents and sizes, and hardware/native checks remain pending. Compare the indicator across all three routes before deciding which viewport or host layer owns its placement.

The recovered browser qualification bundle (build receipt `020f89be09d54c0d97697edf9e28c7b7`) reproduced these observations using the same steps.

| Geometry | Recovered build scene PNG SHA-256 |
| --- | --- |
| 360×360 round | `230dc1baaf94fde3e4b7d5b73ff86af2af2fa8a49d9e0505ba2aef487cafd6d3` |
| 256×144 rectangular | `dc2ba8f7f98cc5b0a19b652ca4b4185f8dd77b5a4bf78190501158349e31e83d` |
| 800×480 rectangular | `9852b1cd591cd45579cd809c6968a398d0baa197708a209e7a5fb6f1c431fe8b` |

## Native renderer comparison

At 172×640 all settings fit and the prior instruction was redundant. At 600×450, Settings does overflow. The new frame retains the pill, and wheel input changed the scroll position. The pill still overlaps the Display row. At 800×480 and 1024×600, the footer remains visible beneath a clipped settings list. This used the older Linux headless renderer at the specified scene dimensions. See the [compact scroll instruction repair](compact-scroll-instruction.md) for provenance and scope.

| Native geometry | Initial PNG SHA-256 before the repair |
| --- | --- |
| 172x640 | `4ebdb4af3a0e9bedd29c62c6beabec470bdd090d2a70ced7f8bb4c0838eb75d9` |
| 600x450 | `31f8072374a82a5799692f01ffe6e47dd04b2342b16f253565f8b4abd7987fc9` |
| 800x480 | `3f82d27332354a66713c4c53f6fda41234be2a691b500cab075646176541a798` |
| 1024x600 | `e6787f2fd323fc974ae149572d842ea87926864f2021afcb6323080f25522ae9` |

## Initial 256×144 native software frame

Two settings actions fit, with the scroll pill overlapping the second. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `9e874e8edbb287a595a1650656e4369ebcac52bae46664943ece869e1cb90947`.

## Round firmware emulator

See [embedded printer demo navigation](round-emulated-navigation.md) for the current 360×360 no-SD framebuffer replay.

## Full firmware on the short-landscape virtual display

The disconnected ESP32-S3 emulator reached Printer settings from Home at 640×172 and rendered the Choose interface and Special presses rows, the list overflow indicator, and separate Back and Home footer buttons. The next input was a tap at (480,154), the visible Home button. The emulator reported Settings afterward. The identical tap returned to Home in the native renderer, so the remaining mismatch is in the firmware/emulator input or observation path. [Navigation evidence](../coverage.md#short-landscape-firmware-navigation)

## Long-bar list scroll and Wi-Fi navigation

The disconnected Pi-target renderer replayed the 640×172 list with two three-detent downward wheel events at (80,95) and six detents back up. The middle position shows Extrusion settings and Wi-Fi. The end shows About this demo and Reset demo session. The four Back/Home footer crops at y=140–171 are pixel-identical. The middle and end captures have SHA-256 values `bd0aee1007dfa92d9d382ec0d5e35e7c0db8d1db48e287bad5d47ced1cfddd59` and `65efc73fe1013105b90b7b006043432ffdd9c3f71540b2a64d1d90e8d4a448d0`. Tapping (80,100) at the middle position opened the disconnected Wi-Fi screen.

At 172×640 all ten Settings actions fit above the footer. The same wheel events leave all four frames byte-identical (SHA-256 `529af13492edd91aa76abf25ace74000da6979c8808f5a52f4ce65b32d37a11f`). Tapping the visible Wi-Fi row at (80,327) opened Wi-Fi directly. Both runs used Material Dark and the native renderer from build receipt `26794cc186a84e9ab37ceda2d7b2fa8e`. They verify layout and local navigation. [Wi-Fi review](wifi.md)
