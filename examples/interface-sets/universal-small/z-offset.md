# Home Z offset — screen design history

**Source:** [z-offset.yaml](z-offset.yaml) · ID `universal-small-z-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e7b5470e45c93e8f7b8b456517819f223231c393ede34d36d1bd16fc9d1cab8d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the home Z offset, applied at the next homing.

- Root kind: `container`.
- Component/node kinds in current source: `container` (37), `button` (35), `text` (30), `navigate` (21), `back` (7), `machine_request` (7), `number_input` (7), `set_state` (7), `set_z_offset` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Home Z offset`, `Home Z offset unavailable`, `Home Z offset in millimetres`, `Apply home Z offset`, `Temporary · not saved`, `Set a work origin`, `Live Z adjustment`, `Back`, `Stop`, `0 mm`, `concat(text(session.z_offset ?? 0), " mm")`, `Draft home Z offset`, `Home Z`.
- Addressable binding references (sample): `session.z_offset ?? 0`, `concat(text(session.z_offset ?? 0), " mm")`.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 179, "priority": 20}`; `{"shape": "rect", "min_width": 540, "min_height": 160, "max_height": 220, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Z offset] Home Z offset
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Home Z offset] Home Z offset
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration > [Home Z offset] Home Z offset

Outgoing authored navigation targets (sample): `work-offset.yaml`, `babystep.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-center.md](coordinate-center.md), [leveling.md](leveling.md), [motion.md](motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+543/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2295/−129).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+36/−445).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+54/−89).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+4/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+121/−110).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 460. The 640×172 bar shows a large 0 mm and a second editable 0 while the controller capability is unavailable. The 800×480 and 360 inputs look like quiet readouts and lack adjacent units in this state; at 256×144 the last navigation route is below the scroll boundary. The distinction is a temporary draft for the next homing, not reported Z or a live nudge. Keep number_input and its adaptive editor. z_control sends jog requests, while a numeric_keypad clamps on OK and adds a large alternative entry model; neither is a safe replacement. Proposal 1: fieldset · revise | z_offset | Use a plain small-gap fieldset on roomy roots with Draft home Z (mm), the existing number_input and Apply in children; retain a compact primitive layout on micro if the legend consumes needed height. Keep Temporary · not saved and next-homing timing visible, and use a verified edit asset beside the field without obstructing the caret. Do not disable the whole group based on Apply readiness or invent validation errors. | A fieldset adds medium padding and a literal legend; error_text is an extra text node when bound, not an automatic validation mechanism. Wrapping all roots can crowd the exact editor and the consequence. Proposal 2: stepper_input · revise | z_offset | First inspect the actual adaptive number editor. Only trial a nonwrapping 0.1 mm stepper at 800 if a distinct fine-correction benefit is demonstrated, with a literal label, separate screen bind, controlled valid session value and change copying that numeric key only. Suppress it for null or invalid drafts. Keep the bar's single exact input rather than a third number. | The proposed stepper duplicates the exact value and possibly adaptive controls. Its change event follows button activation, not a dedicated encoder-adjust event, and its display clamps controlled values. An extra bar row competes with existing review context. Proposal 3: label · accept | n7 | Separate availability, delivery and delayed-effect text. Label a null draft Not entered instead of treating the bar's fallback 0 mm as applied. Show signed draft and unit once where possible; never claim acceptance means the offset was saved or already took effect. Preserve valid drafts across temporary navigation and audit the supplied null-reset trigger. | Avoids an accidental zero request and false certainty about persistence, unlike a second unlabeled number. Proposal 4: scroll_area · accept | Set a work origin | Use one continuous overflow region for secondary links on micro and round roots, reserving the exact editor, consequence, Apply and exits first where practical. Keep the two-column bar layout and printer guard on Live Z. | Keeps the primary decision accessible while preserving both alternative workflows. Checks/uncertainties: Test null versus deliberate zero, ±0.1, ±50, out-of-range and cancelled edits. Verify screen.draft_z_offset changes session.z_offset only through intended editing, and only Apply sends set_z_offset. | Verify timestamp, Idle, every job exclusion, known mm Z, capability, pending and host authorization; show accepted/not_sent/uncertain without implying persistence or current application. | Check detours via work-offset and printer-only babystep, adaptive physical input, micro scroll, round focus, changed epoch and the supplied null-reset lifecycle action. | The reset trigger and adaptive controls are not supplied. Neither the available-controller view nor any reported home-offset channel is demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/z-offset.yaml 3 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/z-offset.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/z-offset.yaml 3 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../docs/research/screen-reviews/universal-small/z-offset.md). Historic evidence; reconcile actual current revision before acting.

# Z offset Historical round browser first frame at 360×360 with the synthetic profile (JPEG `72a225d7418cb3323313e46fe4a41361c5b01f69cc46c5cb29cb6b8f3e7e0bc7`). The warning, draft and Apply committed Z offset fit. No edit or output command was exercised. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/z-offset.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `9253054afdc93e1291e3cdca6c81759258127e57265aac4d204fcfea9ad1e9ad`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e00d0bf76c9110d072a62feed4fff73a8b1c8572ba2f629787fe76aff902cf02` for universal-small. The home-offset explanation, zero value and Apply button fit above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M152 home Z subset / M153 cloud replay
Twenty native engine cases (keyboard Enter and synthetic host touch Done, ten layouts) distinguish text entry from the staged 0.2 mm draft, preserve the draft on Back/reopen and clear it on controller replacement. Apply remains disabled until commit and was never activated. The Draft and homing labels are inside clip bounds. No source change needed for the tested case, no real machine effect or pixel verification. [Exact runtime evidence](../../../docs/research/shift-notes-iris-20261224/M152-M153-HOME-Z-DRAFT-CLOUD-20261229.json). Heater/fan comparison remains open.
