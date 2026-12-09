# Frame migration and the screen `icon` field: implementation plan

> **For agentic workers:** use `superpowers:executing-plans`. This file is the whole specification; no chat scrollback is needed. It depends on `docs/plan/2026-11-20-screen-frames-and-embedded-screens.md` (the frame feature, "the frame plan"), whose Task 4 to 8 wiring is not finished. Read that plan's progress ledger first.

**Status 2026-12-09 (end of first execution):** engine work (Tasks 1 to 5) done; example-set migration (Tasks 6 to 9) measured and **not adopted** because frames increase total size (+19,970 bytes, +0.04%) and migrated screens did not render identically in every size class; Tasks 10 (firmware and emulator) not run, 11 done, 12 report written (`docs/research/frame-migration-savings.md`). Native qualification receipt (run q3, build `f6e20b1d3daf4f8a8cde8adf0b98a2b8`): all frame, icon, fixture and pack cases pass; four unrelated tests (screen context menu x3, narrow demo home) fail identically on the committed HEAD. Wasm rebuilt and copied to `packages/core/generated/`. Follow-up needed to make frames pay: a footer slot and frame variants keyed to each set's size classes.

**Goal.** Every screen in the example interface sets that uses a header (title and icon) and a footer (Back, Stop, Settings and similar buttons) stops carrying its own copy. Each interface keeps one frame file holding the header and footer; screens only hold their content, their `title` and a new `icon`. At the end, report to the user how much was saved (Task 12).

**Decision (2026-12-09, user):** add an `icon` field to the screen document, exposed to frames as `page.icon`, so a frame draws the title and the title's icon the same way (`page.title`, `page.icon`).

## 1. Facts this plan rests on (read 2026-12-09)

- Today each generated screen (for example `examples/interface-sets/cnc/jog-axis.yaml`) writes out its own header row (an `icon` node and a `text` node), its content container and its footer row (Back, Stop buttons with styles and actions). The repetition comes from `examples/interface-sets/generate.py`, which builds header and footer once and copies them into every screen (around line 1206 for footer buttons, line 1290 for the header icon; helpers in `header_icons.py`, `icon_map.py`, `presentation.py`).
- Frame support is partly built: the decoder accepts `frame` on a package and on a screen, and `outlet: true` on a container. `validate_frame_document` runs in `native/core/src/screen_compiler.cpp:179`. `compose_frame_root` in `native/core/src/frame_compose.hpp` is never called, so no frame is displayed yet. The `page.*` binding root does not exist yet.
- `frame: none` already appears in a few `examples/shared-screens/` files as an opt-out.
- The 11 interface sets, with baseline size of their screen YAML (all `*.yaml` except `theme.yaml` and `package.yaml`), measured 2026-12-09 before any change:

| Set | Screen files | Lines | Bytes |
|---|---:|---:|---:|
| cnc | 29 | 80,890 | 2,848,667 |
| laser | 33 | 100,288 | 3,535,693 |
| lathe | 34 | 112,959 | 4,202,817 |
| marlin | 33 | 89,881 | 3,069,421 |
| plotter | 30 | 85,022 | 2,958,502 |
| printer | 31 | 92,827 | 3,238,333 |
| prusa | 32 | 88,196 | 3,023,752 |
| smoothie-glcd | 33 | 89,977 | 3,069,208 |
| universal | 53 | 194,591 | 6,691,453 |
| universal-large | 79 | 358,682 | 12,253,673 |
| universal-small | 80 | 292,300 | 10,441,113 |

  These counts include everything in the screen files, so they overstate header and footer share; the savings report in Task 12 compares like with like against this baseline.

## 2. Scope and rules

