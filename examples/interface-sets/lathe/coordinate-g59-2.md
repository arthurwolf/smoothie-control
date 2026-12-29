# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `lathe-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3b4bdec801d26da5646a931bf77e2d631615a672f5d5e9500296e015b1248c2c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [G59.2] G59.2
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Inspect work systems] Inspect work systems > [G59.2] G59.2

Outgoing authored navigation targets (sample): `zero-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-2.md](zero-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3341/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+51/−68).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+479/−297).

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

Catalogue case 148. The G59.2 inspection route shows a pale Select G59.2 and a much more prominent origin navigation action before any position information. All three X/Y/Z readings are dashes at 800×480, 256×144 and 640×172; at 360 the two-plus-one layout leaves room to enlarge a useful comparison. There is no evidence that the displayed fixture is a genuine three-axis lathe. Selection is a guarded index-8 request, whereas Set G59.2 origin… is a push. A picker, tabs or a progress sequence would incorrectly couple these distinct actions. Proposal 1: tag · accept | n7 | Use a small outlined tag alongside n6 when the active index is known: Active for 8, otherwise G59.2 inactive. Keep the actual active-frame name in n6. For invalid or absent readings use one explicit unknown line instead of duplicate tags. Retain text-only compact fallback. | Makes a disabled already-active selection understandable without treating the requested frame as applied. Proposal 2: alert · revise | locked_work_offset | Keep an independent titleless nonclosable warning for the current failed timestamp, Alarm, excluded job, machine-state or capability predicate. Render the supported delivery vocabulary separately; qualify uncorrelated results as work-coordinate requests, not G59.2 activation. Show already-active from known integer index 8 only. Retain the existing compact text fallback and all n8 enable checks. | A capability-only warning is insufficient, but session.work_coordinate_delivery is not shown to carry a request identity. An accepted operation may have targeted another frame. Proposal 3: key_value · accept | X position / Y position / Z position | Use independently visible mapped-axis pairs with mono values. Keep the known index-8 and value/unit checks, distinguish Stale and No reading, and suppress unmapped axes. When inactive show a single reason instead of three unavailable values; never substitute machine coordinates. | The operator can tell whether position inspection is possible and which reading is unavailable. Proposal 4: panel · revise | n6 through n21 | Use a plain panel with padding none or small, gap small and align stretch only where the expanded contents improve fit. Give wide observation and action regions explicit usable minima and equal growth; on round grow the actual reading rows. On short roots use a measured column with one continuous overflow owner and fixed shell exits. | panel defaults to clipping, adds a growing inner container and does not itself make fixed-height children expand. A blanket replacement could shrink the 144p controls or leave unused height on the circle. Checks/uncertainties: Test integer indices 1–9, invalid and stale work_offset, remapped X/Z and optional Y. Keep sign, precision and actual unit in machine.work_axes; preserve No reading for mapped missing values. | Check the tag's 30-character maximum and 20 px small height, handoff between known and unknown states, and no duplicate n6/n7 copy. | Inspect touch and keyboard/encoder/button focus from each caller, origin return, resize and controller epoch changes. Only n8 may send set_work_offset index 8 without zero_axes; acknowledgment alone must not update the readings. | The live reason for the disabled state, actual group visibility and relationship between retained delivery and the current target are not observable.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/coordinate-g59-2.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
