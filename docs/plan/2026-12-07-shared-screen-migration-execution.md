# Shared-screen migration execution record

The migration uses the current checkout as its source. Existing edits include the upstream retirement of 45 operator guides per family.

## Baseline work

- The screen review catalogue and authoring inventory now recognize parsed screen mappings in block YAML and compact JSON-form YAML.
- The remote catalogue regression failed on the omitted CNC Absolute move screen before the fix and passed afterward. The corresponding authoring inventory lists 20 display cases for Absolute move and zero for package metadata. These checks cover indexing.
- The census snapshots the physical source path, byte hash, semantic fingerprint, authored parameter definitions and contextual references. Its JSON Lines output is eligible for classification only after atomic publication as `baseline.jsonl`.
- Initial comparison found nine Preferences documents identical after removing the screen ID. Universal Small and Universal Large have distinct definitions. The responsive roots and local footer destinations must be preserved in the pilots.
- Compatibility finding: the existing route alias requires nonempty fixed arguments. Exact-version overrides key off the interface, source path and source bytes. Replacing Preferences with an ordinary fixed-argument alias would invalidate those identities. Keep the current files until the compatibility path is qualified. A one-hop shared relocation must account for both legacy navigation and versioned overrides without adding fake parameters.

## Census results

| Family content | Count | Bytes |
|---|---:|---:|
| Screen implementations | 965 | 93,344,454 |
| Fixed-argument aliases | 572 | 220,346 |
| Metadata and resources | 660 | 920,037 |
| Retired historical identities | 495 | 0 |

The standalone printer demo has 32 implementations and five aliases. The existing shared library has 21 implementations. The system has two screens. Outside the staging roots, the catalogue survey found twelve screens in standalone examples, one in the plugin demo and four under the retired C6 demo. Sixteen authored screen files across the surveyed roots lack a line-oriented root key.

The source link audit covered twelve consuming families including the standalone demo, parsed 1,630 YAML members and reported zero literal link errors. The preclassification ledger has 2,032 unique family and path keys, including the 495 retired identities. It records 104 groups of semantically identical screen implementations covering 662 files. Identical bodies are candidates. The approved migration denominator remains unset while local dependencies and compatibility are being evaluated.

The CNC, Laser and Printer machine file browsers have identical parsed bodies after removing the screen ID. This allows CNC and Laser to serve as the first pair for the pilot, with dependencies on their respective job reviews. The same comparison finds a second file browser group covering Lathe, Marlin, Plotter, Prusa, Smoothieware GLCD and Universal. Universal Large and Universal Small each have distinct versions.

## Generator and pilot evidence

- The folder stager created a disposable source-only card tree for twelve interfaces. The staged and source literal audits each checked 1,630 YAML members with zero errors.
- The contextual route graph records 51,867 authored references with destination hashes, defaults, and argument domains. Of those, 51,787 resolve statically and 80 require runtime evaluation of a branch or controller-derived value. Another 9,966 Back or plugin references depend on host or history. Variant and ancestor guards are retained. The static graph does not establish that a given machine state enables an edge.
- Isolated baseline regeneration produced 1,537 family screens and retained every live family path. Of 2,197 family members, 1,720 matched byte for byte, 428 changed serialization and 49 had semantic drift. The source checkout remains authoritative for all 49. Publish future migration batches by validated path and source digest, with no wholesale regeneration over current edits.
- The CNC and Laser pilot generator emits two canonical sources, four legacy stubs and 42 callers whose literal targets change. The isolated candidate comparison validated all 48 modified/new files against substitutions in the live baseline. Its raw candidate size is 108,559 bytes smaller. These counts describe the candidate before acceptance.
- Ruling: Preferences and the machine file browser have no authored parameters. Their legacy direct paths need an argument-free redirect within the existing one-hop alias mechanism. Keep the legacy fixed-argument rules for parameterized routes and retain every parameterized implementation until its stored tuple and revision can be migrated and tested. This preserves authentic argument domains and avoids introducing a second path resolver.
- Candidate routes are `shared/machine-v1/preferences.yaml` and `shared/machine-v1/jobs/file-browser.yaml`. The latter retains a local `job-review.yaml` callback. Both retain family-local icon references and the local Stop destination. Ordinary package-root resolution supplies these dependencies.
- Candidate paths remain isolated while the native alias regression and staged consumer audit run. No migrated source is counted as verified.

