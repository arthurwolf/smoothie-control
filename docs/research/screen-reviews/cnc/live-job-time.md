# CNC Live Job Time

Reviewed the initial browser frames with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the capture harness JPEG to target dimensions. Round and landscape were reviewed in scaled previews. Reproduction and frame hashes are in the [browser capture matrix](browser-capture-matrix.md).

The compact scroll marker overlaps the edge between Elapsed and Remaining. On round, both titles are legible, but the Unknown values appear clipped near the card edge. Verify this from the original capture before changing the metric layout. The remaining cards start below the fold. Landscape shows the complete cards, including an unknown byte count displayed with its unit.

See [shared findings](../shared-causes.md) for heading and scroll indicator issues. Alternate themes, focus, scrolled and native states remain open where applicable.
