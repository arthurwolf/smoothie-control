# Printer demo — Extrusion

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/extrusion.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `7ff0141d6701e8230cf9818f29aff74ba725d3bf88abab3e334278b4c71947b5`.

Both editable values sit against the upper-left borders. The unit labels have room to wrap and the two filament actions remain readable.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The first field fits while the feedrate caption is clipped. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `0d0ac17b08f81692aaba3789f05b7a9532d835dbed44d117f27d80d7ae734b1d`.

## Current compact and round frames

The earlier candidate source SHA-256 is `b331216c640e4da77d3df5a5e2fe0e7af115f4affc1b1493663c070083296699`. Both menu and history initial frames were recaptured at 256 × 144 and 360 × 360; their pixels match the previous captures. At 240 × 240, the shortened labels and widened fields show both values and units, and Chromium reports no numeric input overflow. The local-only demo warning remains visible. Editing, focus through the full list and physical input remain open.

| Geometry | PNG SHA-256 |
| --- | --- |
| 256 × 144 | `0729cb5654b626c62f27c579b511dda290a50784dd23a9108da9a06d00ba878f` |
| 240 × 240 round | `7883462a989d0bddd0a407c81e4e0e817d2efc369b1e640ae17f12c416b008cf` |
| 360 × 360 round | `5aed19ebe312e4c9877e140f44c48b1f1abf2e4554aedcfc0f358f56311b88db` |

The current narrowed-row source SHA-256 is `5ee922de0527431e10117579e4e324f89fd5d8270a6a3a03f9b39be9a11534f9`. A new 240 × 240 Chromium frame shows both values and units (PNG SHA-256 `01155be0789e9a59a3e16eb5556139686852c8bf7c4bf794abc9bf006f3b13b7`); both inputs have 92 px client and scroll widths. Full editing, physical input and other themes remain open.