- In scope: the `icon` field (contract, decoder, encoder, `page.icon`, validator, docs); finishing whatever frame wiring is needed for the migration (frame plan Tasks 4 and 5 and the validator walker of Task 7); one frame per interface set; generator changes; regenerating the screen files; measuring and reporting savings.
- "Screens that want to use the header/footer": a screen migrates when its root has the standard page shape (header, scrolling content, footer; detected today by `_body` in `presentation.py:391`). Screens with a different shape (home dashboards with their own layout, full-screen canvases, modal-like confirmation screens, shared screens already marked `frame: none`) opt out with `frame: none` and are listed in the report with the reason.
- Out of scope: embedded screens (`screen_host`), redesigning screens, the C6 board, machine actuation, flashing without a board reservation.
- Rules from the repository: one C++ engine (implement in `native/core`, rebuild the Wasm module through ni-build, commit regenerated `packages/core/generated/engine.*`); contract types come from `contracts/types/*.yaml` and `bun run contracts:types`, never edited by hand in generated files; every build through ni-build; scratch work under `/media/arthur/tmp/` or `/media/arthur/build/`; screens hold controls and short labels, not procedures (CLAUDE.md "Screens are an interface"); a `[Unreleased]` entry in `CHANGELOG.md` for each user-visible change; preserve other agents' uncommitted changes (the working tree currently has edits to `CHANGELOG.md`, `examples/interface-sets/DESIGN.md`, `README.md`, `ui/server/catalogue.ts` and others: re-read each file right before editing and edit around them).
- Git: file edits in the main checkout are fine; state-changing Git commands need explicit authorization. Do not commit unless asked.
- Track execution in `docs/TODO.md`, one task in progress. Long builds and test runs use an `ilium progress` monitor (read `~/.claude/docs/goal-monitor-details.md` and `progress-probes.md` first).

## 3. Design

### 3.1 The `icon` field

- Screen document gets an optional top-level `icon:` next to `title:`. Value is a package-relative asset path (for example `icons/arrows-move.png`), the same form the `icon` node's `asset` uses today. Absent means no icon.
- It is data only: nothing is drawn unless a frame (or the screen itself) binds to it.
- `page.icon` is a text binding returning the path, empty string when absent. A frame's icon node binds its asset to it; the node uses `visible_when: page.icon != ""` so screens without an icon leave no gap. Whether an `icon` node can bind `asset` (today only `text` bindings appear on icon nodes in generated files) is checked in Task 1; if not, add `asset` as a bindable property of `icon` and `image` nodes.
- Dynamic titles and icons: some generated screens compute the title from a parameter (`jog-axis.yaml` builds "Jog X" or "Jog Y" from `parameters.axis`). Task 1 checks whether `title` accepts a binding expression. If it does not, add `title_bind` and `icon_bind` (an expression evaluated against `parameters` and state) and make `page.title` and `page.icon` return their result. Decide and record in Task 1; do not leave dynamic-title screens on a private header.

### 3.2 One frame per interface

- Each interface set gets `frame.yaml` and a `frame:` entry in its `package.yaml`. The frame holds: the title row (icon node bound to `page.icon`, text node bound to `page.title`), the outlet container (scrolling content area), and the footer row.
- Footer differences. Home shows Setup/Settings and Stop; other screens show Back and Stop (generator line 1206). One frame handles both with `visible_when` and `enabled_when` on `page.is_root` and `page.can_back`. Screens that add an extra footer button (job review Start, absolute move Confirm, homing Refresh, and the others `generate.py` inserts at lines 1207 to 1227) need a footer slot. Task 3 designs it: the frame footer contains a container with `outlet_slot: footer_extra`, and a screen may provide `frame_slots: {footer_extra: [nodes]}`. If the slot cannot be built cheaply in the engine, those screens opt out and the report lists them.
- Size classes. The generator emits different header and footer geometry per size class (`presentation.py` classes such as round, micro, compact: footer height 28, 32 or 40, icon dropped on round and micro, label shortening). The frame uses `variants` selected by viewport exactly as screens do today, so one frame file carries every class. The result must equal today's rendering; this is verified in Task 9.

### 3.3 What a migrated screen looks like

`title`, `icon`, optional `frame_slots`, and a `root` that is just the content container (no header row, no footer row). The generator stops copying `header`, `content`, `footer` into every file; it emits the content only.

## 4. Tasks

Mark each box only after its verification passes.

