# Printer demo — Leveling

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/leveling.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `5ff4f81e75bf6ffa3f63aacb31ec303357427b3205f32f2d967b960c6fbb2caa`.

All four corner targets and View mesh fit. The card labels are legible and consistently spaced.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The first corner fits. The next corner is partly visible under the indicator. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `679ea5bc27fca0eb7b028d68e36b038f4cac97d2cd8451509c939bda9ac937f4`.

## Corner and mesh return

Opening a corner or the mesh formerly replaced the leveling selector. Returning recreated its default Prepare path and discarded the original caller. The generated screens now preserve the selector in history, including when View mesh replaces a corner detail. Choose next corner, Manual leveling and Back restore the selector when it was opened through history. Standalone corner and mesh routes retain their authored fallback.

Bundled-engine replay passed 60 complete journeys across 20 profiles from Live Z offset, Prepare and Settings. Each journey selected and marked all four corners, accepted a simulated mesh from the selector and opened the mesh from a corner. It then returned through the selector to the original caller at its previous position. All Live Z offset journeys retained the committed value. No machine or plugin activity was emitted. Keyboard replay exercised the internal actions. Current host paint, touch reachability inside the subflow and physical verification remain open.

## Touch reachability

Simulated touch replay passed 60 complete journeys (1,140 internal touch activations) across the same three entrances and 20 profiles. Every action was tapped at the center of its fully visible bounds. Fifteen journeys required continuous scrolling across five presets (256×144, the ESP round and square presets, long-bar landscape and panel landscape). At 256×144 the previous corner could be above the viewport on return, and scrolling upward revealed it. The original caller’s scroll position and committed Live Z offset were restored. No machine or plugin activity was emitted. The Live Z value was prepared with keyboard input before touch replay. Current host paint and physical input remain open.

## Completion feedback

Checking a corner previously left its action label unchanged. The regenerated corner and mesh screens now update the activated control in place to “Corner checked” or “Demo mesh accepted.” The accessible name follows the visible text, and confirmation is scoped to the current detail screen. All 60 simulated touch journeys asserted the visible and accessible confirmation for four corner checks and the mesh acceptance, for 300 checks. The journeys also rechecked the return path. Browser assistive-technology announcement and native paint remain unverified.

An isolated Chromium capture using the retained review renderer and current generated content covered both detail screens before and after confirmation across all 20 profiles (80 frames). The fixture injected the confirmed state. In all 70 frames with the whole control visible on entry, the displayed text fit inside its clip and matched its browser accessible label. Ten frames across the 256×144, long-bar landscape and panel landscape presets require scrolling before that paint check. The engine touch replay covers reachability in those presets. Browser paint after scrolling, live assistive-technology announcement and native paint remain open.

## Browser interaction after scrolling

Imported the current printer demo package through Setup in a retained production Chromium host with no machine connection. At 256×144 and 800×480, real mouse-wheel and click input reached both confirmation controls, verified their visible text and browser-accessible names, and returned through Leveling to Prepare without browser page errors. On the 360×360 round preset, Front left and its confirmation passed, but View mesh remained below the visible scroll body after wheeling. The first scroll moved the button by 21 host pixels, then repeated wheel input at the body center left it in the same position. This result is open for current-host reproduction and diagnosis. Direct engine touch replay had reached the action on the same display profile.

The round-browser failure reproduced at Fit and 100% scale. At 100%, wheel input moved View mesh by 14 scene pixels. The button then stopped with its top 6.47 px below the scroll body while the lower overflow indicator remained visible. Targeting the scroll body directly and using 16 px wheel increments reproduced the same stop. In the bundled engine with synthetic measurement, a pointer scroll directed to the same corner row moved View mesh by 46.47 px and revealed its full 44 px height. The retained browser result requires comparison with a build using the current engine and browser measurements before attributing the cause to the host or shared layout.

## Compact corner arrangement

The compact selector places the front and rear corners in two rows, with left and right in their physical order, and keeps View mesh as a separate action. The shortest layouts retain their one-column arrangement so each row keeps its full touch width. All 60 engine journeys passed again with the new arrangement. The retained production Chromium host imported the current package and passed the round 360×360 workflow at 100%, including both confirmations and return to Prepare. The shared discrepancy between browser and engine scrolling with the previous tall selector still needs current-build investigation.

A follow-up Fit replay stopped at the 256×144 View mesh action with the updated package. The button became visible under the pointer check, but click delivery did not consistently open Mesh. This setup differed from the earlier passing replay in page scroll positioning and wheel strategy. Keep Fit interaction open and reproduce with stable host and panel coordinates before deciding whether the browser or replay is responsible.

