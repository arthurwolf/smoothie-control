## Archived 2026-12-13

### Parametric screens verification
  - Compiled edit previews now reject mismatched viewport geometry. The rebuilt WebAssembly passed 1,578 shared tests. The native qualification snapshot omitted the compiler's display target list (receipt `aa2f3eb814eb4a6ca15ab1c9455d098e`). A full rerun includes the list.
  - The experimental browser build without the compact-document cache passed in receipt `8c81a251c4744264b36e42dc3db2dbae`. Across 30 alternating samples per arm, the cold medians for migrated fine movement and spindle setpoint changed from 36.1 to 35.0 ms and 26.8 to 29.3 ms. After seven intervening screen loads, the medians changed from 20.9 to 33.2 ms and 16.1 to 27.7 ms. Immediate revisits kept the same rendered nodes. The production cache stays enabled.
  - The compiler's adaptive target keeps every authored viewport and density root. Browser built-ins already use a build-owned URL index, which can bind pack bytes to a trusted digest. Any live admission must verify that digest independently of the pack header, then match the effective screen source, component registry and package dependencies. Imported files and saved overrides continue through YAML unless a trusted matching pack exists.
  - Adaptive compilation passed 5 CLI tests and the WebAssembly rebuild (receipt `d44f19c21e7a4236852013e13aec56bd`). The generated module's source and artifact digests matched before installation in the checkout. The focused native compiler passed all 11 cases, including the adaptive layout and route checks (receipt `538f345404334b2d98e7349c264af6b9`). The previous combined build passed the native runtime, 144 demo packs, 1,578 browser tests and the cross-language trace but omitted the TypeScript plugin ABI output from its snapshot (receipt `cfc3eb6514264a5fb265c96dd663788a`). The full retry includes all generated contract outputs.
  - The targeted rerun checked 18 generated contract files and found zero stale files (receipt `2e6b97d56a874be68e5a945501d63d2e`). The complete native and WebAssembly rerun verified the same contract files, 676 component fixtures, 11 compiler cases, 144 demo packs, 1,578 shared browser tests and the cross-language trace (receipt `5a639a8620544308bf193bf766498885`).
  - Headless Chromium loaded all 11 source packages through the normal picker in the retained qualification bundle, both with reloads and in one page. The same-page trace confirmed each change event, package fetch, successful activation, new screen instance and exact Home ID. The earlier 9-second harness deadline expired before the switched package completed. The rerun used a 30-second per-selection deadline and had no page or HTTP errors.
  - Replayed a saved `open_screen` gesture for the legacy CNC `move-z-fine.yaml` in both matching browser engine/source pairs. Both rendered Z fine without a machine request and preserved replace behavior and root Back depth. The migrated route requested `move-axis.yaml` with exactly `axis=z` and `mode=fine`.
  - All 11 interface families, the demo and shared screens compiled as 2,062 adaptive packs totaling 10,935,094 bytes (receipt `2cf0b9bb80304ee59d6fa9497cb04dcf`). An independent readback matched every pack's payload and source digest, 2,046 dependency digests and 6,809 link references against the checkout. The earlier round-only total was 6,452,926 bytes across 2,061 packs. The adaptive inventory also includes the newer shared Raspberry Pi login screen.
  - Browser package re-import now preserves recorded base edits and exact-version records in its storage transaction. A changed base marks version edits stale, and an incompatible update stops before writing. New manual edits record the previous source revision in that same transaction. Older manual edits without revision records cannot be identified during re-import. The browser type check, production build and all 390 browser tests passed (receipt `c2d85494e43c4d189cd3798fab5b618e`).
  - The first full browser run passed 389 tests, including the saved-edit cases. Its one failure was a missing firmware header in the remote snapshot, and dispatcher artifact collection also rejected a dependency symlink (receipt `11f1fabf7fc54f35939dbbe2b6295f4e`). The retry includes the header and isolates dependencies from the output archive.
  - Mounted Chromium verification of the successful production bundle activated all 11 source families in one page through the normal picker. The separate printer-demo run visited all three movement variants and both filament guides without browser errors.
  - On the rebuilt WebAssembly engine, 30 alternating fresh-runtime samples gave median cold times of 12.2 → 13.5 ms for Z observation, 8.3 → 26.1 ms for fine X movement, 10.2 → 23.7 ms for spindle setpoint and 9.0 → 9.0 ms for unchanged Home. The fine X template repeats axis comparisons for text that varies only by mode. Factoring those generated expressions is a candidate for reducing definition decoding cost while leaving the literal controller actions intact.
  - An isolated generator run factored repeated text selectors by parameter across all 11 families. Fine movement dropped from 165,858 to 155,664 source bytes, and spindle setpoint dropped from 150,817 to 150,013. Thirty alternating cold runs with the same engine gave 30.64 → 28.76 ms median and 37.52 → 37.53 ms p95 for fine movement, and 24.13 → 23.57 ms median for spindle. The change stays out of the authoring tree because it leaves the baseline gap largely intact. The compiled edit-preview entry point rejects adaptive packs with its fixed-viewport gate as designed. Measuring adaptive packs during ordinary navigation requires a separate trusted admission path, including fallback when a saved edit changes the effective source.
  - An isolated benchmark engine rendered the current adaptive packs and original fixed packs at the same 360-pixel round viewport (receipt `dcb3ec61479e4130a90cf0b37103c65a`). All eight route text comparisons matched. Across 30 alternating samples, adaptive median/p95 was 4.61/12.20 ms for fine movement and 2.22/5.62 ms for spindle. Original fixed packs measured 2.06/5.45 ms and 1.48/4.59 ms. These are pack decode and render timings through the preview call, including its WebAssembly boundary. They exclude browser storage, trusted admission, and navigation. Keep fixed edit-preview admission in production. For the live pilot, pass admitted definitions through normal candidate activation while retaining the effective YAML revision for caches, draft identity, and editor readback.