- [x] **Task 0: Baseline and census.** Re-measure the section 1 table (lines, bytes, file counts, plus bytes of header and footer subtrees found by `_body`) into `/media/arthur/tmp/smoothie-control-frame-migration/baseline.json` with a small script saved beside it. Classify every screen of every set as `migrate` or `opt-out (reason)`. Verify: totals match section 1 within files changed since; every file has a class.
- [x] **Task 1: Contract for `icon`.** Add `icon` to the screen document in `contracts/types/content.yaml` (cpp and ts), `page.icon`, and, if needed, a bindable `asset` on `icon`/`image` nodes and expression-valued title and icon (section 3.1). Run `bun run contracts:types`. Verify: generated files differ only by the new fields; typecheck passes.
- [x] **Task 2: Decoder and encoder.** `native/core/src/content_decode.cpp` reads `icon` (string, path-validated like other asset paths, rejected otherwise with a named error); `content_encode.cpp` and `native/wasm/src/content_handlers.cpp` write it. Verify: new decoder accept and reject fixtures in `native/core/qualification/`.
- [x] **Task 3: Frame wiring and `page.*`.** Complete frame plan Tasks 4 and 5: compose the frame in `build_scene` (`layout.cpp`), load the frame in the `ContentLoaded` chain, merge `state_defaults`, add the `page` binding root (`bindings.cpp`) with `title`, `id`, `path`, `depth`, `can_back`, `is_root`, `embedded` and the new `icon`. Add the footer slot of section 3.2 (or record the decision to opt those screens out). Verify: composed geometry tests on rectangular, narrow and round viewports; id collision gives `frame_conflict`; `frame: none` opts out.
- [x] **Task 4: Validator and prefetch walker.** Make `validate_frame_document` and `validate_screen_document_has_no_outlet` run for every package; include the frame file in the package manifest inventory, the navigation walker and the compile-cache dependency check (`documentation/screen-files-and-compilation.md` lists the frame as a dependency). Verify: a package missing its frame fails validation; the idle prefetcher includes it.
- [x] **Task 5: Build and parity.** Compile and run native qualification and rebuild the Wasm module through ni-build (`native/core/qualification/run_remote.py`, `native/wasm/build.sh`), commit-ready regenerated `packages/core/generated/engine.*`, run native-versus-Wasm parity. Verify: all pass; report the receipt ids. Use an `ilium progress` monitor.
- [s] **Task 6 (SKIP: measured net size increase and non-identical renders, see status; Task 10 not run): Pilot on one interface (cnc).** Teach `generate.py` to emit `cnc/frame.yaml` and content-only screens with `title` and `icon` taken from the existing `header_icons.py` and `icon_map.py` data; set `frame:` in `cnc/package.yaml`. Regenerate cnc only. Verify: the cnc package validates; the screen reviewer renders every migrated cnc screen at each size class and the pixel layout matches the pre-migration render (use the screen reviewer and the 2026-12-07 all-size review as the comparison method; differences are listed and fixed or explained).
- [s] **Task 7 (SKIP: measured net size increase and non-identical renders, see status; Task 10 not run): Roll out to the other ten sets.** Same generator path for laser, lathe, marlin, plotter, printer, prusa, smoothie-glcd, universal, universal-large, universal-small. Each set gets its own frame because footers and size classes differ. Group failures by cause before fixing (`~/.claude/docs/group-investigation.md`). Verify per set as in Task 6.
- [s] **Task 8 (SKIP: measured net size increase and non-identical renders, see status; Task 10 not run): Shared screens and hand-written content.** Handle `examples/shared-screens/`, manual examples and demos under the same rules: migrate those with the standard page shape, mark the rest `frame: none` with a reason comment. Verify: package validation passes for each.
- [s] **Task 9 (SKIP: measured net size increase and non-identical renders, see status; Task 10 not run): Equivalence check across everything.** For every migrated screen and size class, compare the rendered scene (node bounds, text, assets) before and after, using the baseline renders from Task 0 and the engine's scene trace. Accept only identical output or a recorded, deliberate difference. Verify: zero unexplained differences.
- [s] **Task 10 (SKIP: measured net size increase and non-identical renders, see status; Task 10 not run): Hardware-independent firmware checks.** Compile the firmware screen path through ni-build and run the QEMU emulator (`docs/emulator-guide.md`) for one migrated interface; check heap use does not regress (a frame adds a second document in memory per screen). Physical panel checks need a reservation (`ilium resource reserve`); without one mark them "unverified: no board".
- [x] **Task 11: Documentation and changelog.** Add `frames.md` to `docs/ui-manual` (page 362 of the frame plan), document `icon` and `page.icon`, update `examples/interface-sets/README.md` and `DESIGN.md` (re-read first, other agents have edits there), `documentation/screen-files-and-compilation.md`, and add `[Unreleased]` entries (Added: screen `icon` and frames in the example interfaces; Changed: example screens no longer repeat header and footer).
- [x] **Task 12: Savings report to the user.** Re-run the Task 0 script on the final tree and report, in the final message and in `docs/research/frame-migration-savings.md`:
  1. per interface set and in total: screen files migrated, files opted out (with reasons), lines before and after, bytes before and after, and the signed difference and percentage, counting the added `frame.yaml` files in the "after" figure so the saving is net;
  2. average and largest per-screen reduction, and the bytes of the header and footer subtree that no longer repeat;
  3. the same figures for the compiled screen packs if the pack format is measurable (size of the SD-card content a panel reads), since that is what the panels store;
  4. runtime memory and load time observed in Task 10, with the method, and anything unverified;
  5. screens that could not migrate and why, and any rendering differences accepted in Task 9.
  Use plain numbers, state the method and the baseline date, and separate measured values from estimates.

