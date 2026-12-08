# Mapped output controls

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `adb1618c0cb2959de18321cf9693cb299f736d675ab9f4bd357d0d5f11fb0dd3`). The heading truncates, but the explanation and all five editors fit. Spindle RPM and Spindle normalized are separate destinations. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `a6bfaca9bfd3e5306c00dc5a82e7be89e69594e5ab59786edecce3f88bb29c5a` for universal-small. The output overview and all five mapped setpoint links fit. The body takes the full width. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `db210605456b65d0c1ee54d09d51d6dcbcab80794856eff0acb7016efc5509c9` for universal-small. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `5380338f159a4d41c39cf81701f1a209512c6a7262403dfbe16eb3c2a3762e67`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `29b768686c494551431210598013c57f5bc15f46ec1fa87e90d885953b9b2295`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.
