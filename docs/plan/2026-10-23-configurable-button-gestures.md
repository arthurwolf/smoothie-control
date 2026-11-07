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
- 2026-10-26 firmware input host regression: `firmware/tests/host/run.sh inputs` passed through ni-build (job `b8d3f0b783bb4482b9222c61adf077a7`, receipt exit 0). This verifies isolated host regression tests only; target firmware compilation and physical-panel interaction remain separate acceptance stages.
- 2026-10-26 firmware interface host regression: `firmware/tests/host/run.sh interfaces` passed through ni-build (job `96a1e49c53694719b45490c1b60b3b70`, receipt exit 0). The suite verifies host-side interface discovery, admission and revision-store behavior; it does not establish device behavior.
- 2026-10-26 ESP32-C6 target compilation passed through ni-build (job `40d8e20ffbc24493a87abca3a8fa62e7`, receipt exit 0). The target image was 5,019,040 bytes (SHA256 `7ae467a72e4e378e206b2d5a752317c85d662aa1b6ff8a5326cff4d976370e4c`); this is compilation evidence only, with no flash or physical interaction.

- 2026-10-26 qualification recovery: the static draw-label cache regression failed before correction (receipt `d58fe4cf1e7646f9a4550d1b3d55ed4a`) and all 38 cache cases pass afterward (`a209013ba0ca4922a0d6c0dd8cd92c0b`). That run also passes 1751 TypeScript tests/5284 assertions; native help animation acceptance remains open because its assertion sampled a text primitive rather than the progress bar. The assertion now selects the actual rectangular hold bar; the complete host retry also links the previously omitted customization and manifest cases. Browser platform354/141160 assertions pass (`ed8a72cf17544da5a36f373879a69d7f`); schema checks from that attempt were invalidated by omitted generated manual inputs and are rerunning with those inputs included. Emulator cleanup double-close RED (`2170dbb0369c4a5aaa9b022d040a3af2`) reproduces EBADF; idempotent cleanup GREEN (`105117ad0917450891ccbde775341220`) passes all13 host-client tests. Current-source full-app emulation remains pending. No physical qualification or deployment is claimed.

- 2026-10-26 device settings continuation: typed profile/favorites persistence RED fails at the missing save overloads (`e8d82b913f274213b5fbf4ba9d87d712`); validated encoders and typed save adapters pass save/reopen and invalid-write protection (820281c15c6247a29086c0ffb580e168: settings125, network173, settings-store173, online200, revision-store311; remote cleanup verified). Native non-actuating tester RED fails at the missing observer (`0c4708afe6144998a57aa0a17daa56b6`), then GREEN passes firmware inputs334 and button67 checks with sanitizers (`112c4b2988004be78324e42769646b19`, remote cleanup verified). Entry/exit cancel pending presses; observed single/long/triple presses dispatch no commands, and normal activation returns after exit. This is host execution; the device editor/tester screen integration and physical acceptance remain open.

- 2026-10-27 device editor continuation: validated selection/edit/save model passes settings146 plus network173/settings-store173/online200/revision-store311 (`92e33428151f4d21961985a706b47577`); inert view derived from shared help rows passes settings153 (`951afe9e86e9483b811370a7a07131a3`). Authored settings template tests3 pass after publishing list selection before change handlers (`e4477b8aeb2247a3a87d1b63c5789833`); that broad run passes1751 but four cross-language tests fail because the runner omitted their native executable. Native selection reproduces the same missing effect (`7783b3bea11d434488dbe77fa845e6d9`); both cores now publish the draft before change actions. Full native qualification is running; these results do not establish firmware screen integration.

### Native editor integration decisions (implementation pending)

Use `Application`'s existing scheduler-owned settings workflow in `firmware/main/host_services.cpp`, the validated `GesturePreferenceEditor`, and typed `GesturePreferences` storage adapters. The authored `shared/gestures-v1/settings.yaml` screen consumes `settings.gestures` and sends `gestures.*` commands through normal `set_setting` effects. Keep persistence in the storage worker; publish authoritative readback and update the recognizer on the scheduler only after a successful save. Debounce numeric/text drafts by 600 ms, preserve other profile fields, and reject further mutations while one save is committing rather than creating an unbounded queue. Validate screen/macro availability at the application boundary in addition to codec validation.

The device tester should capture one complete gesture without dispatching it, show its result, then restore ordinary navigation with Test again and Back controls. End observation after the input poll returns, never by destroying the callback from inside itself. Entering/leaving the tester, changing screen or changing profile cancels pending recognition. Do not introduce a reserved exit chord or press-and-turn behavior. Register new authored screens and refresh package hashes only with their host bridge integrated; an unregistered template is not device acceptance.

