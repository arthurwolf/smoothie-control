# Live Z adjustment — screen design history

**Source:** [babystep.yaml](babystep.yaml) · ID `universal-babystep` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `6ac9c18c944b6e3a6d8ef82e27237c2b50f56ab75a43af83dfebf159dca935cc` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Nudge the Z height in 0.01 mm steps while a job runs, typically to fix a first layer. Check the delivery status and the reported Z.

- Root kind: `container`.
- Component/node kinds in current source: `text` (53), `container` (42), `button` (28), `machine_request` (14), `set_babystep` (14), `back` (7), `navigate` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Live Z adjustment`, `Reported Z`, `Unavailable`, `Steps may not show here`, `Total adjustment`, `Not reported`, `Ready`, `Z 0.01 mm`, `Live Z scope`, `Back`, `Stop`, `Reported Z unavailable`, `Total adjustment · not reported`.
- Addressable binding references (sample): `(at(machine.capabilities, "babystep.during_job") ?? false) ? "Available during a job" : "Available only when Idle"`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 179, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 28}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job > [Live Z adjustment] Live Z adjustment
- Machine dashboard > [Move] Manual movement > [Z offset] Home Z offset > [Live Z adjustment] Live Z adjustment
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [All preparation] Prepare machine > [Bed / calibration] Bed and calibration > [Live Z adjustment] Live Z adjustment

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [leveling.md](leveling.md), [tune.md](tune.md), [z-offset.md](z-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1032/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+27/−9).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3098/−317).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+332/−2052).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+100/−157).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+24/−17).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+35/−14).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+807/−119).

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

Catalogue case 467. At 800×480 Reported Z 30 mm and Total adjustment Not reported have almost equal visual weight, despite measuring different things. The 360 signed controls are tall and clear; 256×144 and 640×172 show the qualification below them. All examples report Live Z unsupported, not failed delivery. Keep the two explicit ±0.01 mm buttons: axis_jog_steps and z_control emit jog rather than set_babystep, while a stepper_input edits local state and cannot replace these distinct one-shot commands. Proposal 1: stack · accept | reported-z-name / n7 / reported-z-step | Group the name, signed reading with mm and qualification in a centered column with small gap; move the qualification above the controls on compact roots. Make n12 a secondary line, not a second metric. Keep both signed buttons equal-growth, with visible disabled borders and existing step-sign extensions. | Reduces confusion between reported height and applied adjustment without calculating a fictitious total. Proposal 2: label · revise | n8 / n13 | Use foreground centered wrapping text or a measured label group for the actual reason. Prioritize pending over Ready without hiding an alarm or a newly lost prerequisite. Require a non-null value for the displayed Reported Z, identify stale separately and audit invalid known/null snapshots before allowing dispatch. Keep the during-job capability distinction and the full original machine/job guards; do not infer unsupported from a missing reading. | The readiness expression can currently say Ready during a pending request. It also relies on known mm validity without an explicit non-null numerical readout. The label component has no centered-text prop. Proposal 3: alert · revise | n5 | Use nonclosable warning and error alerts for uncertain and not_sent on roomy roots; on 144p and crowded bar states substitute a short high-contrast wrapping result in the reserved status area. Keep pending and accepted visible, with no inferred movement. Preserve the qualification and Total adjustment · not reported. | A 36 px alert in addition to all compact content can displace both signs or the exits. Delivery is session scoped; acceptance must not become an accumulated or observed adjustment. Checks/uncertainties: Test supported Idle with no excluded job; during-job Run/Hold subtypes with running and paused, paused-Idle exception, transitional and suspended jobs, missing or stale Z, unit mismatch and remapping. | Check correct configured-axis set_babystep deltas −0.01 and +0.01 exactly once, no activation on focus/drag, pending lockout and no automatic retry after uncertainty or epoch change. | Measure signed accessible names, number and unit, icon placement, qualification, disabled contrast and actual touch regions on 800, 360, 256 and 640; verify Back/Stop and recovery. | Only unsupported examples are supplied. A trustworthy accumulated-adjustment channel, permission response and synchronization of Z readback with nudges are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/babystep.yaml 2 34.2 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/babystep.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/babystep.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/babystep.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #babystep-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#babystep-0-3). Historic evidence; reconcile actual current revision before acting.

Put the reported Z on the fulcrum: Z −0.01 mm · 80 × 60 → 166 × 92 px Center the reported value over the equal negative and positive steps so the operator can read the starting point and choose a direction in one glance. Give the steps more usable height, especially on the round display and landscape bar. Stack the two steps only on the narrow portrait bar, where full-width labels protect the sign, decimal and unit. Keep the warning adjacent, preserve disabled states and leave Back and Stop anchored. On Universal Large, center the state and put progress beside its percentage heading to expose more navigation. The shortest display retains its compact controls. The unpictured short-height and large fallback roots receive conservative alignment changes only. Verify unavailable readings, enabled controls, observation refresh, round-edge clearance and large-resolution spacing in additional frames. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum, and request companion destination frames to assess rail movement.

### Historical comparison or proposal — astra-screen-design.html #babystep-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#babystep-0-2). Historic evidence; reconcile actual current revision before acting.

Put the reported Z on the fulcrum: Z −0.01 mm · 110 × 46 → 110 × 92 px Center the reported value over the equal negative and positive steps so the operator can read the starting point and choose a direction in one glance. Give the steps more usable height, especially on the round display and landscape bar. Stack the two steps only on the narrow portrait bar, where full-width labels protect the sign, decimal and unit. Keep the warning adjacent, preserve disabled states and leave Back and Stop anchored. On Universal Large, center the state and put progress beside its percentage heading to expose more navigation. The shortest display retains its compact controls. The unpictured short-height and large fallback roots receive conservative alignment changes only. Verify unavailable readings, enabled controls, observation refresh, round-edge clearance and large-resolution spacing in additional frames. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum, and request companion destination frames to assess rail movement.

### Existing Markdown review (recorded at earlier revision) — babystep.md
Source: [babystep.md](../../../docs/research/screen-reviews/universal/babystep.md). Historic evidence; reconcile actual current revision before acting.

# Universal babystep ## Browser initial 256×144 Both signed adjustments and the clearance warning fit. This is a visual check with no activation. Synthetic profile. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Compact JPEG SHA-256 `eaa1d9ca0af0e0b1cc36be6d2e78f1e7d817d438a56402d6679d20940bc4bc37`. The panel preview is scaled by the browser host. Other states and input checks are open unless recorded separately. ## Browser initial 360×360 round replay Both signed controls fit with the clearance advisory and fixed footer. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. Round JPEG SHA-256 `237aaff7a0a33b9ba2b5634d0f11e4c04413655faf5e1517efb979e10e5527c2`. Synthetic fixture with no physical controller. ## Browser initial 1280×720 Both signed controls and the full clearance advice fit. The two movement controls stretch across the whole panel. Browser capture receipt `8c3ce1cc2a994bcab8bcbac0567fb8a4`. JPEG SHA-256 `c99e56d67e03411f426da5121c2a81d1f36f22ef61da439a7b8c6f016b5dfdfa`. Viewed in the desktop overview. No active controller.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