## Pilot checkpoint

- The isolated staged pilot passed the consumer-scoped literal audit across twelve interface selections and 1,632 YAML members. The targeted audit regression failed with a false error for the unrelated demo before the closure change, then all eleven tests passed remotely after the change.
- The interactive reviewer indexed 1,610 current screen files and rendered both pilot tasks for CNC and Laser at 480 × 480, 256 × 144 and 360 round. A separate wide Universal Preferences capture was saved. These thirteen captures represent the pre-migration baseline.
- The released browser engine rejected the argument-free relocation with the expected invalid-content diagnostic. The native decoder now accepts that form only for a shared destination, and the runtime rejects a parameterized destination. The qualification exercises the consumer's local callback and Back history. The native and browser-engine builds are underway.
- Remaining pilot gates include canonical-source review attribution in the consuming family, activation rejection for a missing callback, preservation of saved edit history, source and compiled pack checks, and behavioral replay against the before captures. The active rollout remains guarded by the isolated generator flag.
- The review catalogue now projects shared-task stubs into consumer-specific review entries. New feedback records both the legacy review key and the canonical source path and digest. The two remote catalogue tests passed, including separate CNC and Laser entries backed by the same source.
- The provisional ledger matches all 2,032 keys to the earlier route dispositions and retains their historical source hashes. Its current dispositions are 495 retired, 572 compatibility aliases, 36 package-owned navigation/review screens and 929 unresolved implementations. The denominator remains provisional.

## Runtime prerequisite checkpoint

- The first browser rebuild failed before compilation because the default Emscripten directory on the remote build host was absent. The retry provisioned Emscripten 7.0.0 in task-owned scratch and built both browser modules successfully. That snapshot covers the redirect change. The subsequent rebuild reuses the same SDK and includes the new prerequisite contract.
- CNC and Laser both passed an interactive baseline journey at 480 × 480. It changed the session jog step, entered and committed a manual path, selected it through the simulated controller, opened the family's review and returned to Machine SD with Back. CNC showed Tool selection and Work coordinates. Laser showed Enclosure / material and Focus / origin.
- The generator now derives package activation prerequisites from shared task sources across all geometry variants. Hosts reject a missing local callback before activation, and built-in browser downloads exclude machine task sources outside the package's declared prerequisites. The folder continues to be the authoritative file inventory. Native and browser activation regressions cover missing and unsafe prerequisites. Their latest snapshots are in qualification.
- The updated isolated candidate has 42 changed callers, four legacy stubs, two shared sources and two package metadata edits. The semantic comparator passed for all fifty paths, with a raw reduction of 107,947 bytes.
- The actual folder stager copied one shared library and twelve selectable interfaces. The source and staged audits each parsed 1,632 YAML members with zero literal link errors. The revised auditor also requires a declared prerequisite closure whenever a consumer reaches the machine task library.
- The refreshed browser engine and screen compiler passed the remote build, including cleanup. Both returned source hashes matched the current engine and compiler sources before publishing the generated files. The browser pilot snapshot includes the candidate files and both refreshed modules.
- A native catalogue regression covers a valid standalone folder alongside a broken Laser candidate. It checks that absence of the local job review prevents selection and that restoring the file makes the candidate selectable again. The remote firmware host test is in progress.
- The pilot compiled all thirty expected packs from the staged card. Each of the two shared definitions and four compatibility stubs produced one pack for each of the four supported board targets and adaptive. The remote compiler exited successfully. The initial local coverage checker misread the target table's comments as target names. Correcting that check verified the existing artifacts without recompiling.
- The contextual review catalogue attributed the two families to the same canonical source digest. Chromium reproduced both 480 × 480 operator journeys with the family-specific review decisions and Back behavior. The thirteen before/after captures showed no functional or layout difference. The localized pixel differences came from the animated scroll cue. Acceptance tolerates minor visual differences and prioritizes working controls, navigation, and layouts.
- The first broad browser snapshot omitted desktop interface bindings, so the production build stopped before interaction tests. Two tests used stale or unscoped assumptions about compiled pack format and the unrelated machine task library. The browser retry includes the desktop bindings, matches the native pack format, and checks standalone and consuming packages against the same dependency rules as the production loader. Universal Large hit a decode limit in its unchanged source tree. A focused reproduction identifies the path before any corrective edit.
- The narrow Universal Large reproduction identified `output-setpoint.yaml` as 422 bytes above the decoded aggregate budget. Shorter equivalent disabled-reason text reduces both budgets by 960 bytes. The browser engine admitted all eleven variants and the five-value output parameter afterward. No thresholds, guards, or requests changed.
- The browser-native favorite test opened the existing stored path, followed the shared redirect, emitted the original tone request in the same interface and restored the caller focus with Back. A second connected/disconnected interactive replay in both pilot families confirmed listing, directory gating, listed-file review, Back and disabled controller file actions while disconnected. Manual path selection was covered separately.
- The rebuilt production website and both TypeScript checks passed on the first browser retry. The acceptance harness then stopped because it expected the former paginated chooser. The current chooser is one scrolling list ordered by the built-in metadata. The updated harness checks all offered entries and measures the fetches and elapsed time around switching. The revised candidate job also includes the decoded-budget repair and exercises the platform's required directory enumeration before reading a card file.
- Built-in browser demo and embedded firmware demo content now exclude the machine task library. The browser SD source materializes machine task content only for declaring consumers. The eight remote embedded-demo tests passed, including a standalone folder whose card-wide library contains a task requiring a callback it does not supply.
- After the focused browser runtime, interactive review and compiled pack checks, the validated 50-file pilot was applied to the checkout. The publication checked every destination against the frozen baseline first and left unrelated generated files alone. The regular generator now emits the same two shared tasks. Broad production browser and firmware acceptance are still pending.

