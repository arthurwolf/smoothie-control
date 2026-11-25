# Screen frames and embedded screens — implementation plan

> **For agentic workers:** Use `superpowers:executing-plans` to implement this plan task by task. Follow applicable repository instructions and authorization boundaries. Independent workers are optional only when permitted. This file is the combined feature specification and implementation plan; no chat scrollback is needed.

**Status:** Plan written 2026-11-20 and corrected the same day for the single C++ engine (see CORRECTION below). Nothing implemented; Tasks 0 to 23 all open. Every claim about the current code below was read from the repository on 2026-11-20; items marked **[verify in Task 0]** were not confirmed and must be checked by the spike before the dependent task starts.

> **CORRECTION (2026-11-20, supersedes anything below that contradicts it).** `CLAUDE.md` now states there is **one C++ engine**: `native/core` runs natively on the ESP32 and, compiled to WebAssembly (`native/wasm`, built through ni-build by `native/wasm/build.sh`, output `packages/core/generated/engine.mjs`), in the browser and desktop app. `packages/core/src` is only a thin wrapper (`engine/*`, `frame_reader.ts`, `gesture_tester.ts`, `index.ts`, tests); the TypeScript decoder, expander, layout, runtime and validator files named in this plan (`expander.ts`, `screen_decoder.ts`, `layout/*`, `runtime/*`, `package_validator.ts`, `scene_builder.ts` and so on) **no longer exist**. Therefore:
> - Implement every feature **once, in C++** (`native/core/src`: `content_decode.cpp`, `components.cpp`/`template.cpp`, `layout.cpp`, `runtime.cpp`, `packages.cpp`, `navigation_graph.cpp`, `scene_cache.cpp`, `definition_cache.cpp`, `input.cpp`, `screen_customization.cpp`, `generated_registry.cpp`). Read each "TypeScript twin" or "both cores" instruction as: change the C++ file, then rebuild the Wasm module and commit the regenerated `packages/core/generated/engine.*`.
> - The TypeScript side only gets: contract types (`packages/contracts/src`), the wire codec (`packages/core/src/engine/wire_codec.ts`, `native/wasm/src/wire.cpp`), host effect routing for the new `embed` request owner (`packages/browser-platform`), and tests.
> - "Parity" means native output equals the Wasm build's output (`native/core/qualification` parity tests), not TypeScript versus C++. No TypeScript layout code is added.
> - Task 0 must re-map every "[verify in Task 0]" item to the C++ files above and record the real function names.

## Progress ledger (updated 2026-11-20; read this first when resuming)

- **Done and verified (read-only):** Task 0 spike, answers in section 11 (checked).
- **Written, NOT compiled, NOT tested (no box checked):**
  - `contracts/native/include/smoothie_control/contracts.hpp`: `PackageMetadata::frame`, `ScreenDefinition::frame` (path or `"none"`), `NodeWidget::outlet`.
  - `native/core/src/content_decode.cpp`: container accepts `outlet: true`; screen accepts `frame`; `package.yaml` accepts `frame`. (A bad outlet value reports `frame_invalid`.)
  - `native/core/src/content_encode.cpp` and `native/wasm/src/content_handlers.cpp`: serialize `outlet`, screen `frame`, package `frame`.
  - `native/core/src/frame_compose.hpp` (new, header-only so no source list changes): `count_outlets`, `screen_has_outlet`, `validate_frame_document`, `validate_screen_document_has_no_outlet`, `compose_frame_root` (rejects duplicate ids with `frame_conflict`).
- **Compile check passed (2026-11-24):** `run_remote.py --check-native` compiles the frame/outlet decode+encode and `frame_compose.hpp` (no exceptions, no RTTI). `CoreStart.frame` added in `contracts/types/core.yaml` and `runtime_wire.cpp`, regenerated.
- **Contract types are now generated (CLAUDE.md, 2026-11-24):** never edit `contracts.hpp` or `packages/contracts/src/*.ts` directly. The `frame`/`outlet` fields already sit in `contracts/types/content.yaml` (lines ~40, ~266, ~345, cpp-only). Add TypeScript counterparts and every later field in `contracts/types/*.yaml`, then run `bun run contracts:types` and keep the output (`contracts/types/README.md`).
- **Next, in order (design decided, nothing else written yet):**
  1. Compile and run the existing native qualification through ni-build to prove the edits above do not break anything (`native/core/qualification/run_remote.py --out /media/arthur/build/smoothie-control-qualification-<name>`; needs an `ilium progress` monitor, read `~/.claude/docs/goal-monitor-details.md` and `progress-probes.md` first). Fix any compile errors.
  2. Wiring (Tasks 4 and 5): add `frame_definition`, `composed_definition` and the two cached variant indexes to `ScreenSession` (`internal.hpp`); in `build_scene` (`layout.cpp` ~288) select the frame root with `select_screen_variant`, call `compose_frame_root`, and build a cached composed `ScreenDefinition` that temporarily replaces `screen.definition` during the build (the builder aliases node pointers into `screen.definition`, `layout.cpp` `shared_ptr<const NodeDefinition>(screen.definition,&n)`, so the composed tree must be owned by a `shared_ptr` kept alive by the session). Load the frame in the `ContentLoaded` chain in `runtime.cpp` (~256-258) after the screen and before the theme: add `frame` to `CoreStart` (`contracts.hpp:265`, `wasm/src/runtime_wire.cpp:566`, `packages/contracts/src/core.ts`) for the package default; merge frame `state_defaults` in `activate` (`runtime.cpp:130`); run frame `on_enter` before the screen's. Add `page` as a core-owned binding root (`bindings.cpp:9,65`).
  3. Tests: add cases to `native/core/qualification/` (decoder accept/reject fixtures, composed geometry on rectangular, narrow and round viewports, id collision, `frame: none`), then Wasm rebuild and parity.
  4. Then Tasks 3, 6 to 8 and Phase 2 (scopes by key prefix, see section 11 (b)), integration, docs, final verification as listed in section 6.
- **Known gaps to remember:** the navigation walker and package validator (Task 7) do not yet include frame nodes; `validate_frame_document` and `validate_screen_document_has_no_outlet` are not yet called anywhere.

**Goal:** Add two content-format features, implemented once in the C++ engine (`native/core`, shared by the ESP32 firmware and the browser Wasm build):

1. **Frames.** One shared "wrapper" YAML file in which every screen is displayed: a persistent toolbar, status bar, Back button or footer, defined once, with a placeholder (the *outlet*) where the screen's own content appears.
2. **Embedded screens.** An iframe-like region (`screen_host`) inside one screen that displays another screen file, selected by a state key. Typical use: a Settings screen with a category list on the left and a content area on the right that changes when a category is chosen.

