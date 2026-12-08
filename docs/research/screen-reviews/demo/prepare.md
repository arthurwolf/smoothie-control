# Printer demo — Prepare

Historical browser comparison for `demos/3d-printer/prepare.yaml`. The browser bundle was already present from 2026-11-26. Open the printer demo in an isolated browser profile, choose the exact route in Screen graph, close the dialog, collapse Controls, and use 100% scale. Each screenshot is the settled runtime scene at device pixel ratio 1. The demo leaves machine commands disabled.

| Geometry | Scene PNG SHA-256 |
| --- | --- |
| 360×360 round | `4dd3267fdfc0a7b8ace2ccafe91d9327210b128f5f61f27dd41953825e8f2410` |
| 256×144 rectangular | `f4509bc8849df0b971fc54a4f096dc55d883e4e23a92388a79e2eae9647c228d` |
| 800×480 rectangular | `8fb9e79fe593376141820cbe467d9d405b900e1f261eeda7e28b384b2b668240` |

At 360×360, the downward scroll indicator sits over the fourth row near the row label. At 256×144 it sits within the second row, with only two complete choices visible. At 800×480 the six choices fit with even gaps and both navigation buttons remain clear.

Scroll interaction, keyboard and physical focus, alternate themes, other contents and sizes, and hardware/native checks remain pending. Compare the indicator across all three routes before deciding which viewport or host layer owns its placement.

The recovered browser qualification bundle (build receipt `020f89be09d54c0d97697edf9e28c7b7`) reproduced these observations using the same steps.

| Geometry | Recovered build scene PNG SHA-256 |
| --- | --- |
| 360×360 round | `0dbaefaf67d50d6bc5787057f9ecb8bd266d9fbbb5da2974c436059dfcfdc43c` |
| 256×144 rectangular | `69b24dc8d4612d8e1c84c84a7a763a35131acfb8906c7dbc7475e69830563d75` |
| 800×480 rectangular | `8fb9e79fe593376141820cbe467d9d405b900e1f261eeda7e28b384b2b668240` |

## Native renderer comparison

All six actions fit at 172×640 and 600×450. The fixed instruction appeared even with no overflow. The native before/after check confirms the instruction is gone while the action list and navigation remain visible. This used the older Linux headless renderer at the specified scene dimensions. See the [compact scroll instruction repair](compact-scroll-instruction.md) for provenance and scope.

| Native geometry | Initial PNG SHA-256 before the repair |
| --- | --- |
| 172x640 | `e4fc4aeaffa6dbeb2f803466edb298d89eef2769d52e4a0949e5ed7d0d3e2981` |
| 600x450 | `b6bdb6531fd1b8cab315422c17aed362d251745d603f4856bd45ea3bf5ea7787` |
| 800x480 | `0a89722e93fa6df0c746df22f3e8be46a52901751ba9df87a10c28d08aeba253` |
| 1024x600 | `6c331cc5baf96fde3ee8c352bf840c896ac38d3b724e5a018349fb942838a618` |

## Initial 256×144 native software frame

The first two actions fit. The second row briefly overlaps the indicator at the scroll boundary. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `b9ef48385e63d8e720b8605c963b82cf45b645fa5e9d399cca9385e6fce23a98`.

The [small-panel text repair](small-panel-text-fit.md) records the current native captures and outstanding checks.

## Shared scroll indicator interaction baseline

The current Linux headless renderer reproduced the center overlay at 256×144 using Material Dark. Run `frame_dump --run demos/3d-printer prepare.yaml OUT 256 144 --theme themes/material-dark.yaml --key ArrowDown --key ArrowDown --key ArrowDown --key ArrowDown`. The initial marker overlaps Temperature. Down successively focuses Preheat material, Temperature, Move axes and Home axes, revealing each offscreen control while preserving the Back and Home footer. Once scrolled, the top marker overlaps the partly visible preceding row. All five frames had zero failed reads and missing assets.

| State | PNG SHA-256 |
| --- | --- |
| Initial | `224cf784df161f945178f803dea87c100b09004b16aeba6fd450a3f09ac7a08e` |
| Temperature focused | `ceb7c79a427bfacc672daac159c403411e9d22350b4b15224c24a63b941adcb6` |
| Move axes focused | `bfa81bd4d7f145c47679a4e08515144ff432aef6a288b8bc414a0fead3fabd8c` |
| Home axes focused | `bebdb40fcba115dcdce264ba2da2c04ba1961054a79417f3e4a29a2e9abd4ed4` |

The [shared cause ledger](../shared-causes.md) tracks the indicator repair. Preserve this focus sequence and complete reveal when moving the marker.

## Current compact and round frames

The current authored screen SHA-256 is `465c36320025427f698a6bb9dd18c04814eff745edbd3ea7256eb9e1020a1698`. Fresh Chromium initial frames show the demo notice and navigation at 256 × 144, 240 × 240 round, and 360 × 360 round. The small round layout now applies through 299 pixels. The runtime regression checks the notice and Home bounds; the demo package route validation also passes. Scroll interaction, return focus and physical rendering remain open for the current variant.

| Geometry | Current PNG SHA-256 |
| --- | --- |
| 256 × 144 | `860ad55b4149bcbcadb00e6165c8f4fc7c53bc3e3c1cd6a5899dd1609bd7779c` |
| 240 × 240 round | `d751c43d6739cc7dc667838ad44fce8267860196f6bf9e35027073fd8eaad4e1` |
| 360 × 360 round | `a6b1454f7ac319ca5b1dc93432222ffc810fdb561092ed72cf98996bdab76b8f` |
