# Absolute move — screen design history

**Source:** [absolute-move.yaml](absolute-move.yaml) · ID `universal-large-absolute-move` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `3c5eeed5da418335c4529fc5810885e8615d52035fe080b158c4e4d2053edd0f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move the tool head to a chosen XY position by tapping a map of the machine bed. The tap must be armed first, so check the arm state, the position readout and what happens when the position is unknown.

- Root kind: `container`.
- Component/node kinds in current source: `set_state` (25), `line` (11), `container` (7), `button` (5), `text` (5), `label` (3), `machine_request` (2), `move_absolute_xy` (2), `number_input` (2), `back` (1), `canvas` (1), `icon` (1), `navigate` (1), `rect` (1).
- Current visible labels from authored roots (sample, not a render): `Absolute move`, `XY unavailable`, `XY position unavailable`, `Select a target on the map`, `Arm tap move`, `Arm or disarm one tap to move`, `XY work position preview`, `Target X in millimetres`, `Target Y in millimetres`, `mm`, `Back`, `Enter XY`, `Edit target coordinates`, `Go`, `Move to selected XY target`, `Stop`.
- Addressable binding references (sample): `(screen.absolute_armed ?? false) ? "Disarm tap move" : "Arm tap move"`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [XY map] Absolute move
- Universal workspace > [Motion] Manual movement > [Jog X] Jog axis > [XY map] Absolute move

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [motion.md](motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3859/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1584/−3705).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+35/−33).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+3/−1).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+156/−83).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 1 universal-large/absolute-move.yaml
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type":"result","source":"universal-large/absolute-move.yaml","target":"adaptive","pack":"compiled/adaptive/universal-large/absolute-move.scpk","bytes":44557}

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 287. The 800×480 preview shows XY travel limits missing above a large empty grid and disabled Enter XY. At 360 round the grid is reduced to a thin strip; at 640×172 it is barely evident and at 256×144 even the reason is lost behind the shell. These are not proof that Universal Large supports those sizes. The valid map is a specialized absolute-position editor: an unarmed tap previews, an armed valid tap immediately requests motion, and Go separately commits a reviewed target. A joystick sends relative per-axis jogs and is not an equivalent historical substitution. Proposal 1: empty_state · accept | n9 / absolute_work_area | When the existing valid-geometry/readout predicate fails, replace the unusable map body with a centered short reason from n9: missing limits, work system not reported or unavailable XY. Further distinguish unit mismatch and inconsistent samples when evidenced. Keep Absolute move, disabled entry or its reason, outstanding outcomes and exits. Do not add a fictitious Refresh action. Audit Universal Large eligibility separately at 800×600, 1024×600 and larger, providing an eligible alternative family rather than squeezing the observed micro roots. | Explains why no target can be selected instead of presenting an apparently tappable empty bed; avoids treating unsupported previews as an accepted motion layout. Proposal 2: key_value · accept | n8 | Show Work plus the validated active frame and paired foreground X and Y readings with exact signed millimeters above the map. Preserve Last qualification for synchronized older observations. Do not turn an older sample into a motion-ready signal. | Prevents one-line ellipsis from hiding an axis or confusing old coordinates with a current machine observation. Proposal 3: label · revise | absolute_entry_x_axis / absolute_entry_y_axis / target_mm / n10 | Use a short state label such as No target when the map is usable but no validated draft exists. Show Target with exact X/Y and mm only under the current session/frame/bounds checks. Retain the explicit Enter XY editor and preview-only state. Distinguish an armed tap's consequence. | The proposed instruction conflicts with the no-teaching rule and n10's current visibility excludes its fallback. An armed tap is not merely selection. Proposal 4: stack · accept | n8 / n10 / absolute_work_area | On eligible rectangular roots use a stretched summary row for actual and draft, the growing map below, and a distinct arm/status row beside the exact editor where width allows. Keep shell exits fixed and avoid overlays on the travel area. Preserve the 4% inset transform, inverted Y and the separate measured and target markers; differentiate their shapes as well as tones. | Gives more usable map area than redundant status strips and avoids confusing coincident reference and target crosses. Proposal 5: fieldset · revise | absolute_entry_x / absolute_entry_y | Retain both exact inputs, ±1000000 envelope, 0.1 step and the independent other-axis preservation. Use a plain fieldset with a measured row of children and a real validation message for adjusted/out-of-range drafts. Require reviewed session, epoch, frame, limits and origin consistency on both paths before commitment; treat missing invalidation support as a runtime requirement. Do not clear unresolved delivery on edit. | A fieldset has a fixed legend, column layout and no automatic validation. The source captures session and frame but not epoch or origin; number_input changes silently clamp and clear delivery. Proposal 6: tag · revise | n12 | Use a short warning tag gated on a verified live arm and keep the explicit dynamic Arm/Disarm button. Require arm clearing on departure, draft change, recovery or lost readiness/context through verified lifecycle handling; allow disarming without authorizing motion. Do not introduce a sticky toggle. | A tag only displays a state and cannot expire or invalidate an arm. The current button shares readiness gates with arming and could leave Disarm unreachable after readiness loss. Proposal 7: alert · revise | n11 / n20 | Separate delivery and target state. Keep persistent uncertainty/not-sent feedback and require reconciliation before retry. Record the sample only for a dispatched request, preserve pending/acknowledged/observed-motion distinctions, and retain the existing stricter arrival predicate. Verify the host delivery contract before implementation. | The source clears absolute_delivery on new selections and records a sent sample unconditionally on Go; a layout alert cannot establish actual dispatch. Checks/uncertainties: Audit family selection at 800×600, 1024×600 and larger on both dimensions; supply an appropriate alternative family rather than squeezing the unsupported previews. | Simulate invalid/equal/reversed limits, absent frames, out-of-bounds or mismatched work samples, stale data, and exact entry via keyboard/encoder/buttons. Validate 4% inset, inverted Y, one-pixel tolerance, corner clamps and 0.01 mm rounding; no drag or pointerless dispatch. | Check all Idle/job exclusions, fresh matching work/machine mm samples, capability and authorization. Verify one move_absolute_xy with exact target, session, frame, machine-minus-work origins and minimum of 120 and both feed limits. No duplicate or reconnect replay. | Arrival requires acknowledgment and newer synchronized Idle samples within ±0.01 mm on both axes. Verify Back, local stop.yaml, failed dispatch and changed context. | No eligible large-workspace, valid map, arm lifecycle, exact editor or real outcome view is supplied. Epoch/origin capture and request correlation are unresolved.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/absolute-move.yaml 5 21.1 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/absolute-move.yaml 5 12.0 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/absolute-move.yaml 5 5.7 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/absolute-move.yaml 5 5.4 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/absolute-move.yaml 5 26.9 x 5.4

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-5
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-5). Historic evidence; reconcile actual current revision before acting.

Absolute move: The movement workflow gains a work-area map. It distinguishes the reported XY position from the chosen target and shows a travel line when fresh telemetry confirms movement. Earlier workflow shown on Manual movement . Session transcript line 39705. Absolute move labels last-reported coordinates and draws the travel line only when fresh position telemetry confirms motion. Before route examples/interface-sets/universal-large/motion.yaml · source SHA-256 0613ff1faac0da1368f43d27f314e44b62c1f518c7b0c9f192ac577168f3b0c2 After route examples/interface-sets/universal-large/absolute-move.yaml · source SHA-256 fd19b969e4e55c7e44b953a29cb43bcf3756cf5181945f2f7f325dcb68a791c5

### Historical comparison or proposal — panel-random-check.html #s18
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s18). Historic evidence; reconcile actual current revision before acting.

Absolute move: Identical · 0 pixels changed (0.00%) With position unavailable, both versions leave most of the panel blank.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