The stable Fit replay passed at 256×144, 800×480 and 360×360 round with the current package in the retained production Chromium host. It closed Setup after import, used a 1440×1200 browser viewport, aligned the panel before each step and let rendering settle before pointer hit testing. The three workflows used six, one and one wheel events respectively. Each verified both confirmation labels through the visible text and accessible names and waited for the Bed leveling control on return to Prepare. No browser page errors were recorded. This resolves the Fit replay gap for these three presets. Current host builds, narrower browser widths and physical input remain separate checks.

At a 390×844 browser viewport, Fit replay passed for the same three display presets with the current imported package. It sent a real mouse click at the browser’s measured, hit-tested position instead of asking the automation locator to scroll the page again before clicking. Browser pointer-down events confirmed that View mesh received the intended input in every preset. The workflows used six, two and one wheel events respectively, verified both confirmation labels and returned to Prepare with no page errors. This verifies narrow-host pointer behavior. Native touch hardware and screen-reader announcements remain open.

## Physical-control simulation

Encoder detent simulation passed 60 complete journeys across 20 profiles and three entrances. The engine made 2,999 focus steps and 1,200 activations, revealing every chosen action fully before activation and restoring the Bed leveling control’s focus and position on return. A separate directional-button check exercised 108 moves on the nine profiles with a two-row corner grid. In six profiles, Left from Rear right selected View mesh instead of Rear left on all three entry paths (18 deviations). The shared spatial scorer weights the perpendicular distance but gives no explicit preference to a same-row candidate. This leaves the grid’s directional behavior open. No machine or plugin activity was emitted.

A scoring comparison on the 108 captured directional moves matched all 18 existing deviations and predicted zero with perpendicular overlap preferred. At 480×480, the old score favored View mesh (218.5) over Rear left (237) despite the latter overlapping the focused corner’s row. The shared engine source now prefers candidates with perpendicular overlap and uses the existing distance score between candidates of the same alignment. A focused regression checks both the directional hint and the resulting move. Native and regenerated WebAssembly execution and a cross-interface navigation replay are pending. The scoring comparison is an analytical check of the captured scenes.

## Directional reachability comparison

A static graph of visible enabled buttons on 511 retained-engine scenes found that absolute row/column priority could remove 60 previously reachable button pairs, in Universal Small Settings and the printer demo Leveling screen. The shared source now gives diagonal candidates a 30% distance penalty instead of excluding them whenever an aligned candidate exists. The compact demo also aligns View mesh under the right corners, preserving its downward approach. With both changes the static comparison preserved all previously reachable pairs in the 511 scenes, including paths to Stop, and selected the expected corner in all 108 leveling comparisons. The revised content passed 60 retained-engine workflows and the round Fit workflow at a 390 px Chromium host width. A separate 256×144 browser replay intermittently delivered the intended View mesh click to Front right and remains open. Static graph predictions do not exercise scroll or the rebuilt directional engine.

The intermittent 256×144 Fit interaction reproduced with both the host page scroll and the browser surface scroll fixed. The same View mesh node repeatedly jumped among engine-painted positions while focus cycled through the corner buttons. A 100% control run passed. Suppressing only browser focus events on nodes already marked focused by the renderer stopped the observed failure in the Fit replay. At 390 px host width the instrumented run reached View mesh, verified both confirmations and returned to Prepare with six wheel events and no page errors. The focus adapter source now ignores those echoes while forwarding native focus on a different node, and a regression exercises both paths. The controlled replay used a retained build with a probe; current-build tests and cross-consumer browser verification remain open.

Repeated the narrow 256×144 Chromium Fit workflow three times with the focus-echo probe. All three required six wheel events, reached both confirmations and returned to Prepare with no page errors. After each run, a real DOM focus request on the different Home button propagated to the engine and painted its focus. This checks that the intervention preserves new native focus requests as well as preventing scroll movement from echoed focus. The compiled adapter remains to be verified.

Fresh production Chromium verified Prepare → Bed leveling → Front left → corner confirmation → View mesh → mesh confirmation → Manual leveling → Back to Prepare. The pointer replay passed at 256×144, 360×360 round, and 800×480 Fit in a 390 px window, with continuous wheel scrolling and no page errors. The focus-echo diagnostic guard was absent. Physical controls remain open.

The [rear-corner layout replay](../inventory/motion-workflow.md#printer-demo-leveling-corners) records the current grid fix and directional and browser checks.