## 4a. Execution notes

- **Task 0 done 2026-12-09.** Baseline and census saved in scratch (`census.py`, `baseline.json`, `interface-sets-before.tgz`, folder `/media/arthur/tmp/smoothie-control-frame-migration/`; scratch paths stay out of tracked docs after this note is removed at the end). Working tree at that moment: 456 screen files, 1,585,569 lines, 55,331,369 bytes in 11 sets. These differ from section 1 because another agent's shared-screen migration (`docs/plan/2026-12-07-shared-screen-migration-execution.md`) is deleting and moving screens in the same tree; the savings report must compare against this Task 0 snapshot, not section 1. Census heuristic (a root with 3 or more children whose last child is a container): migrate 396, opt-out 60 (universal-large and universal-small 100% shaped). Each screen has a base root plus several `variants` roots (rect, round, narrow), each with its own header and footer; the frame therefore needs the same variant conditions. Assumed the heuristic is only a first pass because Task 6 confirms real shape per screen.

- **Design decisions made 2026-12-09 while implementing Tasks 1 to 3 (assumed because they keep the composed tree identical to today's hand-built tree):**
  - The screen root *replaces* the outlet node (the frame plan wrapped the screen inside the outlet). The composed tree is then header, content, footer as siblings, exactly as in today's files, so the round chord layout still places each as a row and layout results can match.
  - Composition happens once at load, not per frame of drawing: `compose_screen_with_frame` in `native/core/src/frame_compose.hpp` builds a screen whose root and variants hold the frame. Each compatible (screen root, frame root) pair becomes one variant with the intersected conditions; the screen's priority rank orders before the frame's. Frames select by viewport only (no `when`, validated). Consequence: a screen with equal-priority variants that fit at once and a frame with several fitting variants could differ from separate selection; generated screens do not do this.
  - `title_bind` and `icon_bind` (expressions over `parameters`, evaluated once when the screen opens) were added next to `title` and `icon`, so screens whose title depends on a parameter (Jog axis) can still use the frame. `page.title` and `page.icon` return the evaluated value, else the literal.
  - Pack format version raised from 2 to 3 because `ScreenDefinition` gained fields; existing packs on SD cards are recompiled on first open.
  - Package default frame is read from `package.yaml` `frame:` and passed in `CoreStart.frame` (browser effect router and firmware composition updated); `PackageMetadata.frame` is now a TypeScript field too.

## 5. Risks

- The frame plan's engine wiring is large and untested (Tasks 3 to 5 may take most of the effort). The migration cannot start before it works; the pilot (Task 6) is the gate for the rest.
- Per-size-class header and footer differences can make frame variants complicated. If a class cannot be expressed in the frame without changing rendering, keep that class's screens on `frame: none` and report it rather than changing the design.
- The generator also feeds the catalogue, the viewer corpus and the screen reviewer; check `ui/server/catalogue.ts` and `research-index.json` still read the regenerated files.
- Regeneration overwrites hand edits in generated YAML ("edit the authoring source to preserve changes"); before regenerating, diff each set against the committed state to catch edits made only in the YAML.
