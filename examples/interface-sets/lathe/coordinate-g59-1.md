# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `lathe-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c7a5941ca9ea27657ae801114f7c51729d0c39cdcb5142bdc9fcd3b61e9a32cd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [G59.1] G59.1
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Inspect work systems] Inspect work systems > [G59.1] G59.1

Outgoing authored navigation targets (sample): `zero-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3341/−0).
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

Catalogue case 147. G59.1 is the intended frame, while Active system: No reading describes missing observation, not a selection result. At 800×480 two very tall action strips push three dash tiles to the bottom. At 360 the X/Y pair and full-width Z leave a substantial unused central band. At 256×144 all three tiny dash cells fit, but no useful reason explains disabled Select. The 640×172 rail leaves enough width to compare the target and actual frame. An X/Z lathe must not acquire Y just because the fixture contains it. These are work coordinates, not stored offsets for an inactive system. Proposal 1: alert · revise | locked_work_offset / locked-work-offset | Keep n6's checked integer 1–9 conversion. Show an independent nonclosable warning near n8 for actual failed readiness predicates, distinguishing absent status, job, non-Idle and false versus unreported work_offset capability. Use compact wrapping text when the 36 px small alert cannot fit. Show pending and supported outcomes separately; name G59.1 only with matching request context. Known index 7 means already active, not an error. Preserve every n8 guard and its index 7 intent. | The supplied session delivery field is shared across work-coordinate operations and does not prove which selection or zeroing request it describes. An unknown active system is not itself one of n8's blocking conditions. One alert cannot be allowed to suppress a later alarm. Proposal 2: key_value · accept | n14–n21 position pairs | Show only configured applicable axes. Bind stacked mono pairs to the existing mapped work_axes values only when known integral work_offset equals 7, value exists and unit is present. When another frame is active replace the group with a G59.1 inactive reason; distinguish unknown frame, stale and No reading locally. Preserve signed values and units. | Eliminates misleading dash rows and avoids displaying another frame's positions; costs some caption space. Proposal 3: stack · accept | n6, n8, n10 | Place the frame comparison and position group together above actions. Use separate, equally growing action boxes side by side on 800×480 and 640×172 if measured labels fit; stack them on round and 144p. Keep distinct Select and Set G59.1 origin… treatments and fixed exits. | Makes inspection usable before commitment without turning the two actions into a picker. Proposal 4: tag · additional | n7 relationship indicator | Use one outlined neutral tag with short bound text for a known different frame where space permits. Replace it with a single inline inactive explanation on compact roots; suppress it when n6 already reports an unknown frame. | Makes inspection of another frame distinguishable from missing axis telemetry without repeating the same status. Checks/uncertainties: Compare all three entry paths, including Positions from zero-g59-1.yaml. Check 1, 6, 7, 8, 9, fractional, stale and unavailable active indices; hide positions immediately when identity changes. | Check remapped X/Z, legitimately configured Y, absent readings, zero and signed high precision. Use the stacked pair's actual start alignment and 80-character value limit when measuring. | Exercise every excluded job state, pending, host refusal and acknowledgment without observed change. One deliberate Select sends index 7 without zero_axes; origin pushes zero-g59-1.yaml only. Verify physical and touch return, focus and fixed exits. | The screenshots do not show the expected n7 unknown tag, the exact blocker, or available delivery correlation. Active-frame and populated position layouts remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/coordinate-g59-1.yaml 2 10.7 x 3.7

### Historical comparison or proposal — screen-layout-trials.html #saved1
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved1). Historic evidence; reconcile actual current revision before acting.

Active coordinate frame: The active system was a footnote above two large choices. Body text makes it easier to compare the current frame with the requested one.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
