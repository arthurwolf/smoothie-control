# Mapped output controls

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `bbff95a9ffdb4661340f8d2c7e1a0d9edb87ce94893ddd04447761cc223f38e3`). The heading truncates, with Outputs and wire units explained in the card. Hotend setpoint fits and Build plate setpoint begins below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `b16a18d4218bc55018c5c1e14ca158c9879f6f63c830b25b757b955228ce6f3f` for universal-large. The output overview and all five mapped setpoint links fit. The status sidebar is visible. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `380420d7bbe33cef6f89abfb41bce5d0e5be12b561884b5cb9f5357786293e73` for universal-large. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `3e44f96b2c56330e632c0a31f673d50e15005e155840be6ac8586f449c7090ca`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `60fdaf7b0c39b2b77537a1f72906d63271803a6b8163042c7ab39d2c319f2316`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.