**Architecture (one paragraph).** Both features are *composition*, not new layout. The cores keep a single layout engine. A frame is composed with the screen after variant selection and before layout; an embedded screen is composed into its host node the same way. After composition the layout, hit-testing, focus, scene building and painting see one ordinary node tree, so no host (browser, ESP32) needs a special case. The only new runtime concept is a **state scope**: an embedded screen keeps its own `screen.*` state, timers, change triggers and drafts, separate from the host screen's.

**Tech stack:** Existing TypeScript/Bun core and contracts, native C++ core, YAML contracts and the component registry (`contracts/components`), browser platform, ESP32 firmware, Jekyll UI manual (`docs/ui-manual`). No new dependency.

---

## 1. Scope and authorization

- Implementation is requested through this plan. Respect the global rules: the main checkout only receives file edits; Git state changes need explicit authorization; builds go through `ni-build` (see `~/.claude/docs/ni-build-rules.md`, read before the first native build); scratch work goes under `/media/arthur/tmp/<project>-<task>/` or `/media/arthur/build/<project>-<task>/`.
- In scope: content-format additions, decoder and validator changes, both cores, contracts (`packages/contracts`, `contracts/native`), library components, the manual, examples, a recipes section, changelog, tests, emulator verification.
- Out of scope: converting the existing 1,900 example screens (Appendix A lists the opportunities; conversion is a separate, later task), machine actuation, firmware flashing without custody of a board (`ilium resource reserve`), new hardware profiles, anything for the ESP32-C6 (no longer supported, per `CLAUDE.md`).
- Hardware: physical-panel checks only with a reservation. Without one, mark the stage "unverified: no board" and rely on the QEMU emulator (`docs/emulator-guide.md`).
- Track execution in `docs/TODO.md` (one task in progress). Add a `[Unreleased]` entry to `CHANGELOG.md` (or `changelog.d/<topic>.md` if that folder exists; it does not today) for each user-visible change.
- Preserve other agents' uncommitted changes. Re-read each file immediately before editing it.

## 2. Current state (read from the repository)

| Topic | Finding | Source |
|---|---|---|
| Wrapper/frame | None. `app_bar`, `status_bar`, `toolbar`, `footer`, `bottom_nav`, `navigation_rail` exist as ordinary components a screen places itself. | `contracts/components/layout/` |
| Shared chrome today | The examples get a uniform header/footer only because `examples/interface-sets/generate.py` (`make_root`, lines ~300-340) copies `header`, `content`, `footer` into every generated screen. | `generate.py` |
| Sub-screens | None. `tabs` switches `panel_1..panel_6` slots inline in one file; `splitter` and `navigation_rail` give geometry; `visible_when` on a state key achieves the same by hand. | `contracts/components/navigation/tabs.yaml` |
| Component model | Components are expanded to primitives at decode time, inside one screen, with no file access. | `packages/core/src/components/expander.ts`, `packages/core/src/content/screen_decoder.ts` |
| Screen sessions | One `ScreenSession` per stack entry: own `StateStore`, `BindingCache`, input/focus, scroll, timers, change triggers, drafts. Navigation pushes/replaces whole sessions. | `packages/core/src/runtime/screen_session.ts`, `navigation.ts` |
| Content loading | A navigate target is loaded by a `read_content` effect, validated, then committed; stale completions are dropped by request key. | `packages/contracts/src/core.ts`, `docs/ui-manual/pages/navigation.md` |
| Cross-file references | `validate_package_references` collects navigate targets, themes, assets, sounds; every referenced file must be in the manifest inventory. `native/core/src/navigation_graph.cpp` is the single walker shared by the validator and the idle-time prefetcher. | `packages/core/src/packages/package_validator.ts`, `native/core/src/navigation_graph.hpp` |
| Variants | A screen has `variants` selected by viewport (`min_width`, `shape`, `density`, ...). | `packages/core/src/layout/variants.ts` |
| Binding roots | Screen, session, machine, plus host roots `settings`, `network`, `live`. | `packages/core/src/runtime/host_roots.ts` |
| Docs | Manual in `docs/ui-manual` (Jekyll). Navigation in `_data/navigation.yml`. Library component pages are in `pages/components/<kind>.md`. The registry README says the registry feeds generated outputs. There is **no cookbook/recipes page** today; closest are `pages/machine-patterns.md` ("Guides"), tutorials, `pages/examples.md`. | `docs/ui-manual/` |

### Architecture constraint that shapes the design

`CLAUDE.md` forbids a host-specific layout path: both cores must implement every layout/geometry feature identically and the TypeScript-versus-native parity traces must cover it. Therefore:

- Composition happens in each core's shared pipeline, never in a host renderer.
- Any new field goes through `contracts/` and is mirrored in `contracts/native/include/smoothie_control/contracts.hpp`.
- Arithmetic follows the existing rules (1/64 snapping, `-ffp-contract=off`).

## 3. Feature A — Frames

### 3.1 Authoring model

**Frame file.** A normal screen-shaped YAML document (same `schema_version`, `id`, `root`, `variants`, `theme`, `state_defaults`, `on_enter`, `on_leave`, `on_change`) with exactly one *outlet* node in each root it can select (base `root` and every variant root).

```yaml
schema_version: "0.1"
id: app-frame
root:
  kind: container
  id: frame_root
  layout: {direction: column, width: {percent: 100}, height: {percent: 100}}
  children:
    - {kind: status_bar, id: frame_status, bindings: {text: page.title}}
    - {kind: screen_outlet, id: frame_outlet}          # the screen appears here
    - kind: footer
      id: frame_footer
      children:
        - kind: button
          id: frame_back
          text: Back
          enabled_when: page.can_back
          events: {activate: [{kind: back}]}
```

**Selecting a frame.** Three levels, most specific wins:

| Level | Field | Meaning |
|---|---|---|
| Package | `frame: frame.yaml` in `package.yaml` (next to `entry_screen`, `theme`) | Default for every screen of the package |
| Screen | `frame: <path>` or `frame: none` in the screen document | Override or opt out (full-screen jog, splash, camera view) |
| Variant | A frame may itself have `variants`, selected exactly like screen variants | Per-size chrome: round panel bar, compact status line, wide sidebar |

An embedded screen (Feature B) never receives a frame; its host screen already has one.

**Outlet.** Authored as the library component `screen_outlet` (category `layout`). It expands to a `container` carrying the new decoded field `outlet: true`. Rules (all decode errors, code `invalid_content` unless stated):

