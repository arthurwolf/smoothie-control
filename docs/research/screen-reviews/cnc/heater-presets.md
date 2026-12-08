# CNC Heater Presets

Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md).

The Hotend alias shows its warning, mapping and numeric setpoint link. The compact marker crosses the first preset and round places it near the bottom of the mapping. Landscape shows all presets.

See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable.

## Output editor navigation

**Disposition: keep this navigation.** The current connected-idle replay exercised 3 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Numeric setpoint”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `1c9989a8be6e395205ab399bec9748c8efe093a008fa1ac64d915c488ef3e05c`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status.

The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.