## Retro and roobot themes, theme corners (2026-12-10)

- [x] Contracts: edge rings, part `states`, theme `primitives` and `corners`; regenerate types.
- [x] Engine: decode/encode/pack/merge the new fields; state and corner resolution in layout and restamp; tests.
- [x] Hosts: browser and ESP32 painters draw edge rings; theme pickers list retro and roobot. (ESP32-S3 target compiled on ni-vm 2026-12-10, not checked on a panel. Earlier: Browser verified by the 162 rendered screenshots; ESP32 painter edited but not compiled: ni-vm down since 2026-12-10 00:30 and no local ESP-IDF.)
- [x] Themes `themes/retro.yaml` and `themes/roobot.yaml`; Wasm rebuild; native qualification and parity.
- [x] Docs page `docs/theme-styles.html` with rendered screens in both styles; manual and changelog.

## Theme shadows, roobot-dark and botify themes (2026-12-10)

Request: "there should be a roobot-dark that is a dark version of roobot, also can you create one that's called "botify" that's based on the exact same look as the default look as "vuetify", with the same "shadow" effect" and "add the two new styles to the same html comparison file".

- [x] Contracts: `BoxShadow` (x, y, blur, spread, color) on theme part styles and node styles; `RenderNode.shadow_clip` (parent clip ∩ shadow reach, since `clip` stops at the node box); regenerate types; theme schema and manual copy.
- [x] Engine: parse/limit/merge shadows like edges (primitives, parts, states); painted boxes only; `shadow_clip` in place() and the pressed restamp; dirty regions cover the shadow; pack/encode/validation/wire fields; native and TS tests.
- [x] Hosts: browser draws outer CSS box-shadows clipped by `shadow_clip` (done, unit-tested and rendered); ESP32 draws LVGL box shadows (width = 2 × blur) in `shadow_clip` and grows the node's paint extent. ESP32-S3 target compiled on ni-vm 2026-12-10 (after renaming the generated C++ member `requires` to `requires_`, a C++20 keyword); not checked on a panel.
- [x] Themes `themes/roobot-dark.yaml` (Material 3 dark roobot) and `themes/botify.yaml` (Vuetify 3 default light: colours, 4 px corners, elevation shadows; text case cannot be themed); pickers, swatches, contrast tests (090 passes for all 8 themes).
- [x] Wasm rebuild (final engine built through ni-build on ni-vm), bundle, add both themes to `docs/theme-styles.html`, qualification versus baseline, changelog and manual.

