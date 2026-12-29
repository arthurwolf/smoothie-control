# Live Z adjustment — screen design history

**Source:** [babystep.yaml](babystep.yaml) · ID `universal-small-babystep` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `25de8def65e31539d45de3d44a326734d21c45dd006796f62d7d9164222bfd13` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Nudge the Z height in 0.01 mm steps while a job runs, typically to fix a first layer. Check the delivery status and the reported Z.

- Root kind: `container`.
- Component/node kinds in current source: `text` (44), `container` (34), `button` (24), `machine_request` (12), `set_babystep` (12), `back` (6), `navigate` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Live Z adjustment`, `Reported Z`, `Unavailable`, `Steps may not show here`, `Total adjustment`, `Not reported`, `Ready`, `Z 0.01 mm`, `Live Z scope`, `Back`, `Stop`, `Reported Z unavailable`, `Total adjustment · not reported`.
- Addressable binding references (sample): `(at(machine.capabilities, "babystep.during_job") ?? false) ? "Available during a job" : "Available only when Idle"`.
- Current variant roots: 5 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 179, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 28}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job > [Live Z adjustment] Live Z adjustment
- Machine dashboard > [Move] Manual movement > [Z offset] Home Z offset > [Live Z adjustment] Live Z adjustment
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration > [Live Z adjustment] Live Z adjustment

Outgoing authored navigation targets (sample): `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [leveling.md](leveling.md), [tune.md](tune.md), [z-offset.md](z-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1032/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3082/−301).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+169/−2184).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+84/−133).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+24/−18).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+29/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+639/−97).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ['examples/interface-sets/universal-large/babystep.yaml', 'examples/interface-sets/universal-small/babystep.yaml', 'examples/interface-sets/prusa/babystep.yaml', 'examples/interface-sets/universal/babystep.yaml', 'examples/interface-sets/smoothie-glcd/babystep.yaml', 'examples/interface-sets/printer/babystep.yaml', 'examples/interface-sets/marlin/babystep.yaml', 'examples/shared-screens/machine-v1/common/babystep.yaml']

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 379. Live Z adjustment already has good paired signed controls at 800×480 and on the 360 circle, with Reported Z 30 mm clearly separated from Total adjustment Not reported. The 640×172 bar has large inline 0.01 mm buttons and a side rail; micro retains both buttons, the caveat and the unknown total. The simulated Live Z unsupported state is not a reason to replace this with a generic Z jog. An accepted babystep is not a measured cumulative correction. Proposal 1: alert · revise | n8 and n5 | Use conditional nonclosable warning/error alerts on roomy roots and one concise wrapped status group on micro. Keep eligibility separate from delivery, suppress Ready during pending, and distinguish explicit unsupported from unavailable capability, missing timestamp, wrong units, stale or absent numeric Z. Preserve the exact Idle and during-job alternatives. | The small alert minimum is 36 pixels before extra wrapping; it cannot simply replace the short micro reason line without displacing essential controls. n8 also tests eligibility independently of the pending guard on the buttons. Proposal 2: stat · accept | n7 | For valid numeric millimetre telemetry on roomy roots use centered medium Reported Z with mm and verified source precision up to three decimals; retain exact formatted text if precision exceeds that contract. Use an explicit unavailable alternative and preserve the step caveat. Never compute n12 from acknowledgments. | Makes actual height easier to read while keeping an unknown offset visibly separate. Proposal 3: stack · accept | n10 and n11 | Use an equal-growth row with zero peer basis, usable minima, visible gap and themed disabled outlines. Keep filled rounded minus/plus symbols, step-sign extensions and signed accessible names. Retain independent typed ±0.01 requests and all current guards; require a non-null current numeric Z and verified mapped target before dispatch. | Improves compact target recognition without introducing an artificial adjustment draft. Proposal 4: label · revise | n13 and reported-z-step | When babystep capability is true, show a short scope label only if it adds information beyond the current readiness text. Use distinct Idle only and During-job supported wording; keep the measurement caveat adjacent to a valid reported Z and the total explicitly Not reported. | The existing n13 visible_when only allows the during-job branch. Simply exposing the hidden Idle-only text can duplicate the blocker and imply readiness while an exclusion applies. Checks/uncertainties: Test known mm zero, signed fractional and missing numeric Z, stale samples, unmapped Z and eligibility changes. Confirm stat's three-decimal ceiling does not round more precise reports. | Check the normal Idle/no-active-job branch and the explicit babystep.during_job branch for running or paused with Run/Hold prefixes or paused Idle. Test starting, cancelling, suspended, Alarm and denied authority. | Simulate each touch, keyboard, encoder, joystick and two-button activation yielding at most one mapped set_babystep delta −0.01 or +0.01. Confirm signed accessible names, no movement from focus/scroll, pending suppression and no reconnect replay. | Inspect both themes, 144p text fit and actual hit regions; retain navigation to stop.yaml and Back. | No enabled or processing state is pictured. No cumulative adjustment telemetry is evidenced. z_control and axis_jog_steps dispatch jog rather than babystep; stepper_input would invent a local setting and cannot preserve these semantics.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/babystep.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/babystep.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/babystep.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/babystep.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/babystep.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #babystep-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#babystep-2-0). Historic evidence; reconcile actual current revision before acting.

Put the reported Z on the fulcrum: Z −0.01 mm · 174 × 96 → 174 × 144 px Center the reported value over the equal negative and positive steps so the operator can read the starting point and choose a direction in one glance. Give the steps more usable height, especially on the round display and landscape bar. Stack the two steps only on the narrow portrait bar, where full-width labels protect the sign, decimal and unit. Keep the warning adjacent, preserve disabled states and leave Back and Stop anchored. On Universal Large, center the state and put progress beside its percentage heading to expose more navigation. The shortest display retains its compact controls. The unpictured short-height and large fallback roots receive conservative alignment changes only. Verify unavailable readings, enabled controls, observation refresh, round-edge clearance and large-resolution spacing in additional frames. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum, and request companion destination frames to assess rail movement.

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../docs/research/screen-reviews/universal-small/babystep.md). Historic evidence; reconcile actual current revision before acting.

# Live Z adjustment Historical round browser first frame at 360×360 with the synthetic profile (JPEG `9c79d06ee894b91df9e94dc77dec0499da136b2f6d1d4f1467181f85c7cc6c02`). The full title and complete sign and clearance warning fit with both signed controls. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/babystep.md#browser-initial-256144-compact). SHA-256 `ee8f675415c2cc3c2e4617782a6ab1c1ac984140efd869eb5b014e705ac17eab`. This assessment covers the historical initial view. Interaction requires separate evidence. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `68faa197fd3a7eb41f370444bce545884a8868c314c3c9ed8f52e863db5f14b4` for universal-small. The clearance guidance and both signed Z increment buttons fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M154/M155/M156 cloud replay
Thirteen native runtime viewport/family cases show mapped Reported Z, the steps caveat and separate total adjustment (not reported). In two tiny 256 × 144 layouts capability scope is entirely clipped when Ready. Isolated proposal adds scope to the existing Ready line; both show it and preserve Idle-only blocking, all recorded controls and bounds. No motion activation or shared YAML edits. [Runtime replay and exact patch](../../../docs/research/shift-notes-iris-20261224/M154-M156-LIVE-Z-CLOUD-20261229.json). M155 point-of-choice navigation and visual/hardware evidence remain pending.
