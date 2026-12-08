# CNC Output Setpoint

Reviewed the historical initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md).

Hotend °C fits across all three sizes. Compact and round show the initial numeric field, signed adjustments, Apply, and Off. Landscape additionally shows reported and requested metrics. The initial small-field value resembles a static readout and needs focused/editor verification. No output command was issued.

See the [shared findings](../shared-causes.md). Alternate themes, focus, scrolled, disabled and native states remain open where applicable.

## Research-led output delivery update

**Disposition: improved, partially verified.** Source SHA-256 `de6565dab2f2ef92f56e8eaaefe19037073575df075853651849fd6e576ab7eb`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off.

All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme.

See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open.

The editor now labels the input “Draft” beside the value. Updated source SHA-256 `fe2f64a345e831c0561b58fa293f198e8e338923d2b57d8c4d9f1e9a546dbef1`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback.

The short-height layout now includes the 640×172 panel. Final source SHA-256 `493161efc9e18a61086534fbb9732e4cec32a7b469f1fab966086c28f8d8b181`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.
