# Fans — screen design history

**Source:** [fans.yaml](fans.yaml) · ID `laser-fans` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e842fa46f71d4ad36e4fb3eaed022f55424c180240b84b3e00723511087db48a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped fan with an on/off switch; the name opens that fan's speed screen.

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `button` (8), `text` (6), `machine_request` (4), `navigate` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Fans`, `Some outputs are not mapped`, `Output control not permitted`, `Fan`, `Stale`, `Off`, `Fan on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Laser workflow > [Job] Job > [Tune] Tune job > [Fans] Fans

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/fan.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+521/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+7/−5).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+39/−3).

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

Catalogue case 119. The empty 800×480 view places No fans available immediately under Fans, leaving a broad blank body. The 360 circle centers it successfully; 256×144 and 640×172 use bottom navigation rather than a rail. Populated rows are not rendered. Their source has two independent actions: a name opens a speed editor and a switch requests 0 or 255 PWM. A non-stale missing reading currently risks a misleading disabled thumb alongside Off. Only fan_name explicitly shows the profile filter in these excerpts. Proposal 1: empty_state · accept | device_list_status | Center the existing small/medium empty state in the remaining body at every root as on the circle. Compute absence from final eligible named fan rows, not raw length alone. Keep loading, configuration error, unavailable and ready-with-none distinct; do not show orphan controls. | Makes the current empty state intentional without introducing a fictitious setup route. Proposal 2: card · revise | fan_name / fan_switch / fan_off | Use a single repeated owner with the profile/identity filter covering name, state, switch and fallback Off together. Put the dynamic name button and controlled state row in card.children, not its static title or trailing action slot. Use small padding where viable and a single compact themed row otherwise. Verify fan=$index resolves to the same $item.id on arrival. | Cards are suitable only if the repeat owner and associated visibility gates remain aligned. Extra padding on every micro row may leave almost no readable content. Proposal 3: stack · accept | fan_name / fan_switch | Use a center-aligned row with a small gap, growing name button and separately sized state/control region. Stack the state on narrow chords if necessary; do not let the name activate the switch. | Keeps large distinct touch targets and associates each action with the fan. Proposal 4: switch · revise | fan_switch | Use a meaningful literal such as Fan power with verified accessible item association; require a repeat-aware accessible solution if generated hits remain ambiguous. Bind value to the valid reported PWM state, require the original controllability/unit/capability/connection checks, and keep change→0 or 255, never last speed. Withhold the thumb for invalid readings and suppress pending duplicates only with correlated support. | Power is a generic static name, not proof of a fan-specific accessible label. The switch's actual focusable hit copies the literal label. There is no per-fan pending key in the facts and nonnegative alone is insufficient for a documented bounded PWM reading. Proposal 5: label · accept | fan_off / fan_stale | Use a foreground No reading label with the existing gated Off fallback for unknown data, and the existing Stale tag for stale data. Name incompatible units locally; never issue 255 on an unknown observation. | Preserves the intentional Off path while distinguishing unknown from confirmed off. Proposal 6: alert · accept | locked-set-output / unmapped_outputs | Use a small nonclosable capability warning with accurate wording and separately report actual permission denial if known. Preserve the global output-count wording; do not imply all unmapped outputs are fans. | Explains disabled controls without conflating discovery and authorization. Proposal 7: scroll_area · accept | fan_name | Use one vertical fill viewport for populated rows, with visible overflow cue and fixed exits. Center a short group only when it fits; start overflowing lists at the top. | Supports large configurations without tiny switches or paging. Proposal 8: meter · additional | Known fan PWM observation on wide rows | Only if the controller confirms a linear 0–255 PWM channel, trial a small read-only horizontal meter with min 0, max 255 and a separately labeled exact PWM value. Hide it on missing/stale data and constrained roots. | Distinguishes a partially driven fan from full output without changing the binary toggle or implying measured RPM. Checks/uncertainties: Test empty/filter inconsistency, unmapped count, one, several and maximum rows, long names, reordering, missing ID, known 0/intermediate/255 and invalid units. | Check distinct name, thumb and Off hits; no activation on swipe. Test physical focus reveal, editor return, resize, denied/uncertain delivery and reconnection. | Verify the name only pushes fan.yaml, unknown Off only requests zero and no automatic request follows a report update. | Populated geometry, PWM observation bounds, repeat accessibility and delivery attribution require evidence. No actual fan speed telemetry is shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/fans.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/fans.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/fans.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/fans.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/fans.yaml 2 52.9 x 5.4

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
