# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `laser-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d2e9caef6b1c9e916e121bc1515246641f81ebfb8840361e66a7b3e2cfefa699` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup > [Set G59.3 Z origin…] Zero G59.3
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Laser workflow > [Move] Manual movement > [Work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

Outgoing authored navigation targets (sample): `coordinate-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [coordinate-g59-3.md](coordinate-g59-3.md), [laser-focus.md](laser-focus.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+39/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+594/−431).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 143. G59.3 is consistently visible as the target. At 800×480 the context is compact, but the pale XY and Z actions lack an immediate blocker while Positions has the prominence of a third command. The 360 round layout retains the full vertical sequence with a faint consequence. At 256×144 the active reading takes nearly half the usable body; on 640×172 the broad two-line tile also pushes Z across the scroll edge. The scoped Focus route must remain limited to known active G59.3. Proposal 1: key_value · revise | Active system / n9 | Use a measured inline Active system key_value, tone:foreground, bindings.value with known integral range 1–9 and explicit Stale/No reading branches. Keep primitive foreground text for the pair if theme contrast or a narrow chord requires it. Do not bind the active field to the intended index 9. | The component's foreground tone cannot increase its caption contrast, and the currently supported data distinguishes a known integral index from a missing or stale report, not a selected local draft. Proposal 2: alert · accept | locked_work_offset / locked-work-offset | Use a nonclosable short local alert explaining the actual failed check: waiting status, unavailable capability, authority, machine/job busy, pending delivery, no applicable axes or known active G59.3 required for focus Z. Do not impose the focus-only gate on the general all scope. | Makes the disabled state actionable without silently changing which frame is edited. Proposal 3: stack · accept | origin_context / zero_choices | Place eligible command buttons in equal stretch rows on 800 and measured 640 variants, retain the narrow column on round/micro, and keep Positions separate and less dominant. Retain coordinate-g59-3.yaml and each original zero_axes mapping, including the lathe-only XZ alternative. | Makes inspection easier to reach without introducing an unsupported combined operation. Proposal 4: label · revise | n6 | Render a concise foreground consequence with wrapping text where needed, specific to the eligible subset under scope=z. Use a separate persistent work-coordinate delivery line; attribute it to G59.3 only with correlated metadata. Distinguish accepted from observed coordinate change and actual denial from failure to send. | The proposed outcome must not assign a shared session acknowledgment to the current G59.3 operation. label itself has no wrap or center prop. Proposal 5: scroll_area · accept | Zero G59.3 X and Y through Positions | Use one continuous vertical action viewport with a visible overflow cue and stable fixed shell; keep the current-system context above it where practicable. Reveal Z completely when focused. | Provides usable command targets and access to the inspection link on the smallest panel. Proposal 6: empty_state · additional | zero_choices with no visible actions | Use a small centered Z axis unavailable or No eligible axes fallback only when none of the final mapped subset conditions holds. Keep the active-frame report, Positions and shell. | Separates missing mappings from disabled but recognizable commands without bypassing confirmation. Checks/uncertainties: Compare scope=all and scope=z, active 9 versus 8, missing, stale, invalid 10 and fractional values. Check the two general entry paths and the Focus route, including the Positions detour and Back. | Verify the exact index-9 set_work_offset payload for mapped XY, Z or pure-lathe XZ only. Preserve Idle, timestamp, all job exclusions, capability, nonempty identifiers, pending suppression, authorization and downstream validation. | Inspect full translated labels on both short panels and the circle, touch boundaries, keyboard, wheel, encoder, joystick and two-button access to the final route. No write on navigation, scrolling, focus, resize or recovery. | Only blocked all-scope captures are provided. The reason for the current disabled state, physical scrolling behavior, host delivery attribution and coordinate readback remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/zero-g59-3.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/zero-g59-3.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
