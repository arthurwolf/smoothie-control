# Smoothie Control all-size screen improvements

The shared-screen migration passed the required release checks and supplied the consumer route map. The follow-on review uses operator access, status and recovery as its acceptance criteria. Small visual differences across displays are acceptable.

## Inventory

The frozen post-migration source tree contains 851 canonical YAML screen identities and 785 consumer aliases. The initial exclusions cover 495 retired guidance identities, four retired C6 screens and ten development fixtures. Host dialogs and transitions have separate acceptance checks within their parent journeys. Changes arriving in the live tree during inventory were left in place and the audit uses a frozen source snapshot to keep evidence tied to a specific revision.

## Interactive qualification

The review application rendered the three pilot routes in eight layout families with both connected and disconnected samples. All 48 after cases met their assertions. The interactive checks changed the jog increment in Printer Preferences, opened Machine SD from Marlin Main and restored Main with Back, and opened Laser Job Review from a simulated selection. Start was disabled without a selected file. The previous synthetic laser sample supplied 54 for the raw work system index. The test sample now supplies index 1, corresponding to G54 in the controller contract.

| Operator task | Before | Qualified behavior |
|---|---|---|
| Printer Preferences | The selected jog step followed the choices. | The current step and units come first. Selecting 1 mm updated the session readback. The feedback tone has its own action. |
| Marlin Main | Print from media followed five controls in the connected sample. | Print from media is first. Temperature and Tune come next. File selection and Back preserve the original destinations. |
| Laser Job Review | The same section mixed controller readings and physical work, and displayed the raw coordinate index. | Separate headings identify controller readings and human checks. Work coordinates display G54 through G59 for valid readings and Unavailable for stale or invalid readings. |

The [offline capture index](2026-12-07-all-size-screen-review.html) loaded its eight pilot images at both 1280 and 390 CSS pixels in Chromium. Each image could be opened in its native dialog and closed offline. The review application build and type checks passed in build receipt `c7dc51ac76794b9199e21d6790936330`.

## Operator proposal candidate

Seven additional journeys passed their square-panel interaction checks in the actual browser review application. Their 112 layout and connection-state cases passed the focused browser assertions. The checks were simulated. No hardware commands were issued.

- CNC Home shows the work position above Jog, Setup, Programs and Current job. Programs enters the machine file browser and Back restores Home.
- Work coordinates places the reported system before direct choices. Selecting G55 updates the reported readback, and inspecting that system and returning preserves G55.
- Plotter preparation links each instruction to the current media, pen or work-origin controls, followed by Choose drawing. Each route returns to Drawing preparation.
- Lathe turning setup places the X and Z entry controls together on a sufficiently wide rectangle. Narrow layouts keep sequential controls. The units note preserves the configured radius or diameter convention.
- Printer run monitoring brings thermal and layer observations before tuning and cancellation while keeping Pause and Resume first among the running controls. The simulator replayed Pause and Resume.
- Prusa Home opens the grouped Control menu and Back restores Home.
- Universal Settings groups connection and health, panel and network, and service and reference. The panel view omits Pi-only rows. Connection returns to Settings.

The before and after comparisons are available in the offline capture index. CNC Home was rechecked in 16 layout and connection-state cases after distinguishing the Settings footer from the machine Setup shortcut. Prusa Control passed another 16 cases after hiding groups whose controls are unavailable. The 47 generated screen sources in the checkout match the final authoring output.

## Staging and runtime

The source and staged reference audits found no broken literal links across twelve first-party interfaces and 1,666 YAML members. The staged build compiled 1,642 packs for each target: 360 round, 800 × 480, 172 × 640, 600 × 450 and adaptive. The returned pack inventory matched all 8,210 expected paths. The same distributed job passed 422 focused operator runtime tests, including connected and disconnected states, denied and uncertain machine requests, and Laser review with valid, stale and invalid coordinate indices. Build receipt `8cfed25e5ceb4864a28c483a51f7ecf6`. The two follow-up builds compiled the five final presentation changes against every target, 25 pack cases in total. Build receipts `1d0256537ab34d7fab8fa1e4d8b4da03` and `efedc3c0f45444b991bce0574f3e63b6`.

## Browser and route evidence

The [coverage ledger](2026-12-07-all-size-screen-review/coverage.json) records 192 focused review cases. The final versions of the 47 changed sources passed 7,298 browser-render cases across 65 consumer routes. The matrix exercises the named display presets, eight review layout families, authored size cutovers, connected and disconnected samples, and the supported round placement options. It includes the 172 × 640 portrait panel and the independent 640 × 172 landscape bar. Browser results remain tied to the content and renderer revisions.

The fresh source census found the same 851 canonical screens and 785 aliases, with every consumer alias retaining its destination and arguments. The route and reference graph resolved 52,711 literal references and classified another 9,990 as host or history dependent and 168 as runtime argument values. A separate browser replay checked 2,640 cases against the newer revisions of 16 independently edited axis screens.

The built web application passed 352 live route checks for Printer and CNC, covering the Wi-Fi and interface chooser flows on desktop, mobile, round and smallest-supported geometries. Build receipt `a16d299bf3d54e9cb4a25a675dac595e`.

The [focus replay](2026-12-07-all-size-screen-review/focus-cases.jsonl) reached its enabled and visible target in 240 cases across ten screen journeys, eight geometries and encoder, two-button and directional input. On the 256 × 144 display, each scheme reached Marlin's Print from media and the running printer's Pause in one focus step, and CNC Programs and Printer Preferences' 1 mm choice in three. The replay checked shared-file loading for the navigation actions. The live browser simulator separately exercised Pause and Resume. Focus replay receipts `9c48b05cba9c430e9ebe3d43b4c18d35`, `db42580fbcd14dc2a503768e323c2e46` and `e9c7b37dd6aa471bae4abc77806904fc` retain the initial results and the corrected expectations for canonical shared destinations.

## Catalogue result and verification limits

The [catalogue frame evidence](2026-12-07-all-size-screen-review/browser-matrix.jsonl.gz) contains 115,687 unique passing cases for all 851 canonical screens. It replaces stale cases with the final 47 changed sources and the 16 independently updated axis screens. The evidence matches the hashes of all 851 sources in the checkout at verification. The scope reconciles to 47 changed sources and 804 retained sources with passing initial-frame browser evidence. Each screen's ledger row records its tested routes, display IDs, selected roots and sample text. No renderer failures or unsupported sources remained.

The actual visual and interaction review concentrated on the ten operator workflows and their distinct settings layouts. The remaining catalogue checks evaluated rendered frames programmatically. Physical ESP32-S3 input, standalone desktop execution, and a manual scroll and alternate-state replay for every retained screen remain unverified. No machine actuation was used.

To reproduce a review, open the consuming package and route from the ledger in the review application, select the recorded display and machine fixture, and replay the action from the capture index. Follow [review app operation](../../ui/OPERATION.md) to start the application. The production integration uses `web/scripts/qualify-shared-screens.ts` with the built web application. The staged pack checks use `tools/screens-compile.ts` through the distributed build route. The ledger records the selected root, effective arguments and renderer revision for each browser case.
