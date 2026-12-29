# Override controls — screen design history

**Source:** [override-overview.yaml](override-overview.yaml) · ID `universal-small-override-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7f899fbe5581280f896c54a014c945dec8dcc230af0d740f53413d8e3692eacb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See one override's current value and open its adjustment.

- Root kind: `container`.
- Component/node kinds in current source: `button` (161), `machine_request` (98), `set_override` (98), `container` (65), `navigate` (49), `text` (49), `icon` (32), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override controls`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Reported override unavailable`, `50%`, `75%`, `100%`, `110%`, `125%`, `25%`, `Precision adjustment`, `Tools`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser power scale")`, `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser scale")`.
- Current variant roots: 13 selector records, including: `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.over`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"shape": "round", "max_width": 479, "min_height": 320, "max_height": 479, "priority": 37, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_pro`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"max_width": 479, "priority": 41, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))"`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine`.

Authored navigation examples:
- Machine dashboard > [Tasks] Print preparation > [Filament] Filament > [Print flow] Override controls
- Machine dashboard > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Feed override] Override controls
- Machine dashboard > [Files] Files > [Review] Review job > [Media setup] Media setup > [Drawing speed] Override controls

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `override-adjust.yaml`.

Direct incoming source references (3, not a reachability claim): [filament.md](filament.md), [laser-setup.md](laser-setup.md), [media.md](media.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2524/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4053/−2511).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+230/−288).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+121/−95).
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

Catalogue case 431. This overview includes direct set_override presets as well as navigation to exact adjustment. The five muted feed choices on 800×480 are approximately 240 px high; on 360 the centered three-plus-two arrangement leaves spare room below Precision adjustment. At 256×144 and 640×172 a five-across row fits, but the compact text and muted surfaces make the disabled cause difficult to infer. Reported override unavailable does not explain capability, delivery or same-value gating. A selectable button_group or segmented_control is unsuitable because the choices are immediate requests with independent live enable checks, not a locally selected setting. Proposal 1: key_value · revise | n9 | Use inline key_value on the short rectangles when the label and value fit, with literal Reported and bindings.value from the exact selected machine.overrides channel. On 800 and round compare a centered primitive caption/value group against stacked key_value, retaining stronger measured digits. Handle known non-null zero, stale and absent values independently. Keep n7 as request delivery, not measured application. | key_value's stacked mode aligns to start rather than center and its value uses body type. A direct substitution could demote the actual percentage or undo the centered round presentation. Proposal 2: stack · accept | n11–n24 preset buttons | Use stretched row stacks with small gaps and equal grow/basis for visible peers; retain centered 3+2 on round feed/flow and 2+2 for speed. Reduce the oversized landscape strips in favor of a centered report-and-command group. Give muted buttons a visible themed edge and identify these as direct Set actions, distinct from n26–n28 navigation. | Preserves independent interlocks and physical focus while making command versus editor unmistakable. Proposal 3: alert · accept | override-blocked | Use a small nonclosable warning with mutually exclusive reasons for unsupported target and conflicting flow/speed capabilities, mirroring the existing guards. Keep profile loading/error fallbacks and n7 outcomes separate; permit continuous body overflow if messages grow. | Explains disabled actions without treating a missing reading as a capability failure. Proposal 4: empty_state · additional | unavailable-reason / n10 / n11 | Use two mutually exclusive small fallback groups only on the existing unavailable roots: a profile error with Machine configuration→discovery.yaml, otherwise the appropriate waiting or unsupported status with Available tools→extensions.yaml. Retain the override-specific title and separate exits. | Makes the corrective route apparent without presenting disabled presets as an editable control or losing the profile distinction. Checks/uncertainties: Check all three routes: feed/flow use 50, 75, 100, 110 and 125; speed uses 25, 50, 75 and 100. Verify supported ranges and confirm the meaning of speed before choosing a laser speed or power label. | Capture exactly one matching set_override per eligible activation, none for a known equal preset, absent capability, pending or flow/speed conflict. Do not require a reading merely because it is unavailable visually, and do not infer acceptance from a local highlight. | Check Precision adjustment's override argument and extruder/laser gates, physical focus versus selected styling, touch boundaries, return, resize, uncertainty and controller recovery. Preserve Stop. | The muted sample does not establish which enable condition failed. No active preset, controller range, nonfeed route or reliable speed semantics are shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/override-overview.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/override-overview.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../docs/research/screen-reviews/universal-small/override-overview.md). Historic evidence; reconcile actual current revision before acting.

# Feed override Historical round browser first frame at 360×360 with the synthetic profile (JPEG `0d9060d035f2312f591f9b055d8fb64d5bf99546ff6a607baa9318883513c7cf`). The full title, empty reported percentage and presets through 125% fit. The lower marker indicates more content. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d2a02cbd3ae35b44096dae6b53c2e8376e2275ad875e1a589218b9d0ad7c99b3` for universal-small. All five percentage choices, the precision adjustment link and the controller range advisory fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `9082f2dcd3b492d4f72a9a2a402943852b03a099652ab3c30c1b35146f4ea012` for universal-small. The precision link, missing report and 50% row fit. The 75% row begins at the scroll cue above the footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
