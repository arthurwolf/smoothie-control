# Zero G59.3 — screen design history

**Source:** [zero-g59-3.yaml](zero-g59-3.yaml) · ID `universal-zero-g59-3` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `032d64683d9cc629201b91732cceeec42a85593862a4694057cc2b852c04680c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes in work coordinate system G59.3.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (35), `text` (26), `machine_request` (21), `set_work_offset` (21), `navigate` (14), `back` (7), `icon` (6), `alert` (3), `key_value` (3), `stack` (2).
- Current visible labels from authored roots (sample, not a render): `Zero G59.3`, `Set G59.3 origin`, `Sets the chosen G59.3 axes to zero here.`, `Active system`, `Work system change not permitted`, `Zero G59.3 X and Y`, `Zero G59.3 Z`, `Zero G59.3 X and Z`, `Positions`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [Set G59.3 origin…] Zero G59.3
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup > [Set G59.3 Z origin…] Zero G59.3
- Machine dashboard > [Move] Manual movement > [Work system] Select work system > [G59.3] G59.3 > [Set G59.3 origin…] Zero G59.3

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
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 515. The G59.3 confirmation at 800×480 has a readable target and two large disabled zero buttons, but Positions takes an equally tall strip and the active frame is visually secondary. At 360 round the three actions are fully visible. At 256×144 and 640×172 the Z action meets the trailing cue; the bar has space to compare active and target inline rather than in a tall card. The supplied example is scope:all only. Index 9 is valid and must not be mistaken for a value beyond the range or inferred from the route. Existing command-specific buttons are preferable to a grouped selector with shared enabling. Proposal 1: key_value · accept | n9 / Active system | Use the validated integer 1–9 binding in all variants, with a foreground inline Active system pair on 800 and the bar. Preserve stacked layout only if the compact translation needs it. Show Stale for a stale observation and No reading for invalid or unavailable values. Do not infer G59.3 from the route. | Clarifies that the system currently active can differ from the system being changed and avoids confusing the highest supported index with an invalid value. Proposal 2: stack · accept | origin_context / zero_choices / n13 | Use the small-gap aligned context row where width permits and equal-growth zero choices with a measured minimum width. At 640 try an inline pair of choices after the short context; at 256 retain a column if names cannot fit side by side. Reduce the oversized 800 Positions helper and give disabled zero controls a distinct themed boundary. | Returns space to the actual confirmation rather than making the inspection route appear primary. Proposal 3: alert · revise | locked_work_offset / locked-work-offset | Retain the original capability-specific predicate and separate reasons based on timestamp, machine state, exact excluded jobs, pending and missing configured identifiers. For scope:z distinguish unverified active system from a reported system other than 9. Use concise nonclosable alerts; expose rejected/uncertain outcomes only through a verified correlated channel. Keep Positions enabled independently and do not add an active-frame guard to scope:all. | An unset capability or absent active system does not itself prove a host denial, and no full delivery enum or job-specific freshness signal is supplied. Proposal 4: scroll_area · accept | n10 / n11 / n12 / Positions | Give overflowing choices one labeled vertical viewport with a visible trailing affordance outside button content. Keep the fixed exits, and preserve the push to coordinate-g59-3.yaml. Restore the same logical selection on return but revalidate any operation context. | Makes the lower confirmation and inspection route accessible on 144p and the short landscape bar. Checks/uncertainties: Compare every integral index 1–9, especially 8 versus 9, invalid values, nulls and stale states. Keep the visible consequence and accessible command names specific to G59.3. | On pure lathe confirm the XZ and Z choices; on hybrid and nonlathe profiles check XY and Z eligibility. Test absent map fallback, remapped axes, partial maps and no eligible axes. | Inspect simulated one-shot set_work_offset index:9 and the exact axis set; never combine all axes. Recheck Idle, timestamp, job exclusions, permission and pending at activation, including a changed session or epoch. | Exercise touch and physical reveal to the final Positions row, push coordinate-g59-3.yaml and return with focus and scroll. Check long translations, disabled borders, round chords and stationary bar exits. | The supplied images do not establish a genuine overflow defect versus a scroll boundary, enabled variants, laser Z-only layout or final request outcomes.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/zero-g59-3.yaml 4 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/zero-g59-3.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/zero-g59-3.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/zero-g59-3.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #zero-g59-3-0-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-3-0-6). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Reported active system Zeroing G59.3 changes the selected axes without selecting that coordinate system. Compact the reported active system into a centered horizontal readout so the operator can distinguish the displayed G54 from the G59.3 target. Tighten oversized gaps on standard and wide panels, and on the landscape bar where the readout currently disappears below the fold. Preserve equal axis controls, the consequence warning, disabled states, scrolling, Back and Stop. Give the narrow portrait bar taller axis tiles to use its conspicuous empty space, while retaining the stacked readout for its limited width. Leave the well-balanced round and Universal Small square layouts alone. The narrow portrait observation label remains truncated and its title lacks a symbol, which presentation edits cannot reliably repair. The shortest display still needs scrolling. Verify horizontal readouts with longer reported values, unpictured short-panel variants and the unpictured Universal Large fallback. Check observation refresh, combined-axis support and rail consistency with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No changed render or additional state was supplied for verification.

### Historical comparison or proposal — astra-screen-design.html #zero-g59-3-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-3-0-0). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Reported active system, G54 Zeroing G59.3 changes the selected axes without selecting that coordinate system. Compact the reported active system into a centered horizontal readout so the operator can distinguish the displayed G54 from the G59.3 target. Tighten oversized gaps on standard and wide panels, and on the landscape bar where the readout currently disappears below the fold. Preserve equal axis controls, the consequence warning, disabled states, scrolling, Back and Stop. Give the narrow portrait bar taller axis tiles to use its conspicuous empty space, while retaining the stacked readout for its limited width. Leave the well-balanced round and Universal Small square layouts alone. The narrow portrait observation label remains truncated and its title lacks a symbol, which presentation edits cannot reliably repair. The shortest display still needs scrolling. Verify horizontal readouts with longer reported values, unpictured short-panel variants and the unpictured Universal Large fallback. Check observation refresh, combined-axis support and rail consistency with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No changed render or additional state was supplied for verification.

### Historical comparison or proposal — astra-screen-design.html #zero-g59-3-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-g59-3-0-2). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Reported active system, G54 Zeroing G59.3 changes the selected axes without selecting that coordinate system. Compact the reported active system into a centered horizontal readout so the operator can distinguish the displayed G54 from the G59.3 target. Tighten oversized gaps on standard and wide panels, and on the landscape bar where the readout currently disappears below the fold. Preserve equal axis controls, the consequence warning, disabled states, scrolling, Back and Stop. Give the narrow portrait bar taller axis tiles to use its conspicuous empty space, while retaining the stacked readout for its limited width. Leave the well-balanced round and Universal Small square layouts alone. The narrow portrait observation label remains truncated and its title lacks a symbol, which presentation edits cannot reliably repair. The shortest display still needs scrolling. Verify horizontal readouts with longer reported values, unpictured short-panel variants and the unpictured Universal Large fallback. Check observation refresh, combined-axis support and rail consistency with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No changed render or additional state was supplied for verification.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
