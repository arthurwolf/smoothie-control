# Configurable button gestures and contextual customization — implementation plan

> **For agentic workers:** Use `superpowers:executing-plans` to implement this plan task by task. Follow applicable repository instructions and authorization boundaries. Independent workers are optional only when permitted; do not require an additional design approval. This file is the combined feature specification and implementation plan.

**Status:** Implementation in progress (2026-10-23). Recognizers, configuration contracts, isolated browser preferences and initial navigation semantics exist; end-user integration and acceptance remain incomplete.

**Goal:** Add configurable long, double and triple presses to important controls, with useful navigation defaults, YAML contextual/favorites/help screens, and persistent customization of the actual screen YAML.

**Architecture:** Keep gesture recognition deterministic and separate from action execution. Both TypeScript and native C++ cores consume equivalent semantic actions and render the same authored content through the existing engine. Hosts own physical input, storage and machine access; screen components own presentation and interaction, not persistence logic.

**Tech stack:** Existing TypeScript/Bun/browser/Vue infrastructure, native C++ core, ESP32 platform and YAML content/contracts. Use installed dependencies and current project tooling; do not introduce a second layout engine.

**Spec:** The requirements and explicit design decisions in this document are the self-contained specification; no chat scrollback is needed.

## 1. Scope and authorization

- This handoff requests implementation when invoked through the accompanying `/goal`; preparing this file itself authorizes documentation only.
- The feature implementation request supersedes the old documentation-only product restriction for this feature alone. It does not authorize unrelated research or product work.
- Respect main-checkout write and Git permissions. The accompanying command explicitly authorizes feature-local source, tests, content and documentation edits in this checkout. It does not authorize Git mutations, creating worktrees, merging, pushing, installation, flashing, restarting pre-existing services, external messages or real machine actuation. Follow applicable process-custody rules.
- Preserve other agents' changes, especially firmware input/composition and research files. Inspect immediately before edits and coordinate only material overlaps. Do not rewrite the research corpus.
- Implement browser and ESP32/native behavior, including contracts and examples. A browser-only demonstration is insufficient. Build using the required remote ni-build route; repair failed routes rather than bypass compilation restrictions.
- Perform runtime tests on isolated browser/emulator instances and disposable content. Physical verification without authorization or available hardware remains explicitly unverified; it must not be represented as emulator proof.
- Track execution in `docs/TODO.md` with exactly one in-progress task. Read only relevant ranges of shared working documents. Update the appropriate changelog fragment or `[Unreleased]` entry for user-visible implementation changes.
- Keep internal implementation records under `docs/`. Update the actual maintained authoring manual and public `documentation/` where applicable; verify whether `docs/ui-manual/` is the current manual source before choosing documentation targets. Never silently relocate established documentation.

## 2. Required gesture coverage and defaults

Inventory all supported schemes, physical button capabilities, browser simulations and input routes before editing. At minimum cover two-button, wheel/encoder and arrow-key schemes, with and without a dedicated Back button, plus touch contextual access. Important buttons include the two main two-button controls and Select/Enter, Back and relevant navigation controls elsewhere. Preserve single-click and directional repeat behavior.

### Two-button defaults

| Gesture | Action |
|---|---|
| Enter long | Contextual menu for the focused item |
| Enter double | History Back |
| Next long | Home |
| Next double | Parent towards root, one level |
| Enter triple | Special-press help |
| Next triple | Special-press help |

### Wheel/arrow defaults with a dedicated Back button

| Gesture | Action |
|---|---|
| Enter long | Contextual menu for the focused item |
| Enter double | Switch between the two most recent ordinary screens |
| Back long | Home |
| Back double | Parent towards root, one level |
| Enter triple | Special-press help |
| Back triple | Special-press help |
| Back single | History Back |

Without dedicated Back, apply the two-button pattern to Enter and the designated Next/forward button. If hardware cannot supply a required gesture, state that capability and provide an accessible alternative; do not claim a missing physical button exists. Additional important buttons are configurable; leave unneeded extra bindings unassigned. Defaults must not reinterpret ordinary arrow/wheel movement.

