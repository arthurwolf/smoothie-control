# CNC Home

Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md).

The round marker overlaps the clipped X and Y position readings while compact overlaps the lower card edge. The first four task links and both footer actions are visible in all three views.

See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable.

At 360×360 with simulated Cross controls, the focus hint for the static CNC schematic occupies local x=70–86 and y=22–38. It crosses the accent line at x=76, y=34–38. Reproduced before moving focus and with several focusable Home buttons. The same artwork/hint issue affects the [Special presses illustration](../shared/gesture-help.md). The demo and shared Wi-Fi canvases did not receive a hint under the tested focus targets.

The matched rebuilt browser used the disconnected CNC Home at 360×360 with the Cross input scheme. The schematic remained an enabled focus target. With Prepare focused, the old up-key cap crossed the right edge of the schematic. The new frame leaves that line unobstructed and retains the hints on Files and Job. The PNG pair is `7ccce42a8c56882ccb7ee896e1cd4dcb576d80b25268b88068dd12f292261481` and `9decb7bff12687d0bb4a9c80fe7049f509222f58ab0027b1e7aeb88e36cd376c`. Browser qualification passed 6,722 checks across all 11 families (receipt `2dd4f6ccf2e6418a8076fa91a7764583`).
