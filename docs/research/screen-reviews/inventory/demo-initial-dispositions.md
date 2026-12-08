# Printer demo initial browser review

Inspected 44 distinct image pairs covering all 59 route and argument keys in [the current browser catalogue](current-browser-cases.tsv), at 256×144 and round 360×360 in Material Dark. Verified the retained PNG digests and current authored source digests. Used contact sheets at original pixel size to judge visible labels, status, and where actions first appear. Exact PNG pairs share a visual decision. Return destinations still require separate interaction evidence. Eight supplementary captures matched route arguments, theme, fixture and source digests. Pixel comparison found footer and heading punctuation differences. The initial-view decisions use the consistent catalogue set, and the supplementary captures confirm the footer labels remain visible.

| Routes and applicable arguments | Initial-view decision |
| --- | --- |
| About | [Improved and verified in software](#setup-and-adjustment). The About screen shows the content schema without a stale screen count. |
| Absolute move, both return paths | Keep the coordinate readout and fixed XY entry. Check the visibility of the graph origin and cursor when values move away from zero. |
| Complete | [Improved and verified in software](#compact-job-decisions). Print again is fully visible beside cooldown guidance. |
| Move X, Y, Z and matching aliases | Keep the signed jog labels and fixed Back, Exact and Map actions. Larger steps and homing remain in the scroll region. |
| Display settings | [Improved and verified in software](#filament-mesh-and-display-settings). The timeout label explains zero next to the editor. The narrow portrait stacks the two fields. |
| Extrusion, both return paths | Keep the explicit local setting and unit labels. Check scroll and focus between length, feedrate and load. |
| Fan, both return paths | [Improved and verified in software](#setup-and-adjustment). The editable percentage is the single readout. Both presets update it. |
| Filament guides and Load/Unload aliases | [Improved and verified in software](#filament-mesh-and-display-settings). The initial view shows the essential heat and handling guidance with the simulation action. Full instructions remain in the scroll region. |
| Filament menu, both return paths | Keep task-based labels and order. The first action is visible on each preset. |
| File details | [Improved and verified in software](#compact-job-decisions). The initial view shows the filename, duration and the action to open start review. |
| Files | [Improved and verified in software](#setup-and-adjustment). The Demo files heading fits and the compact file row keeps name and duration together. |
| Home | Keep the visible four-way task navigation. Check whether nozzle and bed readings remain discoverable in compact. |
| Homing | [Improved and verified in software](#setup-and-adjustment). The first action fits beneath the motion-area reminder. |
| Adjust bed corner, both return paths | [Improved and verified in software](#setup-and-adjustment). The corner name, light paper drag criterion and first action fit together. Full instructions remain in the scroll region. |
| Leveling | Keep labelled corners in their spatial arrangement on round. Keep continuous scrolling for the single-column compact layout. |
| Live ISS | Keep the explicit Needs internet state. Verify the Wi-Fi settings action via compact scrolling in addition to the prior live-data state evidence. |
| Mesh, both return paths | [Improved and verified in software](#filament-mesh-and-display-settings). All nine example readings are legible at 256×144, with units in the title. |
| Motion settings | [Improved and verified in software](#setup-and-adjustment). The feedrate label and complete editor are visible together. |
| Move menu | Keep direct X/Y/Z choices and fixed Map access. Verify compact focus reveals Home axes in full. |
| Paused | [Improved and verified in software](#compact-job-decisions). The initial view shows the parked-tool status and a complete Resume action. |
| Preheat, both return paths | [Improved and verified in software](../demo/preheat.md#labelled-targets-and-contextual-return). The readout names both heaters and shows units. The first preset is visible on the compact panel. |
| Prepare | Keep task-first ordering and continuous scrolling. [Preheat now restores selection on Back](../demo/preheat.md#labelled-targets-and-contextual-return). |
| Print confirmation, library and completion origins | [Improved and verified in software](#compact-job-decisions). Both origins show the file and the start action while retaining their separate return destinations. |
| Printing | [Improved and verified in software](#compact-job-decisions). The initial view shows the job, percent complete and Pause. Demo controls remain in the scroll region. |
| Settings | Keep the labelled menu and continuous scroll. Verify the partially visible second item is fully revealed on focus. |
| Speed and flow, both return paths | Keep distinct percentage labels and clearly editable fields. Verify compact reveals Flow and the local-only note. |
| Stop confirmation, paused and printing origins | [Improved and verified in software](#compact-job-decisions). Both origins show the simulation-only consequence and the explicit Stop action. Return to job and Back remain available. |
| Temperature, both return paths | [Improved and verified in software](#setup-and-adjustment). The labelled nozzle editor is fully visible. The bed editor retains its separate label in the scroll region. |
| Tune, both return paths | Keep the same four task labels and order. Verify compact focus reveals each complete action. |
| Wi-Fi networks | Keep an explicit empty-state label and Rescan. Check populated, pending and failed states independently. |
| Wi-Fi | [Improved and verified in software](../demo/wifi.md#radio-status-and-action-labels). Radio status and the requested action have distinct labels, and narrow layouts keep both visible. |
| Live Z offset, both return paths | [Improved and verified in software](#setup-and-adjustment). The initial label explains the negative direction and retains the unit. |

These are initial visual dispositions. Scrolling, focus reveal, alternate themes, host input, state changes and physical displays still use their own evidence. Reproduce the improvement candidates with the current renderer before changing source.

## Compact job decisions

The generator preserves action identities while fitting the decision context and next action on short displays. Each confirmation uses the existing simulated job flow. Start review names the selected file on all variants. The compact layouts keep secondary controls in the continuous scroll region.

Verified 24 browser captures over eight route and argument combinations at 256×144, 360×360 round and 640×172. At 256×144, visual inspection confirmed the full first action on all eight combinations. A browser session closed after capture 17 and a fresh isolated session completed the seven missing cases. The catalogue records verified source and PNG digests for the compact and round captures.

The current shared engine passed 40 simulated button journeys across all 20 profiles, covering a library selection, named start review, progress, running and paused stop returns, completion, declined repeat, confirmed repeat and cancellation. The runs observed no diagnostic, machine or plugin effects. The ni-build receipt `0a6331cffbbe4b4a8a47e628ae327f92` matched all six current source digests and 30 returned screen packs across five targets. Current native paint and physical input remain open.

## Setup and adjustment

Refreshed 24 current browser captures across 12 route and argument keys on the 256×144 and 360×360 round presets. In the compact layout, the homing and corner-check actions are readable beside their prerequisites. Both the motion and temperature editors are visible with their labels. The Live Z editor has its direction cue and the fan editor shows a single local percentage.

The shared engine passed 160 simulated activations across eight routes and 20 profiles, including selection of Benchy, marking a corner checked, setting the fan and heater targets to zero, and entering the intended next screen. The runs observed no diagnostic, machine or plugin effects. The ni-build receipt `eb0a64513d1548d69f99cb18cd58894b` records exit zero and verified remote cleanup. The local wrapper exited 143 after the terminal success record. All eight current source digests and 40 returned packs across five targets match the receipt. The replay covers first actions and next destinations. Current native paint and physical input remain open.

## Filament, mesh and display settings

Verified 22 current Chromium captures for ten route and argument keys on compact and round panels, plus both display forms on the narrow portrait. The two aliases resolve to the same guide as their parameterized destinations. At 256×144 the load and unload actions fit in full, the mesh shows all nine readings, and the timeout meaning stays beside its value. The shared display form is referenced by all 11 bundled machine interface families.

The shared engine passed 60 simulated load, unload and mesh confirmation and Back journeys across 20 profiles, including restoration of the Filament caller for the aliases. Forty additional keyboard edits covered the demo and shared display forms across the same profiles, asserting the timeout request and acknowledged readback. The ni-build receipts `bde7c74b9367400bb5e370d04352a032` and `d3be25f5e90345219b235b72323c9ab3` match the four current source digests and 20 current packs across five targets. Current native rendering and physical input remain open.

[Current geometry, state, focus and native rendering reconciliation](demo-reconciliation.md).
