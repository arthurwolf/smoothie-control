# Heater presets

Source is `examples/interface-sets/laser/heater-presets.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `868a111fd42968ceb1d250a62001758fa7c20d08a0aad53d96904b2eb93620d2`). The numeric setpoint link and mapping warning fit. The mapping value reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 144p browser replay JPEG SHA-256 `7202baffb9a75e0977777e5d85e70bfb4639fbaca239b3dad5ce3a862b41dc36` for laser. The initial viewport is byte-identical to the frame documented in the [plotter hotend review](../plotter/hotend.md). Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `35a2cc967d41894b1410ac3e52d3a19af6ddfc541b622f0d969b0b9230fd98ad` for laser. The initial viewport is byte-identical to the frame documented in the [marlin heater-presets review](../marlin/heater-presets.md). Interaction is tracked separately.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `17f16b773ff0da1657649b428006073a233cc182467d6654248f2dee4ce3fda4`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.
