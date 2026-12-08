# Output editors

Source is `examples/interface-sets/laser/output-editors.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `c31cccec5bd901584c4b3f7ac29d08146c3cad89048c0e15565a34e9ebbbe1be`). The historical title truncates. The Outputs card and Hotend link fit. The next link reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 144p browser replay JPEG SHA-256 `333e496e133cf4d45a4dc6bc125d511daa8a187222ea710af43508672fa9edc3` for laser. The initial viewport is byte-identical to the frame documented in the [prusa output-editors review](../prusa/output-editors.md). Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `377d1e50bdd464405d80fc1d4d766bc33840961791550f21a2ca2916940cd7dc` for laser. The initial viewport is byte-identical to the frame documented in the [marlin output-editors review](../marlin/output-editors.md). Interaction is tracked separately.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `c402c7346303bc7ff99e6c2c1c558bdb159cfab111a767c0e6121fcbab250d5c`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `e019db1f64fb47b38b185c844bef71f18d1b982ae213784b135f4a2973813288`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.
