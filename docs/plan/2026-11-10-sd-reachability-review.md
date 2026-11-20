# SD interface literal reachability review

2026-11-12 source-only audit. Starting at each manifest entry screen, follow literal `navigate` targets through all YAML containers, ignoring conditions. This is an over-approximation of possible routes and excludes runtime-generated routes. It does not prove that screens render, that conditions permit a route, or that a physical card contains the files. `theme.yaml` is a theme, not a screen.

| Interface | Members outside literal entry graph, excluding theme and gesture utilities |
| --- | --- |
| demo | `shared/device-v1/responsive/wifi.yaml`, `shared/device-v1/responsive/wifi-networks.yaml` |
| cnc | `media.yaml`, `operation-center.yaml`, `run-laser.yaml`, `run-lathe.yaml`, `run-plotter.yaml`, `run-printer.yaml` |
| laser | `media.yaml`, `operation-center.yaml`, `run-cnc.yaml`, `run-lathe.yaml`, `run-plotter.yaml`, `run-printer.yaml` |
| lathe | `media.yaml`, `operation-center.yaml`, `run-cnc.yaml`, `run-laser.yaml`, `run-plotter.yaml`, `run-printer.yaml` |
| marlin, printer, prusa, smoothie-glcd | `media.yaml`, `operation-center.yaml`, `run-cnc.yaml`, `run-laser.yaml`, `run-lathe.yaml`, `run-plotter.yaml` |
| plotter | `operation-center.yaml`, `run-cnc.yaml`, `run-laser.yaml`, `run-lathe.yaml`, `run-printer.yaml` |
| universal, universal-large, universal-small | None |

The demo's settings page links its own `wifi.yaml`; the shared Wi-Fi pair is included but not literally linked from that entry graph. The generator emits a shared collection into each family. Its source assigns `media` to the plotter profile, inserts specialized run pages for the matching process, and links the operation chooser from the adaptive hybrid home. These explain why the listed copies are outside the specialized families' literal entry graphs; they are still inventoried and physically unqualified. Confirm conditional and gesture routes against live behavior before closing coverage.

All twelve packages also include gesture utility screens outside the literal graph. `native/core/src/runtime.cpp` opens context, favorites, gesture help, item help, machine controls and brightness via gesture actions, and opens reorder through its reorder workflow. Runtime and physical qualification of those paths remain open. The `settings` and `favorite-settings` gesture screens are reached through literal links and are included in the graph.