- `outlet` is accepted only on `container` nodes, in frame documents only; a normal screen with an outlet is rejected.
- Exactly one outlet per selectable root (base and each variant); zero or two is `frame_invalid` (new stable code, section 3.7).
- The outlet takes the usual container `layout` (default `grow: 1`, `basis: 0`, `shrink: 1`, column, no padding, clip). The screen root is placed inside it as the only child and receives the outlet's content rectangle as its viewport rectangle.
- An outlet has no authored children.

**Per-screen data for the frame.** The frame needs the title, back availability, and so on. Add one read-only host-owned binding root, `page`:

| Key | Type | Meaning |
|---|---|---|
| `page.title` | text | The screen document's `title` (empty when absent) |
| `page.id` | text | The screen document's `id` |
| `page.path` | text | Package-relative path of the screen |
| `page.depth` | number | Navigation stack depth, root = 1 |
| `page.can_back` | boolean | `depth > 1` |
| `page.is_root` | boolean | `depth == 1` |
| `page.embedded` | boolean | True inside an embedded screen (Feature B), false otherwise |

`page` is also readable by ordinary screens (a screen can hide its own Back button when it has none), which is what makes the same screen file usable standalone and embedded. **[verify in Task 0]** whether `HOST_ROOTS` in `packages/core/src/runtime/host_roots.ts` can carry a core-owned root or whether `page` must be a separate "core roots" mechanism; the plan assumes a core-owned root that the host cannot overwrite (`host_root_changed` for `page` is rejected as `invalid_content`).

### 3.2 Composition semantics

Compose in the shared pipeline at scene-build time:

1. Select the screen's root with the existing variant rules.
2. Resolve the frame (screen field, else package default; `none` disables).
3. Select the frame's root with the same variant rules against the same viewport.
4. Replace the outlet container's children with the selected screen root. The screen root keeps its own `layout`; it is a child of the outlet like any other.
5. Hand the composed tree to layout. Layout, focus, hit testing and painting are unchanged.

State and lifetime:

- **IDs.** Node ids must be unique in the composed tree. A collision between a frame id and a screen id fails the *load* (not the render) with `frame_conflict` and names both source files. Convention, documented and linted by the manual's checklist: frame ids start with `frame_`.
- **State.** The frame's `state_defaults` merge into the screen session's state at creation; collisions fail with `frame_conflict`. Frame state is **per screen instance**: it resets on every navigation. Content that must persist across screens (a running clock, a toast) belongs in session state or in host roots, not in frame screen state. The manual states this plainly.
- **Actions.** `on_enter` of the frame runs before the screen's `on_enter`; `on_leave` runs after the screen's. Frame `on_change` triggers count toward the existing 32-trigger screen budget (`screen_decoder.ts`: "Screen and selected ... > 32").
- **Variants.** Frame variant and screen variant are chosen independently; there is no cross-product in the document.
- **Origin metadata.** Each composed node carries an origin tag (`frame` or `screen`) next to the existing component origin, so diagnostics, the inspector and screen customization (Task 11) address the right source file.

### 3.3 Focus and input

- Focus order follows tree order, so with the frame header first, an encoder user would tab through the chrome on every screen. Add an outlet field `initial_focus: content` (default) which makes the *initial* focus land on the first focusable node inside the outlet unless the screen sets its own `initial_focus`. The chrome stays reachable by normal traversal and by touch.
- `back` input events and gestures (`gesture_navigation.ts`) are unaffected: they act on the navigation stack, not on the frame.
- The frame's own Back button uses the existing `{kind: back}` action; `at_root` behaviour is unchanged (a frame back button should use `enabled_when: page.can_back`).

### 3.4 Layout and round panels

- Frame root is laid out against the full viewport; the outlet rectangle is the screen's viewport.
- **[verify in Task 0]** The exact-chord round layout (`packages/core/src/layout/round.ts`, `Viewport.round_layout`) must compute insets from absolute viewport geometry so that a screen placed in a sub-rectangle does not apply the chord twice. If it computes relative to the container rectangle, the outlet must pass the chord context down unchanged; the spike decides and the decision is recorded here.
- A frame is allowed to differ by shape through its own `variants` (`shape: round`).

### 3.5 Package, manifest and validation

- `package.yaml` gains optional `frame` (content path, same grammar as `entry_screen`). Update the manifest decoder (`packages/core/src/content/manifest_decoder.ts`), the native counterpart (`native/core/src/packages.cpp`, `interface_metadata.cpp`), `manifest_encode.cpp`, and the JSON schema under `contracts/schema/`.
- `validate_package_references` adds the package frame and every screen `frame` path to the reference set (must be listed in `files`) and validates each as a frame document (outlet rules).
- The navigation walker (`navigation_graph.cpp` and its TypeScript twin) visits the frame's nodes and actions in the **same** pass, so prefetch and validation include actions defined in frames (for example a frame Home button).
- `frame: none` needs no file.
- Scene cache and definition cache keys include the frame path and revision so a frame edit invalidates composed scenes (`scene_cache.cpp`, `definition_cache.cpp`). **[verify in Task 0]** the key structure.

### 3.6 Memory (ESP32-S3)

- The frame definition is decoded once per package revision and shared by reference across screen sessions; it is not copied per screen. Measure the extra resident bytes on the 16 MiB S3 with PSRAM and on the smallest supported board profile, and record them in the changelog entry.
- The streaming decoder ("screens are decoded one node at a time", CHANGELOG) must handle frames without building a document tree.

### 3.7 Limits and error codes

| Item | Value | Where |
|---|---|---|
| `max_frame_nodes` | 128 (frame definition, after component expansion) | `packages/core/src/content/limits.ts`, native `limits_cases` |
| Frame recursion | A frame cannot name a frame (`frame` field rejected in frame documents) | decoder |
| New error `frame_invalid` | No/duplicate outlet, outlet outside a frame, frame field in a frame | `contracts/spec/error-codes.md` |
| New error `frame_conflict` | Duplicate node id or state key between frame and screen | same |

Both codes: "No candidate activation" state policy (the previous screen stays visible), matching `invalid_content`.

## 4. Feature B — Embedded screens (`screen_host`)

### 4.1 Authoring model

`screen_host` is a library component (category `navigation`) that expands to a `container` carrying the new decoded field `embed` (container-only). It mirrors `tabs`: items, a state key, an initial key.