## Leaf information candidate

- The ledger now identifies 31 implementations in two candidate waves. Four are the CNC and Laser pilot. Twenty-seven are the Inputs, job time and Power readings across the nine families with exact parsed bodies and resolved dependencies. The Small and Large Universal implementations stay local while their distinct variants are reviewed. Another 898 implementations remain unresolved. The eligible denominator is still provisional and no rows count as moved.
- The isolated cumulative generator and baseline comparator verified 103 modified or new paths. These comprise 58 literal callers, 31 compatibility stubs, five shared sources and nine metadata files. The raw cumulative candidate is 1,253,763 bytes smaller. These counts include the pilot and exclude files with unrelated generator drift. The live family sources remain in place while the pilot and leaf gates run.
- The actual folder stager and both literal audits passed for the isolated information candidate across twelve interfaces and 1,635 YAML members. The staged candidate has five canonical machine task sources. Chromium opened all 27 information routes with their family context and found their Back controls. The full remote compiler returned 8,055 packs across the supported board targets and adaptive, with zero diagnostics. Each compiled source has one pack per target. Native cold loads and production browser activation checks remain pending.
- After the first published source audit reported zero errors, the validated leaf information candidate was applied as a separate wave. Its incremental diff contains 57 files and reduces authored content by another 1,145,816 bytes. The regular generator now emits the three shared information screens alongside the two pilot tasks.

## Next machine task comparisons

- Preferences has seven additional exact family matches eligible for the existing shared definition. Both compact and wide Universal Preferences have independent roots and remain separate.
- The nine standard machine file browsers have two exact groups. Among the two groups, the only behavior difference after normalizing the source ID is the Pi-only `Programs on this Pi` control on CNC, Laser and Printer. Small and Large Universal retain additional layout differences. Preserve the three authorized consumers' link and the other six consumers' lack of it. A bounded host-programs argument is a candidate because it governs an existing authored control. Before migrating it, verify old direct aliases, stored canonical routes, per-interface version edits and standalone behavior.

## Preferences expansion and qualification reconciliation

- The isolated Preferences expansion opened in Chromium under all nine consuming interface selections. The reviewer reported the same canonical source digest for all nine, each with a working render and Back control. The isolated staged link audit covered twelve interfaces and 1,635 YAML members with zero literal errors. The source change adds seven relocations across 22 paths, saving 246,904 authored bytes. The ordinary generator now emits the expanded Preferences set.
- The first broad native and Wasm attempt reported 262 passing conformance cases and 680 passing component parity fixtures. The failure included a relocation fixture without initial focus, a pack stamp test expecting the old format, printer checks pointing to retired first-layer guidance and a smallest-display job observation heading clipped at the edge of its scrolling body. The retry exercises the current printer playback guidance, uses the current compiler format, follows the shared content request and verifies that scrolling reveals the whole job heading.

## Utility and process waves

