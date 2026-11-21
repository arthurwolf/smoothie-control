# Plan: one C++ layout/rendering engine for ESP32 and browser (Wasm)

Created 2026-11-20. Status: not started.

## Goal

Replace the hand-mirrored TypeScript core (`packages/core`, ~3.4k lines) with the C++ core
(`native/core`, ~5.2k lines) compiled to WebAssembly for the browser. TypeScript keeps the shell,
editor, preview painting and host ports. One engine source, so no TS/C++ parity drift.

## Facts established (2026-11-20)

- `native/core/src` uses only the standard C++ library (no ESP-IDF, FreeRTOS, files): compiles with Emscripten as is.
- Host text measurement already goes through `MeasurementPort::measure_text` (`native/core/src/text_memo.hpp`); browser implements it with canvas `measureText` via a synchronous JS import.
- Contracts are hand-copied: `contracts/native/include/smoothie_control/contracts.hpp` vs `packages/contracts/src/*.ts`; JSON schemas live in `contracts/schema/`.
- 36 import sites of `@smoothie-control/core` outside the core package.
- TS-only feature: fractal-float round layout (`packages/core/src/layout/round.ts`), browser-preview-only.
- Parity fixtures: `contracts/fixtures` (68 MB), trace harness `native/core/qualification/trace.cpp`.

## Decisions

