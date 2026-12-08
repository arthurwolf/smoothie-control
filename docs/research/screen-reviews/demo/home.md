# Printer demo status

**Source** — `demos/3d-printer/home.yaml`, authored by the demo generator. The screen starts the printer demonstration and links to Print, Prepare, Tune and Settings.

## Browser capture pilot

Open the already-built web preview in a fresh Chromium context at 1500×1100. Open the printer demo, wait for the status content and for the ready message to clear. Collapse the simulated Controls panel, select 100% preview scale and select each display preset. Capture the `.runtime-scene` at native size. The existing build's main script begins with SHA-256 `9746672159119d4d`. The build is historical comparison evidence until the current source has been rebuilt and reviewed.

| Preset and state | Visible review | Screenshot SHA-256 |
| --- | --- | --- |
| 360×360 round, Material dark, default encoder hints | Readings, status, all four actions and footer are legible. The Settings button stacks icon and label while adjacent actions remain inline. The hint leaves less usable width for Settings and is a candidate for cross-screen testing. | `01b67133b0702e45021fdaa931fe385fbd9a99013786250e1db8528f7370a2a5` |
| 800×480 rectangular, Material dark, default encoder hints | Status and actions are readable. The bottom chevron shows a scroll cue with the full action grid already visible. Verify whether reachable content really exists beyond the edge before treating the cue as a defect. | `81261e2f49165f7aa6d6cb54dc98e936d446909bf5e230409908ee90c057a5b9` |
| 256×144 rectangular, Material dark, default encoder hints | Compact status entry keeps all four actions visible. It omits the temperature readings and diagram. Treat the omission as variant behavior pending a workflow check. | `a8e4be041ce33aa5a75564aca95693bd8f7bb6b2b04fb5cdf2b8eb9be44284a7` |
| 1280×720 rectangular, Material dark, default encoder hints | Main content and left navigation both fit. The collapsed host Controls header intrudes into the bottom-right edge of the capture. See [shared host finding](../host/simulated-controls.md). | `d8ea55ffac3b575aa5cc4098a8ea50972ddac158557147380e144607aaad46d6` |

**Disposition** — Browser capture route proven. Findings still need reproduction on a fresh build. Additional themes, physical inputs, native geometry variants and actual hardware remain pending. No product repair has been verified for this screen.

## Native renderer comparison

The native 800×480 and 1024×600 Status frames clip “Ready to print” below “Ready to”. The browser comparison showed the full phrase. Check the fixed text box with the current native font before changing authored dimensions. At 172×640 and 600×450, the compact status block has a large gap above the temperatures. This used the older Linux headless renderer at the specified scene dimensions. See the [compact scroll instruction repair](compact-scroll-instruction.md) for provenance and scope.

| Native geometry | Initial PNG SHA-256 before the repair |
| --- | --- |
| 172x640 | `bcc0365bedbd20c012a9af4ac3cad110b4441e121047ea71f1001c5ce78301de` |
| 600x450 | `f707d0a963ad1d5d94688f938fddebdca8ccb7c59a4c601dcfdafe95fa4aadbf` |
| 800x480 | `bdb9c492754f7ad767a0693d8300619a2fe0d237c6ae8b94fc58b8fcfc396881` |
| 1024x600 | `c5204f08fee9e5b6e346a8a1fbc426b585e04ae23c611e28626e22e6da8117af` |

The [small-panel text repair](small-panel-text-fit.md) records the current native captures and outstanding checks.

## Round firmware emulator

See [embedded printer demo navigation](round-emulated-navigation.md) for the current 360×360 no-SD framebuffer replay.


## Browser theme comparison

Open the printer demo in the browser qualification bundle at a 1280 px host width, choose the 360×360 round panel, then select each Panel style. The preview applied each selected style. The title, temperatures, status and four actions are readable in all four. Settings uses a two-line icon and caption because its key hint occupies the trailing edge. The caption fits. The layout is consistent between themes.