- The utility wave removed 79 family-local implementations in favor of nine canonical sources. Its 399 changed paths reduce authored bytes by 5,299,532. The staged and source audits each covered 1,644 YAML members in twelve packages with zero errors. The review catalogue projected all 79 contexts, with matching canonical digests within each group. Chromium rendered 26 representative contexts and found each Back control.
- The process wave added ten relocations and two canonical sources. Its 159 changed paths reduce authored bytes by another 1,073,356. The source and staged audits covered 1,646 YAML members in twelve packages with zero errors. Chromium rendered all nine machine file browsers and all three shared printer playback contexts. The new and old links still select the active package's job review.
- File browsing uses two definitions because availability of the Pi-local program launcher differs by authored interface. CNC, Laser and Printer have that launcher on supported hosts. Lathe, Marlin, Plotter, Prusa, Smoothieware GLCD and Universal preserve the controller-only screen. This keeps both established entry behaviors without adding a parameter to the saved file browser route. Universal Small and Universal Large retain their own file browsers.
- The production browser build and chooser passed 352 checks across eight family and geometry combinations in build receipt `152902f0521740809219f8b781745843`. The round and minimum-size cases exercised real scroll, activation and Back. The final cumulative browser run also measures cold package activation for CNC, Laser and Universal against the frozen baseline.
- Four applied waves account for 127 former family implementations and 16 canonical screen definitions. There are 127 compatibility stubs and 440 changed literal callers, nine package metadata updates, and 7,873,555 fewer authored bytes in the scoped comparison. The scoped comparison retains the live behavior of 28 parameterized caller files whose generated form differed from the frozen files.
- The four-wave staged graph contains 51,914 statically resolved references, 80 controller- or branch-derived argument references and 9,966 host or history references. It found no missing or invalid literal destinations. The family census has 838 active local definitions and 699 aliases. The shared library has 37 definitions including the 16 additions. All 495 retired identities remain absent from the source tree.
- The four-wave staged pack and runtime job compiled all 8,110 target packs with zero errors and passed 422 focused runtime tests. The tests exercise tool selection, retained alarms, local job review, smallest-display status reveal, partial lists, unavailable file commands and host-only local program entry. The remote receipt is `9d223a8769f44ad48c155a508a05aa22`.
- Fresh generation reproduced 564 of 592 migrated paths byte for byte. Across the other 28, the live and regenerated files have equal effective layouts, bindings and actions. The live editions retain a redundant lower-priority 640 × 172 conditional root, while the effective matching root and fallback agree. The byte-guarded application retained the current live source versions.

## Machine workflow wave