- 2026-10-27 device action staging passes settings171 with sanitizer-enabled host execution (`aade207566ac42809ac0d51418b9300c`, exit 0, verified cleanup). Incomplete screen/macro parameters are visible inert drafts and cannot replace stored bindings. A separate save workflow regression reproduces the missing bounded commit coordinator (`b2df25d5f6d84bc3903135daf51aee5b`); its green run is pending. The scheduler-owned firmware bridge is now authored in `firmware/main/gesture_settings.cpp`, using typed worker saves, readback, debounced drafts and a one-gesture non-actuating tester. Target compilation and package/screen integration remain unverified; this is not deployed or physical-panel evidence.

- 2026-10-27 bounded save coordination passes all191 settings checks (`71e6258815184a278915ace1524187cf`, sanitizer host run). Conditional parameter UI RED reproduces the missing destination field (`cde6a1e4086d4cbb97f853ed9b1d3348`, 3 pass/1 fail); authored conditional fields are now under qualification. All twelve first-party package inventories include the Settings template; all42 Settings variants have a Special presses link, with generator sources updated without regenerating unrelated content. The firmware emulator Wi-Fi recipe now accounts for the added focus target. Package/runtime rendering and the current target build are still acceptance gates.

- Parameter-screen diagnosis identified an invalid authored numeric maximum above the shared node decoder bound (`3428e8ff362c4e64b9abce01f8ea764e`). Removed the widget maximum; the unchanged action validator retains the allowed increment domain. Native reduced-motion persistence RED fails at the missing typed setting (`8a2e3a8f6e734edb951099bd7bb42309`); a boolean setting and shared YAML animation preference are now under qualification. Package hashes were refreshed for both edited utility templates.

Device editor follow-up (2026-10-27): conditional action parameter YAML passes four tests / 22 assertions (receipt 3ef92309856b45289e2914de2b006318). Native reduced-motion settings save/reload and existing settings regressions pass 185 checks (8e78ebe7a7eb46fba7b4f0a80b2ca9d0). Favorites model RED confirms missing class (750c3660df3149bc90d988175f299017), and template RED confirms missing authored screen (3232dab23fc74f41b08669638a87700a). Both implementations are now authored with GREEN qualification pending; device host integration, destination validation and rendered acceptance remain open.

Favorites progress: 239 sanitizer-enabled settings checks pass (629499536f5a4f49b62a07c355688f6d), including stable IDs, invalid drafts, removal and generation-guarded saves. The real Favorites editor YAML passes two interaction tests / 13 assertions (d16321cff66b4f92a23c434e35241a61). A follow-up regression covers coalesced edits to a new draft, and another covers manifest refresh retaining both device editors. The native Favorites settings-service bridge is authored but not yet target-compiled or emulated.

Follow-up RED evidence: new-Favorite coalescing failed at `coalesced.ok` (ca4750a5b0a1491a81d72c1628ba09f9). Drafts now recognize only their own last staged entry, rejecting identity collisions. Manifest refresh failed because its inventory omitted settings.yaml (e3757faa82434565a38b09cb4419683e); both editor templates are now registered in the nine-screen inventory, all twelve manifests refreshed. GREEN checks pending. Native Favorites storage-worker integration is authored with saved readback before metadata publication; target/emulator qualification remains open.

Integrated evidence (2026-10-27): shared sanitizer/native qualification and TypeScript cross-language traces pass (394abfe8a655436e84a5db089b32c97f): TypeScript1755 / 5300 assertions, native runtime33 and component parity666, with all named native suites passing. This snapshot predates the later Favorites settings service. Initial gesture-settings firmware target passes compilation and17 SDK tests (e20a73e30c2247bb9133904c10f90fbb), cleanup verified; image5164464 bytes, SHA256265f6fc174bfe0aebf77c7d7468b903085384f97871c6488fb25b19b9ac7856d. Manifest-refresh regression passes4 tests (756e67a398dd413eb143820ac89f7bb8). Broad older host regression failed at display refresh assertion `present_renders_at_once_but_recovery_waits_for_tick` (44e812e36f664d81960915b33f8f2aca); diagnosis underway, no gate waived. No firmware installed or physical acceptance claimed.

New-Favorite coalescing and identity-collision protection pass243 sanitizer settings checks; manifest updater4 tests also pass in the same receipt (9726368ee09c4836b75f886f072003b4). Display-gate diagnosis verified the intentional current Renderer::present staging contract in present.cpp and tick-driven refresh in panel.cpp; the stale inline-render regression now requires no premature paint, exactly one coalesced tick paint, and no extra idle paint. Production rendering was preserved; the focused display suite is under qualification.


