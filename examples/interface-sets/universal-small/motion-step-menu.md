# Positioning — screen design history

**Source:** [motion-step-menu.yaml](motion-step-menu.yaml) · ID `universal-small-motion-step-menu` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b982798a076b233efcd45839571a65c3f3cbd8a19746fd985b346a3dfcd7f689` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which axis to move in fine or travel steps (mode chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `container` (56), `navigate` (49), `text` (21), `back` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Positioning`, `0.01 mm per step`, `No axes reported`, `Back`, `Stop`, `parameters.mode == "fine" ? "Fine" : "Coarse"`, `parameters.mode == "fine" ? "Fine motion" : "Coarse motion"`.
- Addressable binding references (sample): `(parameters.mode == "fine") ? ("Fine motion") : ("Coarse motion")`, `(parameters.mode == "fine") ? ("0.01 mm per step") : ("1 mm per step")`, `parameters.mode == "fine" ? "Fine" : "Coarse"`, `parameters.mode == "fine" ? "Fine motion" : "Coarse motion"`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Fine · 0.01 mm] Positioning

Outgoing authored navigation targets (sample): `move-axis.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [motion.md](motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+990/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2939/−398).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+57/−627).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+679/−64).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+219/−523).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+73/−24).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+51/−27).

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

Catalogue case 422. The pictured Fine motion menu shows 0.01 mm per step and X/Y/Z/A. The 800×480 grid has ample room with strong axis letters; at 360 the grid stops well above the footer. The 256×144 layout uses four short inline icon/letter targets and the 640×172 one uses tiny stacked letters despite ample width. These are links to move-axis.yaml, not direct steps. A degree-valued A can lead to a rotary navigation branch, so an unqualified common millimetre increment is misleading. The historical button_group and stepper_input suggestions fail on independent runtime axis visibility or imply value editing rather than navigation. Proposal 1: label · revise | n6 | Retain centered text or a measured centered wrapper for the exact mode increment, derived only from mode fine/coarse. When supported linear and rotary axes coexist use Linear · 0.01 mm or Linear · 1 mm, mark degree-valued axes explicitly, and omit the linear claim when none are known. Do not derive a rotary step from the session preset. Preserve supported and unknown-unit routes for diagnosis. | label is not intrinsically centered; it expands to a row containing a growing text child. The displayed four-axis fixture does not establish A's unit. Proposal 2: panel · revise | X, Y, Z, A, B, C | Use measured equal-width rows with visible-only axis buttons. Retain two-by-two for four where it fits and trial three-by-two on 800/640 for six; at 360/256 prioritize chord-safe or readable target minima and a single continuous overflow region if necessary. Refit pinned bar letter sizes. Consider bypass only at the originating link after verifying the destination shows the correct mode and step and the chooser owns no necessary context; never redirect on a live count change. | A plain wrapping panel cannot enforce a two-by-two or three-by-two grid without measured bases. Bypassing a lone route could also remove the only visible increment context, especially for rotary targets. Proposal 3: empty_state · accept | n14 | Use a small centered No axes reported empty state in the remaining grid area, driven by the identical final visibility predicates. Keep the task heading and exits; omit unverified recovery actions. | Makes a genuinely empty result intentional instead of leaving an orphaned line. Checks/uncertainties: Test fine and coarse for zero, one, two, four and six visible axes, remapped aliases, units missing or mixed, pure lathe hiding Y and A versus hybrid profiles. Match the empty predicate to all six final gates. | Check the degree route, longest translated labels and actual signed step at arrival. Each eligible activation must push exactly move-axis.yaml with logical axis and parameters.mode, never a jog. | Exercise touch, encoder, joystick, keyboard and two-button focus across filtering and resize; one Back restores the meaningful caller, mode and previous offset. | Only fine with four axes is shown. The actual unit of A, automatic-bypass ownership and eligible single-axis layouts are not visible.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/motion-step-menu.yaml 5 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/motion-step-menu.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/motion-step-menu.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/motion-step-menu.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/motion-step-menu.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #motion-step-menu-3-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#motion-step-menu-3-5). Historic evidence; reconcile actual current revision before acting.

Center the step, enlarge the axis choices: Z · 109 × 46 → 109 × 70 px Make the step distance a shared heading over equally weighted axis tiles. Center the inline icon and axis letter together, leaving physical key hints at the edge. Raise both grid and row height limits so two visible rows can use more of the empty space, particularly on portrait bars and the large interface. Keep growth bounded on very tall displays, preserve scrolling and fixed exits, and retain the compact round layout's conservative heights. Put Progress and its reading on one line in the large sidebar. The unpictured short and compact round variants, six-axis and empty states, physical hint clearance and largest displays need render verification. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum, and compare companion destinations for sidebar movement.

### Historical comparison or proposal — astra-screen-design.html #motion-step-menu-3-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#motion-step-menu-3-6). Historic evidence; reconcile actual current revision before acting.

Center the step, enlarge the axis choices: Z · 258 × 44 → 258 × 60 px Make the step distance a shared heading over equally weighted axis tiles. Center the inline icon and axis letter together, leaving physical key hints at the edge. Raise both grid and row height limits so two visible rows can use more of the empty space, particularly on portrait bars and the large interface. Keep growth bounded on very tall displays, preserve scrolling and fixed exits, and retain the compact round layout's conservative heights. Put Progress and its reading on one line in the large sidebar. The unpictured short and compact round variants, six-axis and empty states, physical hint clearance and largest displays need render verification. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum, and compare companion destinations for sidebar movement.

### Historical comparison or proposal — astra-screen-design.html #motion-step-menu-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#motion-step-menu-3-0). Historic evidence; reconcile actual current revision before acting.

Center the step, enlarge the axis choices: Z · 173 × 96 → 173 × 132 px Make the step distance a shared heading over equally weighted axis tiles. Center the inline icon and axis letter together, leaving physical key hints at the edge. Raise both grid and row height limits so two visible rows can use more of the empty space, particularly on portrait bars and the large interface. Keep growth bounded on very tall displays, preserve scrolling and fixed exits, and retain the compact round layout's conservative heights. Put Progress and its reading on one line in the large sidebar. The unpictured short and compact round variants, six-axis and empty states, physical hint clearance and largest displays need render verification. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum, and compare companion destinations for sidebar movement.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../docs/research/screen-reviews/universal-small/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

# Fine motion default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0a8957700252b55258d8672a8d1fabf8a553bd4eb43b6bfee5bf7f8d97af07d1`). The generic route opens Fine motion. The 0.01 increment explanation and X/Y/Z/A links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../universal-small/fine-motion.md#historical-compact-browser-followup). No control was activated. JPEG SHA-256 `c74a9f15a751bb96367528cb4f58721768339f3960059afa13d7c75cbf36428f`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `86f19fb0078e67650f29c14aba13ac6c4cffeb0899a1d6f75b2b46553ef406a0` for universal-small. Fine positioning and its four axis links fit across the full-width layout. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
