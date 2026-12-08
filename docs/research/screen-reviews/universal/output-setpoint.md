# Output setpoint

Source is `examples/interface-sets/universal/output-setpoint.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `4a257cf545c87df12a1e85f459ef9f150e2b4c360d5c0bd483ff95215b95fd1e`). Hotend °C, the draft value and both five-degree steps fit with Apply and Off. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical compact Universal browser replay JPEG SHA-256 `ab7c6ce85071b4989ae9485e343799dedb0dc89e304551cb6f630560abf60186`. The zero draft, presets and both output actions fit.

Historical desktop Universal browser replay JPEG SHA-256 `9393423f9b71664023eab9a34b6032e4fdf74a15ac7b88d4a888fd3fcd840535`. Draft, steppers, output actions and unit cards fit.

## Research-led output delivery update

**Disposition: improved, partially verified.** Source SHA-256 `547c92d4d323e326246af3b62c6ac73352496aab6eb8ae577f9d2cec9fa37b85`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off.

All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme.

See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open.

The editor now labels the input “Draft” beside the value. Updated source SHA-256 `d0a1cb33c1a0b6fcb954b42e1b7749a99b6733caeb8275cc236c9fa9e2aa4673`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback.

The short-height layout now includes the 640×172 panel. Final source SHA-256 `785bf3a0075d8ff6174602e436d47a406153a7b659b190f329a74230b321652a`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.
