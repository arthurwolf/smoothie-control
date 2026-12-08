# Spindle

Source is `examples/interface-sets/lathe/spindle.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6365e63aa950c32493d46d224e1d6a0b7269871c176a196638f1b19e95c96d56`). The historical RPM editor caption omits its units. See the [shared caption repair](../host/spindle-editor-captions.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 144p browser replay JPEG SHA-256 `987079fb99cd161fa93223c9dd8ef8506de21971b807f4956a911ff8a4729610` for lathe. The initial viewport is byte-identical to the frame documented in the [plotter spindle review](../plotter/spindle.md). Interaction is tracked separately.

Historical desktop Lathe browser replay JPEG SHA-256 `a852ff21b128ddc25e08c47cad9ec801e3501f97cf13273b03aa38fed21a8317`. Both editor links, subdued presets and normalized output guidance fit.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `547d841192a8550546603240e623d12fee70059f2554cc3a0bb51d4f87a68e56`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

## Configured spindle unit

**Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `3835a19a178f1a52a335264614d3aa5f3aad962bddf501c692b51cac642468b6`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.
