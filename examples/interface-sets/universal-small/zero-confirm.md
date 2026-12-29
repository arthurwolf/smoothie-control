# Set G54 origin — screen design history

**Source:** [zero-confirm.yaml](zero-confirm.yaml) · ID `universal-small-zero-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dbb6f9acba399bf1d683642e5ffcf5889c1ab5d3091082bcb12f8ea6e5f91400` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing G54 axes at the current position.

- Root kind: `container`.
- Component/node kinds in current source: `button` (35), `container` (29), `text` (28), `machine_request` (21), `set_work_offset` (21), `back` (7), `navigate` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Set G54 origin`, `Active system: Unavailable`, `Sets the chosen G54 axes to zero here.`, `Zero G54 X and Y`, `Zero G54 Z`, `Zero G54 X and Z`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation > [Select work system] Select work system > [Set G54 origin…] Set G54 origin
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup > [Set G54 Z origin…] Set G54 origin

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+639/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+57/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2292/−152).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+28/−444).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+56/−40).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+7/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+417/−181).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/interface-sets/universal-small/zero-confirm.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 461. This is an explicit G54 zero confirmation. At 800×480 and 360 the disabled XY and Z choices are grouped high with a large empty band. At 256×144 both choices fit tightly against the exits; the 640×172 bar has room to enlarge their small captions. The visible Wait for status and unavailable active frame are separate facts. Scope all does not require G54 already active, whereas scope z does. A single remaining Z command is still a confirmation, never a bypass candidate. Neither historical multiselect nor dropdown homing ideas justify creating additional zero combinations. Proposal 1: key_value · accept | n7 | Use a short foreground Active system pair next to the G54 consequence. Preserve validated known integral 1–9 formatting including G59.1–3, and report Stale or No reading locally. In scope z, explain that G54 must be reported active; retain that gate. For scope all explicitly distinguish an inactive target without silently changing targeting policy. | Reduces wrong-frame interpretation without claiming selection or automatically switching frames. Proposal 2: label · revise | n5 | Retain the consequence as foreground wrapping text. Present an independent live readiness reason for missing timestamp, alarm, job, capability, unknown state and Idle, with a separate scope-z G54 requirement when applicable. Show session delivery as a general coordinate request unless target and operation correlation are verified. Preserve pending exclusion and the exact original visibility and enable expressions; keep accepted and uncertain distinct from observed coordinates. | The current shared session delivery value may describe a frame selection or another zero operation. A single formatted label may still hide an active alarm, and label has no explicit wrapping or centered text property. Proposal 3: empty_state · accept | n10 | When none of n9–n11 is visible after scope, axis and profile filtering, show a centered small task-specific reason such as Z not configured for confirmed missing Z. Distinguish unknown mapping from confirmed absence. Retain the title and exits, and do not replace disabled but correctly mapped controls. | Prevents a blank confirmation or an invented axis action. Proposal 4: stack · accept | n9 | Use a measured central stack with a short gap from active frame to consequence and separate equal-growing buttons. Center compact content on 800 and round when it fits, preserving the micro layout and rail. Give disabled surfaces a visible themed boundary and refit the bar's labels. Keep n9 XY, n10 Z and n11 pure-lathe XZ alternatives separate. | Improves legibility and grouping while preserving unmistakable axis scope versus a combined picker. Checks/uncertainties: Exercise both scopes with G54 active, other valid frames including G59.3, stale, missing, fractional and out-of-range reports. Confirm no automatic frame switch. | Compare pure lathe XZ and Z, hybrid/nonlathe XY and Z, missing and remapped axes, and missing versus empty configured_axes. Check each allowed fixture emits exactly index 1 and its original ordered mapped zero_axes; never a combined XYZ or a substitute ID. | Check every excluded job state, missing timestamp, alarm, host refusal, pending and late outcomes. Recheck session and epoch changes before deliberate reactivation. | Measure disabled and enabled text contrast, translated consequence and all hit bounds on touch, arrows, joystick, encoder and two buttons; preserve Back and Stop. | Only scope all with disabled controls is visible. The controller's inactive-frame semantics, delivery provenance and mapping validation beyond the shown guards need confirmation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/zero-confirm.yaml 3 69.3 x 5.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/zero-confirm.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/zero-confirm.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/zero-confirm.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/zero-confirm.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #zero-confirm-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-confirm-2-0). Historic evidence; reconcile actual current revision before acting.

Make the axis choice the visual center: Stop · 174 × 28 → 174 × 36 px Center the job restriction and consequence above the three equal choices so they read as one confirmation sequence. Keep paired-axis icons inline on normal panels to align all three labels, and strengthen the unusually small action labels and footer on Universal Small. Keep compact controls and the landscape action rail intact. On Universal Large, center the machine state within its own card and the confirmation copy over its action column. The pictured active-job restriction conflicts with the Idle sidebar and populated progress, so verify observation refresh and disabled-state behavior separately. Check combined-axis support, especially for lathe, and request companion navigation frames for rail movement. The narrow portrait title lacks a symbol. Unpictured compact roots, enabled actions and other display sizes remain unverified. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../docs/research/screen-reviews/universal-small/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

# universal-small zero confirm ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. Both warning sentences and all three choices fit. No machine action was exercised. JPEG SHA-256 `ecfe61b17d4dcea3d4f8298fa1f5ea68161e7f86f4572cb978e290ab9f2455db`. ## Round browser consequence copy 360×360 round viewport. Both warning sentences fit. The title is truncated in this capture. All three axis choices fit in the compact layout. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `dddcb2b114b49becc334cf139737d26254612aa98b90c1562751c28a2a2b3f66`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning and all three zero choices are visible simultaneously. No machine action was exercised. JPEG SHA-256 `ae19b1848b56ea1992333a324fbc24f8dc8fe88a5d073a1b250ef48e64f9290f`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
