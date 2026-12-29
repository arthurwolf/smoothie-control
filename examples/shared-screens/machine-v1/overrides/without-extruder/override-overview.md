# Override controls — screen design history

**Source:** [override-overview.yaml](override-overview.yaml) · ID `machine-v1-overrides-without-extruder-override-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a64e1bba4fdb1554f12d94dffbce78fd2c54ed30a801986e05b8a8ed23a28098` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See one override's current value and open its adjustment.

- Root kind: `container`.
- Component/node kinds in current source: `button` (154), `machine_request` (98), `set_override` (98), `container` (65), `text` (49), `navigate` (42), `icon` (32), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override controls`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Reported override unavailable`, `50%`, `75%`, `100%`, `110%`, `125%`, `25%`, `Precision adjustment`, `Tools`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser power scale")`, `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser scale")`.
- Current variant roots: 13 selector records, including: `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))) ?? false)"}`; `{"shape": "round", "max_width": 479, "min_height": 320, "max_height": 479, "priority": 37, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_height": 160, "max_height": 319}`; `{"max_width": 479, "priority": 41, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_height": 320, "max_height": 479}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\")`.

Authored navigation examples:
- Plotter: Plot workflow > [Files] Files > [Review] Review job > [Media setup] Media setup > [Drawing speed] Override controls

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/overrides/without-extruder/override-adjust.yaml`.

Direct incoming source references (1, not a reachability claim): [media.md](../../../../interface-sets/plotter/media.md).

Shared body for 3 explicit aliases: [cnc/override-overview.yaml](../../../../interface-sets/cnc/override-overview.md), [lathe/override-overview.yaml](../../../../interface-sets/lathe/override-overview.md), [plotter/override-overview.yaml](../../../../interface-sets/plotter/override-overview.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3919/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+125/−100).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+18/−7).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+258/−170).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 89. This is an immediate override command screen, unlike the draft-only presets screen. At 800×480 the disabled 50–125% buttons are very tall while Precision adjustment is the most visually actionable element. On 360 a centered 3+2 arrangement leaves spare height. The 256×144 row fits, and 640×172 has tiny fixed percentage captions despite generous cells. The unavailable readout does not establish the reason for disabled controls. A slider, radio picker or segmented_control would imply draft selection or an active default rather than independent immediate requests. Proposal 1: heading · revise | n11–n24 immediate preset row | Identify the direct action with a compact Set feed now group heading on roomy roots, or incorporate Set feed into the existing short title on micro. Validate target arguments and retain interface exclusions. Do not assert that speed means laser power without the verified host contract. Keep the precision editor separate. | An additional heading above a known-target title and report may displace more important status, particularly on the bar. The default heading binding also calls every non-feed/non-flow target Laser power scale without confirming its semantics. Proposal 2: stat · accept | n9 | For known non-null percentage telemetry representable without precision loss, display a centered stat captioned Reported with unit %, no trend and suitable decimals. Retain explicit fallback text for stale, missing or more precise values. Never use session draft or requested percent as readback. Keep a compact textual fallback on 144p when needed. | Prioritizes actual state over the highlighted navigation link without manufacturing a gauge range. Proposal 3: alert · revise | n7 and override-blocked | Preserve global/target capability and opposing exclusions, each preset's reported-equality suppression and the pending guard. Use specific short blockers and nonclosable failure alerts only for established conditions, with independent accepted/pending wording. Do not hide or disable valid commands solely for missing telemetry. Keep the speed interface-limit root and validate other host eligibility before showing flow. | The displayed unavailable measurement is independent of request capability, and the session delivery key lacks visible correlation to a controller epoch. Proposal 4: stack · accept | n11–n15 and n26 | Use equal-growth command peers with stable gaps; on round retain a centered 3+2 layout but allot spare height to usable targets and the reported-state group. On the bar refit the tiny percentage text consistently across five buttons and center the precision link. Preserve independent enabled_when and exact authored target/value combinations. | Improves round and bar usability without confusing selection state with delivery or merging precision navigation into the command row. Checks/uncertainties: For CNC, lathe and plotter exercise supported feed 50/75/100/110/125, separately eligible flow values and the source's 25/50/75/100 speed definitions only in an actually supported branch. Verify one corresponding set_override per explicit eligible press. | Check null, stale, zero, high-precision and custom readings. Use stat only if its maximum three decimals preserve the reported value; verify equality blocking against the original raw value. | Test denied, pending, uncertain and acknowledged-without-readback states, target changes and session recovery. No automatic retry or session-draft mutation. | Measure 360 peer heights, 144p spacing, bar font refit, translated captions and all physical/touch access. Precision adjustment only pushes the feed editor. | Only the feed/unavailable-reading state appears. Actual process support, controller limits and the reason for the gray command row are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-overview.yaml: 3.49-inch bar, landscape cnc/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-overview.yaml: 3.49-inch bar, landscape lathe/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-overview.yaml: 3.49-inch bar, landscape plotter/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-overview.yaml: 2.41-inch cnc/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-overview.yaml: 2.41-inch lathe/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-overview.yaml: 2.41-inch plotter/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-overview.yaml: 1.85-inch round cnc/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-overview.yaml: 1.85-inch round lathe/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-overview.yaml: 1.85-inch round plotter/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-overview.yaml: 3.49-inch bar, portrait cnc/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-overview.yaml: 3.49-inch bar, portrait lathe/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-overview.yaml: 3.49-inch bar, portrait plotter/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-overview.yaml: 5-inch cnc/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-overview.yaml: 5-inch lathe/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-overview.yaml: 5-inch plotter/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-overview.yaml: plotter/override-overview.yaml · retro · 172 31.37 29.16 +7.0% 40

### Historical comparison or proposal — astra-screen-design.html #override-overview-2-1
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#override-overview-2-1). Historic evidence; reconcile actual current revision before acting.

Turn the narrow preset strip into a vertical percentage ladder: 75% · 30 × 279 → 166 × 90 px The immediate decision is whether to keep the reported override, choose a preset or adjust precisely. On the 172 × 640 portrait display, give each preset a full-width row with room for its physical key hint. Allocate most available height to the ladder and keep precision adjustment compact. On round displays, center the wrapped presets and give five-choice groups a balanced three-plus-two arrangement at the pictured size. Keep four-choice groups compact. On rectangular panels, let the preset row take more of the available space than precision adjustment and remove the Universal height caps that strand space above Back and Stop. Preserve the short landscape action rail and inline controls. Center unavailable explanations without centering scrolling containers. The supplied images show reported feed at 100% only. Flow, speed, unavailable states, smaller round roots, unpictured panel sizes, hint clearance, focus reveal and observation refresh remain unverified. Check valid preset limits and device coverage separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Companion destination frames are needed to judge rail movement. No behavior, wording or routing changes are included.

### Historical comparison or proposal — screen-layout-trials.html #saved16
Source: [screen-layout-trials.html](../../../../../docs/research/screen-layout-trials.html#saved16). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-overview.yaml: Feed override: Separate the reported percentage from the selectable percentages. Center precision adjustment in its large target.

### Historical comparison or proposal — screen-layout-trials.html #saved16
Source: [screen-layout-trials.html](../../../../../docs/research/screen-layout-trials.html#saved16). Historic evidence; reconcile actual current revision before acting.

Feed override: Separate the reported percentage from the selectable percentages. Center precision adjustment in its large target.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../../../docs/research/screen-reviews/cnc/override-overview.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-overview.yaml: # CNC Override Overview Reviewed the historical initial browser previews in the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [capture matrix](browser-capture-matrix.md). Compact shows 50% and 75%, with the historical marker touching the latter. Round truncates Feed override and leaves later presets below the fold. Landscape shows the five presets and the request advisory. See the [shared findings](../shared-causes.md). Current renders, alternate themes, editors, and physical behavior remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../../../docs/research/screen-reviews/lathe/override-overview.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-overview.yaml: # Override overview The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `64fa36dbfe4ddae0376142025eafc5044fc1b9ece04563a73460041cf7d516ee` | [Reviewed frame](../universal-large/override-overview.md) | Historical compact Lathe browser replay JPEG SHA-256 `01966eea21fa929ed8d3941fac0dd4463ca59bc1ddd1285d4236d9556b35c302`. The missing reading and first preset fit. The next preset starts at the scroll cue. Historical desktop Lathe browser replay JPEG SHA-256 `e31be4eae28df489d8c19ba31c5a9ed2251215d2f84856a37dbfd491480545d5`. The editor link, missing observation and all five presets fit.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../../../docs/research/screen-reviews/plotter/override-overview.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-overview.yaml: # Feed override Historical round browser first frame at 360×360 with the synthetic profile (JPEG `ed419032e04277a3be0ef1cb59dafcb80fda9ae02a96054671ebcd4951b3cfb6`). The title, Precision adjustment, missing reported percentage and first preset are readable. Additional presets continue below the initial scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-overview.md#browser-initial-1280720-desktop). SHA-256 `c9d2dcb3c0659dd5f7b913778067d9695b204f61a7f400bedf33a0d3d14fe5ca`. Interaction and alternate states require separate evidence. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-overview.md#browser-initial-256144-compact). SHA-256 `7acfd2eb353e9618cba19cfb4f9a6de3dbefb26134bb6b57e2869458665d5646`. Scrolled positions and action behavior require separate evidence.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