Device picker continuation (2026-10-27): native catalogue RED confirms the missing module (01bf105a61084b35ba5866d5ef82103c). The implementation decodes screens and uses the execution action decoder to reject invalid macro definitions; native GREEN is running. Authored destination/macro selection RED reproduces missing lists (ccb84e0d4f764734a0f915d82e573793: six pass/two fail); GREEN passes all eight editor tests / 51 assertions (dfca3128f7c046d9a7e1045a7a8dac7e), with no navigation or machine effects from choosing a target. The scheduler bridge now loads four manifest-pinned YAML files per storage batch, verifies their bytes/digests, ignores stale-revision completions and stages only available changed targets. All twelve package manifests were refreshed. Current ESP32-S3 compilation is running; no installation or physical verification is implied. The display regression independently passes162 display and210 pure-render checks (3e6c7e312def4022a2d3b8f48f424522), preserving staged/coalesced rendering.

Device editor review fixes (2026-10-27): direct parameter editing now starts from the selected persisted binding, and Favorite candidate validation remains pure until an accepted save is staged. Regression RED confirms the missing explicit acceptance/current-profile APIs (4bf6e01f5ccb4f8599541c3608da4026); GREEN passes260 sanitizer settings checks plus4 manifest checks (54842f8d35a8437ab9b04b0151593c04), with verified remote cleanup. Additional physical Previous/arrow button gesture coverage is under test; repeating navigation retains precedence. Target and rendered device acceptance remain open.

Package destination catalogue passes15 sanitizer host checks and4 manifest checks (ebba4f009e6745499a171e25e56d6558). ESP32-S3 device preference integration compiles with verified dispatcher cleanup (9db81bef568f43e989d2f6bcc403649b): image5205008 bytes, SHA256844c1bfa6a33a322a6cffc136c558337f239e651e3c062d523784f8f206e29c3. This snapshot predates the later editor review and physical capability fixes. Browser qualification passes type checking, production build, authored help5/24 assertions, stored YAML edits6/36, contextual actions7/33, pointer input16/27, source listing1/2 and31 live interaction checks (c2a00d6da2fc47cd9cb29e6f41d6e535). Screenshots inspected for mobile destination selection, round dark help/context and compact light help; compact content requires scrolling. Reorder visuals and native editor rendering remain open. No deployment or physical acceptance is claimed.

Preserved verification checkpoint before current qualification: Latest verified: TypeScript1751/5284 assertions and native scene-cache38 pass (a209013ba0ca4922a0d6c0dd8cd92c0b); browser354/141160 pass (ed8a72cf17544da5a36f373879a69d7f). Native tester input isolation334/hold67 pass (112c4b2988004be78324e42769646b19); typed gesture/favorites save-reopen and invalid-write protection pass (820281c15c6247a29086c0ffb580e168: settings125, network173, settings-store173, online200, revision-store311). Physical Back capability defaults pass inputs350/hold67 (4a1c2d0f7cb24ca1b9e10374bbbf44de); forward repeat passes inputs359/hold67 (407064adebfc44378922ee249406a319), and help capability passes native32/TypeScript5 (d1f822b99bfd48f4937c65fe690d3928). Schema contracts116/1290 pass; generated manual regenerated/read back (0f9a6021f43648d39e9a6f85da36e82d). Emulator input/frame synchronization18 tests pass (11d72c2ca8f64806a2a089eb4962bfe4); Device editor validation/persistence model passes settings146 (92e33428151f4d21961985a706b47577); shared help-derived editor view passes settings153 (951afe9e86e9483b811370a7a07131a3); staged action parameters pass settings171 (aade207566ac42809ac0d51418b9300c). Save coordinator191 checks pass (71e6258815184a278915ace1524187cf). Favorites draft/removal/shared save model passes239 checks (629499536f5a4f49b62a07c355688f6d), Favorites YAML2/13 passes (d16321cff66b4f92a23c434e35241a61), parameter YAML4/22 and motion persistence185 pass. Coalesced new drafts243 and manifest refresh4 pass (9726368ee09c4836b75f886f072003b4). Device picker YAML8/51 passes (dfca3128f7c046d9a7e1045a7a8dac7e); native catalogue/current target qualification is running. Firmware editor/tester bridge and twelve package links are authored; target compilation, full-app rerun and final rendering remain open.

Attached-button continuation: Previous/arrow special presses reproduce missing dispatch (c98defa8b36b4a75b5c6d8aaf70d4faf). Capability API/editor RED receipts8bcb412ee2d54f498340e6e6eb706b5d and8555804845ae4209814e1464945b450e confirm missing physical inventory. Frozen-input GREEN passes settings276, input413 and hold67 sanitizer checks (9196d3f7e4ac478e96e2ad43e724ca06), cleanup verified. Unconfigured arrows remain immediate; explicitly configured non-repeating directions preserve their own single action. Repeat-reserved/missing controls reject edits with reasons while retaining saved profiles. YAML disabling RED reproduces an enabled reserved action (34602b191a8c4f8982b025a7eb0bd9c4:8pass/1fail); authored availability status/guards and all twelve package hashes are now updated, GREEN pending. The first UI fixture omitted its light theme; repaired before behavioral RED. An input run rejected a changing source snapshot before execution (1a15a81d6cb647efb9966a95c436bf19); subsequent checks use frozen inputs.

