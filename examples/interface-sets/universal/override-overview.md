# Override controls — screen design history

**Source:** [override-overview.yaml](override-overview.yaml) · ID `universal-override-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ce20ba6251acf93d0ce457672551a8e88e6bc8679cf1f3bf9d84f0e6acecdaba` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See one override's current value and open its adjustment.

- Root kind: `container`.
- Component/node kinds in current source: `button` (161), `machine_request` (98), `set_override` (98), `container` (65), `navigate` (49), `text` (49), `icon` (32), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override controls`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Reported override unavailable`, `50%`, `75%`, `100%`, `110%`, `125%`, `25%`, `Precision adjustment`, `Tools`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser power scale")`, `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser scale")`.
- Current variant roots: 13 selector records, including: `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.over`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"shape": "round", "max_width": 479, "min_height": 320, "max_height": 479, "priority": 37, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"max_width": 479, "priority": 41, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Filament setup] Filament > [Print flow] Override controls
- Machine dashboard > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Feed override] Override controls
- Machine dashboard > [Files] Files > [Review] Review job > [Media setup] Media setup > [Drawing speed] Override controls

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `override-adjust.yaml`.

Direct incoming source references (3, not a reachability claim): [filament.md](filament.md), [laser-setup.md](laser-setup.md), [media.md](media.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2524/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4053/−2511).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+244/−302).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+134/−108).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+8/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+260/−172).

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

Catalogue case 492. This is the immediate preset-command page, unlike override-presets, which only writes a draft. At 800×480 the five grey feed choices and bright Precision adjustment link dominate the missing reported value. At 360 the 3+2 layout fits but leaves spare height; 256×144 and the bar have small percentage labels. The historical override-overview slider proposal is unsuitable because its commit fires per detent and would change the command model. button_group has decode-time item enable flags, so it cannot safely reproduce each live matching-value exclusion. Retain independent buttons. Proposal 1: key_value · accept | n9 | Use a foreground Reported pair bound only to the selected machine.overrides value, checking known validity and non-null value. Show Stale or No reading separately; retain reported zero and exact precision. Use compact inline layout on rectangles and a centered narrow grouping on the circle. | Makes the actual controller observation distinct from the immediately actionable preset numbers. Proposal 2: label · accept | n7 / n11–n24 | Add a visible Set now label adjacent to the preset group and target-specific accessible names such as Set feed to 75 percent. Give Precision adjustment a distinct navigation treatment. Retain the appropriate target's delivery state and word acknowledged as request accepted, not value applied. | Clarifies the major difference from choosing a draft while avoiding a new confirmation step for every preset. Proposal 3: alert · revise | override-blocked | Keep all immediate preset predicates unchanged, including feed/flow 50/75/100/110/125 and speed 25/50/75/100, reciprocal flow/speed exclusions and actual matching-value disablement. Use a tightly bounded nonclosable capability/conflict warning and independent target-specific delivery text; show uncertainty persistently pending review/readback. Use compact wrapping text on 144p if necessary. | A single alert must not conflate separate capability, current-value and delivery conditions. The source does not prove an authorization reason or a safe retry merely because pending has ended. Proposal 4: stack · accept | 50% / 75% / 100% / 110% / 125% / Precision adjustment | Center the measured command group vertically where it fits. Use equal-growing peers with visible gaps, an outlined disabled surface and common readable caption sizing; use three-plus-two for five on round and two-plus-two for four speed presets. Keep the editor separate, preserve all target-specific constants and profile-guarded override-adjust push. | Makes disabled tiles recognizable and reduces waste without changing the immediate command model. Proposal 5: empty_state · revise | unavailable-reason | Use separate visible branches for profile read error versus waiting/unsupported, with short literal action_text and events.action pushing the current controller/discovery or tools/extensions route. Keep the target title, validate the accepted override arguments and preserve the current editor availability guards. Keep the ordinary overview for missing telemetry alone. | The fallback's action label and destination cannot follow a live error-state binding within one empty_state. Its default wide padding and 44 px button also need checking at 144p. Proposal 6: scroll_area · accept | Override controls | Use a single body viewport when expanded reasons and target rows do not fit, with focus reveal and fixed exits. Do not scroll inside a preset button. | Retains accessible commands without removing the status explanation. Checks/uncertainties: Compare all three target routes with zero, nonpreset, matching, stale, absent and fractional observations. Verify reported laser scale semantics independently of actual emitted power. | In non-actuating fixtures inspect every literal preset request, guard combination, pending, host denial, uncertain and acknowledged without matching telemetry. Precision adjustment must only push the matching parameter. | Check Set now and the reported value fit alongside every preset at 256, 360, 640 and 800, with contrast, key gutters and clear focus distinct from matching-value disabled state. Test swipe, physical activation, Back and changed session/epoch. | The pictured disabled feed controls do not establish the actual capability or refusal. Speed scale and target-specific controller limits require contract evidence.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — panel-random-check.html #s25
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s25). Historic evidence; reconcile actual current revision before acting.

Feed override: Identical · 0 pixels changed (0.00%) The selected percentage and precision adjustment already had this layout.

### Historical comparison or proposal — astra-screen-design.html #override-overview-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#override-overview-0-1). Historic evidence; reconcile actual current revision before acting.

Turn the narrow preset strip into a vertical percentage ladder: 75% · 30 × 60 → 166 × 90 px The immediate decision is whether to keep the reported override, choose a preset or adjust precisely. On the 172 × 640 portrait display, give each preset a full-width row with room for its physical key hint. Allocate most available height to the ladder and keep precision adjustment compact. On round displays, center the wrapped presets and give five-choice groups a balanced three-plus-two arrangement at the pictured size. Keep four-choice groups compact. On rectangular panels, let the preset row take more of the available space than precision adjustment and remove the Universal height caps that strand space above Back and Stop. Preserve the short landscape action rail and inline controls. Center unavailable explanations without centering scrolling containers. The supplied images show reported feed at 100% only. Flow, speed, unavailable states, smaller round roots, unpictured panel sizes, hint clearance, focus reveal and observation refresh remain unverified. Check valid preset limits and device coverage separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Companion destination frames are needed to judge rail movement. No behavior, wording or routing changes are included.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../docs/research/screen-reviews/universal/override-overview.md). Historic evidence; reconcile actual current revision before acting.

# Override overview Source is `examples/interface-sets/universal/override-overview.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a01606b76147608abad79b871fa44dc67d24ae843a1853a3afccb190e1577018`). Precision adjustment, the unknown reported percentage and the first 50% preset fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `c2b7ec8bfd4ca33b7f403c267e9957b5f3e9bb3e45128d6cf5be71f0bbbceab9`. Missing reading and first preset fit. The next begins below. Historical desktop Universal browser replay JPEG SHA-256 `d6deddbbb6653f746269e9fa3840641b6aab61adc1948c0b7e2aaf02b3614a28`. All five presets, caveat and footer fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
