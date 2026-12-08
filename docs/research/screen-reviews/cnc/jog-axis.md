# CNC Jog Axis

Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact frames are resized to target dimensions from the harness JPEG. Round and landscape were reviewed in scaled previews. Reproduction and exact scene hashes are in the [browser capture matrix](browser-capture-matrix.md).

The alias resolves to Jog A in the fixture, including its position and axis units. The compact step pills wrap, and the round scroll marker overlaps the clipped next row. Landscape shows the full control set. No motion was requested.

See [shared findings](../shared-causes.md) for round headings and scroll indicator placement. Alternate themes, focus, scrolled and native states remain open where applicable.


## Current exact-distance mode

Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.
