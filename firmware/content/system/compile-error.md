# Screen error — screen design history

**Source:** [compile-error.yaml](compile-error.yaml) · ID `system_compile_error` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `469d12d209fd79b0e47dd7044f452020b39fe0cbc19760b0b50fb3806aeecdaf` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Shown automatically by the panel when a screen file cannot be loaded, with the file, line, column and error message.

- Root kind: `container`.
- Component/node kinds in current source: `text` (8), `container` (2), `back` (1), `button` (1).
- Current visible labels from authored roots (sample, not a render): `Screen error`, `Line`, `unit(screen.diagnostic_line ?? 0, "", 0)`, `column`, `unit(screen.diagnostic_column ?? 0, "", 0)`, `Back`.
- Addressable binding references (sample): `screen.screen_name ?? ""`, `screen.diagnostic_path ?? ""`, `unit(screen.diagnostic_line ?? 0, "", 0)`, `unit(screen.diagnostic_column ?? 0, "", 0)`, `screen.diagnostic_message ?? ""`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- Shown by the panel itself while loading a screen; no button leads here.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `76cab29e` · Firmware: on-device screen compile pipeline, dev watchdog, USB and controls (+53/−0).
- 2026-12-09 · `6360fb86` · Firmware: ESP32-S3 screen compiler module, AI screen edits and host tooling (+7/−0).
- 2026-12-15 · `0e449363` · Engine, machine service and web shell: button fitting, motion toast, jog accumulation, polling freshness (+1/−0).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-11-24 · Session input (authorship unverified), Claude agent-ac0d6a89e74be3ef0 item 63a49be4-31af-4887-bc36-904ac50e280b: - Fixture: ContentFiles, CountingStore, CheckedSet, NativeCompilerBackend, ManualWorker, CompileService, PackLoader (builtin packs compiled from stand-in `system/compiling.yaml` and `system/compile-error.yaml`), ScreenSource, and the real runtime (`themes/light.yaml`, round 360). Folder `cnc` holds package.yaml (theme `theme.yaml`), theme.yaml, home.yaml and a.yaml.
- 2026-11-24 · Session input (authorship unverified), Claude agent-ac0d6a89e74be3ef0 item c87a2a78-22d3-4976-b9e8-db15b27ec003: - SCPK compiled screen packs at `data/screens/compiled/<target>/<P>.scpk`; sources `data/screens/src/<folder>/<P>.yaml`; roots sd/flash/builtin; builtin interface id `builtin:demo`; pack keys below src (`demo/home.yaml`, `shared/...`, `system/compiling.yaml`, `system/compile-error.yaml`).

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 646. This firmware-owned fallback is different from the blank probing views. At 800×480 and 360 round, Screen error is prominent, Line 0 column 0 is small and muted, and Back looks like plain text rather than an obvious button. At 256×144 and 640×172 only the title and a small downward scroll cue appear initially. That cue suggests overflow rather than proving permanent clipping, but the exit and diagnostic are not immediately accessible. The empty name, path and message are consistent with an unpopulated diagnostic fixture, not proof that a real compiler supplies no detail. Proposal 1: heading · accept | compile_error_title | Use a concise heading such as Screen load failed, centered on the circle and large rectangle, with a smaller safe role on 256×144 and 640×172. Reserve only measured title height and keep the failure understandable without an icon. | States the consequence while recovering room for the actual diagnostic instead of a disproportionately large title. Proposal 2: scroll_area · accept | compile_error_message | Give the diagnostic body one labeled vertical fill viewport. Show the first message prominently and the affected name/path and location together; omit empty rows. Remove lossy diagnostic line limits or offer a complete reading path within that viewport, wrapping unbroken path tokens safely. Center only a short fitting group. | Allows an operator to read the complete reason rather than losing its last lines or scrolling the entire screen to find Back. Proposal 3: footer · revise | compile_error_back | Reserve an independently sized native Back button with existing compile_error_back ID and kind back action outside the diagnostic viewport. Use a labeled footer only if supported by the embedded pack and its expanded button keeps a contrasting themed surface, full hit area and safe lower-chord alignment. Prefer a fixed right column on 640×172 and a measured bottom exit on 144p. | A footer is not intrinsically fixed: it must sit outside the scrolling ancestor. Its trailing action defaults can also create a small right-aligned button instead of the centered, usable escape needed here. The built-in error pack should not depend on a fragile optional expansion path. Proposal 4: key_value · accept | compile_error_line | Present Line and Column as compact inline pairs from the diagnostic fields, using foreground monospace values. Test presence separately for each coordinate; omit unavailable pairs or show Unknown. Preserve a genuine zero if the runtime defines it as valid. | Avoids presenting the current fallback 0:0 as a verified location while improving legibility. Proposal 5: label · accept | compile_error_message | When no usable message or identifying detail is supplied, show a short foreground diagnostic-unavailable label. Keep an available name or path even if the message is missing. Treat all bound diagnostic strings as inert text. | Explains the otherwise empty error presentation without guessing a file or failure cause. Proposal 6: stack · additional | compile_error_line_label | Group independently present Line and Column pairs in a centered small-gap row where both fit, with a column on narrow chords. Keep their numeric text aligned and use the actual diagnostic indexing contract, not unconditional zero defaults. | Keeps coordinates associated with the affected path and prevents the widely separated centered rows from obscuring the cause. Checks/uncertainties: Compare embedded fallback behavior on a named file with positive line/column, missing or partial location, valid zero if supported, no message, multiline errors and very long unbroken paths. Verify that a second failure cannot display stale fields. | Remove or work around the two-line name/path and four-line message limits; check full reading access with touch, wheel, keyboard, joystick, rotary and two buttons, including passive text after the last focus stop. | Check smaller heading roles, button visibility, first diagnostic line and safe chords at the four supplied sizes, both themes and native font/glyph availability. Retain centering only when content fits. | Verify actual failure handoff, Back to previous valid screen or home with empty history, repeated failure handling and independence from the broken package. No machine command. | No actual diagnostic was rendered. The runtime's indexing and missing-value conventions, scroll input behavior, and component availability in the firmware fallback pack must be checked.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
