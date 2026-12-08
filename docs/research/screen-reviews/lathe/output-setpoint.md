# Output setpoint

Source is `examples/interface-sets/lathe/output-setpoint.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `1a9088eaceba6301d1116a409ac9e715ed826f327e20f605db0af3acb1d0abae`). The Hotend value, five-degree steps, Apply and Off fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical compact Lathe browser replay JPEG SHA-256 `7aeed7ff48a2fdc95c5cfb4fc7aa9710ef4b3f6a4f0705877a2af570f6a06b4e`. The zero draft, both presets and Apply and Off fit.

Historical desktop Lathe browser replay JPEG SHA-256 `03edcd01957eab271d69ca181d00574b8e6897de60b512f524362efcdfce64be`. The draft, presets, output actions and mapping readouts fit.

## Research-led output delivery update

**Disposition: improved, partially verified.** Source SHA-256 `a198f390779ec89b31ad377dcb2a530722e6f3ebbebc8673d79ded5f31bf8152`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off.

All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme.

See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open.

The editor now labels the input “Draft” beside the value. Updated source SHA-256 `660c5ac1b326c243f1cca365dbe131ef2a8b4606746a0cd0d5027a19ac966ecf`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback.

The short-height layout now includes the 640×172 panel. Final source SHA-256 `36fc0a1668f733e9ec33cbdd11f60000af555b1c1ba6e6b6ea213cbb94a32e14`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.
