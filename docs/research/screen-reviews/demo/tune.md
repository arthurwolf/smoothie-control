# Printer demo — Tune

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/tune.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `89dddaba4b5bbe1e925f06074504619f632cf4ced6585c773f85f975aed6bbbe`.

All five choices and their icons fit, with consistent separation.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

Two choices fit. The second is near the scroll indicator. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `c58bde1641a17f5dcf455a0215903828b391e050f2e8539c55e51c26c437dff7`.

## Running print and Home return paths

Back from Tune previously sent an operator adjusting a running print to Home. Temperature also backed out to Prepare. The routes now restore Tune from Temperature, Fan, Speed and flow, or Live Z, then restore the print with Back or Return to print. Tune opened from Home hides Return to print and backs out to Home. The bundled engine passed 140 keyboard journeys across 20 profiles, including all six in-print branches and the Home branch. In-print returns preserved Benchy at 50%. No machine, plugin or diagnostic effects occurred. Current browser and native rendering and physical input remain open.

The retained Chromium host imported the current demo and passed the full four-adjustment return sequence, Return to print, and direct Back to the job at 50%. Emulated touch passed at 256×144 exact size and 360×360 round Fit, with 13 and 3 short swipes respectively. Mouse input passed at 800×480 Fit and 1920×720 Fit inside a 390 px host window. All four runs used the focus-echo diagnostic guard and had no page errors. Current compiled hosts and physical input remain open.

## Committed adjustment values

Temperature, fan, speed and flow editors now commit to demo session state. The original seed values are used when there is no session value. Heater shutdown and fan presets update the same values the editors display. All 60 bundled-engine keyboard journeys across 20 profiles passed after entering values, returning to the print at 50%, and reopening the editor. Fan off, Fan full and heater shutdown also updated the editors in a four-profile replay. Browser and physical edit interactions remain open.

The retained Chromium host’s on-screen numeric editor committed and displayed all five values at 800×480 Fit, and reopening each adjustment after returning to the print showed the same values. After Done, the first pointer Back left each adjustment screen open in this run. The second Back restored Tune. The first Temperature Back also briefly exposed the Bed target editor in the DOM. The same first-Back failure reproduced on round and wide displays. The run used the focus-echo diagnostic guard. One-step post-edit Back and current host parity remain open.

The shared browser editor intercepted pointer-up when opening the overlay without releasing the engine’s capture from pointer-down. The engine then ignored the next pointer-down. The controller now sends a cancel for the captured press when it consumes the release. A source-level integration replay with the bundled engine reproduced the first Back failure before the change. All 60 replays across 20 profiles passed with one Back and committed value readback after the change. This exercised the current controller source. Rebuilt Chromium and the browser platform test suite still require ni-build.

Fresh production Chromium verification passed through ni-build receipt `20437cd306194074abeff76a90e5afc1`. The current engine fingerprint matched the returned bundle, and the 55 focused editor and printer-demo checks passed. Pointer editing at 800×480 Fit, 360×360 round Fit, and 1920×720 Fit inside a 390 px window saved and restored all five values. The first Back after Done returned to Tune in every run, without the focus-echo diagnostic guard. Physical input and the full browser-suite Wi-Fi failures remain open.
