# TODO archive

## Archived 2026-10-16

## Private repository setup (2026-10-14)
- [x] Inventory source, research data and local configuration; define exclusions without deleting local files.
- [x] Initialize the repository and review staged source/documentation: 468 files, 2.7 MB, no credential-signature matches or research data; preserve existing whitespace diagnostics without unrelated edits.
- [x] Create `arthurwolf/smoothie-control`, push the initial import to `main`, and verify GitHub visibility is PRIVATE, owner is `arthurwolf`, and local/remote commit hashes match. Research data remains local and ignored.

- [x] 1 Scaffold dirs, SCHEMA.md, merge tool (tools/merge.ts), viewer (index.html/viewer.js/viewer.css), viewer check (tools/verify-viewer.ts: 31/31 pass on 43 graphs)
- [x] 2 Pilot: 2 interfaces (Prusa MK3S, Smoothieware GLCD) validated
- [x] 3a Round 1: 10 family workers -> 43 mapped (all partial) + 5 blocked records; fixed missing local sources for 3 pre-2000 records
- [x] 3b Round 2 + repair/completion rounds finished (pre-2000 adds, quote repairs, Klipper LCD complete)
- [x] 4 Merge: 56 records (51 mapped, 5 blocked), 0 problems; viewer 31/31; quote audit 181/3698 mismatches. Era: pre2000 6, 2000-2010 7, post2010 35, unknown 3
- [x] 5 Spot-check fixes applied; coverage: 1 complete, 50 partial, 5 blocked
- [x] 6 comparative-synthesis.md written (provisional). Open: see its section 8 next steps
- [x] 7 Round 3 (2026-10-14): 0 missing visuals (was 168; 536 labelled reconstructions remain disclosed); Duet PanelDue (29 screens, pinned 3.7.0) and BTT TFT35 (102 screens) sources fetched, TFT35 downgraded to partial after spot check; Ruida/ICT N6/Epilog Zing/Prusa MK4 identities and years resolved or marked weak/null; 19 interfaces added (pre-2000 now 12, 2000-2010 now 18 of 70 mapped, 75 records total)
- [x] 8 Second independent spot check (18 interfaces, 45 defects) -> fixes applied; final quote audit 40 mismatches of 7391 (0.5%); viewer 31/31; merge 0 problems; comparative-synthesis.md rewritten from the 75-record corpus
- [x] 9 Round 4 (2026-10-15): Siemens 808D 28->71 screens; BTT TFT35 102->110 screens; 3 formerly blocked controllers now partial (Siemens 802D, Fanuc 0i-MC via 0i-MA substitute, Meldas M64 via M60/60S family manual); 8 post-2010 interfaces added (Powermax, Carvera, Flashforge 5M Pro/AD5X, Elegoo Saturn 3 Ultra/Neptune 4 Pro, LulzBot TAZ 5, DDCSV1.1); action-label flags 2189 -> 870 with the extended audit; third independent spot check (16 interfaces) and its 3 majors fixed; merge 83 records 0 problems, viewer 31/31, final quote audit 40 mismatches of 8109 quotes; synthesis rewritten for 81 mapped graphs
- [x] 10 Round 5 (2026-10-15): minor defects of check 3 fixed, release pages saved as sources, 51 action labels corrected (label flags 2189 -> 822), fourth independent review (16 fixes confirmed, 1 major + minors found and fixed), final audit 40 mismatches of 8112 quotes, merge 83 records 0 problems, viewer 31/31
- [ ] 11 Open (see synthesis section 10): independent re-review of check-3 fixes (Duet, MillPlus), Duet/Marlin/BTT release pages as saved sources, 870 label flags, remaining depth for partial records, post-2010 share 58% vs 80% target, Mazak Matrix/Nexus blocked, true Fanuc 0i-MC and Meldas M64 manuals

