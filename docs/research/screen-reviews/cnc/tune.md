# CNC Running adjustments

Historical default-theme browser replay of `tune.yaml` with the synthetic profile. The [capture matrix](browser-capture-matrix-2.md) records the 256×144, 360×360 round and 1280×720 evidence.

Feed override and Extrusion flow each appear twice. The paired labels lead to distinct overview and numeric editor routes, so visual repetition makes the operator guess the destination. Both routes should have distinct captions. Round also truncates the heading.

Additional themes, native rendering and physical input remain open.

## Shared generator repair

The generator now calls the numeric editor links Adjust feed %, Adjust flow % and Adjust laser %. The overview links retain Feed override, Extrusion flow and Laser power scale. All 11 consumers were regenerated. A parsed comparison found exactly 102 editor link labels and their accessible equivalents changed. Targets, arguments, enabled/visible conditions and IDs stayed identical. Both routes remain independently reachable.

Replay the browser qualification harness from build receipt `c9ba73d59b204e04811b52e8f43fbb1d`, swapping in the current generated `tune.yaml` for CNC, Laser and Universal. Set Preview to the synthetic capability-rich profile. All nine candidate renders had distinct button labels. In each case, focus and activate the two Feed links and confirm they arrive at the numeric editor and the overview respectively. Only navigation was exercised. The current round title comes from the separate [standard title repair](../host/round-header-fit.md).

The Laser 360×360 scene PNG changed from `5a31c05f2335c97cc969846b6dedba969ca54fc55be1807e94f2f0256e5e939d` to `84a4801fc1e7028ffec04713220d3f900a913a2992a7a403f1733d60f28a8804`. All 55 packs compiled on the five target modes and passed file header and size readback, build receipt `c1eccfb6c43143be8e3011b0ddbdc444`. The other family renderings, other display modes and physical input remain open.

## Native rectangular and long-bar initial states

Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings.

| Viewport | Observation | PNG SHA-256 |
| --- | --- | --- |
| 600×450 | Both adjustment links and the footer fit. | `dec674a231250c0999712c917d1e026daadb390d38eff7ee6f51750103e8f7ba` |
| 800×480 | Both adjustment links and the footer fit. | `2fcbbad2b798751e9253712fa329ca5cf6a1e53ea52ca6b397aaeeaecbac108d` |
| 640×172 | Adjust feed is visible. The second link requires scrolling. | `b61c2d56ae29b1e66160b0af11c659f2785bf5921d76a778ce9b1327a99d563d` |
| 172×640 | The title ellipsizes to “Running…”. Both links fit. | `ef97ac7b8fe4d6d3cc47032e365d546bffeac70f2f975b80e555a16b8a56016b` |

A keyboard replay at 640×172 revealed the complete focused control. At 360×160 the bottom of the outline still clips. See the [short landscape boundary replay](../inventory/geometry-boundaries.md#focus-at-the-short-landscape-boundary) for the neighboring sizes.