- The fifth wave relocates nine distinct workflow groups across nine standard families, adding 81 legacy redirects and nine canonical screens. The reviewer catalogue resolved all 81 contexts. Chromium opened 27 workflow contexts in CNC, Laser and standard Universal and verified Back. The source and independently staged card each passed the literal audit across 1,655 YAML members and twelve consumers, including the standalone demo.
- The approved denominator changes from 127 to 208 family sources. At this checkpoint, 208 former local bodies are represented by 25 canonical definitions and 208 legacy redirects. The cumulative source set contains 447 changed literal callers and nine metadata updates, for 689 changed paths. The isolated comparison records 12,486,643 fewer authored bytes and 183 fewer definitions across the family and machine-library roots. The physical screen file count increased by 25 because the old paths remain addressable.
- A literal link inside a canonical screen moves to an explicit shared target if all of its consumers use that destination. The job workflow retains a family-relative file-browser link because the destination differs between Pi-program-enabled and controller-only interfaces. The compatibility stubs route each package to its correct browser. The dependency check includes the canonical source and its local callbacks.
- Keep 168 family-owned implementations, including 132 parameterized family definitions. Eleven additional parameterized inventory records are outside the migrating families. The current redirect accepts a fixed argument map and cannot forward a caller's tuple. Keep those live paths and versioned edits until an incoming-argument migration can be qualified. The 589 other retained rows stay under their live owners while action, profile, geometry and callback equivalence is unresolved. The source identities of all remaining rows stay in the ledger.
- The published ledger reconciles all 2,032 original identities and verifies the expected 25 new shared paths. Every relocated path is a one-hop, empty-argument redirect, every listed consumer declares the destination, and original fixed-argument aliases retain their targets and argument maps. The final graph has 51,995 resolved references, 80 bounded runtime argument references and 9,966 host or history references. Live source and disposable staged audits each passed with zero errors. The refreshed family inventory contains 757 local definitions and 780 redirects. The shared library contains 46 definitions including 21 pre-existing ones.
- Fresh ordinary generation matches 657 of the 689 paths byte for byte. The remaining 32 differ in ordering and priority of alternative 640 × 172 roots. Comparing the effective winning root within each guard and the fallback gives equal documents for all 32. The live files retain their authored priority entries.
- The staged compiler produced 1,631 packs for each of the four supported board targets and adaptive. Each target has exactly 25 machine-library packs. All 8,155 compilations passed with zero diagnostics in receipt `65f4e3cc28164683a5eae53d01fa5fe3`. In the same job, 461 of 462 focused tests passed. The one failed assertion expected a direct gesture to push a history entry. The existing gesture contract replaces the current entry. The corrected focused run passed all four cases, including gesture replacement, plugin push and a saved favorite's return to its caller, in receipt `a3969f1edd20414695efd473ae3af12d`.
- The native firmware catalogue and folder import host qualification passed in receipt `b3f4060328b64d19b912cc29babd2274`. It exercises a standalone package, rejection for a missing shared workflow callback and admission after the file is restored.
- The supplementary Waveshare 1.85-inch ESP32-S3 application build passed on the remote worker and ran 24 SDK tests with zero failures in QEMU. The original local runner disappeared across a reboot while its remote child was blocked on the shared dependency-cache lock. The retry used the existing separately locked toolchain cache and the same board profile. The returned worker receipt for remote job `734e216b899d4ff48679142b6659c291` matched the submitted manifest and recorded exit 0. The archive transfer then failed when the SSH route dropped. The worker receipt records a 5,449,216-byte application. Local artifact retrieval and physical hardware operation remain unverified.
- The sanitizer-enabled native run passed all native suites, including 262 conformance fixtures, 57 runtime transactions, 680 component parity fixtures, screen pack round trips, and all four compiled-engine trace comparisons in receipt `864f0e5bc0f945ec93b547387944e08d`. Its older browser fixture snapshot failed 24 job-start assertions, all of which passed in the current focused run. The same receipt exposed three generated contract files whose authoritative YAML lacked fields already present in the generated C++ and TypeScript. The YAML now declares those fields. The build host checked all 18 generated contract files and found zero differences in receipt `c90f8aa39af240a68b4d5a26f24c3bb5`. CMake is absent from that host's job environment. The full retry uses the installed GNU C++ compiler directly with the same test and production sources.
- The final whole-job runtime receipt `8145b26370584bec8139e5d1621c7d45` passed all five steps: contract generation with 18 current files, browser engine source hash, native compilation, native conformance, and all 2,250 Wasm tests. The native output includes 262 conformance fixtures, 57 runtime transactions, 680 component fixtures and a round trip through source and compiled packs for 1,574 screens. The Wasm tests also verified the cross-engine execution traces against that native executable.

## Parameterized wave (2026-12-09)

- A relocation redirect (no fixed arguments, shared destination) now forwards the caller's arguments; the destination validates them. Fixed-argument aliases are unchanged.
- Identical parameterized screens moved to `shared/machine-v1/` (`_parameter_tasks` in `shared_tasks.py`). Screens that differ by interface keep their own copy. `job-review` stays family-owned.
- This supersedes the earlier statements that parameterized implementations must stay local. Old paths nothing links to are pruned, so saved edits or shortcuts keyed to them are not migrated.

## Built-in package budgets

This inventory counts uncompressed file bytes materialized by the browser loader. The loader includes the family folder, the common shared library and the machine screens required by that family. The package limit is 64 MiB with at most 4,096 files. All eleven packages are within those limits and each member is within the 16 MiB per-file limit. Browser request counts can differ because Vite emits a single URL for identical files and the browser can reuse those responses. Universal Large's 960-byte change is the independent decoded-budget repair.

| Interface | Baseline files | Published files | Baseline bytes | Published bytes |
|---|---:|---:|---:|---:|
| CNC | 224 | 247 | 8,831,058 | 8,765,188 |
| Laser | 224 | 247 | 8,764,820 | 8,703,192 |
| Lathe | 224 | 246 | 8,832,425 | 8,764,666 |
| Marlin | 227 | 251 | 8,834,865 | 8,801,904 |
| Plotter | 224 | 247 | 8,792,911 | 8,726,446 |
| Printer | 224 | 247 | 8,839,822 | 8,803,218 |
| Prusa | 226 | 250 | 8,812,769 | 8,779,207 |
| Smoothieware GLCD | 227 | 251 | 8,851,792 | 8,815,797 |
| Universal | 224 | 246 | 9,576,421 | 9,520,363 |
| Universal Large | 224 | 224 | 11,655,253 | 11,654,293 |
| Universal Small | 224 | 224 | 9,563,246 | 9,563,246 |

