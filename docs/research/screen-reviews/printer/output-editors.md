# Output editors

Source is `examples/interface-sets/printer/output-editors.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `ce5b709d6dde78adbd363abf0273d83bede6b983fdf530a7f8a243d4877e9727`). The historical title is truncated. The Outputs explanation and Hotend setpoint link fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical compact Printer browser replay JPEG SHA-256 `1bd4bdc6367881cabb90b9b7fae3fb8e118589e3d0d9c5639a3f9a1bb349a656`. The output mapping explanation fits. Hotend setpoint meets the scroll edge.

Historical desktop Printer browser replay JPEG SHA-256 `f0f06e0e4c2484088ee0021ff60fd2e0885241837d06c9372e535c53afe268ab`. The mapping introduction and five output links fit.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `9e512007f205a331148e978260c1e2a94c334618ef2f02104d67fd4240ab94a0`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `8c51dbcf405580394bfa66a817dda0ab5ce9f36fc65a7c8ae79f32d564a9c501`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.
