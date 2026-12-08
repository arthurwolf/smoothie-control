# Mapped output controls

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ff3fc8a136425356560fcf0f75c4daf5b4d4a7328bbc5537b687910c10fd8ff8`). The heading truncates, with Outputs and wire units explained in the card. Hotend setpoint fits and Build plate setpoint begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

## Historical desktop diagnostics overview

1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/output-editors.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc`.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `c21ebbbb4b0aec5dbd47e5f581f7ad93b4e75c87a107abd4fd36d32fbc6b6ac8` for marlin. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `e9ed3572101766f0d98672fda45593b74afae8ca6845322c437b29c8cbb14b40`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `4010fb79b906d0d16863c3806e3eecfd7a524df2e9a03a0b9ac962b440230fbd`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.