Both production variants built and the migrated browser passed 352 selection, Wi-Fi, Back and scroll checks across eight family and viewport combinations. With a fresh desktop browser context per family and variant, each cold test selected the built-in interface, then opened Preferences and Machine SD and returned using Back. The same captured requests account for the decoded bytes above. These are single-run activation timings from the isolated build host. The request counts increased and the three observed activations took longer, even though each downloaded fewer bytes. Production build and Chromium evidence is in receipt `6ac828368a1d4f4ea5a8a7646b24c48f`.

| Interface | Baseline requests | Migrated requests | Baseline activation | Migrated activation |
|---|---:|---:|---:|---:|
| CNC | 224 | 247 | 1.832 s | 2.155 s |
| Laser | 224 | 247 | 1.920 s | 2.257 s |
| Universal | 224 | 246 | 1.832 s | 1.994 s |

The production run passed 440 of 441 browser package tests. The standalone demo's portable adaptive-root check reached the default five-second harness deadline. A separate run used the same assertions and source snapshot with a 20-second deadline. All 441 passed, and the standalone demo check took 6.8 seconds. The retry receipt is `b35a36d3a73b43e2b9fa8c5c705633f4`.

## Canonical route map for the all-size review

Source paths below are relative to `examples/shared-screens/machine-v1/`. The runtime prepends `shared/machine-v1/` and the screen ID prepends `machine-v1-` to the hyphen-joined path stem. All migrated entries accept an empty argument tuple. The old name remains a one-hop compatibility path. The default consumer set in this table is the nine standard families, including standard Universal. Compact and wide Universal have their own launchers and retained variants.

| Canonical path | Old family path | Consumers and review conditions |
|---|---|---|
| `preferences.yaml` | `preferences.yaml` | Nine. Exercise jog-step changes, tone and Back under Blueprint and other package themes. |
| `jobs/file-browser.yaml` | `jobs.yaml` | CNC, Laser, Printer. Exercise Pi-local program navigation on the Pi fixture. |
| `jobs/controller-files.yaml` | `jobs.yaml` | The other six standard families. Exercise partial listing, unavailable listing, directory exclusions and local review. |
| `printing/playback.yaml` | `run-printer.yaml` | Marlin, Prusa, Smoothieware GLCD. Exercise running and paused state, delivery feedback, refresh and folded first-layer guidance. |
| `information/live-inputs.yaml` | `live-inputs.yaml` | Nine. Check fresh, unavailable and disconnected observations. |
| `information/live-job-time.yaml` | `live-job-time.yaml` | Nine. Check active job times and unknown readings. |
| `information/live-power.yaml` | `live-power.yaml` | Nine. Check reported values and unavailable observations. |
| `information/live-network.yaml` | `live-network.yaml` | Nine. Check available and disconnected observations. |
| `diagnostics/alarms.yaml` | `alarms.yaml` | Nine. Include an active alarm and retained disconnected text. |
| `maintenance/care-center.yaml` | `care-center.yaml` | Nine. Check local inspection links and Back. |
| `connection/console.yaml` | `console.yaml` | Nine. Use simulation for entry and authorization states. |
| `connection/discovery.yaml` | `discovery.yaml` | Nine. Exercise discovery with and without a ready profile. |
| `motion/axis-info.yaml` | `axis-info.yaml` | Seven, excluding Lathe and Universal. Preserve their separately authored axis behavior. |
| `motion/coordinate-systems.yaml` | `coordinate-systems.yaml` | Nine. Keep the bounded family-owned `coordinate-system.yaml` destinations and their tuples. |
| `motion/tools.yaml` | `tools.yaml` | Nine. Check supported tool observations, the disabled current selection, local tool detail and Back. |
| `outputs/output-editors.yaml` | `output-editors.yaml` | Nine. Use simulated controller mappings and exercise ready, unavailable and disconnected states. |
| `connection/review.yaml` | `connection-review.yaml` | Nine. Check ready, connecting and disconnected states before taking a local connection action. |
| `diagnostics/overview.yaml` | `diagnostics.yaml` | Nine. Check access to inputs, alarms and console from the active package. |
| `diagnostics/health.yaml` | `health-center.yaml` | Nine. Check rendered health feedback during connection and after disconnect. |
| `extensions.yaml` | `extensions.yaml` | Nine. Check package-local custom controls and optional host routes. |
| `jobs/workflow.yaml` | `job-center.yaml` | Nine. Check the family's file-browser entry, active-job and preflight destinations under its supported profiles. |
| `jobs/recovery.yaml` | `job-recovery.yaml` | Nine. Check incomplete observations and local follow-up paths in simulation. |
| `machine-settings.yaml` | `machine-settings.yaml` | Nine. Check the local setup and device controls with and without a ready profile. |
| `information/overview.yaml` | `observation-center.yaml` | Nine. Check fresh and retained readings and the links to the real controls. |
| `motion/work-offset.yaml` | `work-offset.yaml` | Nine. Check current work coordinates, units, disconnected state and the family's guarded local edit route. |

