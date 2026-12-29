# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `smoothie-glcd-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9286f9f3f6aff14cb2a4f8d92b21cd852931775e400d532f2dc3ab49923c42d7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [Set G59.3 origin…] Zero G59.3
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

Outgoing authored navigation targets (sample): `coordinate-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-3.md](coordinate-g59-3.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−431).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 286. The GLCD G59.3 confirmation displays the correct target independently of Active system: No reading. At 800×480 the small passive fact is visually weak next to two large gray commands and a full-width Positions row. At 360 round the compact column fits. At 256×144 and 640×172 an oversized stacked active-frame block pushes the Z choice into the overflow boundary. A partially visible row can be acceptable only if physical focus and scrolling reveal it completely. Proposal 1: key_value · accept | n9 | Use a foreground, inline Active system pair on 144p and the short bar. Retain the exact known-integral 1–9 validation and conversion, with explicit stale and missing states. Enlarge or strengthen the 800×480 actual-frame value relative to the current small blue text. | Protects the distinction between the inspected G59.3 and actual frame while recovering a compact action row. Proposal 2: label · accept | n6 | Present Zero selected G59.3 axes here as foreground body text, with a Z-only equivalent for scope z. Retain the target name and explicit zero consequence, not procedural instructions. | Keeps the consequence legible alongside the prominent command labels without spending an extra explanatory line. Proposal 3: stack · accept | origin_context / zero_choices | Use a compact horizontal context and two equal-growth command peers where measured on the 640×172 bar. Keep the 360×360 column and use a full-width single Z when it is the only visible command. Make Positions a clearly separate, modest navigation surface on 800×480 and recover unused vertical space for the context. | Makes the Z choice and inspection route easier to find than the current overflowing stack. Proposal 4: alert · revise | locked_work_offset | Keep nonclosable, titleless condition-specific feedback for missing snapshot, capability unavailable, non-Idle, job exclusion and pending. Distinguish unknown versus another active system for scope z only. Preserve the original gates and show refusal or uncertainty only when an actual correlated result is supported; use wrapped compact feedback if necessary. | The supplied capability alert does not cover other readiness conditions, and the single session delivery value is not proof of a verified index-9 outcome. Proposal 5: scroll_area · accept | Zero G59.3 Z / Positions | Use one vertical continuous viewport for overflowing choices and the Positions link, with a visible affordance and full focused-row reveal. Keep the title, critical frame information and exits outside when practical. | Preserves access on the compact root even with additional warning text, rather than shrinking command targets. Proposal 6: empty_state · additional | zero_choices | Use a small title-only No eligible axes result only when no command is visible under the final profile, mapping and scope predicates. Leave Positions and Back/Home/Stop available. | Makes scope incompatibility distinguishable from a pending command or authority failure. Checks/uncertainties: Check upper valid index 9 against 8, invalid 10, fractions, negative, stale and absent readings. Scope all must not gain a known-active requirement. | Test both callers, XY/Z, pure-lathe XZ/Z, hybrid profiles, remapped IDs and missing axes. A lone Z remains an explicit confirmation, not an automatic operation. | Simulate Idle and timestamp checks, the seven excluded job states, capability, host authorization, simultaneous activation, pending and changed session/epoch. One activation sends set_work_offset index 9 with exactly its original mapped axes, never a combined write. | Inspect measured bar and circular clearances, the micro action viewport, touch swipe, wheel, encoder, joystick, arrows and buttons. Verify coordinate-g59-3.yaml push, Back, resize and no command on navigation. | The idle simulation does not establish the disabled reason, result contract, z-only behavior or physical input handling.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/zero-g59-3.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/zero-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
