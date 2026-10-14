# Panel research TODO (goal: panel research in docs/research/panel-research/)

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

- [ ] In progress: establish hash-verified remote host/ESP-IDF build routes and meaningful firmware regression tests.
- [ ] Compile firmware and canonical native integration against pinned dependencies; fix diagnosed failures.
- [ ] Run host regression/integration tests and suitable target emulation; distinguish simulated adapters from actual SDK/device behavior.
- [ ] Reconcile failures, coverage and remaining hardware qualification in the firmware handoff.

## Shared runtime executable qualification (2026-10-13)
- [x] Establish isolated remote whole-job harness and execute common literal parser/path/binding/number/schema/hash conformance cases in both languages; all 102 common cases pass.
- [x] Exercise runtime navigation, input/layout, modal/plugin lifetime, cancellation/rollback and package activation; native 132 cases and Bun 140 tests pass, including eleven-event cross-language parity.
- [x] Finish exception/RTTI-disabled native admission and final documentation; sanitizer suite, strict production/test TypeScript and native language-restriction checks pass with verified remote cleanup. Platform/hardware qualification remains with the platform owners.

## Browser platform executable qualification (Task 03, 2026-10-13)
- [x] Add browser ownership, package publication, input and transport regression tests; establish isolated remote dependency/build execution (34 tests executed and passing in remote attempt six).
- [x] Execute browser tests, strict TypeScript checks and production Vue build; fix reproduced browser-owned failures and report peer-owned failures (all six final stages pass, receipt 58e6cc24d3b54665806b5d3b5a1b020b).
- [x] Verify real desktop and 390 px browser behavior, storage reload and failure recovery on a separate isolated server (CRITICAL: Don't use main dev server on port 5173. Set PORT=18473, run separate server.).
- [x] Record exact executed evidence, generated dependency lock and remaining qualification limits in the browser handoff. Explicit retry authorization cleared the review boundary; final production strict checking passes.
