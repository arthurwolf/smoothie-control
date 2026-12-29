# home — screen design history

**Source:** [home.yaml](home.yaml) · ID `home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `277854b4302d5cb6def3ce0a6ffd4573978bdbccd2978f8aae85053b659ac2cc` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen that starts a small demonstration plugin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (1), `container` (1), `run_plugin` (1), `text` (1).
- Current visible labels from authored roots (sample, not a render): `Plugin test`, `Start plugin`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- home is the start screen of this interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-21 · `5252acdb` · Add plugin-hello demo, C SDK hello test and emulator scenario (+18/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+8/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Verification:** Demo state changes are local simulation evidence only; never claim real controller delivery. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 32. This is a developer entry screen with one real plugin invocation, not a redundant one-link operator menu. Start plugin has a clear outline and 22 px caption in all supplied views. At 800×480 it stretches nearly edge to edge and sits at the top of a largely empty screen. The 360 circle also leaves most of its central area unused. At 256×144 and 640×172 the existing content fits and needs only modest grouping. Proposal 1: heading · accept | title | Use a short Hello plugin test heading, centered with the action on round and compact roots; select a measured h2 or smaller role that does not wrap unnecessarily. Do not add a fake runtime status. | Identifies the plugin under test without requiring a technical detail view or a second action. Proposal 2: stack · accept | start | Center the heading and original outlined text button as a single spaced column in the available root. Use a measured comfortable width on large rectangles and stretch within compact safe bounds. Preserve the existing 22 px authored button text if it fits and keep a visible normal-state outline independent of focus. | Improves first-action discoverability on the large and round panels without turning the lone action into an automatic shortcut. Checks/uncertainties: Use a centered heading with measured h2 or h3 role and a column stack with align:center, justify:center and a visible gap. Give the parent available height and constrain the action width independently; stack defaults alone will not center a content-height group vertically. | Retain the original start ID, button kind, explicit 22 px text where it fits, a readable outline in the unfocused state and one logical focus stop. Check both light and dark inherited themes. | On 360 round measure the heading and both button edges at their actual chords. At 256×144 allow a compact heading without shrinking the action; avoid an unnecessary scrollbar on either short rectangle. | Check entry, redraw, resize and returning from the plugin do not launch it. One deliberate touch, keyboard Enter, encoder click, joystick Select or supported button activation must dispatch run_plugin with plugin_id hello, entry main and payload {} exactly once. | Inspect the authorized host's denied, unavailable and successful invocation handling independently. Do not manufacture completion, loading, timer or error state from a press. | Plugin admission, host permissions, execution results, navigation stack and any asynchronous startup feedback are not provided. The displayed outline may reflect focus rather than a persistent border. No automatic bypass or new plugin-control component is justified.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../docs/research/screen-reviews/plugin-hello/home.md). Historic evidence; reconcile actual current revision before acting.

# Plugin test The emulation-only fixture has one authored entry at `demos/plugin-hello/home.yaml`. Use the Linux native renderer with `frame_dump --run demos/plugin-hello home.yaml OUTPUT WIDTH HEIGHT --theme themes/material-dark.yaml`. The default focus is on Start plugin. The original title and focus outline touched the display edge. The authored root now uses the same 8 px padding as the basic utility screens. Both the title and the four sides of the focus outline are visible. The button keeps its 56 px height and existing activation. | Native viewport | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | 256×144 | `ee315e4ed9c09c1c31ee63cffe80be955fe6adf93db5abe6a53852adfced3a42` | `49ce4f4e178641bcc93b93a40cba97c4a8d25083c138a65987fa4bb5d8b3720a` | | 172×640 | `d3577defbece9c07fbff88df72c5838d2e3cfe5a757397d159f8b825a14665e7` | `ec9b48351d4c6dc9a887e0f94d4c95f9491b10e09b25a214d84961cd9aaa2d99` | | 800×480 | `54503682b3108479fd2d3b3d6d4cadd5da3c6528cd849dbaec1923ec768d16bc` | `9936be2e9dc25cfe6366196f3ee4196a411cce09ec7d8849f918de03b8951f25` | The Linux viewer verifies the authored entry. The ESP32-S3 emulator attempt (receipt `8877262ed6a7440dab54aef0a5293c64`) returned seven 360×360 captures, but the images showed the built-in printer demo and recovery screen. The build log records that LVGL font sources were unavailable when the runner tried to stage the SD card. That attempt could not qualify guest startup, permission denials, pointer dispatch, memory limits, or Back. The fixture is outside the ordinary interface catalogue. ## ESP32-S3 emulator The second ESP32-S3 QEMU run resolved the LVGL fonts during dependency setup and staged the Plugin Hello interface on emulated SD before building the image. The repository runner is `firmware/tools/remote_validate.py emulate` with the Plugin Hello scenario, fixture-only trust and machine support disabled. The emulator receipt is `399b89ff31d9401386f33393dcb6b86f`. Seven 360×360 frames were captured and visually inspected. | State | Observation | PNG SHA-256 | | --- | --- | --- | | Entry | Plugin test and the full Start plugin focus outline fit. | `38cb445696ebfc42f39b040a6555038c505d03b96609271fabd049a4be656bf8` | | Guest and reload | The guest opens and fits within the round shape. Both permissions appear as pending until the first input. Reload restores the initial frame byte for byte. | `4396af4f456842f5a518d0789c0adae3897a48dea4e276f96cd1b9e0cb22c56c` | | Pointer tap | Three input events were reflected in the count. Both sound and machine now show e4, the fixture's display of the local SC_DENIED result. | `f6d2e8e6bf094cf2495e308171823b67a075c742aa595334f40bd12aa7e707b9` | | Memory growth | Twenty focus-next events grew linear memory twenty times. A rejected growth was not observed. | `0d1ea162f970ff4fc6ee28f4b5f354a0b4dbab179ebc7f71152232d225613311` | | Back and second Back | Both return to the byte-identical entry frame. | `38cb445696ebfc42f39b040a6555038c505d03b96609271fabd049a4be656bf8` | The stale initial permission labels originate in `sdk/c/test/hello.c`. Initialization presents the scene before performing the two permitted-to-fail requests. Synchronous denials update local buffers and do not call their callbacks, so the next input is the first event to repaint them. This is an actionable fixture presentation finding. Physical input, other guest geometries and memory refusal remain unverified. The fixture now presents its initial scene after recording synchronous request results. Async completions retain their redraw callbacks. The C SDK guest build passed (receipt `6be50f6a9d0a480ea35a58cc5eca1a1a`), and the packaged module matches the rebuilt SHA256 `14764c1da7469a053c305caf2079ef2a0b84d5d4f9b9ee881b460e85f6866442`. The round rerun uses that verified digest and 34 growth requests. The rebuilt round emulator passed (receipt `15f26fbdbc3944f897c3050a1b1c16f3`). The first draw and reload both show input count zero and `sound:e4` and `machine:e4` immediately. The two frames match (PNG SHA-256 `ea2f114e0b30a3931689d73f005355bdd7838581c48256735b2a9da5948a74c5`). The tap still produces three events and is pixel-identical to the baseline tap. After 34 growth attempts the frame shows 37 total inputs, 26 successful grows and refusal markers (PNG SHA-256 `c5a701531e7d0672b6a5be67d7dd47b44eec618dbd7dbc5ce50324b15a1a7688`). Back and the second Back match the original home frame byte for byte. Physical and other geometry evidence remains open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
