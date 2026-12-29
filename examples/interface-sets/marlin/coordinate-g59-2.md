# G59.2 — screen design history

**Source:** [coordinate-g59-2.yaml](coordinate-g59-2.yaml) · ID `marlin-coordinate-g59-2` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d4b64899825c787924b19684f5cecbd494173141e48812f83d857aefe2e7bf23` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.2.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.2`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.2`, `Set G59.2 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [G59.2] G59.2
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Set G59.2 origin…] Zero G59.2 > [Positions] G59.2
- Info screen > [Menu] Main > [Motion] Manual movement > [Work system] Select work system > [Inspect work systems] Inspect work systems > [G59.2] G59.2

Outgoing authored navigation targets (sample): `zero-g59-2.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-2.md](zero-g59-2.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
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

Catalogue case 183. G59.2 is a fixed selection target; Active system: No reading is an observation. The 800×480 screen has two prominent full-width buttons and three relatively small, left-aligned position cells. At 360 there is a spare band below the X/Y and Z tiles. At 256×144 and 640×172 the complete shell fits but the dash placeholders do not tell whether G59.2 is inactive or the sensors are unavailable. Preserve the Marlin axis configuration rather than imposing a lathe X/Z pattern. Selection and setting the origin are different tasks. Proposal 1: key_value · accept | n6 | Use a foreground Active system pair on larger layouts with the existing validated G54–G59.3 mapping, including No reading; use a short inline form on 144p and the bar. Keep the target G59.2 title separate. | Places observation and target in different semantic roles rather than suggesting title equals active frame. Proposal 2: tag · accept | n7 | Use a noninteractive outlined relationship tag where room permits: G59.2 active, G59.2 inactive or Active system unknown. Reconcile its final visibility with n6 and remove redundant unknown copy. Inactive or unknown configurations get a single Positions unavailable line instead of three dashes. | Gives an explicit explanation before the operator considers changing frames. Proposal 3: stat · accept | n15 / n18 / n21 | When active index is 8, put configured axes first and center stat values with axis captions for known observations exactly representable in up to three decimals and a supported authored unit. Preserve original exact text for other precision or units. Use local Stale or No reading fallbacks and no trend. Keep compact text pairs on narrow roots. | Uses the wide and round spare space for position inspection rather than oversized Select; avoids rounding away exact measurements. Proposal 4: label · revise | n8 / locked-work-offset | Keep independent current-blocker and delivery regions near Select. Show missing status, non-Idle, excluded job and capability false/unknown accurately; retain an active alarm even if delivery is nonempty. Use a short foreground label for pending and acknowledged, and a persistent warning for supplied failure/uncertainty. Name index 8 only with matching operation and context. Preserve all n8 guards and the separate origin push. | Using a single line for delivery and readiness risks repeating the existing problem of an accepted request concealing a new blocker. The session field alone does not identify G59.2. The supplied capability warning does not distinguish unreported support from denial. Checks/uncertainties: Check integer 1–9 conversion, particularly G59=6, G59.1=7, G59.2=8 and G59.3=9. Test fractional, stale, absent and out-of-range indices. Hide old frame data immediately on change. | For stat use align center, literal axis caption and known authored unit, no delta. Check exact representability before using its maximum three decimals. Keep exact text for higher precision, unsupported units or overlong readings; no rounding merely for fit. | Test 800 and 360 with realistic signed XYZ, reduced mappings, zero and stale values; compare the short inline treatments on 144p and bar and ensure no duplicate unknown tag. | Verify index 8 selection without zero_axes, pending and already-active locks, status/host refusal, delayed telemetry, Inspect and Positions return, and no request from zero-g59-2.yaml navigation or focus. | No active-frame numeric render, optional-axis mapping or target-specific delivery association is provided. The actual metric stat width and tag visibility need interactive comparison.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape marlin/coordinate-g59-2.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch marlin/coordinate-g59-2.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round marlin/coordinate-g59-2.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait marlin/coordinate-g59-2.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s4
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s4). Historic evidence; reconcile actual current revision before acting.

G59.2 coordinates: Detail · 349 pixels changed (0.15%) A grid replaces the tools symbol. The active system and work readings stay put.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
