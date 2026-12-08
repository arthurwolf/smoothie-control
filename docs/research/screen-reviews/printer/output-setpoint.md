# Output setpoint

Source is `examples/interface-sets/printer/output-setpoint.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `99feba4bc17071fa4b02bc656b89607752255fc77089ade8d43bf2800da8aa79`). The Hotend value, step buttons and Apply and Off controls fit. The hint clears the edit value. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical compact Printer browser replay JPEG SHA-256 `11a1ffff30ea6c862a774ec99ae9b25b37df3aec8dfbf501abdccf001f8543bc`. The draft, adjustment presets, Apply and Off fit.

Historical desktop Printer browser replay JPEG SHA-256 `9393423f9b71664023eab9a34b6032e4fdf74a15ac7b88d4a888fd3fcd840535`. The draft, presets, output actions and mapping fields fit.

## Research-led output delivery update

**Disposition: improved, partially verified.** Source SHA-256 `be18cafb3636ff413c17c17af5d964b59aaf23e371c540e26785a4c498cc759c`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off.

All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme.

See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open.

The editor now labels the input “Draft” beside the value. Updated source SHA-256 `6f04bbde8c41ac8f4ddd06fcd4c0d8bcd350627098ebfe69eaa5bb960154d3cc`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback.

The short-height layout now includes the 640×172 panel. Final source SHA-256 `1e12200397e9dafc599df428c832ffeaad3d58fc9bc60e3e16896559538c2bbb`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.