```yaml
- kind: screen_host
  id: settings_pane
  select_key: settings_category        # screen-scope state key (default generated from the id)
  initial: wifi
  items:
    - {key: wifi,    text: Wi-Fi,   icon: wifi,     screen: settings/wifi.yaml}
    - {key: display, text: Display, icon: sun,      screen: settings/display.yaml}
    - {key: motion,  text: Motion,  icon: route,    screen: settings/motion.yaml}
  placeholder:                         # slot, shown while loading or when nothing matches
    - {kind: text, id: settings_pane_loading, text: Loading...}
  retain: current                      # current | none (see 4.4)
  layout: {grow: 1, basis: 0}
```

Props:

| Prop | Type | Default | Notes |
|---|---|---|---|
| `items` | list, max 12 | required | `key` (unique), `screen` (content path, required), `text`, `icon`, `enabled` |
| `select_key` | state key | generated | Same semantics as `tabs.select_key`. Anything can write it (`set_state`). |
| `initial` | string | first item | Seeds `select_key` |
| `retain` | enum `current`, `none` | `current` | `none` frees the child on every switch; `current` keeps only the visible child |
| `load` | enum `lazy`, `prefetch` | `lazy` | `prefetch` asks the idle prefetcher to warm sibling items |
| slot `placeholder` | up to 8 nodes | a centered spinner-free text from the theme | Shown while pending, on failure, or for an unknown key |
| events `loaded`, `failed` | action lists | none | `failed` receives the error code in `event.error` |

The selection UI is **not** part of the host. It is whatever the author places beside it (a `navigation_rail`, a list of buttons, `tabs` without panels, a `segmented_control`), writing `select_key` with ordinary `set_state` actions or its own `select_key`. This keeps the host a pure outlet and matches the user's "bar on the left, area on the right".

A convenience composite, `master_detail` (category `layout`, Task 9), expands to `container(row){ navigation_rail(items) ; screen_host(items) }` sharing one key, and collapses to a vertical list that *pushes* the child screen on narrow viewports via its own `variants`. It is optional and does not block the core features.

### 4.2 Scope model

An embedded screen is a **child scope** of the host's session:

