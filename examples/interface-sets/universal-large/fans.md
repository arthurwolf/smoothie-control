# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `universal-large-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2c8528566d76292eac8dc28ba8bb0ce8ff7596711ce3c86c554df95192a54e7b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (9), `navigate` (6), `button` (4), `menu_link` (4), `divider` (2), `machine_request` (2), `set_output` (2), `back` (1), `empty_state` (1), `icon` (1), `progress` (1), `switch` (1), `tag` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Fans`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- Universal workspace > [Job] Job > [Tune] Tune job > [Fans] Fans

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `fan.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+459/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+47/−20).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+54/−6).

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

Catalogue case 306. The 800×480 and 640×172 examples explicitly show No fans available, so there is no visual evidence that populated rows fit or that switches are aligned. On 360 the generic rail appears before the fan task; 256×144 similarly shows only status. In source fan_switch has a blank label, is visible for some unknown readings and can present an off-looking disabled switch beside Off. The current known test lacks an upper bound and unit check for display. The fan name opens a speed screen; the switch requests 0 or 255 independently. Proposal 1: card · revise | fan_name | Repeat small-padding cards with a row stack in children, placing the bound name button in a growing cell and separate bounded switch/Off cells. Use a passive bound name when navigation is unavailable. Preserve fan=$index only after verifying index-to-slot identity and revalidate the target on arrival; prevent navigation to a different fan. | card is a non-scrolling column. Its title is literal, and preserving $index alone cannot guarantee that fan_by_slot still identifies $item.id after filtering or reorder. Proposal 2: switch · revise | fan_switch | Show the controlled switch only for known nonnull PWM 0–255. Use an action label such as On = 100%, bind value to the validated observed value >0, retain controllable/unit/capability/connection guards and the original 0/255 dispatch. Provide independently accessible fan identity and actual level; require a verified accessible association before using repeated identical switch labels. | Full output would suggest an intermediate observed PWM is already full. switch.label is not bindable and the expanded hit button uses that literal label. Known nonnegative alone includes invalid PWM values. Proposal 3: tag · accept | fan_stale | Use mutually exclusive small read-only Stale, No reading and Unit mismatch tags beside the identified fan; retain the independently guarded zero-only fan_off action when applicable. | Avoids representing missing telemetry as Off. Proposal 4: alert · revise | locked-set-output | Retain its timestamp gate, but distinguish unsupported/unreported output control with short bound text; show host refusal only from actual feedback. Keep unmapped_count separate and never describe that total as fan count. | The lock predicate does not distinguish unknown capability from an authorization refusal. Proposal 5: scroll_area · revise | device_list_status | Use one labeled vertical fill viewport for populated cards. Derive empty-state visibility from the same resolved row predicates, preserving loading/error/ready distinctions. Keep compact task output first and restore by verified device identity, not row position alone. | Final visible row counting and stable restoration cannot be inferred from a scroll_area or from length alone. Checks/uncertainties: Use labeled fixtures with zero, one, several and maximum devices; exercise sparse slot IDs, removal, reorder, stale, null, negative, >255 and non-PWM values. | Check name versus switch versus Off touch boundaries, keyboard/encoder/joystick traversal, last-row return, pending duplicate prevention and confirmed telemetry after requests. | Inspect correct $item.id and unit for each request; unknown readings must never enable full output. Preserve the existing independently permitted zero path. | No populated render, per-fan delivery key, accessibility association or guaranteed array-to-slot mapping is demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/fans.yaml 10 7.5 x 4.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/fans.yaml 10 4.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/fans.yaml 10 0.0 x 6.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/fans.yaml 10 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/fans.yaml 10 7.6 x 4.4

### Historical comparison or proposal — panel-changes.html #sample-24
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-24). Historic evidence; reconcile actual current revision before acting.

Fans: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #fans-10-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#fans-10-0). Historic evidence; reconcile actual current revision before acting.

A steady fan-name column with thumb-sized round controls: Now fully in view — Settings, Settings · Fixed workspace rail Left-align fan names so device icons and names share a stable starting point whether the separate Off action is present or hidden. Keep switches aligned at the right edge. On round displays, increase both fan buttons from 28 to 40 pixels for easier selection while retaining the compact footer and scrolling. On Universal Small, recover horizontal room with tighter inline spacing and smaller button type. On Universal Large, widen Off to separate its symbol and label from the adjacent switch. Preserve Back and Stop throughout. The 172-pixel portrait layout remains a concern because two fixed-width controls leave little room for a device name. Verify long names, unmapped outputs, populated and active fans, observation refresh, device coverage, round-edge focus reveal and unpictured sizes. Request companion frames to check navigation rail movement and review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Fans: Job progress stays visible in the workspace while this page is open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
