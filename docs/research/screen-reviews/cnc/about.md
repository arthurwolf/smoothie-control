# CNC About

Browser default-theme start frame at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Reviewed the compact frame at target dimensions from the harness JPEG and the round and landscape frames in scaled contact sheets. Exact scene hashes and capture reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md).

The round title truncates to “About CN…” and the overflow marker intersects the last text line. The compact marker also intersects the visible paragraph. Landscape layout and footer are intact.

See [shared findings](../shared-causes.md) for round titles and the scroll marker. Scrolled, focused, alternate theme and native states remain open where applicable.

## Native rectangular and long-bar initial states

Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings.

| Viewport | Observation | PNG SHA-256 |
| --- | --- | --- |
| 600×450 | All four shortened provenance lines are accessible in one viewport. The source IDs may wrap at 600 px. | `403b8e04663c79183d2e43a82f45a805b20b3f526c5f32dce3ed17639b4577ba` |
| 800×480 | All four shortened provenance lines are accessible in one viewport. The source IDs may wrap at 600 px. | `05e85fcecc7e451cb8f0e3ccb25d2a48249c7dd7f88b861d1d68eb7118f2c828` |
| 640×172 | Two opening lines fit before the scroll indicator. | `230f5bc098b6d7d2f542aab53ba15ffc5ec8e705cf8dda6bdfe4531dd60a4170` |
| 172×640 | The heading ellipsizes. The ID list fits vertically but line wraps split long IDs. | `cfd905c5e7773f60cd27b8b32efd9d600e88b829259fe69c6f2c4b114902b4ec` |