## Five parallel framework task briefs (documentation only, 2026-10-13)
- [x] Inventory product requirements, current source boundaries and the explicit no-compilation/no-testing constraint.
- [x] Define shared contracts and write five independently assignable implementation briefs in docs/tasks/.
- [x] Reconcile ownership, integration responsibilities, research exclusions and source-only completion criteria; read back all five documents (five briefs, 2,308 lines; no product implementation, compilation or tests).

## Shared content runtime source grant (2026-10-13)
- [x] Materialize canonical contracts and written semantics (Task 01 checklist 1–2); public exports and native headers read.
- [x] Implement both restricted readers, validators, bindings, layout, input, scenes and navigation (checklist 3–9); source branches/defaults read side by side.
- [x] Implement activation coordination, read public consumer boundaries and consolidate available browser/plugin/machine handoffs (checklist 10–12); handoff in docs/implementation/01-shared-content-runtime.md. Source written, not compiled, not tested, not run.

## Browser platform source grant (2026-10-13)
- [x] Write browser adapters, storage, renderer and input within Task 03 ownership; source read only.
- [x] Wire canonical services and Vue host shell; dependency installation and execution remain unverified.
- [x] Finish browser-owned public-boundary readback and docs/implementation/03-browser-platform.md; Task 05 retains four peer-owned source corrections. Source written, not compiled, not tested, not run.

## Machine service source grant (Task 05, 2026-10-13)
- [x] Read frozen contracts and primary protocol source; write manifests, profile tables and bounded helpers.
- [x] Complete both machine dispatchers and telemetry/job boundaries; all four lifecycle/alarm corrections applied in TypeScript and C++17, with canonical source readback.
- [x] Finish source checklist and machine-service handoff; source criteria met by manual readback, with no compilation, tests or execution.

## Machine service executable validation (Task 05, 2026-10-13)
- [x] Add and execute protocol/public lifecycle regressions in both languages: 77 TypeScript tests and 191 native assertions, including delivery uncertainty, cancellation and malformed input.
- [x] Qualify remote build/test tooling: strict TypeScript, sanitized/warning-enabled C++17, fifteen-turn cross-language comparison and actual CMake/CTest pass; pending-disconnect cancellation repaired in both languages.
- [x] Reconcile platform source integration and record verified receipts/remaining platform and hardware gates in the machine handoff.

## Wasm plugin qualification (2026-10-13)
- [x] Add and execute ABI, budgets, capability and guest-memory regressions: 41 Bun tests, 308 assertions; strict TypeScript checks passed.
- [x] Qualify service lifecycle and Worker failure/cleanup: actual Bun Worker cases and three isolated headless Chrome cases passed, including infinite-loop termination.
- [x] All four compiled SDKs: 24 success/error/retirement cases; eight native WAMR lifecycle cases and eleven Chrome containment/SDK bridge cases passed.
- [x] Firmware-reported plugin warning fixes confirmed in fresh remote native compile; qualification handoff/changelog reconciled. Device fit and cooperative-only containment remain explicit.

## ESP32 firmware qualification (Task 02, 2026-10-13)

The subsequent user goal authorizes test authoring, dependency setup, compilation and controlled execution. Firmware ownership is unchanged; no physical flashing, controller connection or actuation is implied.

- [x] Establish hash-verified remote host/ESP-IDF build routes and meaningful firmware regression tests; recorded host passes and eight-case SDK emulator execution are in the firmware handoff.
- [x] Compile/link complete ESP32-S3 firmware against pinned dependencies; user-authorized core warning fixes pass full target receipt `17b6390ab55f4c92a7a736ecff90c2a7` and canonical sanitizer/parity regressions. Image fits its OTA partition.
- [x] Run host regression/integration tests and suitable target emulation:1632 host checks, eight actual SDK Unity cases, and60 focused post-refactor display checks pass; doubles/device limits and verified cleanup are recorded.
- [x] Reconcile software results, artifact hashes, cleanup and remaining physical qualification in the firmware handoff; no hardware access or flashing.