Button chords, modifier sequences, press-and-turn, extra-long holds and four-click sequences were discussed as possibilities, not selected requirements. Do not implement them as part of this feature. Existing hold-to-repeat remains supported and must arbitrate correctly with long press.

## 3. Configurable action catalogue

Use stable action identifiers, typed parameters, runtime validation, localized/display labels and availability reasons. Offer these actions in binding settings where applicable:

- Home, resolving the active interface's entry screen.
- Parent towards root with configurable positive level count; default one.
- History Back, traversing actual visited ordinary screens.
- Previous-screen switch, repeatedly alternating the two most recent ordinary screens.
- Open chosen screen/bookmark, including a validated destination picker.
- Open favorites; open contextual menu; show item help; show special-press help.
- Fine/coarse adjustment toggle and configurable increment where supported.
- Reset to authored default and revert edit-session changes as distinct operations where meaningful.
- Jump to first/last entry in the active list or focus group.
- Open machine controls, as a screen/menu rather than immediate actuation.
- Cycle configured brightness presets or open brightness adjustment.
- Run a configured macro, preserving existing confirmations, permissions and machine-state restrictions.
- No action.

Do not add theme cycling or a hidden navigation/edit-mode toggle. Entering an input visibly begins editing; leaving it returns to navigation.

Navigation semantics must be distinct. Parent uses authored hierarchy or an explicit hierarchy context, not arbitrary chronological history. For screens with multiple possible parents or no declared hierarchy, expose a deterministic, documented context or an unavailable action; never guess a parent from an arbitrary graph edge. Home/root and exhausted history have safe, explained behavior. Transient contextual/help/favorites overlays must not pollute history or previous-screen switching. Closing restores originating focus and scroll, including after a content refresh.

## 4. Recognition and Settings behavior

- Recognize debounced down/up transitions using monotonic time. One physical sequence produces exactly one semantic gesture/action. Triple must not first execute single or double; long must not later produce a release-click.
- Do not implement double/triple by executing single early and attempting to undo machine or navigation effects. Defer ambiguous activation until the recognition window settles. Immediate press feedback is separate from action execution.
- Proposed starting defaults: long threshold 650 ms; maximum inter-click gap 300 ms. These are implementation assumptions, not measured ergonomic results. Expose validated accessibility-friendly timing controls and adjust from measured testing if needed, recording the decision.
- Define threshold boundaries, release/gap semantics, maximum pending state and behavior after more than three clicks. Use bounded state, cancellation and deterministic timers. Do not leave pending events attached to a newly focused item after navigation, scheme change, device disconnect, blur or disposal.
- Prevent keyboard OS autorepeat, switch bounce, duplicate synthetic events and touch-to-mouse compatibility events from becoming extra clicks. A long touch canceled by drag/scroll must not open a menu or activate the item.
- Long press fires once. Directional repeat has explicit precedence: existing repeat must remain useful and may not trigger a new dangerous long action. Test any configurable overlap; disable impossible combinations with an explanation rather than guessing.
- Settings allow per-scheme/per-important-button bindings, action parameters, timing, reset-to-defaults and a gesture test surface that displays recognition without executing bound commands. Show physical button names, not only internal role identifiers.
- Restore validated preferences on startup. Migrate existing appearance/settings records without resetting unrelated fields. Toggles/selects save immediately and numeric/text edits follow existing debounce conventions, with saving/error states and authoritative readback.
- Effective bindings may depend on interaction context only when visible and documented. Do not silently replace user bindings during number editing. The help screen must show the bindings effective in the originating context.

## 5. YAML contextual menu

Create an ordinary editable YAML screen, rendered with normal reusable components and existing adaptive layout. It receives an explicit, bounded invocation context identifying origin screen, focused component, applicable capabilities and allowed action descriptors. A service supplies validated entries; YAML controls layout, ordering, grouping and presentation. Do not place a hardcoded HTML or firmware menu beside the shared engine.

