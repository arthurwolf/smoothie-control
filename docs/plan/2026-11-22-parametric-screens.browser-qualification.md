# Parametric screens browser qualification

See the [implementation plan](2026-11-22-parametric-screens.md) for acceptance criteria and [qualification history](2026-11-22-parametric-screens.archive.md) for earlier measurements.

## Adaptive packs with browser delivery

The native admission check passed in build receipt `28ff1b96badb496eb2428ee5158a9e6b`. The WebAssembly navigation fixture compared eight screens in receipt `30651f6dc52942e4bff9953d9513f53e`. Median cold times fell from 30.83 to 10.72 ms for fine X movement and from 29.69 to 7.18 ms for spindle setpoint. The fixture excludes browser storage and asset delivery. Tampered or stale packs fell back to the effective YAML.

The staged browser build included 2,051 screen packs and passed 390 tests with receipt `f9d3bdeed3a74baeb5b8543efccf3e9c`. Chromium loaded all 11 built-in families through the normal picker. It also checked the printer demo movement and filament variants, corruption fallback and edited YAML precedence.

A bounded browser pack-byte cache passed 11 focused saved-edit tests with build receipt `8d5a36228ce444d9b8a7cee1cce9fe6a`. Chromium issued one Move X pack request for 22 opens. Eight cold printer-demo Move X samples per arm yielded a median of 300.3 ms for YAML and 226.1 ms with packs. Across two 20-sample YAML reopen runs, the medians were 44.1 and 58.3 ms. The pack reopen median was 48.6 ms.

## Mounted CNC routes with full pack delivery

Eight trials per arm in headless Chromium alternated bundle order, rotated route order and reloaded each arm between trials. Both used the same built-in CNC source files. The test invoked the production saved-gesture handler using each legacy path and timed the host snapshot changing to the resolved screen instance. It returned to Home before reopening each route. Each sampled rendered view matched the YAML control. No controller was connected.

| Legacy route | YAML cold median (ms) | Pack cold median (ms) | YAML reopen median (ms) | Pack reopen median (ms) |
| --- | ---: | ---: | ---: | ---: |
| Z observation | 309.9 | 557.0 | 219.6 | 254.6 |
| Tool 1 | 334.3 | 473.1 | 248.6 | 279.1 |
| G54 coordinate selection | 333.9 | 514.8 | 263.5 | 345.9 |
| G54 zero confirmation | 257.7 | 419.0 | 210.7 | 325.7 |
| X jog | 300.1 | 432.5 | 257.9 | 288.8 |
| Fine X movement | 264.9 | 451.4 | 194.1 | 227.1 |
| Spindle setpoint | 196.9 | 485.5 | 171.8 | 254.6 |

The browser requested 15 distinct assets on each trial, including the legacy alias and the target for each route. These mounted timings show a regression despite faster engine-only decoding. The next build skips pack delivery for source files under 64 KiB and overlaps the remaining pack download with dependency reads.

## Mounted CNC routes with packs limited to larger screens

Build receipt `565a0fcc74cd4ad696a017add42d95aa` passed the production build and 11 focused saved-edit tests. The printer-demo smoke test preserved all three movement and both filament screens, edited YAML precedence and corrupt-pack fallback. The same eight-trial CNC comparison matched the rendered views and made no requests for alias packs. The browser requested four distinct assets once per trial.

| Legacy route | YAML cold median (ms) | Staged cold median (ms) | YAML reopen median (ms) | Staged reopen median (ms) |
| --- | ---: | ---: | ---: | ---: |
| Z observation | 285.8 | 140.3 | 181.9 | 263.3 |
| Tool 1 | 255.5 | 130.4 | 194.4 | 261.1 |
| G54 coordinate selection | 249.3 | 185.4 | 208.8 | 209.2 |
| G54 zero confirmation | 246.1 | 206.8 | 251.3 | 303.8 |
| X jog | 222.7 | 258.3 | 202.2 | 279.6 |
| Fine X movement | 191.9 | 194.4 | 174.1 | 237.7 |
| Spindle setpoint | 196.6 | 168.5 | 250.1 | 281.8 |