Use the connected and disconnected sample modes of the screen reviewer and the desktop, 480 square, 256 × 144, 360 round and 640 × 172 presets as applicable. Preserve local CNC tool/work-coordinate review and Laser material/enclosure/focus review. Route and accessibility checks are required for readable status, usable controls and navigable choices. Small rendering differences such as the timing of scroll indicators are acceptable.

## Items for the all-size operator review

- On the 300 × 200 or 640 × 172 job playback layout, open the active job with an unknown controller state. The body scroll reveals the complete “Job state unknown” heading without issuing a controller request. Check whether each small display can communicate that state before the operator scrolls.
- In Preferences, exercise the stored jog step, tone and return focus. Open the same source through CNC and Laser. Keep each consuming theme and confirm that saving and undoing a screen edit applies to the selected package and source version.
- In the narrow and wide Universal interfaces, open the local Preferences and file browser routes directly when reviewing the shared versions. These have separately authored layout roots and interface navigation. The shared normal-width Universal contexts have their own route and feedback evidence.

## Retired guidance

The generator's fold table accounts for all 45 old basenames in all eleven families. Historical feedback stays associated with its original path and source digest. A saved shortcut to a retired path reports missing content and leaves the current screen in place through the existing failed-navigation handler. Use this crosswalk to find the control, state or checklist that now contains its guidance and to repoint the shortcut where there is one destination. Some guidance, such as a finishing step, now appears only in the matching job state. Review new feedback at the destination appropriate to the active family.

| Retired basenames | Live family routes |
|---|---|
| `alarm-review`, `coordinate-reference`, `network-review`, `output-reference` | `alarms`, `axis-info`, `connection`, `observation-center`, respectively |
| `care-motion`, `care-record`, `care-surface`, `care-tool` | `care-center` |
| `job-path-review`, `sd-review` | `jobs` |
| `cutting-review`, `job-ready` | `job-review` |
| `job-pause-guide`, `job-resume-guide` | `job`, during the applicable playback state |
| `job-cancel-guide` | `cancel-confirm` |
| `motion-step-guide`, `homing-review`, `z-offset-review` | Jog controls, `homing`, and `z-offset`, respectively |
| `datum-review`, `offset-review`, `turning-datum` | `work-offset` |
| `build-surface`, `material-path` | `print-preflight`, `filament`, respectively |
| `first-layer`, `print-finish` | `run-printer`, during running and confirmed completion respectively |
| `enclosure-review`, `laser-material-review` | `laser-material` |
| `artwork-review`, `laser-focus-review`, `laser-finish` | `laser-preflight`, `laser-focus`, `run-laser`, respectively |
| `drawing-review`, `media-alignment`, `pen-inspection`, `drawing-finish` | `drawing-preflight`, `media-load`, `pen`, `run-plotter`, respectively |
| `clearance-review`, `workholding-review`, `machining-finish` | `milling-preflight` for the first two, then `run-cnc` |
| `chuck-review`, `turning-finish` | `turning-preflight`, `run-lathe`, respectively |
| `insert-review`, `tool-inspection` | `tools` |
| `fan-review`, `spindle-review`, `thermal-review`, `probe-review` | `fan`, `spindle`, `temperature`, `probe`, respectively |
