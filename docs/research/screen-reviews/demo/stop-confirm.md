# Printer demo — Stop confirm

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/stop-confirm.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `816b966fa8196a66a73228cf708406e74a33d9fd5c519f4cd6fd91e82bd53b20`.

The warning copy and both actions remain distinct. Stop simulated job has tight horizontal padding and its icon is close to the edge.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The warning text fits but the Stop action is below the initial scroll window. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `3c9551da704d96705cdf4ae802a67a4bc3c28c9a966787eff96fed2f9bf168a5`.

## Return from a paused job

A keyboard replay of the current demo selected Benchy from media, started the simulated job, advanced to 50% and checked both running and paused entries into Stop print. Before the repair, selecting Return to job or Back while paused opened Printing in all 20 profiles, although the session was still paused. The demo author now passes a validated running or paused caller into the confirmation. Back and Return to job go to that caller, and explicit Stop still goes Home. All 120 bundled-engine journeys passed after regeneration (20 profiles × two callers × three actions). The non-stop paths retained Benchy and 50% progress, confirmed directly after return or after explicit Resume. No machine or plugin activity was emitted. Browser and native host verification remain open.

## Cancellation outcome on short displays

After a confirmed stop, the 256×144 and 640×172 Home screens omitted the cancellation outcome because their short variant omits the body status. The short Home footer now shows “Simulated print cancelled” after a confirmed stop. It otherwise keeps the local demo label and uses the existing footer geometry. Across the same 120 scene journeys, all 40 confirmed stops now produced the complete status node on entry to Home, including the four previously missing cases. All 80 non-stop returns still preserved the job. Host text paint and physical input remain open.

Chromium opened the current imported demo at 390 px host width in Fit mode and replayed the paused Return to job and Back paths, explicit Resume at 50%, and confirmed Stop. All three profiles (256×144, 800×480 and 360×360 round) reached Home with the complete accessible label and no page errors. The retained host used the focus-echo diagnostic guard. Text range bounds fit at 800×480. At 256×144 and round, the range’s font box extended slightly above the element, so the rendered footer crops were inspected and showed the complete readable cancellation text. Native paint and the firmware-only long-bar host remain open.

## Current compact and round frames

Current source SHA-256 `ec66d20e9cedd25a4c2a81d6d380d4709f27cbb37dfdc1b7e5e0fd342e49ce46`. At 256 × 144 the simulated-stop action, demo warning and Back/Home are visible; Return to job is in the scrolling content. At 240 and 360 pixel round sizes both Stop demo and Return to job are visible. A compact shared-engine replay activated simulated Stop, returned Home with the cancellation result in bounds, and emitted no machine request (receipt `a24679526dc943589b5576f112c39c0c`). Return-to-job input, other states and physical panel acceptance remain open.

| Geometry | PNG SHA-256 |
| --- | --- |
| 256 × 144, paused return | `fb93a12eb61c6f018de26a00920bf64aa95799551b6ef4d0a2d398e5aea074aa` |
| 240 × 240 round | `2840fb66f0d88f17a9dd8a7defb7fdc0f9ce23fdb0a30a4edf240a0b4a0e7788` |
| 360 × 360 round, paused return | `da5a90e1d94e9a7db393a0bb4232262c55316f2cbcdedafd97ad0e1acfa6d3e0` |
