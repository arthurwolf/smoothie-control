# Output editors

Source is `examples/interface-sets/universal/output-editors.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `951f7a82b3a7f1c9ad67b5364fe516b273a6c772421eca7a35f55e815385d879`). The historical title is truncated. The Outputs explanation and Hotend setpoint link fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical compact Universal browser replay JPEG SHA-256 `1bd4bdc6367881cabb90b9b7fae3fb8e118589e3d0d9c5639a3f9a1bb349a656`. The mapping explanation fits. Hotend setpoint is visible above the footer.

Historical desktop Universal browser replay JPEG SHA-256 `f0f06e0e4c2484088ee0021ff60fd2e0885241837d06c9372e535c53afe268ab`. Output card and all five editor links fit.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `4d6ae277ad6f3d75dbd1a47e4cafb6772ed0d68ecbf9b24986ef4ad830d7e7cd`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `5d93b039ee4edd79a03d9e74a017433c931637950e821390e9642909467bbd7f`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.
