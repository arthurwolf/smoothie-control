# Printer demo — Filament

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/filament.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `b446d416f545e95a6dadfec6dcc52769a3289d2b6eaca9e288c99df1cf0fd5a0`.

The workflow description and four action labels fit. The primary grouping is clear in the initial frame.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The first action fits and the next is only partly visible. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `aac46010d3a9a60832b0b8b64695dc8e7b01ecc676b12548af26073808fc851e`.

## Paused-job and Prepare returns

The retained engine reproduced wrong returns in all 76 completed baseline journeys before the replay process was interrupted. Back from Filament opened Prepare when the operator had entered from a paused print. Routes through Preheat and Custom targets could also lose the Filament caller.

The canonical demo now uses history for the filament workflow and its detail screens, with direct-entry fallbacks. The generated screens passed 200 keyboard scene journeys across 20 profiles, two entry points and five paths (direct, load, unload, extrusion via Load, and preheat via Custom targets). Every path returned through Filament to the original caller. Paused journeys retained Benchy and 50% progress, confirmed after explicit Resume. No machine or plugin activity was emitted. Browser and native host verification remain open.

## Browser interaction

At a 390 px host width, the retained production Chromium host imported the current package and played the paused workflow through Load, Unload, Extrusion and Preheat with Custom targets. Back restored the paused screen and explicit Resume showed 50% progress. A separate Prepare journey returned from the Load guide through Filament to Prepare. The 800×480 and 360×360 round Fit paths passed. The 256×144 exact-size path passed on rerun after an intermittent Back attempt did not reach Resume. The paths used the focus-echo diagnostic guard and had no page errors on the completed runs. The intermittent case, fresh host build and native input remain open.

## Current compact and round frames

Current source SHA-256 `667e90233ea508e895d6b2882575dd2c38c241e39e6754acd9fdc9a7d1a33867`. Chromium captures show the demo warning, filament actions and Back/Home controls. The 256 × 144 layout initially shows Load filament; the 240 and 360 pixel round layouts show Load, Unload and Preheat first, with more actions in the continuous list. Menu and history entry variants have identical initial compact and 360-pixel frames. Selection, scrolling, return focus and physical input remain open.

| Geometry | PNG SHA-256 |
| --- | --- |
| 256 × 144 | `cedf44a5ea6d8db6b348744716b003103fdb368c37b32875be35fbde57854c33` |
| 240 × 240 round | `4a864f9dcb4fe9d16dc4a432c361e588f10fa68b6622cbb97c3ad149997772f8` |
| 360 × 360 round | `57e67a8c5242b573dfe49ba8d0cac56dbe854b9b97c7b8273d8c89f8b7f74440` |
