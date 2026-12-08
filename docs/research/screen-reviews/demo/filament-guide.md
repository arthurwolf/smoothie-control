# Printer demo — Filament guide

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/filament-guide.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `f6ec7b76f34d19a21f48eb464f0e89f46b75709ec1d81c0a428f00dc0c1ef6a6`.

The instructions remain legible. The simulated completion action wraps cleanly, while Return to filament is tight against the outer edges.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

Only the first two numbered instructions are visible initially. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `eee11b6c7e007b18ec3b554334ba42a422ade1721faa41c138215953fa14f3ca`.

## Simulated completion while paused

The load and unload buttons now display and announce their own confirmation, so the operator gets feedback at the activated control. The paused job status remains intact. Keyboard scene replay with the bundled engine passed 40 load and unload journeys across 20 profiles, including return to Paused and resume at 50%. The same 40 journeys passed with an instrumented scene binding that read the paused job and filament states. Neither replay emitted machine, plugin or diagnostic effects. Current compiled host and physical-input verification remain open.

The retained production Chromium host imported the current demo package. Pointer activation kept both confirmation buttons hit-testable at their activated locations at 800×480 Fit, 360×360 round Fit, and 256×144 at 100%, inside a 390 px browser viewport. The full route resumed at 50% in all three passing runs. The round run initially failed to reach Paused after clicking Pause and passed on retry. Runs used the focus-echo diagnostic guard.

## Direct entry with no job

Direct Load and Unload start without a session status. The completion action previously skipped the status write and emitted a missing-value diagnostic. It now handles the absent value and records the result. All 40 direct-entry keyboard journeys across 20 profiles passed with confirmation, status readback and Return to Filament. All 40 paused-print journeys also passed again. The replay used the bundled engine and an instrumented status label. Direct-entry browser and physical evidence remain open.

Fresh production Chromium verified the paused load and unload actions at 256×144 exact size, 360×360 round Fit, and 800×480 Fit. Each mouse replay confirmed that the replacement caption remained clickable in the same position, returned to the paused print, and resumed at 50%. All three passed without the focus-echo diagnostic guard. There were no page errors. Direct-entry browser coverage and physical input remain open.