| Theme | PNG SHA-256 |
| --- | --- |
| Light | `dcf1f23aeafe364b9adaff53b1c909a75523c7b89980c216a788ba1c9cb87bcc` |
| Material Dark | `b90c86ed54e9a874613baf810348a4ec3f8517ae8f72516eaf0e250776e295b8` |
| Cyberpunk Dark | `555714dda9acc73e658cf35a4b69cbd9624070a32819ca139d6e5000f2e2beb5` |
| Blueprint Dark | `b0a999520c269747087c1a13d36ea3b21c04d2f3ae442575b12f19484baf6be2` |

This covers the initial browser scene on one geometry. Other states and native theme painting remain open.


## Native theme comparison at 600×450

Run `frame_dump --run demos/3d-printer home.yaml OUT 600 450 --theme themes/THEME.yaml` with an existing output directory per theme. The renderer from the long-bar neighbor qualification has executable SHA-256 `c1cc2120cc339aecf932a7636eff011cac2976517ded7ff43469c6c1b2175819`. All four runs report 22 nodes and zero failed reads or missing assets. The temperature labels, “Ready to print”, four action captions and footer are fully visible. The wide empty areas above and below the central action group appear in all four themes. This is a layout observation to compare across neighboring rectangular sizes.

| Theme | Native PNG SHA-256 |
| --- | --- |
| Light | `3b8146fbff768fc8133751787b9c098118f3279da905f0f5d99d94b7cccabcf7` |
| Material Dark | `150b0857f314890bc57daaddb0a62293f71d0111db41b9b669a751da5437fdc7` |
| Cyberpunk Dark | `3b0860bbd8326dee1e4fea7d5b570cadb2098c48775d0def35a3b38789917b56` |
| Blueprint Dark | `e59fe7a74fc3cd303aa10679f4aa01c1ad0c6be3748419cdef84ff5a88e7342e` |

These are Linux software renders at the small rectangular panel dimensions. Firmware panel painting and interaction at this size remain unverified.

The same renderer and Material Dark theme show the full status phrase at 599×450, 601×450, 800×480 and 1024×600. The smaller rectangular layout remains stable on either side of the 600 px panel width. At 800×480 a downward scroll cue is present below the settings grid, although the four actions themselves fit. The cue is absent at 1024×600. Confirm actual scroll extent and reachable content at 800×480 before changing the cue or the shared spacing.

| Geometry | Native PNG SHA-256 |
| --- | --- |
| 599×450 | `2b3537522b53e7c794e90ac41950eef44f9b6708ac7b68e963ecb7bad6b2ac55` |
| 601×450 | `49aa2317d5d2f78c1d9a145991234708cd14377b9de5854603d4a3fd3c5ffe0f` |
| 800×480 | `821680df72254263ab3b61a73845473af350d0b4c8d775a6956fc4b658393c5e` |
| 1024×600 | `abab159b3e9545986fd0df30b38fbec2f4e11a90baa42334e4f05e97172b0071` |

At 800×480, add `--wheel 470,360,-4 --wheel 470,360,4` to the native command. The down step moves the center content about 13 px and changes the cue from down to up. It reveals no additional label, status, or control. The reverse step restores their original positions and the down cue. The frame has 30 nodes throughout, with zero failed reads or missing assets. The end and return PNG hashes are `f70924967b9091095c39b8ad0cc0f027d981df48fd113c6d3a55378592215730` and `7313e3d812b55ab32ed785d1d9d297f227497e5566241535b535775a0aeb8e40`. The cue reflects real scroll travel. Investigate the wide Home layout's vertical size budget for unnecessary overflow before changing the shared marker behavior.

## Status layout repair

The demo author set the noncompact Home row's minimum height to 280 px. The diagram column needs 264 px for its caption, illustration, status, gaps and padding. The temperature and action column needs 254 px. The author now uses the larger intrinsic requirement. Regeneration changes only the five standard, wide and scaled minimum heights in `home.yaml`. The 800×480 native software replay shows all controls and readings, with no cue. Rolling the wheel produces a byte-identical image. The repaired PNG SHA-256 is `1281cec7d048b31db15b13205274c5e5b481c4dd5aafeb07e5aa7434b14d8f2b`.

