# Axis observations — screen design history

**Source:** [observe-axis.yaml](observe-axis.yaml) · ID `lathe-observe-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ca5c673a06a68fe5ba131b87ab2add8646fb2dc670b42a6024fa6b9273d673d2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only details of one axis (given as a parameter).

- Root kind: `container`.
- Component/node kinds in current source: `container` (110), `text` (86), `button` (57), `navigate` (38), `back` (13), `icon` (9), `banner` (6), `machine_request` (6), `refresh_status` (6).
- Current visible labels from authored roots (sample, not a render): `Axis observations`, `Axis unavailable.`, `Machine status`, `Back`, `Stop`, `Axis readings`, `Position is stale`, `Refresh`, `Displayed position`, `Machine position`, `Work position`, `Reference`, `Endstops`, `Fine movement`, `Coarse movement`, `Work system`.
- Addressable binding references (sample): `concat(parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X", " observations")`, `(machine.timestamp ?? 0) <= 0 ? "Waiting for status" : "Axis not available"`, `concat(parameters.axis == "a" ? "A" : parameters.axis == "y" ? "Y" : parameters.axis == "z" ? "Z" : "X", " readings")`.
- Current variant roots: 12 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 0}`; `{"max_width": 319, "priority": 10, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machi`; `{"max_height": 159, "priority": 20, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((mach`; `{"when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machine.configured_axes ?? null) == nul`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"max_width": 319, "priority": 40, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machi`; `{"max_width": 319, "priority": 32, "shape": "round", "min_height": 160, "max_height": 319}`; `{"min_width": 320, "priority": 40, "shape": "round", "min_height": 320}`; `{"min_width": 320, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null)) || (parameters.axis == \"y\" && ((at(machine.axes, ((machine.configured_ax`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "(parameters.axis == \"x\" && ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? n`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Lathe operating modes > [Move] Manual movement > [Fine · 0.01 mm] Positioning > [X] Move axis > [Axis observations] Axis observations
- Lathe operating modes > [Settings] Settings and information > [Diagnostics] Machine diagnostics > [Axis observations] Axis positions > [X] Axis observations

Outgoing authored navigation targets (sample): `status.yaml`, `shared/machine-v1/common/stop.yaml`, `move-axis.yaml`, `shared/machine-v1/motion/work-offset.yaml`.

Direct incoming source references (1, not a reachability claim): [axis-info.md](axis-info.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2077/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4845/−1292).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+64/−267).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−6).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+64/−47).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+30/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+853/−160).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 163. The priority defect is wrong-axis attribution: B and C are declared routes but the shown title, mapped-ID resolver and endstop prefix fall through to X. At 800×480 the warning says Position is stale although all three visible X values say 10 mm, and Reference says Unknown rather than the shown binding's Not reported. At 360 all three position frames fit before overflow, at 256×144 only Shown and Machine fit, and the 640×172 bar cuts the reference/endstop row at its scroll boundary. This is read-only inspection with further navigation, not a reason to add a motion widget. A definition_list would require a maintained value array rather than the existing direct observations. Proposal 1: label · revise | n4 and n3 axis title variants | Use explicit x/y/z/a/b/c branches for the logical name and uppercase slot, including unavailable roots, every validity and age lookup, homed and endstop keys. Use parameters.axis as the fallback ID only when the map itself is absent. Keep bound primitive titles with their existing rotation and the short circular form; use a generic static accessible icon name or verified axis-specific authored variants. Reject invalid arguments without a readout or movement link. | The resolver correction is essential, but label does not implement rotated text or a bindable accessible icon name. Replacing the title node with it cannot guarantee the current bar geometry or correct a mistaken lookup. Proposal 2: key_value · accept | Displayed position, Machine position, Work position, Reference, Endstops | Use individually bound foreground, mono position pairs in one equal-width row on 800/640, two plus one on round, and compact inline pairs at 256. Apply the same selected-axis resolver to banner and values. Render Stale with valid observed age only, No reading otherwise, and known signed values with units. Keep reference tri-state; where separate min/max reports exist expose both without suppressing the non-triggered side or treating unknown as clear. | Makes the reason for a stale warning traceable to a particular frame and preserves useful endstop detail. Proposal 3: stack · accept | Fine movement and Coarse movement | Use an equal-grow row with a gap for these two navigation buttons on 800 and 640, then Work system separately. Keep readable full-width links where captions will not fit. On micro place machine state and Refresh side by side when measured fit permits, freeing a line for Work. | Recovers space without representing movement destinations as a stored mode selection. Proposal 4: scroll_area · accept | n8 Refresh and observation body | Use one continuous vertical reading viewport below the compact title and warning, with fixed shell exits, nonnested scrolling, suitable round inset and offscreen-focus reveal. Retain manual refresh_status and the capability-gated axis_readback query timer; prevent overlapping manual requests while pending. | Allows encoders as well as touch to inspect hidden readings and reach Work system; avoids arbitrary pages. Proposal 5: empty_state · accept | unavailable-reason | Center the waiting or unavailable explanation and existing Machine status push in the body when the axis cannot be resolved. Keep the named task and exits; do not substitute this for individual missing frame readings. | Provides a clear recovery path without concealing partial data. Proposal 6: banner · additional | position_stale | Retain the small nonclosable warning and its OR over displayed, machine and work validity, using the corrected ID. Give the banner an accessible label. Add the approved information asset and a Help action only if a relevant existing explanation route is verified. | Preserves a prominent stale warning while individual frame readings make its source understandable. Checks/uncertainties: Cross all six axes with aliases, partial maps and distinct displayed/work/machine numbers. Test stale ages with valid, missing, future and incompatible timestamps, both endstops, min/max unknown and aggregate-only reports. | Check the repeating axis_readback 1000 ms timer sends only query.status when supported and active. Retain manual refresh_status, prevent pending overlaps and check cancellation on departure/recovery. Acceptance is not a new observation. | Verify Fine/Coarse same-axis pushes from both callers, Work system, Machine status fallback, physical reading and touch scrolling, safe chord and return focus. | The timer's scheduling lifecycle, common clock basis, stale-help target and cause of the render/binding discrepancies are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/observe-axis.yaml 3 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/observe-axis.yaml 5 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/observe-axis.yaml 5 33.1 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/observe-axis.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/observe-axis.yaml 2 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #observe-axis-1-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#observe-axis-1-4). Historic evidence; reconcile actual current revision before acting.

Give each narrow-axis reading a full line: Now fully in view — 10 mm, 10 mm, 10 mm The immediate decision is whether the displayed, machine and work positions agree before choosing a movement or returning with Back. On the narrow portrait display, use the empty vertical space to give each position, reference and endstop reading its own full-width tile. This removes the pictured label truncation and reserves more room for signed values and units. On square displays, reclaim horizontal space inside position tiles and strengthen Universal Small's numeric hierarchy. Tighten the standard landscape bar's spacing to reveal more of the endstop row. Center short machine states and unavailable messages without centering scrolling containers. Preserve the existing round layouts, movement order, exit controls and safety behavior. Unpictured sizes, unavailable and stale states, other axes, long signed readings and populated endstops remain unverified. Check observation refresh capability, missing title symbols on narrow variants, the dash legend, fallback navigation and rail movement using companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — observe-axis.md
Source: [observe-axis.md](../../../docs/research/screen-reviews/lathe/observe-axis.md). Historic evidence; reconcile actual current revision before acting.

# Lathe observe axis ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/babystep.md). SHA-256 `c51238e7074b5898f69e6d78f7e429556d59aba57226e530ed10951291c1988f`. Alternate states and interactions need separate evidence. Historical round Lathe browser replay JPEG SHA-256 `e7428b3995b6230ef312e54cd50b7de57aba0620fdf5459f64e8e76c46b804cd`. The capability-gated screen shows the unavailable explanation, Available tools, Back and Stop. Historical desktop Lathe browser replay JPEG SHA-256 `79ae5bde4ac56bec4a07446782524d268efff30b607fdb15d04a2c14fbf17268`. Unavailable explanation and Available tools fit above Back and Stop. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R22 R22-S16 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 ca5c673a06a68fe5ba131b87ab2add8646fb2dc670b42a6024fa6b9273d673d2. R22-S16-F6: Z observations Min triggered, Not referenced, work30/machine130.; R22-S16-F7: Verified Z min and reference state.. See docs/research/shift-notes.html#ref-R22-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R28 astra-162-2: isolated comparison
Passive axis facts only: wrapped known/stale/missing readings, foreground measured text and reference tag to primitive text. Exact binding expressions, IDs, guards, typed actions and source wording retained. No coordinate resolver change, no machine actions. 3/3 matching static pairs. Both signed values now fully visible and work stays Unknown. Good compact improvement. Readings already fit; downsizing does not expose Reference/Endstops values. Keep original. Original bold values better; no need to reduce. All five observed facts remain available. No production change or workflow approval. Baseline `ca5c673a06a68fe5ba131b87ab2add8646fb2dc670b42a6024fa6b9273d673d2`; draft `b199519c00ca004f99e3c7bcfde36c3a383ce10fa458db0fcb40b3d32fae989c`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r28-astra-162-2).
