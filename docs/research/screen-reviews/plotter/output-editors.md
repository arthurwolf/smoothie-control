# Mapped output controls

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `099580d6afb0ccd1ad0b16668fc8f8b8999f1a5b1978e33a6cd3293a1a4178f5`). The heading truncates, with Outputs and wire units explained in the card. Hotend setpoint fits and Build plate setpoint begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

## Historical desktop diagnostics overview

1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/output-editors.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc`.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `72173d190eb7507ec64a9a51c0a9405d2dd0c295419d7ecf0d46a7c1a6bcd496` for plotter. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `85c017d5d81fcd59a06b58127b9fbe469327255df42a2970a621134109e81a1e`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `c3c200b832c2e165522c10c61edab478bc39bea0d7b8c9594cdcaf671c2919f8`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.