Only zero confirmation, jog, fine movement and spindle used packs. The variation on routes that used YAML in both arms shows the mounted measurements include scheduling and rendering variability beyond pack work. Among the packed routes, the cold effect varied and the reopen medians remained higher in the staged arm. Keep this stage open until a test distinguishes the cost of preparing and forwarding a redundant pack from the browser baseline variation.

The shared runtime and browser WebAssembly parity suite passed after adaptive pack compilation in build receipt `5a639a8620544308bf193bf766498885`. It covered 676 component fixtures, 11 compiler cases, 144 compiled demo packs across four targets, generated contract consistency and the cross-language runtime trace. This receipt predates the navigation cache hint.

## Avoid redundant pack preparation on a cached screen

The shared runtime now includes the most recently cached source digest for a destination when emitting the host content request. The browser can skip preparing a pack if its trusted index lists that same digest. The host still reads the effective source and the engine validates its digest before reuse, so a saved edit can take effect on the very next navigation. The WebAssembly build in receipt `e27df2893a0d48f89165e8ffc871cc87` matches the published source hash. A direct check of the rebuilt module observed an absent hint on a cold read, the exact digest on a reopen and activation of a changed source despite the old hint.

Production build receipt `be2b085c051441288e29bc30e01314db` passed all 11 saved-edit tests. Mounted Chromium matched three movement and two filament variants, honored edited movement YAML, recovered from a corrupt filament pack and reopened the recovered definition without fetching the pack again.

The mounted CNC comparison alternated two pack-enabled builds for five trials, rotating the route order. Both builds rendered identical labels and each fetched four distinct assets per trial. The new build eliminated all 20 redundant large WebCrypto digests on reopen (five each for zero confirmation, jog, fine movement and spindle). No large digests were observed on the three unpacked routes in either build. These timings include browser scheduling and layout, with substantial variation even on the unpacked controls.

| Legacy route | Prior staged reopen median (ms) | Cache-hint reopen median (ms) |
| --- | ---: | ---: |
| Z observation | 311.1 | 336.9 |
| Tool 1 | 230.6 | 146.0 |
| G54 coordinate selection | 317.7 | 270.6 |
| G54 zero confirmation | 399.1 | 329.2 |
| X jog | 243.3 | 309.6 |
| Fine X movement | 360.0 | 217.1 |
| Spindle setpoint | 310.7 | 286.5 |

### Final mounted comparison against YAML delivery

Eight fresh paired trials matched the rendered labels on all seven CNC legacy routes. The staged build made 32 requests across four distinct pack assets. The YAML build made none. The trials measured dispatch to destination activation through the application subscription.

| Legacy route | YAML cold median (ms) | Staged cold median (ms) | YAML reopen median (ms) | Staged reopen median (ms) |
| --- | ---: | ---: | ---: | ---: |
| Z observation | 225.1 | 127.1 | 186.0 | 215.7 |
| Tool 1 | 280.4 | 170.1 | 237.6 | 235.3 |
| G54 coordinate selection | 308.2 | 208.5 | 226.7 | 257.0 |
| G54 zero confirmation | 203.9 | 286.1 | 254.2 | 218.1 |
| X jog | 177.1 | 235.4 | 237.7 | 210.4 |
| Fine X movement | 280.5 | 290.8 | 190.4 | 197.5 |
| Spindle setpoint | 249.4 | 301.2 | 194.2 | 256.1 |

The cache hint removes the measured warm pack preparation cost. Cold mounted pack performance remains mixed and has no consistent improvement over YAML delivery. Keep browser packs opt-in. The default build uses effective YAML, and the compiled-pack admission tests remain useful for qualified staged builds.

## Qualification limits