- Enter-long opens the focused component's context. Touch-long opens the touched component's context; noninteractive/empty areas can provide screen-level context. Ordinary touch interactions remain intact.
- Include item help, reset/revert, fine/coarse/increment settings for suitable inputs, reorder for suitable collections and configurable macro entries. Unsupported actions have deliberate hidden/disabled behavior and readable reasons where helpful.
- Include machine controls near the bottom by default. Opening controls never performs a machine command by itself.
- Close/Back is obvious and works through touch and every key scheme. Restore focus/scroll and validate that the origin still exists if content changed.
- Macros inserted through configuration use the existing action and safety pipeline. Labels and parameters are validated; configuration does not gain authority to bypass host permissions.

## 6. Favorites YAML and configurable components

Create an ordinary favorites YAML screen with a reusable configurable-button and/or configurable-button-list component. A component obtains entries from validated configuration; the host must not persist data from inside a renderer.

Support add/remove/reorder, editable labels and targets, screen bookmarks and permitted macros, empty state, missing destinations, bounded entry counts and stable entry identifiers. Persist favorites separately from their presentation template. Expose Settings access even if no gesture opens favorites. Preserve return focus/scroll and provide documented examples of styling and reusing the component.

## 7. Editing actual screen YAML

Reorder and remembered input increments must update the actual active editable YAML document, not merely a separate preference overlay. On ESP32 this means the actual content file on the storage volume; in the browser, update the authoritative stored content bytes and provide a documented export/readback route. Browser IndexedDB changes must not be described as writing an arbitrary host filesystem file.

Introduce a narrow content-edit service with stable screen/component identifiers, revision/precondition checks, validation, storage adapter and commit outcome. Preserve comments, formatting where practical, unknown fields and unrelated sections. Re-read current bytes before committing. Do not serialize an old in-memory document over another agent/user edit.

Reordering mode must:

1. Offer a contextual Reorder entry for eligible lists of buttons/links/entries.
2. Visibly pick up an entry, show its original location and insertion position, move it by touch or the active key scheme, then place it.
3. Preserve meaningful group boundaries unless the authored schema explicitly allows crossing them.
4. Offer Save and Cancel; Cancel leaves source bytes unchanged.
5. Save the complete order to the actual YAML sequence, then refresh the displayed in-memory screen without losing useful focus/scroll.

An input's contextual adjustment preference changes its actual YAML fields. Save increment/mode, never an incidental live machine value as a new authored default. Define reset-to-authored-default versus reset-customization semantics explicitly; do not promise an original value that was overwritten without retaining its provenance.

Writes must use atomic replacement or the existing journal/transaction mechanism, with startup recovery appropriate to the storage medium. Validate before activation, handle absent/read-only/full/busy storage, preserve the last valid document and show actionable errors. Saved status requires authoritative readback, including reload/restart tests. Update in-memory projections only through a coherent committed revision; an unsaved preview, if provided, must be visibly marked.

Package hashes/manifests/signatures must remain coherent. Trace current activation/integrity rules first. If installed packages are immutable, introduce an explicitly editable working revision and activate its actual edited YAML through the normal validated transaction. Do not secretly bypass integrity checks, mutate signed originals, or substitute a preferences-only overlay for the requested file edits. Keep edits confined to the selected screen and explicitly associated metadata.

## 8. Special-press help and animation

Triple clicking either main button opens the same help screen. It must also be accessible from Settings, because triple click is not self-discovering. Provide a subtle first-use/settings hint without obstructing normal operation.

Use an ordinary YAML screen with data from the effective binding registry: the four configured main extras, both triple-help bindings and all additional configured gestures. Show each physical button's name, press name, action label and parameters/destination. Never maintain a second manually authored mapping table.

When an entry is focused, animate how to perform it and show an illustrative preview of the outcome: long-press progress ring, distinct repeated click pulses and a small navigation/context-menu demonstration. Touch selection selects the demonstration. Demonstrations never execute real bound actions or machine commands. Reflect actual scheme button shapes/labels where known.

Use supported SVG/engine animation primitives on both hosts. If native SVG support is limited, implement equivalent shared animated primitives rather than silently substituting browser-only animation. Respect reduced motion; static diagrams must remain understandable. Stop animation/timers on close, avoid flashing and bound memory/frame work on ESP32.

## 9. Implementation sequence and verification tasks