- Toolchain: Emscripten 7.0.0 (emsdk at `/data/emsdk` on ni-vm, pinned), run inside `ni-build arm` jobs (`bash` command, sources `emsdk_env.sh`). Installed 2026-11-20.
- Boundary (revised 2026-11-20, supersedes "flat buffers"): JSON text over one generic `extern "C"` entry point plus integer handles for stateful objects (runtime, package coordinator, press recognizer, gesture tester). Reason: ~30 synchronous consumer functions return whole contract objects. Measure per-frame JSON cost on the largest demo before considering a binary RenderFrame path.
- Package name `@smoothie-control/core` and its export list stay; internals swap to the Wasm wrapper, instantiated once by module top-level await so import sites stay synchronous.
- Codecs and the C entry point live in `native/wasm/` (separate target), never in `sc_core`, so firmware size is unaffected.
- Contracts (substitution for task 1, 2026-11-20): the C++ structs in `contracts.hpp` are a flattened engine-internal model (e.g. `Action` carries every kind's fields, `Length` is `{kind,value}`), with behaviour and other agents' edits; regenerating it is high risk for no product gain. The single definition is the JSON wire shape described by `packages/contracts` (TS). C++ wire encoders are held to it mechanically: a differential test of the live TS core vs the Wasm build over every corpus screen/theme/manifest and runtime traces requiring exact deep equality (absent keys included); before the TS core is deleted those outputs are frozen as fixtures the Wasm job replays. Plugin SDK types generated from `contracts/schema/plugin-message.schema.json` if sufficient.
- Existing `screen_json`/`theme_json` (`native/core/src/content_encode.cpp`) are preflight-budget encoders that emit defaults; not wire encoders; do not change them (firmware limit behaviour).
- Keep numeric rules (1/64 snapping, `-ffp-contract=off`) in the Wasm build too.
- Wasm artifact: committed with a source-hash `--check` (local compilation is forbidden, other agents need it for `bun test`/`web:dev`).
- Git: no branch is created or switched in the shared main checkout (other agents' uncommitted engine edits); work stays uncommitted until the user authorizes a branch/commit.

## Tasks

1. Shared contract definitions: pick the source format (extend `contracts/schema` JSON or one IDL), write a generator emitting `contracts.hpp`, `packages/contracts/src` types and SDK types; regenerated output byte-compatible in behaviour; existing native and TS tests pass.
2. Emscripten route: add/verify Emscripten on ni-build; CMake target building `native/core` to `.wasm` + JS loader with the same compile flags.
3. C ABI + host ports: `extern "C"` entry points for load document, set viewport/theme, layout, input/gesture events, scene readback; JS import for `measure_text`; TS wrapper package `packages/core-wasm` exposing the current `@smoothie-control/core` public API.
4. Parity proof: run the existing parity fixtures through the Wasm build and compare to native and TS outputs; all must match.
5. Port TS-only features to C++ (fractal floats) with parity cases.
6. Switch the 36 import sites (browser platform, web, desktop, editor, preview) to the Wasm wrapper; async init before first layout; browser renderer still paints absolute rectangles.
7. Migrate or retire `packages/core/src/test` cases: keep behaviour tests by running them against the Wasm wrapper; drop pure TS-internals tests.
8. Delete `packages/core` engine code; shrink fixtures to a native-vs-Wasm cross-compiler check; rewrite the CLAUDE.md "implemented twice" rule to "one C++ engine, native on ESP32, Wasm in browser"; update README/documentation and CHANGELOG `[Unreleased]`.
9. Size checks: report Wasm binary size (target under 600 KB, trim `sstream`/`locale`/`iomanip` if above); ESP32-S3 firmware flash/RAM before vs after (should be unchanged).

## Definition of done

- Browser, desktop and editor run layout only through the Wasm-compiled C++ core; no TS layout engine remains.
- Contract types for C++, TS and plugin SDK are generated from one source; hand copies removed.
- Native tests, Wasm parity fixtures, migrated TS tests, typecheck and web build all pass (receipts recorded).
- Real browser verification: a demo interface renders and responds to input at desktop and 390 px widths, including a round viewport, with no console errors.
- ESP32-S3 firmware builds; size delta reported.
- CLAUDE.md rule, docs, CHANGELOG updated; work committed on a non-main branch; "Ready to merge into master, say go".

## Progress log

- 2026-11-20: Emscripten 7.0.0 installed on ni-vm. Spike: whole native conformance harness (`native/wasm/conformance.sh`) compiled with em++ -O2 -fexceptions and run under emsdk Node: all suites pass, incl. 666 component parity fixtures, 226 conformance, 36 runtime, 38 scene cache (ni-build job 680676ec9d54410484cf8e582551ea83). Harness wasm 4.4 MB (test build with exceptions; not the product size). Only warnings: 22 -Wmissing-field-initializers.
- 2026-11-20: Production module `native/wasm/build.sh` (em++ -O2, -fno-exceptions/-fno-rtti, parallel compile, SINGLE_FILE ES module) builds clean, 0 warnings (ni-build job 6289ba9685e9468d94142493318d834c). `engine.mjs` 1,870,062 bytes (~1.4 MB raw Wasm): above the 600 KB target, trimming deferred to task 9. Wrapper lives in `packages/core/src/engine/` (not a new package). Boundary ops so far: normalize_content_path, read_restricted_yaml, decode_manifest, decode_interface_metadata, decode_screen, decode_screen_value (`screen_wire.cpp` rebuilds the TS normalized ScreenDefinition from the authored tree after native validation). JS->Wasm path runs under Bun; first differential run shows error-message/code divergences (tally via `packages/core/src/test/engine_divergence_tally.ts`).
- Next (advisor-reviewed): thin runtime slice first (create/dispose, start, content_loaded, input, tick, viewport_changed; read_content/render/diagnostic effects; snapshot; measure_text via JS import with primitive args, JS throws caught; theme_tokens reattached by the wrapper, not serialized per frame), measure per-dispatch cost on the largest demo, Vite build + headless load, then a dual-runtime shim running the behaviour suite. Genuine engine divergences are logged here as intended behaviour changes, not bent to match TS. Before deleting TS: check key-order consumers (std::map sorts keys) and add contracts/fixtures inputs to the corpus. Task 1 remains a reported substitution.

### 2026-11-20 07:40 — runtime boundary complete, registry sharing
- All CoreEvent and CoreEffect variants now cross the boundary (machine snapshot decoder, plugin requests, dialogs, sounds, screen edits, gestures, request completion). Plugin scenes cross as their authored value (WeakMap provenance from `decode_screen_value`).
- Native `RuntimeSnapshot` gained `screen_path` (native core change, mirrors TS).
- Invalid `theme_changed` tokens become a diagnostic effect, as in TS.
- Memory: custom component registries were copied per runtime (~1.3 MB each); dropped test drivers exhausted Wasm memory. Now registered once (`register_registry`, id shared), and runtimes/registries are released by `FinalizationRegistry`. Memory stays flat at 20 MB over repeated renders.
- Content corpus differential (~66k inputs): every success value equal. Intended error-code divergences (C++ more specific): manifest `invalid_content`→`invalid_path` (14), screen `invalid_content`→`unknown_field` (20) / `invalid_binding` (1), lone-surrogate path → `engine_protocol` (1). Error wording differs widely; tests gate on codes.

### 2026-11-20 08:20 — engine-only behaviour run: 1472/1482
- `SC_ENGINE=engine` runs the 45 runtime behaviour files against the Wasm engine alone: 1472 pass in 35 s. Four failures are parity tests that need the native executable (remote qualification route only); one is the fractal round layout (task 5).
- Native bug found and fixed: `typed_validation.cpp` checked `Action::Kind` against a stale count of 10, so plugin scenes/actions using `set_setting`, `gesture` or `invoke_entry` were rejected as `limit_exceeded` (ESP32 too). Bound now follows the enum; regression case added to `runtime_cases.cpp`.
- Boundary fixes: line stroke width (native `width`), arc angles, `draw`/`list_keys`/`list_items` presence rules, `controls_changed` code, unknown focus direction rejected, final snapshot kept after dispose.
- Accepted engine behaviour (assertions to adjust in task 7): text measurement failure commits the screen with a `measurement_failed` diagnostic (TS rejected the candidate); an invalid `theme_changed` is rejected at the boundary as a diagnostic effect without setting `last_error`; invalid configured entry reports `invalid_content` (TS `action_unavailable`); no extra render after `screen_edit_completed`; `unsupported_schema_version` code; render-frame viewport omits `round_layout` when it is the default chord; native error wording.
- 2026-11-20 09:30: Task 3 complete. Host helpers now run in the engine: decode_theme, resolve_theme, customize_screen_yaml, valid_interface_settings (re-decodes the recorded screen source), gesture bindings/validators/catalogue/labels, PressRecognizer and PackageCoordinator (handles with FinalizationRegistry), select_root (native select_screen_variant). The Wasm catalogue keeps the browser display order; the native catalogue stays in enum order because firmware gesture_preferences.cpp indexes it by enum. Host differential test 211 passes 8/8 (themes, interface settings, gestures, press sequences, package activation transcripts, round geometry, variant selection). Task 5: fractal round layout ported to C++ (Viewport::RoundLayout::fractal + round_depth, round_geometry/round_row_span in layout.cpp, place_round), wire format and qualification harness extended, 10 fractal parity fixtures (depth 1 and 4 on card, listbox, alert, banner, chip). Engine-only suite 1475/1482 in 32 s; dual suite 1478/1482 (only the 4 SC_NATIVE_TEST parity tests fail locally), 19 logged divergences, all accepted categories (wording, more specific codes, chord default omitted from frame viewport).

### 2026-11-20 09:30 — TS engine deleted, docs updated, final checks running
- Engine build 17 (ni-build job 6ab8a19577974554ae4f269f42f92ad9): Wasm 779,269 bytes (344,155 gzip), registry no longer embedded, emmalloc, sstream/iomanip/locale removed from the core. Still above the 600 KB target; the remainder is code (705 KB), led by the runtime handler table, node builder, binding evaluator and runtime dispatch.
- Negative zero now crosses the JSON boundary as `-0`; `theme_color` and `part_style` engine handlers replace the TS theme helpers used by the theme tests.
- Tasks 7/8: last tests moved to the public API; trigger parity tests (088, 091) now compare the native engine with the fixtures' explicit expectations; 191 (TS GestureNavigation) and the TS-only gesture help helper case dropped; 210/211 differential tests and dual_runtime removed; the eight engine folders and typescript_engine.ts deleted (61 tracked files). Local: core tsc clean, root vue-tsc clean, `bun test packages/core/src/test` 1563 pass, remaining failures only the SC_NATIVE_TEST parity tests that run remotely.
- CLAUDE.md and AGENTS.md architecture rule rewritten; README paragraph and documentation/engine.md added; CHANGELOG [Unreleased] entries.
- Web qualification on the Wasm engine: build and vue-tsc pass, desktop 1440 and 390 px checks pass; the reload check, demo/design script stage and 3 test-typecheck errors fail identically on committed HEAD with the TS engine (baseline run), so they predate this work. A favicon 404 console error was fixed with an inline empty icon.
- Firmware size: working-tree firmware does not build (another agent's unfinished preference_targets.cpp), so before = git archive HEAD, after = HEAD + this task's native/core and contracts hunks only.
- Task 1 (single generated contract source) not done: hand-written contracts.hpp and TS contract types remain; reported as unfinished.

### 2026-11-20 11:10 — final checks
- Engine build 18 (ni-build, picks up the in-progress interface_id rename): 778,939 bytes Wasm, 344,034 gzip; above the 600 KB target.
- Native qualification run 6, receipt 4ef79a6daa6c4587a298ebfcaeb13dca: 1569 pass, 0 fail; 15 native suites 0 failed; native-vs-Wasm trace parity passes.
- Component fixtures regenerated through the Wasm engine: 675/675 semantically identical to the stored native-checked fixtures (key order differs only). Generator gained `--out=DIR`.
- Round qualification 3: chord, square, fractal-1..4 rendered, no console errors.
- qualify-demo/qualify-design: shared/ manifest members now map to examples/shared-screens; shared screens checked by their shared_title heading.
- Web qualification 4: build and app typecheck pass; demo passed 16/17 routes before the shared-screen fix; browser check fails at the stored-package reload step, which the committed-HEAD baseline (TS engine) also fails (stored content starts on reload).
- Firmware (waveshare-original-touch-185): optimized image +2,144 bytes, debug +2,272 bytes; internal RAM and PSRAM unchanged.
- Task 1 (generated contract types) not done.

### 2026-11-20 12:40 — web script repairs and stop point
- qualify-demo/qualify-design repaired for content and app changes made after they were written: shared/ path mapping, shared-screen headings, no route expansion out of shared screens, Enter presses spaced beyond the 300 ms multi-press window (gestures added 2026-10-23), transition-safe return home, collapsed floating controls card.
- Web qualifications 7-9: the demo passes all 36 routes at 1440 px on the round ESP32 preset plus numeric-entry Cancel/Done interactions, then stops at the stored-package reload step (pre-existing app behaviour, same as the committed-HEAD baseline). Design passes the round route walk and several presets; the remaining failures vary between runs (transition timing).
- Not done: task 1 (generated contract types), a clean end-to-end web qualification, the 390 px demo route walk (blocked behind the reload step), Wasm under 600 KB, commit.
- Scratch under the task's build folder left for the reaper (recursive delete outside the repo is blocked by the safety hook).

## Remaining work (2026-11-20, after the user committed everything on main)
- [x] R1 Contract types from one source: one definition under contracts/ generates contracts.hpp, packages/contracts TS types and plugin SDK types; start with types crossing the Wasm boundary; hand copies removed; native qualification + TS tests pass.
- [x] R2 Stored package must not start by itself after a page reload (qualify-browser "Reload silently started stored content"/"Select stored package" step); then the qualify-demo 390 px pass runs.
- [x] R3 qualify-design transition flakiness (Home/Back waits); qualify-remote result.json all zero except known pre-existing type errors, which are fixed too (3 test-typecheck, 2 Blob tools-typecheck).
- [x] R4 Wasm size: trim toward 600 KB or record an accepted size with attribution in documentation/engine.md.
- [x] R5 Engine handlers for test 010's skipped ops (binding, number, sha256) or explicit documented gap; CMake target for native/wasm or documented reason build.sh replaces it.
- [x] R6 Final: docs/CHANGELOG, ni-build receipts in this log, firmware size delta if native/core changed.

## Progress log 2026-11-21 (branch wasm-engine-finish, commit f47a1984)
- R1 contract types generated from contracts/types/*.yaml, staleness check in native qualification run.sh and package.json. R2 reload no longer auto-starts stored package. R3 design pass deterministic (waits on lifecycle/pending); the draft check failed only because a control scheme was active (Enter opens the entry editor), now scheme is switched Off first. R4 Wasm 748,300 bytes vs 600 KB target, attribution in documentation/engine.md. R5 documented. R6 done.
- Receipts: native qualification 4e53071b48aa4f88bc477c3367f7bc77; final full web qualification 88f5ffd62ef14be7b5cafe5568b7213e (all *_exit 0, 792 design checks, 88 demo, 14 browser).
- Firmware delta: native/core unchanged, so inferred 0 bytes; not built.