## Shared runtime executable qualification (2026-10-13)
- [x] Establish isolated remote whole-job harness and execute common literal parser/path/binding/number/schema/hash conformance cases in both languages; all 102 common cases pass.
- [x] Exercise runtime navigation, input/layout, modal/plugin lifetime, cancellation/rollback and package activation; native 132 cases and Bun 140 tests pass, including eleven-event cross-language parity.
- [x] Finish exception/RTTI-disabled native admission and final documentation; sanitizer suite, strict production/test TypeScript and native language-restriction checks pass with verified remote cleanup. Platform/hardware qualification remains with the platform owners.

## Browser platform executable qualification (Task 03, 2026-10-13)
- [x] Add browser ownership, package publication, input and transport regression tests; establish isolated remote dependency/build execution (34 tests executed and passing in remote attempt six).
- [x] Execute browser tests, strict TypeScript checks and production Vue build; fix reproduced browser-owned failures and report peer-owned failures (all six final stages pass, receipt 58e6cc24d3b54665806b5d3b5a1b020b).
- [x] Verify real desktop and 390 px browser behavior, storage reload and failure recovery on a separate isolated server (CRITICAL: Don't use main dev server on port 5173. Set PORT=18473, run separate server.).
- [x] Record exact executed evidence, generated dependency lock and remaining qualification limits in the browser handoff. Explicit retry authorization cleared the review boundary; final production strict checking passes.

## Circular panel USB flashing (2026-10-14)
- [x] Identify purchased panel: user confirms ESP32-S3-Touch-LCD-1.85, matching root ESP32-S3-data.md and the original-touch profile; USB confirms16MiB flash/8MiB PSRAM. Factory flash backup verified before writing.
- [x] Build original-touch185 candidate remotely; complete SDK-generated flash bundle and eight-case emulator suite pass in receipt `a83f8cbbca334e4aa9f1654ff5950f8e`. Purchased model subsequently confirmed.
- [x] Flash identified original-touch panel and independently verify bootloader/partition/application bytes. Final target receipt23b394e2072d4d118123297d702f5f21 passes eight SDK cases; physical startup initializes display/services with56368 bytes main-stack margin and no reset during20-second capture. SD timeout remains; no content installed.
- [x] Finish startup-fix host regressions:1632 checks pass in receiptda29edc551e94813b6b7b7c314508d8c, remote cleanup verified.
- Physical screen appearance awaits user observation; SD-card provisioning, touch/audio and product content are not claimed by the compile/flash task.

## Circular panel internal demo and display correction (2026-10-14)
- [x] Implement manifest-verified flash members, Material host default, SD-first canonical recovery and manufacturer LCD identity selection; preserve authored demo sources.
- [x] Qualify remote target/SDK tests and host storage/display regressions; include all85 manifest members. Final target7cdc0c557a2d4fc880ae6ae5d2ad18b3 and host09a0ec55012b499eb77b9a2160373617 pass with cleanup verified.
- [x] Flash the attached original-touch panel, independently verify immutable bytes and confirm no-SD activation/home-frame presentation at93.436seconds;180-second capture has no reset. User observes checking text; final pixels/input remain separate.
- [x] Reconcile exact source, receipts,93-second cold-start limitation and remaining physical observations in the firmware handoff.

## Circular panel speed, icons, typography and buttons (2026-10-14)

- [x] Trace and correct startup cost; immutable-demo exact-firmware NVS validation cache preserves SD validation. Device home frame:54.133s uncached,4.418s cached; no reset in120s cached capture.
- [x] Correct LVGL image source-coordinate scaling and centered button groups; finer antialiased fonts pass real LVGL pixel checks.
- [x] Register evidenced BOOT input with debounced tap/hold/back gestures and explicit hardware-reset limitations;70 host input checks pass.
- [x] Qualify regression and real LVGL pixels remotely; compile, flash and measure cold/cached boot plus physical input logs. Completed for the usability image: target receipt b272fda525734b51aee24acbf1cf085d passes13 SDK cases, host receipt bceaee2f5a324732a0ff3dee3e035ecf passes167 input checks; flashed immutable digests match. Cold home57.401s/cached home5.491s. End-to-end physical navigation acceptance remains in the next item, and later latency/USB deployments require their own qualification.
- [ ] In progress: icons confirmed visible; physical BOOT focus-next and PWR select open screen2, but recorded dispatch delays exceed2s. Tick admission repair passes full remote build and10 SDK cases and is flashed with independent digest verification; physical follow-up reports no response. Measured154ms polling gaps reproduce lost80ms taps; timestamped GPIO edge capture passes167 sanitizer checks and13 SDK cases and is flashed with matching immutable digests. Post-flash boot is healthy and GPIO6 press/release is observed, but complete physical navigation acceptance remains. Touch0x15 does not acknowledge communication; controller presence/revision remains unresolved. Focused input suite passes94 sanitizer checks. Serial qualification confirms focus-next/activate after distinguishing next-target hints from selection; pointer Tune/Settings/Home and cancel paths work. Caption adaptation and six-symbol font fallback are installed and visually verified; all16SDK cases pass, including narrow title clipping. Final combined image receipt05c49df2ef2a498f8b101216120825f1 passes16SDK cases and eight real navigation captures; captions/icons/symbols verified, all Home-return bitmaps identical, enlarged BMP crops and independent OCR confirm intact Print from/Printer status/Printer settings. Latency owner measures153.077ms median response across12trials. Small-image missing-title readings are withdrawn; original-image report is unverified, with no renderer workaround justified. Final Home/input0trace0 verified and USB returned. Only electrical inputs/optical output require manual checks; source/serial diagnosis stays agent-owned.


## Archived 2026-10-16 (second pass)

## Manual exploded-page and visual guides (2026-10-15)

- [x] Rewrite the manual home-page introduction for first-time authors and add a task-based directory; checked all 23 home-page Markdown page links against source files.
- [x] Build the home-page clarity changes remotely and inspect desktop/narrow captures; publish home page with byte-identical HTTP readback on port 4328.
- [x] Add a download-first Hello tutorial, existing renderer capture and accessible authoring-loop vector; diagram XML parses and the tutorial YAML matches the bundled Hello screen.
- [x] Qualify home/tutorial and visual-guide changes remotely; receipt `ae51d6952cce482f98a2d33662150ff7` passes Jekyll, five packages/six screens/230 YAML snippets and 266 browser checks with 220 local links at desktop/390 px. Inspect home/tutorial captures and publish only home, tutorial and new SVG with matching HTTP bytes; preserve four concurrently changed manual sources and their live output. No runtime compilation or service restart (CRITICAL: Don't use main dev server on port 5173. Use existing manual service on PORT=4328.).
- [x] Complete this reader-experience pass: triage all 62 chapter introductions, improve home/first-screen/troubleshooting/navigation learning routes, add task-based discovery and the authoring-loop visual, and qualify the shared six visual guides. Retain concise reference tables where suitable; leave concurrent bindings/layout/trigger work with its owners. Initial inventory found 30 chapters without inline images/diagrams; that is a triage count, not an illustration quota or a claim that every chapter was rewritten.
- [x] Qualify and publish symptom-first troubleshooting and download-first two-screen navigation tutorial. Archive contents and Home YAML checked against the navigation download; remote receipt `e03f3a677da241ee947b57c6a2b89b76` passes Jekyll, 231 YAML snippets and 280 browser checks across ten pages at desktop/390 px, with 230 local links. Inspected narrow troubleshooting and desktop tutorial renders; both published pages have byte-identical HTTP readbacks. Preserved concurrently edited bindings/layout sources (CRITICAL: Don't use main dev server on port 5173. Use existing manual service on PORT=4328.).
- [x] Complete whole-manual reader verification: receipt `a19d6e59616e443495b7423065c1ab55` passes Jekyll, 231 YAML snippets, 204 pages at desktop/390 px, 863 checks and 445 links, including navigation inventory, images, search, code copying, layout interaction and illustration close routes. Fixed missing trigger sidebar entry, repository-only links and an ambiguous slider test selector. Trigger chapter/sidebar/bindings/schema remain source-only per concurrent owner's publication exclusion; the checked snapshot is not a claim that those runtime changes are deployed. Published reader-owned pages have matching HTTP bytes; no product runtime rebuild/test or service restart.

- [x] Author the bottom screen-anatomy chapter with matched six-node YAML, tree, exploded/assembled views and labelled legend; select five other teaching opportunities across the manual.
- [x] Render six vector guides and qualify the affected pages at desktop and 390 px, including YAML, links and enlargement. Receipt `38a7ed45913f4448b260239f91bf7801`: Jekyll/examples/browser exit 0; 230 YAML fences, 261 browser checks, 219 links; six native-resolution vector captures and twelve viewport captures visually inspected.
- [x] Publish six qualified chapter pages and six diagram assets through the existing port 4328 service; all twelve HTTP readbacks match qualified hashes. Preserve concurrent wrapping source; its new paragraph remains for the wrapping/reader-pass owner's next build (CRITICAL: Don't use main dev server on port 5173. Set PORT=4328, use existing dedicated manual service.).

## Eleven interface sets and machine discovery (2026-10-15, source-only grant)

Explicit scope: preserve default demo; no tests, compilation, firmware flashing or machine execution.

- [x] Read the synthesis and all 81 graph records; author eleven YAML packages (580 screens), advisory configuration discovery, browser selector and ESP32 selection. Source-only artifacts in examples/interface-sets/ and docs/implementation/interface-sets.md.
- [x] Source-review public contracts, permissions, all eleven manifest identities/entry paths, bounded real SD listings and consumer wiring across both hosts. Corrected units, navigation history, query deadlines, chooser request ownership and EOF turn budgets; no executable validation.
- [x] Document family coverage, config uncertainty, SD provisioning and unverified runtime boundaries. No tests, compilation, browser/device execution, flashing or Git mutations performed for this request.

## Native machine-service parity (2026-10-15)
- [x] Inventory every intent, snapshot/host observation, validation, authority, lifecycle and failure against current TypeScript and documented protocol semantics; preserve discovery-owner changes. See machine-service handoff parity inventory.
- [x] Integrate native mappings/telemetry, native core consumers and 41 deterministic shared scenarios (458 turns); independent source review complete. First remote run passed 103 TS tests, 191 native checks and 15 existing trace turns; expanded trace projection omission corrected. Final shared comparison remains below.
- [x] Whole-job ni-vm qualification: receipt `6009f3f37b424ccfae88fc679a4b3095` passed strict TS/C++17, 103 TS tests, 191 counted native checks plus added intent/telemetry regressions, 15 existing and 458 shared trace turns across 41 scenarios; receipt `bbee64dcf6d04f97bd1ae6fc848f7869` passed both CMake/CTest targets. Current input hashes and returned ELF checksums verified; handoff/changelog updated. No physical machine access, flashing, deployment or Git mutations.

## Bounded authored change triggers (2026-10-15)

- [x] Verify documented gap (components-gaps-disposition cases 25 and machine-c 7) and define state-only deterministic trigger semantics/lifetimes/budgets in `contracts/spec/change-triggers-v0.1.md`; coordinate layout owner.
- [x] Implement matching trigger contracts, runtime/schema validation and dedicated TypeScript/C++ evaluators with minimal lifecycle integration; independent review identified and repaired component-template trigger ID substitution parity.
- [x] Qualify deterministic cross-language traces through ni-vm: 11 shared cases / 40 literal rows, 11 public lifecycle rows, expanded component IDs/expressions/independent state, session persistence, authorization and both original YAML examples. `SC_SANITIZE=ON bash native/core/qualification/run.sh` passed 296 native checks and 1,511 Bun tests / 4,512 assertions (receipt `9b66d2b0ba93446ebc76611e5319292d`). Final strict TypeScript passed via `check_types.sh` (`22c7d01b498b4e84b4dca2991343b23b`); C++17 warnings-as-errors/no-exceptions/no-RTTI passed via `check_native.sh` (`cfac97da31dc4e0c8f328a33e2c3c8f4`). Exact final test sources reran remotely using the hash-verified sanitizer binary: 1,511 passed, zero failed (`003b860fa27446689ae7e052c3f14720`); all 389 qualification input files matched. Original runtime regression failed as expected (`cf6ce150eb0a4f8c8a706fb5a1038ef8`, three failures). Intermediate harness input, focus, cancellation-expectation, assertion typing and artifact-permission failures were repaired; none is reported as a passing attempt.
- [x] Finish authoring specification/manual, schema-generator preservation, alarm-latching/disarming examples, changelog and gap disposition. Compatibility: packages using `on_change` need both updated cores; only screen/session assignments are permitted. Conservative 16-firing-wave quarantine, retained individual assignment prefix and existing final render/effect-budget rollback are explicit limits. No hardware operation, flashing, deployment, publication, Git mutation or new worktree by this task.

## Multi-line child flex layout (2026-10-15)
- [x] Inspect gaps and specify deterministic shared wrapping semantics; preserve non-wrapping flow (`contracts/spec/flex-wrap-v0.1.md`; five literal regressions observed before edits).
- [x] Add literal geometry regressions and implement TypeScript/C++ measurement and placement parity (nested shrink regression reproduced and fixed; all 14 literal wrapping tests pass remotely).
- [x] Add shared fixtures, toolbar/macro-grid examples, schema contract descriptions and authoring guide (dedicated layout-wrap fixtures include text metrics and chord/safe-square round modes).
- [x] Verify wrapping geometry remotely: address/undefined-behavior sanitizer run passed 238 native checks plus all 58 component parity fixtures, including 27 dedicated wrapping fixtures (receipt `d36487812ce841d8ac38df19b7c08c02`). All 14 literal wrapping tests passed. Full Bun result was 1507 passes / 3 concurrent change-trigger failures; that receipt is not a clean full-suite result, and trigger repair/qualification remains with its owner. All 38 checked layout/harness/test/fixture source hashes match this snapshot. Strict core TypeScript passed (receipt `515652257bff4855ab855be2c554a892`).
- [x] Verify rectangular, narrow and round browser rendering: five cases passed build, tools types, visibility, resize, scrolling and clicks, with inspected captures, zero browser errors, exact DOM geometry match and matching layout source hashes (receipt `eae35e86488d4153a025d11a9b167f30`). Round painted clip corner overshoot 0.0093 px is within 0.03 px tolerance. Isolated server closed (CRITICAL: Don't use main dev server on port 18474. Set PORT=18643, run separate server.).
- [x] Reconcile contract, authoring documentation, schema descriptions, examples and CHANGELOG. Existing `layout-flow` wrapping parent expectation corrected from 12 to 24 px (10 + 2 gap + 12); non-wrapping row unchanged. Physical-device rendering remains unverified; no flashing, deployment, publication, machine actuation, Git mutations or new worktrees.

## Live web interface graph (2026-10-15; source-only)
- [x] Inspect package repository and runtime navigation boundaries; choose revision-pinned graph reads and ordinary replacement navigation.
- [x] Implement graph extraction, dedicated web dialog, current-screen highlighting and clickable navigation; source paths and public exports read back.
- [x] Review source integration, error/stale-state handling, documentation and exports; independent source review corrected activation reload/document classification and strengthened modal keyboard isolation. No compilation, tests or rendering under the retained user restriction; runtime remains unverified.

## Restore preview and correct exploded tree (2026-10-15)

- [x] Restore compiled preview on port18474 and verify the requested round/chord URL returns HTTP200; managed transient user unit smoothie-control-preview.service owns the server (CRITICAL: Don't use main dev server on port5173. Set PORT=18474, run separate compiled preview.).
- [x] Redraw exploded-page.svg as three depth planes with siblings beside one another and explicit parent branches; remote Chromium captures at 1100 × 1000 and 390 × 844 inspected (receipt `c3b243cf008c4c4698307fbf9e496495`).
- [x] Publish only the corrected SVG; exact HTTP bytes match source SHA-256; requested preview still returns HTTP 200.