Each task follows reproduce/write failing tests, run them, implement, rerun and record evidence. Use current package scripts and documented remote build commands; do not invent unverified command flags. No commits unless separately authorized by applicable Git rules.

### Task 1 — Confirm integration points and contracts

- [ ] Inventory current input schemes, physical capabilities, browser simulation, YAML action/component schemas, navigation state, storage integrity, renderer animation and settings migration routes.
- [ ] Record exact production/test file ownership in `docs/TODO.md`; use the repository-mandated read-only delegator for cross-file questions. Verify cited locations before relying on them.
- [ ] Define mirrored gesture/binding/action/context/configurable-entry/content-edit contracts and limits. Add schema compatibility and invalid-parameter tests before production changes.

### Task 2 — Deterministic recognizer and host input

- [ ] Add shared trace fixtures for press/release timestamps and expected gestures, including threshold boundaries, single/double/triple/long, bounce, repeat, cancellation, excessive clicks and independent buttons.
- [ ] Implement matching TypeScript/native recognizers and host adapters, keeping raw events distinct from semantic actions. Expose opt-in diagnostics showing detected gesture, binding and cancellation reason without credentials.
- [ ] Verify traces match on both cores and existing single-input behavior remains functional; prove no early single/double side effects during triple recognition.

### Task 3 — Binding persistence and navigation actions

- [ ] Implement catalogue, default tables, parameters, availability and settings migration/load/save on browser and device routes.
- [ ] Implement distinct history/parent/previous/Home behavior and other listed actions through existing services. Test branching visits, cycles, root, missing screens, overlays and package/content changes.
- [ ] Add Settings editor and non-actuating gesture tester; verify save, reload and defaults reset without erasing appearance or unrelated preferences.

### Task 4 — Contextual menu and favorites

- [ ] Extend shared contracts/core/component registries only where needed; regenerate derived schemas/projections through existing tooling.
- [ ] Add authored contextual/favorites YAML, reusable configurable entry components, context service, configurable macros and empty/error states.
- [ ] Verify key/touch parity, long-touch drag cancellation, capability filtering, bottom machine-controls placement and exact focus/scroll return.

### Task 5 — Safe YAML editing and reorder interface

- [ ] Implement the content-edit transaction and browser/ESP32 storage adapters around actual authored documents and package-integrity rules.
- [ ] Add reorder interaction and remembered increment settings with committed in-memory refresh.
- [ ] Verify actual file/stored-byte differences and reload readback; inject conflicting edits, invalid YAML, duplicate/missing identifiers, read-only/full/absent storage and interrupted writes. Last valid content survives; Cancel writes nothing; unrelated text is preserved.

### Task 6 — Animated gesture help

- [ ] Add YAML help template, registry-backed entries, real scheme labels and focused demonstration assets/components.
- [ ] Verify changing a binding updates help, all configured gestures appear, triple only opens help, reduced motion works and previews cannot dispatch machine actions.
- [ ] Verify native rendering and timer cleanup rather than accepting browser animation as device proof.

### Task 7 — Integrated qualification and documentation

- [ ] Run relevant existing browser/core/schema tests and new deterministic suites. Existing script names include `bun run test:browser`, `bun run test:components` and `bun run components:check`; confirm current scripts before use. Use documented ni-build routes for native/firmware compilation and required build/check stages.
- [ ] Verify behavior and geometry parity, including new component fields, with the project's TypeScript/native trace mechanism. Existing tests and affected consumers must pass; report exact counts and remote receipts in the implementation report.
- [ ] Exercise desktop, 390 CSS-pixel mobile, small rectangular and 360-by-360 round layouts through the actual engine, in light and dark themes. Inspect text, clipping, focus, reorder visuals, animations, touch and key interaction; check browser console and resource failures.
- [ ] Run isolated emulator/device-equivalent navigation traces and storage restart tests. Distinguish emulator, target compilation and physical-panel qualification. Do not flash or disturb boards without separate authorization and custody.
- [ ] Document action identifiers/parameters, all defaults, gesture timing/latency, unavailable actions, examples, editable YAML sources, migration, recovery, package integrity, favorites/context customization, animation limits and accessibility. Add changelog entry.

