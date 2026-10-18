# Wrapping child widgets

These standalone screens demonstrate `layout.wrap: true`, which wraps widgets rather than text. `toolbar.yaml` uses fixed 76 × 36 buttons; `macro-grid.yaml` uses fixed 88 × 42 buttons. An 8 px gap separates items and lines. Narrow viewports form more rows, and overflow scrolls vertically. On round viewports a wrapping root uses the inscribed safe rectangle.

The buttons deliberately have no actions and never send machine requests. `state_defaults.show_extra` keeps the second widget visible; changing that state demonstrates removal and line reformation.

The dedicated remote browser qualification builds `web/scripts/flex-wrap/` and runs `web/scripts/flex-wrap-shots.ts` on isolated port 18643. It uses the shared scene builder and actual browser renderer, checks geometry, visibility, resize and scroll, and captures rectangular, narrow and round views. The page is a test harness, not a new application host; its outer controls supply isolated snapshots directly to the scene builder.

See [the deterministic layout contract](../../contracts/spec/flex-wrap-v0.1.md) for sizing, allocation and clipping rules. Browser captures do not qualify physical-device rendering.