- Route compatibility was checked for every legacy alias at three viewports and through fake-controller intent comparisons. Mounted browser checks cover an unchanged package re-import, stale exact-version edits after a base update, and save, cold reload and Undo. An arbitrary saved edit against a pre-migration YAML revision has no automatic translation onto the new template. The browser retains its revision provenance and rejects a stale edit rather than choosing a parameter tuple on its behalf.
- The firmware entry point opened migrated YAML in the ESP32-S3 emulator and on the machine-disabled 2.41-inch panel. Standalone compilation and browser admission cover the compiled artifacts. The firmware card loader has no compiled-pack admission path, so a deployed compiled card update and rollback remain unverified. The pre-migration firmware and its matching YAML were exercised separately.
- The authorized panel passed matched observation and Move X timing and physical exact-version save, cold reload and Undo. The broader physical touch, focus, overflow, draft and mode-switch matrix and shared-scope persistence remain unverified. Browser and emulator navigation and sanitizer-enabled host persistence tests provide separate evidence. The panel was restored, no process held its serial port at readback, and all physical trials used machine-disabled firmware. The cooperative reservation remains fenced because Ilium requires stop proof for the registered workload and its installed command surface has no clearance operation.
- The physical pilot measured 30 accepted cold trials per observation variant and for each Move X comparison arm. The full requested warm, Back, repeated switching and transient largest-block matrix was not captured on the device. The mounted browser timings, host cache checks and idle and in-window heap observations record the available evidence without extrapolating it to the missing physical cases.

Final native and WebAssembly qualification after the cache hint passed in build receipt `f1dbad5b1f6a4c4ebb7f20c2bd3af73d`. It passed the new cold/warm/changed-source case, 676 component parity fixtures, 11 compiler cases, 144 demo packs, generated contract consistency, the cross-language trace and all 1,578 shared-runtime tests.

## Original versus migrated YAML in the mounted app

A paired run used the same production browser bundle and storage path for both arms. One isolated browser origin read the pre-migration screen files and the other read the regenerated templates through their legacy paths. The comparison found that header icons used generic accessible labels even though the visible headings and controls retained their variant. The generator now binds asset-icon labels to the same selected titles. This preserves accessible target names in connected and unavailable layouts without duplicating the visual trees. Structural comparison found 486 changed icon bindings across 132 templates and no other YAML changes. The production WebAssembly engine matched the legacy accessible labels in 2,200 comparisons across 550 generated aliases, two viewports and connected/disconnected states. The literal card link audit reported zero errors across 2,086 YAML files.

The mounted rerun matched all seven variants' visible text and accessible labels. For six alternating trials, original → migrated cold medians were 157.1 → 425.8 ms for Z observation, 154.0 → 325.5 for Tool 1, 138.7 → 230.7 for G54 selection, 151.8 → 268.9 for zero confirmation, 156.4 → 331.5 for X jog, 135.8 → 252.9 for fine X and 156.4 → 258.0 for spindle. This legacy-route comparison includes the extra source lookup and dispatch for the alias. It is separate from direct navigation in the migrated menus and from the ESP32-S3 timing limits.

A separate four-trial mounted check used a real authored button for each route, with the original literal destination in one arm and the migrated destination with explicit arguments in the other. This removes the alias lookup. Labels matched on all seven cases. Cold medians in ms were 182.0 → 144.7 for Z observation, 94.3 → 74.1 for Tool 1, 157.5 → 126.9 for G54 selection, 126.5 → 129.7 for zero confirmation, 192.5 → 105.0 for X jog, 123.2 → 202.0 for fine X and 151.2 → 172.5 for spindle. The direct fine-movement cost remains the strongest candidate for further optimization. The few headless samples and the spread on each route preclude a precise browser-wide latency estimate.

## Share the fine and coarse movement controls

The movement source now shares the mode switch, axis observation link and readouts across modes. Each direction control keeps its literal axis and the generator's axis-availability condition. The shared engine evaluates the distance and feed from the selected mode at activation. The CNC movement template fell from 168,464 to 93,665 source bytes. All 264 movement render cases matched across three viewport sizes, the mode and observation links requested their expected tuples, and 176 fake-controller cases matched with 168 exact emitted requests and zero denied requests.