## 10. Review focus

1. Triple recognition or a long release must never trigger an earlier navigation or machine command: covered by Tasks 2, 3 and 6.
2. SD absence, failed writes or power loss must not report success or corrupt working YAML: covered by Task 5 and restart tests in Task 7.
3. Dynamic lists, concurrent edits and duplicate identifiers must not rewrite the wrong component: covered by Task 5.
4. Context overlays, screen changes and disconnected inputs must not retain stale focus, history or pending gestures: covered by Tasks 2–4.
5. Small/round screens and native animation limits must not leave help, Save/Cancel or reorder controls inaccessible: covered by Tasks 5–7.

## 11. Definition of done

- [ ] All required schemes/important-button routes are inventoried; required long/double/triple recognition and exact defaults above work on both runtime implementations.
- [ ] Settings can configure valid actions, destinations, macros and timings, restore defaults and test recognition. Persistence survives reload/restart without resetting unrelated settings.
- [ ] Single/double/triple/long are mutually exclusive per recognized sequence; repeat, bounce, cancellation and context transitions have tested behavior and measured latency.
- [ ] History Back, parent/multiple-level navigation, previous-screen switching and Home are demonstrably distinct and predictable.
- [ ] Contextual menu, favorites and special-press help are real editable YAML screens, not hardcoded host UI. Configurable entry components are reusable and documented.
- [ ] Contextual input/reset/help/reorder/macro actions and default near-bottom machine controls work only when applicable, with correct close/focus behavior.
- [ ] Reordering and remembered increments modify the actual authoritative screen YAML/stored bytes, preserve unrelated content, satisfy package-integrity rules, update memory and survive readback/restart. Failure, conflict and cancellation paths preserve valid data.
- [ ] Triple on either main button opens accurate, registry-derived help for the active scheme/context. Focused entries animate gesture plus illustrative result on both hosts; reduced-motion and timer cleanup work; previews perform no real actions.
- [ ] Relevant regressions, schema generation, TypeScript/native parity and remote native/firmware builds pass, with recorded results. Real rendered interaction checks pass on desktop/mobile/round/small surfaces in light and dark themes.
- [ ] Manuals/examples/changelog and execution checklist are updated. Existing appearance, navigation, input, package integrity and machine safety behavior remain intact except for explicitly documented changes.
- [ ] Final report names changed files, assumptions, commands/results and verification limits. Edited, tested, compiled, physically verified, installed and deployed are reported separately. Any unavailable physical acceptance is explicitly unverified with the nearest achieved emulator equivalent; no silent claim of full hardware completion.
- [ ] No unrelated research edits, unauthorized Git mutations, publishing, installation, flashing, process restarts, paid inference or real machine actuation occurred.

## Execution evidence (2026-10-23)

- Native recognizer RED: remote receipt `b4fe9692971645f1b78372dc84fc1955` failed for the intentionally missing recognizer header. GREEN: receipt `827ed110ea9b4a5d90fe0c67af46cbbe` compiled and ran seven focused native cases, all passed; remote cleanup verified. This is host-native execution, not ESP32 firmware or physical-panel verification.
- Added twelve literal shared gesture fixtures covering click-window boundaries, long deadlines, repeats, cancellation, independent roles and suppression after triple. Browser corpus passes; integrated remote native corpus and existing regressions are running.
- Browser recognition/preferences: 28 tests, 71 assertions passed, including scheme isolation, close/reopen readback and protection of corrupt/future records. Existing appearance settings remain separately stored.
- Browser control adapter: 24 existing/new tests passed, preserving the existing two-button Back chord, multi-source holds and ordinary directional repeat. Extra gestures are opt-in until the complete application/UI integration is qualified.
- Initial browser navigation: 16 tests/51 assertions passed across new navigation tests and existing runtime transactions. Parent requires explicit `smoothie:navigation.parent` metadata and does not infer ancestry from visited edges or directories. Native mirror and integration tests authored; remote checks pending.
- Assumed 650 ms hold / 300 ms inter-click window as specified starting defaults. No ergonomic/physical validation is claimed. No Git mutations, deployment, service restart, board access or machine actuation performed.
