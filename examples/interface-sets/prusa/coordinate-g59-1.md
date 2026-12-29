# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `prusa-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `90994764e65026a47fa7ec0861bf2e91315f8fa0beb4b83cadd1f6d6b8000904` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [G59.1] G59.1
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1
- Home > [Control] Control > [Move axis] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.1] G59.1

Outgoing authored navigation targets (sample): `zero-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+477/−295).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 256. All simulated G59.1 views say Active system: No reading, with a muted Select G59.1, separate origin-review link and three dashes. The expected inactive/unknown tag is not evident. At 800×480 the two actions occupy substantially more height than the observations. The 360 circle uses X/Y then Z with spare height below; the 256×144 and 640×172 rows are already tight. The page serves both inspection and frame selection; it cannot present another system's active work coordinates as G59.1. Proposal 1: tag · accept | n7 | Resolve why the outlined tag is absent in the No reading fixture. Use one short read-only condition beside the active line for known-other or unknown frame; avoid repeating the same unknown message on micro by using a single integrated text fallback. | Explains unavailable positions without implying that another frame's values belong to G59.1. Proposal 2: key_value · revise | X position | Place a single Work · G59.1 context above compact X/Y/Z pairs for verified configured axes only. Bind mono foreground values to the existing mapped work_axes expressions with known integral active 7, non-null value and actual unit. Preserve signed precision, use Stale, No reading or Unit missing, and replace inactive values with one frame-level reason. Use centered primitives where key_value cannot fit or preserve alignment. | Three Work-prefixed label/value pairs repeat context, and key_value stacked aligns to start, not center. A record missing from work_axes is not necessarily an unconfigured axis. Proposal 3: stack · accept | Select G59.1 | Place the observation group immediately after the active line. Share width equally on rectangles; retain the round X/Y then Z arrangement if needed, growing the observations into the unused band. Keep n8 and n10 distinct with visible edges and normal navigation emphasis for n10. | Inspection no longer requires scanning past two large controls. Proposal 4: alert · accept | locked_work_offset | Use a nonclosable local alert for verified job, capability or readiness blocks and delivery states. Distinguish already-active from rejection; never infer success from activation. Retain original n8 guards and host checks. | Explains disabled Select without locking the independent origin review link. Proposal 5: scroll_area · accept | Set G59.1 origin… | Provide one continuous body viewport when warnings or measured text exceed available height; pin the existing footer or rail. | Keeps complete actions accessible without ellipsizing coordinates. Checks/uncertainties: Trace direct work selection, Positions from zero-g59-1 and Inspect work systems. Show n7 only where needed using null-safe frame validity; check inactive versus stale versus unknown and active 7 without duplicated messages. | Simulate XZ, XYZ, remaps, mapped-but-missing readings, negative values, zero, long precision and unsupported units. Compare 256, 360, 640 and 800, mirrored layouts and physical hints. | Preserve Select's exact Idle, positive timestamp, seven job exclusions, capability, pending and already-active gates and host authorization. One explicit request is set_work_offset index 7 without zero_axes; acknowledgement does not supply coordinates. | Check n10 only pushes zero-g59-1.yaml, all exits remain reachable, passive content can be read via physical scrolling and Back restores focus/scroll after resize. | The cause of missing n7, mapping membership rules beyond the excerpts, and target-correlated delivery or observation freshness are unresolved.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape prusa/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch prusa/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round prusa/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait prusa/coordinate-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