| Aspect | Rule |
|---|---|
| `screen.*` state | Own `StateStore`, seeded from the child's `state_defaults`; reset when the child is swapped out under `retain: none`, and when the host screen is disposed |
| `session.*`, machine, settings, network, live | Shared and read/write with the same permissions as any screen |
| `page.*` | `page.embedded` is true; `page.title` and `page.id` are the child's |
| `parent.*` | Not provided in v1. Children and hosts communicate through `session` state or through actions. Decision: avoid implicit coupling; revisit if recipes demand it |
| Timers, change triggers, drafts, scroll, input capture | Per scope; cancelled on swap |
| `on_enter` / `on_leave` | Run on show/hide of the child (swap or host dispose) |
| Node ids | Prefixed `<host_id>.` at composition (`settings_pane.wifi_ssid`), so the composed tree stays unique and hit-test/focus code is unchanged. Bindings and actions inside a child resolve relative to its scope: an action raised by a composed node runs against the scope recorded on that node |
| `navigate` / `back` from a child | Act on the **whole-screen** navigation stack (push/replace the host's page). Back leaves the host screen, not just the child. There is no "navigate into the host" action in v1; the selection key is the mechanism |
| `show_dialog` | Owned by the host session; the result returns to the raising scope |

**[verify in Task 0]** how `BindingCache`, `StateStore`, `ChangeTriggerState` and `InputState` are keyed today (`screen_session.ts`, `scene_builder.ts`, `input_router.ts`); the spike produces the minimal change that adds a `scope_id` to composed nodes and routes each lookup through it, and records whether `clone_screen` (copy-on-dispatch) must copy child scopes.

### 4.3 Loading

- A host asks for its selected item through the existing `read_content` effect, tagged with a new request owner kind `embed` (owner = session id + host id). On completion the core decodes with the same limits and registry as a navigated screen, then commits atomically; stale completions (key changed, host disposed, selection moved on) are dropped exactly as for navigation.
- While pending, the placeholder is shown. If the load fails, `embed_load_failed` is recorded as a diagnostic and the `failed` event runs. The previous child stays visible until the new one is validated if `retain: current`, to avoid flicker (the placeholder is shown only for the first load).
- Package validation requires every `items[].screen` to be a listed, valid screen file (same as `navigate` targets) and records them as references; the walker reports them as reachable embedded targets so prefetch can warm them.
- One resident child per host. The reservation is bounded: `max_embed_hosts` per screen and `max_embed_depth` = 1 (an embedded screen cannot contain a `screen_host` or have a frame; decode error `embed_nested`).

### 4.4 Memory and performance

- Resident cost per host = one decoded child definition + one scope. Report measured bytes on the S3 board profiles (`docs/memory-budget-by-board.html` lists the budgets to compare against).
- `retain: none` is for boards with little PSRAM; `retain: current` is the default.
- Layout is recomputed for the composed tree only when the child changes or the viewport changes; the scene cache key includes `(screen, frame, host selections)`.

### 4.5 Focus, input and accessibility

- Traversal is tree order: sidebar items, then the child's controls. Add host field `focus_on_select: stay | content` (default `stay`): after the user activates a sidebar item the focus stays on it (touch users see the change, encoder users keep their place); `content` moves focus to the child's initial focus (useful for wizards).
- Scrolling lists inside a child scroll in their own viewport (screen-design-rules: lists scroll continuously; Back/Apply stay outside the list).
- Accessibility: the host region gets role `region` and a label from the selected item's `text`; the change announces the child's `title` (`page.title`).
- Two-button schemes: with a frame and a host on one small screen, the number of focus stops rises. The spike for focus (Task 6) measures stops on the 2.41-inch and round 1.85-inch profiles and the recipes document the recommended pattern (sidebar collapsing to a list, section 4.1).

### 4.6 Limits and error codes

| Item | Value |
|---|---|
| `max_embed_hosts` | 4 per screen |
| `max_embed_items` | 12 per host |
| `max_embed_depth` | 1 |
| `embed_load_failed` (diagnostic) | Child missing, invalid or timed out; host shows placeholder |
| `embed_nested` (decode error) | Child contains a host or frame |
| `frame_conflict` | Reused for id/state collisions between host and child (prefixing prevents ids; state keys are scoped, so only `page`-level collisions remain) |

## 5. Contracts and wire format

Update, in this order, keeping TypeScript and native in step (mirror edits file by file):

1. `contracts/spec/serialized-fields-v0.1.md`: add `frame` (screen, manifest), container `outlet`, container `embed`, composed-node origin/scope fields (these two are **runtime-only**, not authored; list under "not accepted from authored serialization" next to `source_locations`).
2. `packages/contracts/src/content.ts`: `ScreenDefinition.frame?: ContentPath | "none"`; `NodeDefinition` container fields `outlet?: true`, `embed?: EmbedDefinition`; `PackageManifest.frame?`.
3. `contracts/native/include/smoothie_control/contracts.hpp`: equal structs.
4. `packages/contracts/src/core.ts`: `CoreEffect`/`CoreEvent` carry the owner kind for embedded loads; extend `content_loaded`/`content_failed` correlation (the key already exists).
5. `contracts/schema/`: JSON Schema for screen, manifest and node fields. Regenerate the manual's `schema-reference` and `package-reference` pages (see Section 8).
6. `contracts/spec/error-codes.md`: `frame_invalid`, `frame_conflict`, `embed_nested`, `embed_load_failed`.
7. `packages/core/src/engine/wire_codec.ts` and `native/wasm/src/wire.cpp`: serialize the new fields for the WebAssembly boundary. **[verify in Task 0]** which structs cross it.
8. Component registry: `contracts/components/layout/screen_outlet.yaml`, `contracts/components/navigation/screen_host.yaml`, optional `contracts/components/layout/master_detail.yaml`. Run `bun run components:build`, which regenerates `contracts/components/registry.json` and `packages/contracts/src/component_registry.ts` (and the native generated registry used by `native/core/src/generated_registry.cpp`); `bun run components:check` must pass. Follow `contracts/components/README.md` ("Add a component end to end").
9. Theme: add `screen_outlet` / `screen_host` part entries only if they paint (they do not; no theme slot needed), and a `frame` theme token group is **not** added; the frame is plain components, themed like any screen.

## 6. Tasks

Each task: write the failing test first, implement, run it, check the box only after the test passes. Native builds and tests go through `ni-build`. Group independent tasks for parallel work only when they own disjoint files.

### Phase 0 — Spike and decisions

- [x] **Task 0: Verify the assumptions marked [verify in Task 0].** Read-only. Produce a short addendum at the end of this file (section 11) answering: (a) can `page` be a core-owned root; (b) how state, binding cache, triggers, input and scroll are keyed, and the smallest change that adds scopes; (c) does `round.ts` compute chord insets from absolute geometry; (d) scene/definition cache key structure; (e) which structs cross the wasm wire; (f) whether `clone_screen` copies child scopes; (g) how `screen_customization.ts` addresses source nodes. Change the design sections only where an answer contradicts them.

### Phase 1 — Frames

- [ ] **Task 1: Contracts for frames.** Spec text, TypeScript and native types, JSON Schema, error codes, `page` root contract. Test: contracts type-check (`native/core/qualification/check_types.sh` through ni-build) and schema fixtures accept/reject examples.
- [ ] **Task 2: Decoder.** TypeScript (`screen_decoder.ts`, `manifest_decoder.ts`, outlet rules) and native (`content_decode.cpp`, `packages.cpp`). Test fixtures under `contracts/fixtures/frames/`: valid frame, no outlet, two outlets, outlet in a normal screen, frame in a frame, `frame: none`, per-variant outlets. Both cores must produce identical accept/reject and error code.
- [ ] **Task 3: `screen_outlet` component.** Registry entry with props (`initial_focus`, layout defaults), examples, `bun run components:build`, `bun run components:check`, `bun run test:components`.
- [ ] **Task 4: Composition in both cores.** New module `packages/core/src/layout/compose.ts` (pure function `compose(frame_root, screen_root)`), native twin in `native/core/src/` (new `compose.cpp`, registered in `CMakeLists.txt`). Insert after variant selection in `scene_builder.ts` / `scene_cache.cpp`. Test: unit tests plus parity traces (`native/core/qualification/trace.cpp`) comparing composed rectangles for the five cases: no frame, frame, frame + screen variant, frame variant on a round viewport, `frame: none`.
- [ ] **Task 5: `page` root and state merge.** Implement `page.*`, merge frame `state_defaults`, run order of `on_enter`/`on_leave`, trigger budget. Test: bindings resolve; collision gives `frame_conflict`; budget error when 32 exceeded.
- [ ] **Task 6: Focus.** `initial_focus: content`, traversal across the outlet. Test: initial focus, encoder wrap, two-button traversal on a frame with three chrome buttons; measure focus stops on the 2.41-inch and round profiles.
- [ ] **Task 7: Package validation and walker.** Manifest `frame`, references, `frame_invalid` at package level, walker visits frame nodes and actions in both implementations; prefetcher includes frame-only targets. Tests: `package_cases.cpp`, `prefetch_cases.cpp`, TypeScript package validator tests.
- [ ] **Task 8: Caches.** Scene/definition cache keys include the frame; shared frame definition by reference. Test: editing a frame invalidates exactly the composed scenes; resident byte delta recorded.

### Phase 2 — Embedded screens

- [ ] **Task 9: Contracts for embedding.** As Task 1 for `embed`, `retain`, `load`, events, limits, error codes, `embed` request owner.
- [ ] **Task 10: Decoder for `embed`.** Item validation (unique keys, listed paths), `embed_nested`, limits. Fixtures `contracts/fixtures/embedded/`.
- [ ] **Task 11: `screen_host` component** (and optional `master_detail`). Registry entries with examples; selection key semantics identical to `tabs`.
- [ ] **Task 12: Scopes.** Implement the scope model chosen in Task 0 in both cores: scoped state, binding cache, triggers, timers, drafts, scroll, input. Highest-risk task; land it behind the unit tests before any host work. Tests: two scopes with the same `screen.x` key do not interfere; actions run against the raising scope; `session.*` is shared; swapping disposes timers; `clone_screen` copies scopes.
- [ ] **Task 13: Loading.** `embed` owner kind on `read_content`, atomic commit, stale-drop, placeholder, `failed` event, prefetch of siblings. Tests: runtime cases for success, failure, stale completion after fast double selection, host disposed while pending.
- [ ] **Task 14: Composition into the host.** Extend `compose` to splice the child's selected root into the host node, prefix ids, record scope on each node. Parity traces: sidebar + child; two hosts; child with variants; child with its own scrolling list.
- [ ] **Task 15: Focus and accessibility.** `focus_on_select`, region role, announcement. Tests as Task 6 plus selection change moves/keeps focus.
- [ ] **Task 16: Navigation semantics.** Back and navigate from inside a child act on the stack; a dialog raised in a child returns to the child. Tests in `runtime_cases.cpp` and TypeScript runtime tests.
- [ ] **Task 17: Screen customization and gestures.** `screen_customization.ts` / `.cpp` address composed nodes by origin (`frame`, `screen`, `embedded`) and write edits to the right file; contextual menu and favorites (`gesture_context.ts`) resolve the focused composed node. Tests: customizing a frame node edits the frame file only.
- [ ] **Task 18: Memory.** Measure scope + child cost on the S3 profiles and under `retain: none`; add a limits case to `limits_cases.cpp`; allocation-failure case in `cache_allocation_failure.cpp`.

### Phase 3 — Integration

- [ ] **Task 19: Browser platform.** Wire the new request owner through `effect_router.ts` and the browser content store; web inspector shows origin tags; `web/src/interface_graph_layout.ts` draws frame and embed edges (the interface graph currently draws navigate edges only; **[verify]**).
- [ ] **Task 20: Examples.** Build the examples listed in section 7 under `docs/ui-manual/examples/` and `examples/`; add each to the example qualification scripts (`docs/ui-manual/scripts/qualify-examples.ts`, `build_examples.py`).
- [ ] **Task 21: Emulator and firmware.** Build the S3 firmware through ni-build, run the QEMU emulator (`docs/emulator-guide.md`), capture screenshots of a framed screen and a sidebar/child screen on a rectangular and a round profile; reserve a physical board only if one is available, otherwise state "unverified: no board".
- [ ] **Task 22: Documentation and changelog** (section 8 is the checklist).
- [ ] **Task 23: Final verification.** All suites, sizes, docs build, adoption candidates re-checked (Appendix A).

## 7. Examples to write (also used as test fixtures)

All go into `docs/ui-manual/examples/` (one package folder each, with `package.yaml`; follow `docs/ui-manual/examples/settings/` for layout) and are registered with `qualify-examples.ts`.

| Example | Shows |
|---|---|
| `frame-basic` | Package frame with status bar title from `page.title`, content outlet, footer Back disabled at root |
| `frame-opt-out` | Same package, a jog screen with `frame: none` |
| `frame-adaptive` | Frame variants: round (compact bar), narrow, wide (left rail) |
| `frame-machine-status` | Frame status bar bound to `machine.machine_state` and `machine.connection_state` on every screen |
| `embed-settings` | Settings with a left category bar and a `screen_host` showing `wifi`, `display`, `about` screens |
| `embed-adaptive` | Wide: sidebar + host; narrow: plain list that pushes the same child screens (the child screens hide Back with `visible_when: page.embedded == false` or use their frame) |
| `embed-wizard` | Host driven by buttons (`set_state` next/previous) for a multi-step flow, `focus_on_select: content` |
| `embed-lazy-failure` | Missing child file, to demonstrate the placeholder and the `failed` event |
| `frame-and-embed` | Both together: framed Settings screen with a host inside it |

## 8. Documentation plan

Documentation is a first-class deliverable. Update, in this order:

### 8.1 Normative specs (`contracts/spec/`)

- `content-format-v0.1.md`: add the manifest `frame`, screen `frame`, `outlet`, `embed` (it is a short file pointing at the type sources; add a section naming them and the composition rule).
- `serialized-fields-v0.1.md`: fields from section 5.
- `components-v0.1.md`: the two components and the rule that `outlet` and `embed` are the only container fields components may set for structure.
- `error-codes.md`: four codes.
- `layout-and-input-v0.1.md`: composition, initial focus, focus traversal.
- `contract-v0.1.md`: new request owner, scope rules, `page` root.
- `components-gaps-disposition.md`: if it lists "wrapper/frame" or "sub-screen" as gaps, mark them closed (grep first).

### 8.2 Registry README

`contracts/components/README.md`: add `screen_outlet` and `screen_host` to the examples of structural components, note the decoded fields, and extend the "Cross-check error codes" section.

### 8.3 UI manual (`docs/ui-manual/pages/`)

New concept pages (add to `_data/navigation.yml` under "Concepts" after "Navigation and screen lifetime"):

- `frames.md` ("Frames: shared screen chrome"): what a frame is, the three selection levels, the outlet, `page.*`, state lifetime, opt-out, adaptive frames, focus, limits, pitfalls (id collisions, persistent state belongs in session), troubleshooting checklist.
- `embedded-screens.md` ("Embedded screens"): the host, selection key, scopes, loading and failure, retention, navigation semantics, accessibility, memory, choosing between `tabs`, `screen_host`, `navigate` and `visible_when`.
- Update `navigation.md`: add "Frames and embedded screens" with a decision table and links; fix the "Avoid these traps" list (Back inside an embedded screen).
- Update `screen-anatomy.md` (top-level screen fields: `frame`), `package-reference.md` (manifest `frame`; this page is generated from the schema, so regenerate via `docs/ui-manual/scripts/generate_reference.py`, do not hand-edit), `schema-reference.md` (same), `screen-reference.md`, `layout.md` and `layout-additions.md` (outlet geometry), `round-panels.md` (frames on round panels), `host-differences.md` (state that both hosts compose identically), `limits.md` (new limits), `glossary.md` (frame, outlet, host, embedded screen, scope), `bindings.md` (the `page` root), `state.md` (state scopes), `migration.md` (how to move repeated chrome into a frame, with the generator example), `accessibility.md` (region role, focus), `performance.md` (retain/prefetch), `machine-patterns.md` (frame status bar for machine state).

New component pages (the library pages live in `pages/components/`; add them next to `app_bar.md` and `tabs.md`, and to `_data/navigation.yml` under the matching "Library:" section; confirm in Task 22 whether `generate_reference.py` or another script produces them from the registry, and if so only register the component and regenerate):

- `components/screen_outlet.md`, `components/screen_host.md`, and `components/master_detail.md` if Task 11 includes it.
- Update `component-gallery.md` and `component-library.md` counts and lists.
- Update `components/tabs.md` and `components/navigation_rail.md` ("see also: `screen_host`").

### 8.4 Cookbook ("Recipes")

There is no cookbook today. Create a new top-level navigation section **Recipes** (`_data/navigation.yml`) with an index page `recipes.md` and one page per group, each recipe being: goal, complete YAML, what to check, variations, links.

`recipes-frames.md`:
1. A standard application frame with Back and title.
2. A machine status bar on every screen.
3. A screen without a frame (full-screen jog, splash).
4. A different frame for round panels and for wide displays.
5. A frame with a Home button that returns to the root with `replace`.
6. Moving the repeated header and footer of an existing package into a frame (before/after).
7. A frame toolbar that shows a context action only on some screens (`page.id` conditions).

`recipes-embedded.md`:
1. Settings with categories on the left and content on the right.
2. The same Settings that collapses to a list on small panels.
3. A wizard driven by Next/Previous.
4. A dashboard with two independent embedded panels.
5. A host that keeps only one child in memory (`retain: none`).
6. A child screen that works both standalone and embedded.
7. Choosing between `tabs`, `screen_host`, `visible_when` and `navigate`.
8. Reacting to a failed embedded load.

### 8.5 Other documents

- `README.md` features list; `CHANGELOG.md` `[Unreleased]` entries: Added (frames, outlet component, `screen_host`, `page` root, manifest `frame`), Changed (package validator and prefetcher walk frames and embedded targets), plus measured memory.
- `docs/screen-design-rules.md`: one short section "Frames and embedded screens" (Back stays outside scrolling lists; frame chrome must not hide the only Back path on round panels; focus order).
- `docs/emulator-guide.md`: how to screenshot a framed screen.
- `docs/adaptive-input.html` is historical; do not edit.
- `documentation/` (public): check whether it mirrors the manual; if so update the same pages (the global rule says `documentation/` is public, `docs/` internal; `docs/ui-manual` is the existing authoring manual, so verify before choosing, per the earlier gesture plan).
- Manual screenshots: add captures to `docs/ui-manual/shots` via the existing tool (`docs/ui-manual/tools/shots`), and diagrams via `scripts/generate_diagrams.py` (one for composition: frame + outlet + screen; one for scopes).

## 9. Verification

| Check | How |
|---|---|
| Registry | `bun run components:check`, `bun run test:components` |
| TypeScript core | Existing `packages/core/src/test` runner plus new tests numbered after the highest existing prefix (`202-...` is the latest seen) |
| Native core | `native/core/qualification` cases built and run through ni-build (`run.sh`, `check_native.sh`, `check_types.sh`); new cases `frame_cases.cpp`, `embed_cases.cpp` |
| Parity | `trace.cpp` vs TypeScript traces for every example in section 7 on three viewports (rectangular wide, narrow, round) |
| Conformance | New JSONL fixtures in `contracts/fixtures/` run by both cores |
| Browser | `docs/ui-manual/scripts/qualify-examples.ts`, `qualify-browser.ts`; headless screenshots at desktop and 390 px |
| Firmware | S3 emulator run with screenshots; heap/PSRAM before/after |
| Docs | Jekyll build of `docs/ui-manual`, link check, every YAML snippet loads (`qualify-examples.ts`) |
| Edge cases | Missing frame file, unlisted frame, id collision, frame with variants and screen without, embed child missing/invalid/slow, double selection race, host disposed while loading, child with timers, dialog from a child, Back from a child, round panel, 2.41-inch panel, encoder-only input, empty `items` |

State explicitly in the final report what was not verified (physical boards, power-cut behaviour, third-party hosts).

## 10. Risks and decided defaults

| Risk | Decision |
|---|---|
| Scope model touches core runtime keying (highest risk) | Task 0 spike first; land Task 12 behind unit tests; no host work before it passes |
| Round chord applied twice | Spike (3.4); parity trace on a round viewport is mandatory |
| Focus stops multiply on two-button panels | `initial_focus: content`; measure; recipe for collapsing sidebars |
| Memory on small boards | One resident child per host, `retain: none`, limits, measured deltas |
| Authors couple screens to their frame ids | `frame_` prefix convention and `frame_conflict` error |
| Embedded Back confusion | Back always acts on the whole screen stack; documented and in the recipes |
| Preview-only divergences | None permitted: if one core lags, label the feature "preview" everywhere (README, CHANGELOG, UI) until parity lands (per `CLAUDE.md`) |
| Over-engineering `master_detail` | Optional; Phase 2 completes without it |

Assumptions recorded: frames are chosen by path, not by screen category; embedded screens do not read parent state; no nested hosts in v1; `page` is read-only.

## 11. Task 0 addendum (fill in)

Spike run 2026-11-20 against the single C++ engine. Evidence is from `native/core/src` and `native/wasm/src`.

- **(a) `page` root.** Binding roots are a fixed allow-list in `bindings.cpp:9` (`root_allowed`: screen, session, machine, settings, network, live, capabilities, time) and resolved in `bindings.cpp:65-68` from `BindingSnapshot` (`internal.hpp:92`). Host roots arrive through `HostRootChanged` (`runtime.cpp:264`); `time` and `capabilities` are already core-supplied. **Decision:** add `page` as a core-owned root like `time`: a new `std::optional<PageInfo>`/object field on `BindingSnapshot` filled when the snapshot is built, added to `root_allowed`, rejected by `HostRootChanged` (it already fails for unknown roots).
- **(b) State, cache, triggers, input keying.** A session has ONE flat `Object state` (`ScreenSession`, `internal.hpp:136-142`); `screen.<key>` is a flat dotted lookup (`bindings.cpp:65`). Bindings are cached per node id (`BindingCache.entries`), timers per key, triggers per trigger key, drafts/text edits/scroll per node id. **Decision (simpler than separate stores): a scope is a key prefix on the one flat state object.** Composed child nodes carry a runtime-only `scope` string (the host id). Binding evaluation and `set_state`/timer/trigger keys for a node with a scope resolve `screen.k` to the flat key `<scope>.k`; child `state_defaults` are inserted prefixed; disposing a child erases the prefix. Ids are already prefixed `<host>.`, so node-keyed maps need no change. `clone_screen`-style copies copy the single `state` object, so scopes are copied for free.
- **(c) Round layout.** `layout.cpp:299` decides `chord` from the resolved root and viewport, and `place_round(measured, vp, ...)` works from the absolute viewport. A composed frame+screen tree is one root, so the chord applies once to the whole tree, exactly like a hand-written screen. No double application. Composition must therefore happen **before** `builder.resolve(*root)` (`layout.cpp:291-293`), by building a composed root `NodeDefinition` there.
- **(d) Caches.** `scene_cache` is keyed by interaction stamps and scene artifacts per session (`scene_cache.hpp`); `definition_cache.cpp` caches decoded definitions per path. A frame is a second definition looked up by its path; the composed root is rebuilt when the screen, the frame or a host selection changes. Frame must be part of the invalidation (new field on the session recording the frame revision).
- **(e) Wire.** Metadata crosses in `wasm/src/content_handlers.cpp:21` (`entry_screen`, ...) and `packages/contracts/src/content.ts:10`; start events in `runtime_wire.cpp:566`; screens are serialized by `screen_wire.cpp`. New manifest `frame`, screen `frame`, container `outlet`/`embed` must be added to `content_handlers.cpp`, `screen_wire.cpp` and the matching TypeScript types.
- **(f) Clone.** Covered by (b).
- **(g) Customization.** `screen_customization.cpp` addresses a node by `request.screen_id` + `request.node_id` in the authored JSON of that screen, so a frame node edit must be addressed with the frame's id; composed nodes need an origin tag (`frame` | `screen` | `embedded`) so the host UI can send the right `screen_id`.
- **TypeScript side.** `packages/core/src` has only `engine/*`, `frame_reader.ts`, `gesture_tester.ts`, `index.ts`; every TypeScript file named elsewhere in this plan is gone, so tasks that say "both cores" mean the C++ files above plus the wire/types files in (e).

---

## Appendix A — Where the existing screens could use these features

Read from the repository on 2026-11-20 (file counts from `examples/` and `demos/`; the analysis is structural, not a visual review).

### A.1 Frames

| Opportunity | Evidence | Effect of adopting |
|---|---|---|
| **Interface sets generator** (`examples/interface-sets/*`, 11 sets: cnc, lathe, laser, marlin, plotter, printer, prusa, smoothie-glcd, universal, universal-large, universal-small) | About 169-172 screen files per set (about 1,860 in total); 168-171 per set contain a `back` action. Every page is `root = column[header(icon + heading), content, footer(Back + Stop)]` built by `make_root` in `generate.py` (lines ~300-340), duplicated per file and per size variant. | One `frame.yaml` per set (with per-size variants) replaces the header/footer in each screen; the generator would emit only `content`. Estimated to remove roughly a third of each generated file and make a footer change a one-file edit. Pages that deliberately differ (`home`, which has no Back and has a sidebar on wide) would use `frame: <other>` or `none`. |
| **3D printer demo** (`demos/3d-printer/`, 36 files) | 34 of 36 contain the bottom navigation (Status, Print, Prepare, Tune, Settings) and Back/Home buttons, repeated across 3 or 4 size variants each (for example `motion.yaml` repeats it at lines 53-78, 132-159, 213-236); 252 "Back" buttons in total. | A frame with variants for the four sizes (`min_width` 1100/1800/3000 in `home.yaml`) holds `bottom_nav` and Back/Home once; each screen file shrinks to its content per size. Largest single-package saving. |
| **C6 compact demo** (`demos/c6-compact/`) | 5 files with the same pattern. | Not worth doing: the ESP32-C6 is no longer supported (`CLAUDE.md`); leave unchanged. |
| **Shared screens** (`examples/shared-screens/device-v1/responsive/`, `gestures-v1/`) | Settings-like screens (`wifi.yaml`, `interfaces.yaml`, `settings.yaml`, `favorites.yaml`, `brightness.yaml`) each carry their own Back control (7 of 8 gestures files, 2 of 2 device files). | They are shared by several packages; a frame supplied by each consuming package gives them a consistent Back without editing the shared files. Careful: shared files are version-pinned by manifest (`docs/shared-screen-libraries.md`), so removing Back from them is a versioned change. |
| **Component lab** (`examples/component-lab/`: `navdata.yaml`, `input.yaml`, `layout-display.yaml`, `navdata-2.yaml`) | Already uses `tabs`, `navigation_rail`, `app_bar`, `status_bar`, `toolbar` or `footer`. | Natural test bed for the frame examples; no conversion needed. |
| **Manual examples** (`docs/ui-manual/examples/navigation`, `settings`, `status`) | Small packages repeating Back. | Convert one (`navigation`) as the reference "before/after" for the migration page. |

### A.2 Embedded screens

| Opportunity | Evidence | Effect of adopting |
|---|---|---|
| **3D printer demo `settings.yaml`** | A 2-column grid of seven `navigate ... mode: replace` buttons: Choose interface, Special presses, Bed leveling, Motion settings, Extrusion settings, Wi-Fi, Display, Live data, About (lines 26-34). Each target is already a standalone screen (`wifi.yaml`, `display-settings.yaml`, `about.yaml`, `motion.yaml`, `extrusion.yaml`, `live-iss.yaml`, `leveling.yaml`). | The wide variants (1800 and 3000 px) become sidebar + `screen_host`; the narrow variants keep the list of navigate buttons. Same child files serve both. This is the closest match to the Settings-with-categories use case. |
| **3D printer demo `prepare.yaml`** | Menu to load, unload, preheat, filament, level, z-offset, mesh (all separate screens). | Same pattern as settings, on wide displays. |
| **Interface sets, generated `menu(...)` pages** | `generate.py` defines menu pages `settings`, `motion`, `tune`, `temperature`, `prepare`, `peripherals`, `stock`, `media`, `laser-setup`, `turning`, `configuration`, `advanced`, `main`, `control`, `info`: each is a list of `nav()` buttons to child pages. | On `universal-large` (and the wide variant of other sets) the menu becomes a rail with the selected child shown beside it. |
| **Interface sets, wide home variant** | `make_root(wide=True)` (generate.py ~310-313) already builds a 260 px sidebar with status meters and `nav('Job'/'Coordinates'/'Motion'/'Settings')` beside a task column; the buttons navigate away. | The task column becomes a `screen_host`, so choosing Job, Coordinates, Motion or Settings swaps the right pane and the status sidebar stays: the "persistent status + task workspace" design the generator comment describes ("simultaneous status + task workspace"). |
| **Gesture settings** (`examples/shared-screens/gestures-v1/settings.yaml`) | One long screen of sections (Special presses, Button and press, Assigned action, Destination screen YAML, Configured macro, Parent levels, Adjustment increment, Brightness presets) with `favorite-settings.yaml` and `brightness.yaml` as sibling screens. | Candidate for a left category list on wide panels; lowest priority, because the screen is built around one shared draft. |
| **Jobs / files flow** (`demos/3d-printer`: `files.yaml`, `file-details.yaml`; interface sets: `jobs`, `job-review`) | Master (file list) then detail (file info) as two screens in a push chain. | A master-detail layout on wide displays (list left, details right). Needs `page.embedded` handling for the detail screen's Back. |
| **Component lab and manual examples** | Use `tabs` with inline panels. | Keep `tabs` (inline content is the right tool); mention `screen_host` as the alternative when panels become files. |

### A.3 Not worth converting

- `tabs` with short inline panels (component lab), small packages (`hello`, `status`), and the ESP32-C6 compact demo.
- Screens that need full viewport control (jog, canvas/lab screens) would use `frame: none`.

### A.4 Suggested adoption order (after the features land)

1. `docs/ui-manual/examples/navigation` as the migration reference.
2. `demos/3d-printer` (frame with four size variants, then Settings and Prepare hosts).
3. `generate.py` change to emit a frame per set and content-only screens; regenerate one set (for example `prusa`), run the corpus qualification (`native/core/qualification/interface_corpus.sh`) and compare screenshots before regenerating the other ten.
4. Wide home sidebar to `screen_host`.
