# CNC Live Inputs

Reviewed the initial browser frames with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the capture harness JPEG to target dimensions. Round and landscape were reviewed in scaled previews. Reproduction and frame hashes are in the [browser capture matrix](browser-capture-matrix.md).

The compact scroll marker overlays the Probe and Door area. The round marker crosses the partially visible Coolant and Light row. Landscape shows all observed cards and Refresh. The fixture has no Probe or Door observation, and the dashes correctly preserve that uncertainty.

See [shared findings](../shared-causes.md) for heading and scroll indicator issues. Alternate themes, focus, scrolled and native states remain open where applicable.

The [native scroll indicator comparison](../host/shared-scroll-indicator.md#unrelated-cnc-routes-in-the-native-renderer) confirms separate marker space at 256×144, including scrolled and end states. The matching wide frames show a separate vertically clipped body-card heading at 600×450.

The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.