Capability-aware authored screens GREEN: all9 device gesture/Favorites tests pass with58 assertions (2f6c776820a64f82ac89c1366b0e1b49), dispatcher exit0 and cleanup verified. Reserved-repeat controls remain selectable for explanation, while binding editing is disabled and timing/reset/test access remains available. Debug-helper cancellation hypothesis was ruled out: accepted button-up clears the debug protocol held mask before enable0, so disable does not cancel a released pending sequence. Production cancellation behavior remains unchanged. Current integrated host and S3 compilation now use one frozen source snapshot; emulator and reorder visual qualification remain open.

Preserved initial integration checkpoint: shared contracts, input inventory and recognizer parity. Native navigation/shared regressions and 1715 TypeScript tests pass (receipt 951f204cfce64787be9763971d81cb66); firmware host inputs311/hold67 pass (32fb690693534c02ba8a25d8adb23350). Firmware gesture preferences68, network173, settings store173, online195 and revision store205 pass remotely (636199ecd2bf415c8d13321200e44af0, cleanup verified). Authored YAML gesture actions/tester6 tests pass locally; remote strict core types pass (d1ad9ae853a541a8a4a14b27b37ce7d9). Authored actions pass native sanitizer/parity (0f879db6c0424662ba718ac3097b54da): runtime22, component660 and TypeScript1719. The 2026-10-25 S3 trace showed raw press/release without navigation; source timing analysis traced this to scheduler polls advancing the recognizer clock during debounce. The clock guard and 2 ms-poll regression pass the remote firmware input suite (318 checks; ni-build job 673417ee3bff41079864ba8c09e5222d); host composition, user-facing settings qualification and native content edits remain.

Current input inventory: the shared ControlScheme union/enum contains none (touch/pointer), encoder (wheel), cross (arrow keys) and two_button; browser Controls.vue exposes exactly those four. Enter, Back, Next, Previous and four direction roles have configurable extra presses; actual native button inventory comes from attached configuration, with hold-repeat reservation reported explicitly. Dedicated Back presence selects the shared default table; no-Back encoder/cross use the Enter/Next pattern only where that forward control exists. Touch/pointer contextual access is independent of key hints. Production ownership remains this goal for packages/core/src/input and runtime/gesture_context.ts plus runtime.ts gesture dispatch; packages/browser-platform input/preferences/content-edit adapters; native/core gesture_configuration.cpp, gesture_context.hpp, runtime.cpp and screen customization; firmware input, gesture_preferences/preference_targets/settings storage and main gesture/Favorites bridges; shared contracts and nine utility YAML templates. Corresponding core/browser tests, native qualification cases and firmware host tests belong to this feature, preserving concurrent unrelated hunks.

Reorder coverage investigation: the free read-only delegator identified list-only contextual admission and runtime handling; cited production/test locations were verified directly. A new sibling-button-group test reproduces the gap (2c0eb3ce16cc40d98b10bf0788354fdb:7pass/1fail). The TypeScript group fix passes8 tests/42 assertions (5371d8f5c5dc452c9550e6e79e97dce2), cleanup verified. A separate original-position feedback regression reproduces missing provenance (33216b3d388f42af8f4f79d0d4ce4313:7pass/1fail, received “1. ● Second” without its original position). Feedback labels and authored guidance now retain original positions; native group regression, feedback GREEN and eight-surface rendered Save/Cancel/export/reload checks remain pending. A setup attempt lacked its output directory and was repaired in a fresh marked fixture; no source failure was inferred from that pre-execution exit75.

Current S3 integration compiles and passes all17 SDK QEMU checks (dc611105641d4af7b4c0713fc7f4e7eb), verified cleanup; image5209552 bytes, SHA256c66860a1b85ee151006f6c1fa0d2315a24665688cd02d1b4c74e722f3d02fe4f. This predates the sibling-button reorder changes. Native sibling-group RED confirms the missing context action (da6720e9ea6c40b297a131bd00eee1bc:33pass/1fail); mirrored fixes are under full qualification. Rendered reorder attempt c1fcb9d761df49dfada890573921579e passed all type/build/unit stages but failed in its navigation helper: Next changed the list selection while the helper expected the focused node to change. The helper now observes both node and active-descendant changes. An output-directory setup failure occurred before execution and was repaired; no product failure was inferred. No firmware was installed or physically qualified.
