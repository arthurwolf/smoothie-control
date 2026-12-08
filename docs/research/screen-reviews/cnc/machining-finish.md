# CNC Machining Finish

Reviewed the initial browser frames with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the capture harness JPEG to target dimensions. Round and landscape were reviewed in scaled previews. Reproduction and frame hashes are in the [browser capture matrix](browser-capture-matrix.md).

Round truncates the title in the header and repeats the full title in the body. The bottom marker overlaps Open relevant controls. Compact places the marker at the inspection card boundary. Landscape shows the full details and action.

See [shared findings](../shared-causes.md) for heading and scroll indicator issues. Alternate themes, focus, scrolled and native states remain open where applicable.

The [native scroll indicator comparison](../host/shared-scroll-indicator.md#unrelated-cnc-routes-in-the-native-renderer) confirms separate marker space at 256×144, including scrolled and end states. The matching wide frames show a separate vertically clipped body-card heading at 600×450.