The 599×450 compact and 1024×600 standard frames remain byte-identical. At 800×350 use `--wheel 470,180,-9` to reveal the four full actions and the upward cue (PNG SHA-256 `070908eef1747a2e138daf9bb5aec05c3e215465985ac02308416edefcc5f19e`). The wide 1100×420 frame also keeps scrolling when its contents require it. The generated working-tree route matches the isolated render candidate. The normal screen compiler passed 280 demo and shared packs with zero failures (receipt `e13d34ff793b48288d95245d6e65ed2a`). The returned Home source matches the authored file. The five Home pack headers and byte lengths match the compiler report.

The existing browser qualification build loaded the old and repaired Home YAML through Setup → Package folder in fresh sessions. At 800×480, a wheel event over Tune moved the old layout and left the repaired layout stationary. The old lower cue disappeared and all four actions remained readable. The baseline and candidate PNG hashes are `3f8126d3224cf92617312be709c585b12904b1aae728232b2f96e252071140cb` and `9ff7f0f495966377f9318b865d1a90600189dfc852bac5396146dfce6efa54b8`. At 360×360 the imagery matches outside the browser's package selection feedback overlay. This verifies the repair through the browser's package loader using the same executable for both runs. The rebuilt embedded demo also passed the 800×480 no-scroll check at both 390 px and 1280 px host widths (receipt `db05b3e4f30744abbb34114dd92df7f8`). The 1280 px host PNG SHA-256 is `3eec66fb913e35bda29dc3444cd61f41dc145062d3f37065abc34edfbbbdb6b9`.

## Short-landscape navigation

The 640×172 ESP32-S3 emulator captured Home and reached Settings on a tap at (480,112). The return tap remains unverified in full firmware. The disconnected native renderer returned to the byte-identical initial Home frame after the same two taps. [Navigation evidence](../coverage.md#short-landscape-firmware-navigation)

The smallest Home footer now shows simulated completion as well as cancellation. [Completion exit replay](complete.md#repeat-print-review-and-return) verified the Home message across 20 profiles using the bundled engine. Current host rendering and physical-input verification remain open.

## Current compact dashboard finding

Before the status change, source SHA-256 `fe2f629dc03c22fca1a68f0c7ebc7fb528645e5c6e67db7f9934f1de3a0bbada`. Initial Chromium frames show the four primary actions at 256 × 144, 240 × 240 round, and 360 × 360 round. At 256 × 144, the short layout displays “Local demo” in the footer and omits the normal ready status and temperature readings; the 240-pixel round variant has a scrollable status/readings region and the 360-pixel round layout shows status and both temperatures. Current source SHA-256 `2e8c83fbb9a981c4b8820dcfc3fc3ef478ca5bd3a2386ad75237f86a228fe85e`. The authoring source now binds the short rectangular footer to the simulated status instead of “Local demo”. The 256 × 144 Chromium frame shows “Ready to print” below all four actions (PNG SHA-256 `0ccc1ef5d98e60979704befd7d2a0aeb0ca2b4d1932131681231521144eaf4ce`); the runtime suite passed 46 tests and 853 assertions (receipt `06b612a2fce149ceb8b44ef7e93eba4c`). The demo package route and adaptive-root validation passed 2 tests and 19,230 assertions (receipt `ff72611d15af4cd086d475b8621cb99a`), after an earlier run exceeded its five-second test timeout. A subsequent shared-engine replay followed Stop simulated job back to Home and found the cancellation result fully within its node bounds, with no machine request (47 tests and 855 assertions, receipt `a24679526dc943589b5576f112c39c0c`). Completion and cancellation text still need current painted-glyph and physical checks. Focus, changing states and physical panel acceptance remain open.

| Geometry | PNG SHA-256 |
| --- | --- |
| 256 × 144 | `465b35921024a5b48b23f849cf49ece2a32ff39189ef1653a2dee07829d9e916` |
| 240 × 240 round | `c51084f65c3621f2518d1ed71132804b9f5acbae026742764a453775c5d259bd` |
| 360 × 360 round | `847b7ed795cda552441dc41c587474c1d0f2fda021da29de647cbeefc54edaad` |
