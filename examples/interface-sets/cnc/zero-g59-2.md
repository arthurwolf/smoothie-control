# Zero G59.2 — screen design history

**Source:** [zero-g59-2.yaml](zero-g59-2.yaml) · ID `cnc-zero-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a4520be0b8856b9869256e1d0f9ddf2f286225d506fa15e778f7d51d5dac2c9d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.2`, `Set G59.2 origin`, `Sets the chosen G59.2 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.2 X and Y`, `Zero G59.2 Z`, `Zero G59.2 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2
- CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [G59.2] G59.2 > [Set G59.2 origin…] Zero G59.2

Outgoing authored navigation targets (sample): `coordinate-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [coordinate-g59-2.md](coordinate-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+2587/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+35/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+593/−428).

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

Catalogue case 112. At 800×480 the G59.2 consequence fits beside Active system: No reading, but Positions draws more attention than either disabled zero action. The 360 circle fits the three controls and a two-line consequence. At 256×144 the Z caption is partly below the scroll edge, and on 640×172 the tall passive reading and stacked commands leave no first-view Positions. The short variants should recover space from context before reducing command heights. The target is G59.2 independently of the reported active frame. Proposal 1: stack · accept | origin_context / zero_choices | At 640×172 combine a short consequence and inline frame pair in a centered row; place eligible Zero actions in a second stretched row with equal grow and basis zero, ensuring full translated labels. Maintain a column on the circle and micro, with distinct disabled borders. Avoid allocating hidden alternatives any space. | Uses bar width for complete controls and leaves room for the inspection route. Proposal 2: key_value · accept | n9 | Extend inline Active system to the short variants, with strong foreground for the reported value, explicit stale/missing text and unchanged integral 1–9 conversion. Keep G59.2 in the title and command labels. | Distinguishes the current frame from the frame being changed without a tall tile. Proposal 3: alert · revise | locked_work_offset | Use a nonclosable alert for verified blockers and a separate short delivery line. Distinguish no timestamp, actual alarm, excluded job, unsupported control, non-Idle and Z-only active-index-8 mismatch. Preserve the original guards; use generic work-coordinate request wording unless the owning operation is verified. Keep a compact wrapping alternative on 144p. | The current session delivery key gates requests but does not prove target-specific feedback. A false capability is not a host rejection, and an unknown status is not always stale. Proposal 4: menu_link · accept | n13 | Use a normal Positions link with the existing push to coordinate-g59-2.yaml, visually subordinate to the two commands; retain the compact button inside narrow chords if needed. | Makes inspection recognizably navigational instead of a large apparent write action. Proposal 5: empty_state · accept | zero_choices | Show a small centered no-eligible-axes message when the union of XY, Z and XZ visibility is false, with a Z-specific message for scope=z. Preserve Positions and exits. | Distinguishes absent axes from temporarily blocked requests. Proposal 6: scroll_area · revise | zero_choices / Positions | Use one labeled vertical viewport with nonshrinking command rows and Positions, retaining compact target and active context outside where feasible. Disable fade if it covers text and use the existing unobstructed continuation cue. Keep title and navigation fixed. | A fill scroller wrapping the entire body need not obscure the frame during confirmation. Its built-in fade always paints a 20px bottom gradient. Checks/uncertainties: Check both work-system and coordinate-detail entry paths, scope=all and scope=z, active 7/8/9, fractional, unavailable and stale frame reports. Active 8 is required only for scoped Z. | Inspect all four geometries with all mappings, one remaining action, missing Z, XY versus lathe XZ and hybrid profiles. Preserve full translated axis labels and disabled boundaries. | In isolated request traces require set_work_offset index 8 and the precise mapped zero_axes; block each excluded job state, capability loss, non-Idle, missing status, pending duplication and denied authorization. | Check touch, wheel, keyboard, encoder, joystick and two-button access to Positions→coordinate-g59-2.yaml, Back, resize and changed-controller recovery. | Only the simulated all-scope blocked branch is shown. A visible scroll marker does not establish whether the last command is fully reachable or if physical reading access exists.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/zero-g59-2.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/zero-g59-2.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/zero-g59-2.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/zero-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