In the final controlled engine-only sequence of 30 alternating samples per arm, fine X cold median/p95 were 15.8/36.3 ms for original YAML, 48.3/120.5 ms for the larger parametric template and 23.9/57.8 ms for the shared controls. Reopen median/p95 were 3.6/8.1, 11.7/35.4 and 6.2/20.6 ms respectively. Sharing the controls reduced the excess cost, with a remaining engine-only difference versus the smaller original single-variant source. These measurements exclude storage, the compatibility-route lookup and actual display rendering.

The six-trial mounted rerun after sharing the controls matched all seven direct-route labels. Fine X cold median improved from 199.6 ms with the original screen to 176.0 ms with the consolidated screen. The maxima were 224.0 and 224.3 ms. Reopen medians were 108.1 and 120.7 ms. These results cover the normal argument-bearing button action and a disconnected host. A saved legacy path still performs an additional compatibility lookup.

Adaptive compilation after the accessible-label change passed in receipt `ad74630c4d1042a5960d1d90239e457e`. The compiler produced 2,062 packs including themes, with 10,935,580 bytes across the demo, shared library and 11 interface families. The movement-source optimization postdates this receipt.

The production browser build with accessible labels passed all 390 browser tests in receipt `4bf5fd4600ff459fbb41908dac80c936`. A separate production build is checking the final compact movement YAML.

The final adaptive compilation passed in receipt `b83ba8e27f17475e9878c0e274985ffb`. Zero files failed. These bytes include themes and compare adaptive packs before and after sharing the movement controls. The original-to-migrated fixed-round comparison is in the qualification history.

| Package | Packs | Before sharing (bytes) | Final (bytes) |
| --- | ---: | ---: | ---: |
| cnc | 182 | 887,958 | 877,344 |
| demo | 36 | 505,806 | 505,806 |
| laser | 182 | 884,827 | 874,213 |
| lathe | 182 | 876,301 | 868,568 |
| marlin | 185 | 896,920 | 886,306 |
| plotter | 182 | 883,243 | 872,629 |
| printer | 182 | 888,135 | 877,521 |
| prusa | 184 | 891,840 | 881,226 |
| shared | 16 | 101,762 | 101,762 |
| smoothie-glcd | 185 | 905,995 | 895,381 |
| universal | 182 | 936,133 | 925,519 |
| universal-large | 182 | 1,341,488 | 1,328,984 |
| universal-small | 182 | 935,172 | 924,585 |
| **Total** | 2,062 | 10,935,580 | 10,819,844 |

The production WebAssembly engine reopened eight final compiled screens and matched their effective YAML frames. Deliberately incorrect pack digests fell back to YAML, and a changed source still won against the compiled pack. Across 30 engine-only cold samples per arm, valid packs reduced fine X median/p95 from 20.6/40.6 to 6.7/12.2 ms and spindle from 27.9/52.6 to 7.3/28.8 ms. Those paths exclude browser storage, dependency reads and network delivery.

The final default production browser build and 11 focused persistence tests passed in receipt `91c21cbf78a84c4c9eee13b8c4145b6d`. Chromium selected each of the 11 installed interface families through the normal built-in picker and opened the saved fine-X path in each. The requested movement template and its “X fine” accessible label matched in every family. The independent printer-demo smoke test passed all three movement axes and both filament operations with zero browser errors. Final engine fixtures matched all 1,665 rendered cases, 1,110 controller comparisons and 154 output-mapping comparisons.

The final sanitizer-enabled firmware host suite passed the interface catalogue and folder import checks in receipt `d8bfa6d908f443788f5ddbb7c1305eb8`. The dispatcher exited cleanly. This covers the firmware storage implementation with the final shared runtime. The physical and emulator runs above cover their respective qualified images and keep the remaining custody and compiled-card limits explicit.