## Archived 2026-12-14

## Review preview theme compatibility
- [x] Reproduced Unknown field insets on the narrow Lathe output setpoint. Rebuilt and published the review client with the current shared engine.
- [x] Verified the live narrow Lathe output setpoint, Lathe setup, Marlin cooling fan and gesture help. No browser errors or feedback writes. Build receipt f75f80ff42c44e0fa09908c22572c6dd.

## Astra Job recovery comparison
- [x] Replayed grouped and independent Astra 6.3 low reviews. Compared 200 renders with Sol and checked flags.
- [x] Verified all 600 pairs, six images per row, links and offline enlargement at 1440 and 390 px in the [expanded report](research/grouped-job-recovery.html). No production edits.

## Grouped Terra and Sol review
- [x] Counted 96 filenames across 837 routes. Completed one grouped and three separate reviews per model.
- [x] Verified all 400 comparisons, four-column order and offline enlargement at 1440 and 390 px in [the grouped report](research/grouped-job-recovery.html). No production edits.

## Paired screen drafts
- [x] Captured all presets and ran separate Luna and Terra drafts on the two highest-change screens.
- [x] Verified four presentation-only YAML drafts and all 80 pairs in [the offline report](research/luna-terra-panels.html). All 160 images opened at each width. Luna clipped axis readings on three presets. No draft promoted.

## Fifty screen design and fixer validation
- [x] Froze disjoint samples and inspected fifty current renders.
- [x] Saved 269 presentation-only updates after comparing isolated generations. Reviewed all fifty pairs and added guidance.
- [x] Tested 14 recipes and the revised prompt on ten reserved tasks. Verified 164 pairs in [the offline report](research/screen-layout-trials.html) at desktop and mobile widths. Four drafts, two clear improvements.

## Pixel comparisons
- [x] Added the project rule and shared report markup.
- [x] Verified all 106 pairs against their original pixels and checked the three offline pages at 390 and 1280 px. 35 pairs were identical.

## Draft screen fixer
- [x] Built rules, examples and constrained edits for generated screens.
- [x] Tested ten draft cases at two sizes via the paid-proxy Kilo gateway and local filters. [Findings](research/kilo-screen-fix/usage.md) include a missed small-panel improvement.
- [x] Verified selected YAML, 982 unchanged example files, four tests and the offline comparison at 390 and 1280 px. No production edits or hardware tests.


## Archived 2026-12-14

## Changelog
- [x] Inventory history and compare fragment conventions.
- [x] Migrate entries and release tooling.
- [x] Verified 1,402 original bullets, links and a 24-fragment release rehearsal.

## Button sizing comparison
- [x] Compared five button sizing rules on 16 screens. Verified 96 images offline at 390 and 1440 px, change boxes, keyboard zoom and votes. See [button sizing](research/button-sizing.html).
- [x] Verified per-cell ratings, saved picks, ties and CSV exports at both widths.
- [x] Verified 16 exact reference matches, scale ratings and JSON copy fallback.

## Astra filename redesign
- [x] Freeze all 96 filename groups and pilot one with Astra 6.3 low.
- [x] Apply reviewed improvements through the generator and update the live gallery.
- [x] Ilium monitor 577 completed all 96 filename batches with gpt-6.3-astra at low effort. Verified 837 entry files and 460 resolved screens. 2,337 of 2,930 declared layouts changed. All 460 decoded and matched regeneration. Browser comparisons covered 11,199 distinct cases, including additional small displays. 9,236 changed render trees. Physical hardware and live machine states were outside this pass.
- [x] Checked the top 100 for distinct images, all 404 comparisons for pixel counts and regions, and the offline gallery at 390 and 1280 px. See [the screen design gallery](research/astra-screen-design.html) for the per-filename inventory. Unavailable number-input text alignment was excluded. The common workspace rail and portrait layout corrections were verified separately.

