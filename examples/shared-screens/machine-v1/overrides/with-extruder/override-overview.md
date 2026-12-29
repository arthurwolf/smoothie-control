# Override controls — screen design history

**Source:** [override-overview.yaml](override-overview.yaml) · ID `machine-v1-overrides-with-extruder-override-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `897b43f9a0758030ae8f4b55528dd159a65e5c006555d7d23730bfb881ba4f67` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See one override's current value and open its adjustment.

- Root kind: `container`.
- Component/node kinds in current source: `button` (154), `machine_request` (98), `set_override` (98), `container` (65), `text` (49), `navigate` (42), `icon` (32), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override controls`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Reported override unavailable`, `50%`, `75%`, `100%`, `110%`, `125%`, `25%`, `Precision adjustment`, `Tools`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser power scale")`, `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser scale")`.
- Current variant roots: 13 selector records, including: `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "priority": 1}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters`; `{"shape": "round", "max_width": 479, "min_height": 320, "max_height": 479, "priority": 37, "when": "!(((parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_height": `; `{"max_width": 479, "priority": 41, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_height": `; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 44, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((false) `.

Authored navigation examples:
- Prusa: Home > [Filament] Filament > [Print flow] Override controls

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/overrides/with-extruder/override-adjust.yaml`.

Direct incoming source references (1, not a reachability claim): [filament.md](../../common/filament.md).

Shared body for 4 explicit aliases: [marlin/override-overview.yaml](../../../../interface-sets/marlin/override-overview.md), [printer/override-overview.yaml](../../../../interface-sets/printer/override-overview.md), [prusa/override-overview.yaml](../../../../interface-sets/prusa/override-overview.md), [smoothie-glcd/override-overview.yaml](../../../../interface-sets/smoothie-glcd/override-overview.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3943/−0).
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

Catalogue case 198. The pictures show no reported Feed override and five muted 50/75/100/110/125% controls, but no visible explanation of their disabled appearance. Precision adjustment remains available. On 800×480 preset tiles are disproportionately tall; at 360 the centered 3+2 arrangement has spare room below. At 256×144 the five captions fit narrowly, while the bar's 11 px pins leave substantial unused width. These presets send requests immediately, unlike the adjacent draft editor and separate preset-selection screen. Proposal 1: stat · revise | n9 | Use a centered Reported stat with unit:% only for a verified target-specific, known non-null numeric percentage exactly representable at the chosen decimals. Use bound exact text for higher precision and explicit Stale, No reading or invalid states. On 144p prefer a compact inline reported line if the stat's two rows displace commands. | stat supports at most three decimal places and takes its caption and unit at decode time. It cannot format unavailable readings or guarantee that the default zero-decimal display preserves fractional telemetry. Proposal 2: alert · accept | override-blocked / n7 | Show a nonclosable small warning for actual capability/exclusivity blockers and uncertain delivery, a distinct error for not_sent, retaining ordinary pending and accepted-request text. Derive reasons from the matching target's guards; keep profile error and Tools/Controller navigation separate. Reserve body space on short roots. | Explains disabled presets without attributing everything to missing telemetry or implying acceptance equals application. Proposal 3: stack · accept | n11–n24 / n26–n27 | Use small-gap stretch rows of equal basis-zero growing buttons; keep 3+2 centered on round and one row where measured to fit. Share spare height with the report and editor rather than oversizing presets. Give disabled faces a persistent themed boundary. Keep Precision adjustment visually distinct as navigation. | More legible targets without losing the per-button exclusions of separate requests. Proposal 4: label · additional | n11–n24 preset group | Where space permits, add a short foreground Set feed %, Set flow % or verified target-equivalent caption immediately above the direct-request buttons; retain distinct accessible action names for each percentage. Do not bind it to a draft. | Makes immediate commands distinguishable from the identically numbered draft presets reached through adjustment. Checks/uncertainties: Test legal 50/75/100/110/125 feed and flow requests and the authored 25/50/75/100 speed set only on supported roots. Confirm the current known value alone suppresses its matching request, not all other choices. | Check global and individual capability flags, flow/speed exclusion, missing reports, pending suppression, host refusal and uncertain delivery. Reconcile before retry without manufacturing completion. | Preserve the feed and qualifying flow Precision adjustment pushes; verify no speed editor is invented. Test four hosts, compact touch edges, rotary/joystick/button focus, return and resize. | The cause of the muted sample is not proven by the screenshot. button_group, segmented_control and radio_group items are decode-time and cannot reproduce independent live per-preset enable conditions; a slider would incorrectly change immediate-command semantics. Controller limits and actual speed exposure remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-overview.yaml: 3.49-inch bar, landscape marlin/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-overview.yaml: 3.49-inch bar, landscape printer/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-overview.yaml: 3.49-inch bar, landscape prusa/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-overview.yaml: 3.49-inch bar, landscape smoothie-glcd/override-overview.yaml 6 13.4 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-overview.yaml: 2.41-inch marlin/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-overview.yaml: 2.41-inch printer/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-overview.yaml: 2.41-inch prusa/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-overview.yaml: 2.41-inch smoothie-glcd/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-overview.yaml: 1.85-inch round marlin/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-overview.yaml: 1.85-inch round printer/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-overview.yaml: 1.85-inch round prusa/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-overview.yaml: 1.85-inch round smoothie-glcd/override-overview.yaml 8 5.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-overview.yaml: 3.49-inch bar, portrait marlin/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-overview.yaml: 3.49-inch bar, portrait printer/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-overview.yaml: 3.49-inch bar, portrait prusa/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-overview.yaml: 3.49-inch bar, portrait smoothie-glcd/override-overview.yaml 7 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-overview.yaml: 5-inch marlin/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-overview.yaml: 5-inch printer/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-overview.yaml: 5-inch prusa/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-overview.yaml: 5-inch smoothie-glcd/override-overview.yaml 2 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #override-overview-1-1
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#override-overview-1-1). Historic evidence; reconcile actual current revision before acting.

Turn the narrow preset strip into a vertical percentage ladder: 75% · 30 × 279 → 166 × 90 px The immediate decision is whether to keep the reported override, choose a preset or adjust precisely. On the 172 × 640 portrait display, give each preset a full-width row with room for its physical key hint. Allocate most available height to the ladder and keep precision adjustment compact. On round displays, center the wrapped presets and give five-choice groups a balanced three-plus-two arrangement at the pictured size. Keep four-choice groups compact. On rectangular panels, let the preset row take more of the available space than precision adjustment and remove the Universal height caps that strand space above Back and Stop. Preserve the short landscape action rail and inline controls. Center unavailable explanations without centering scrolling containers. The supplied images show reported feed at 100% only. Flow, speed, unavailable states, smaller round roots, unpictured panel sizes, hint clearance, focus reveal and observation refresh remain unverified. Check valid preset limits and device coverage separately. Universal Large needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. Companion destination frames are needed to judge rail movement. No behavior, wording or routing changes are included.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../../../docs/research/screen-reviews/marlin/override-overview.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/override-overview.yaml: # Feed override Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d825d41febd88a7873f8462b8e0845d1d5e0b07e36c15ca0193048e5a8271bb4`). The title, Precision adjustment, missing reported percentage and first preset are readable. Additional presets continue below the initial scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-overview.md#browser-initial-1280720-desktop). SHA-256 `c9d2dcb3c0659dd5f7b913778067d9695b204f61a7f400bedf33a0d3d14fe5ca`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `6172fc30d63b518787f2626a94cd07244fec04ec43e48f4a78e0d5df3cacbef6` for marlin. The precision link, missing report and 50% row fit. The 75% row begins at the scroll cue above the footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../../../docs/research/screen-reviews/printer/override-overview.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/override-overview.yaml: # Override overview Source is `examples/interface-sets/printer/override-overview.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `5eabbb80ac0c1930ebc03b2268495542fa7b2ba901d128e20a2aa0dea433f61c`). Precision adjustment, the missing reported percentage and the 50% preset fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `6af66f970444f94a1393c2af46ed0b5aeb3f775e319f98979631f22a3ce233dd`. The missing value and first preset fit. The next preset begins at the scroll cue. Historical desktop Printer browser replay JPEG SHA-256 `eba155ea20bcc1c72b21351f6318dadb439a4ee9446c9943c68c12ed2f3281a0`. All five presets and the missing reported value fit.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../../../docs/research/screen-reviews/prusa/override-overview.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/override-overview.yaml: # Feed override Historical round browser first frame at 360×360 with the synthetic profile (JPEG `d825d41febd88a7873f8462b8e0845d1d5e0b07e36c15ca0193048e5a8271bb4`). The title, Precision adjustment, missing reported percentage and first preset are readable. Additional presets continue below the initial scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/override-overview.md#browser-initial-1280720-desktop). SHA-256 `c9d2dcb3c0659dd5f7b913778067d9695b204f61a7f400bedf33a0d3d14fe5ca`. Interaction and alternate states require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `aa8bd08959e54245bcfa295088d3422bfd7173776feb5951124caca482783194` for prusa. The precision link, missing report and 50% row fit. The 75% row begins at the scroll cue above the footer. No control was activated.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../../../docs/research/screen-reviews/smoothie-glcd/override-overview.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/override-overview.yaml: # Feed override Historical round browser first frame at 360×360 with the synthetic profile (JPEG `dd3f87585b60d02a697195d84636e1f3b18fb3bc7f3f222e07f08c92550d919d`). The title, Precision adjustment, missing reported percentage and first preset are readable. Additional presets continue below the initial scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop All five percentage presets fit with separate spacing. The reported override is unset. Precision adjustment, the profile-limit note and the fixed footer remain readable. This was a visual assessment of the historical initial frame. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `c9d2dcb3c0659dd5f7b913778067d9695b204f61a7f400bedf33a0d3d14fe5ca`. ## Browser initial 256×144 compact Precision adjustment, the unset reading and 50% fit. The historical down-scroll cue overlaps the partially visible 75% label at the bottom. Check this consumer with the current shared scroll-indicator repair. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `7acfd2eb353e9618cba19cfb4f9a6de3dbefb26134bb6b57e2869458665d5646`. ## Rebuilt compact replay pending The historical capture ledger identifies both the Feed alias (`feed.yaml`) and the parameterized `override-overview.yaml` runtime route. A rebuilt replay must select the alias, wait for the runtime route with zero pending work, and compare the scroll cue bounds with the clipped preset rows. The initial scratch replay retained a wait for the Jog route, so its timeout says nothing about Feed. Two retries with the correct route were interrupted by Chromium closing before a settled frame was collected. Current verification of the historical overlap remains open. See the [shared scroll-indicator repair](../host/shared-scroll-indicator.md) for verified consumers. ### Rebuilt compact result Playwright's installed standalone Chromium headless shell completed the same replay against browser receipt `c5c5fb18aa344e68bcd85477892558b6`. The synthetic Smoothieware GLCD Feed alias settled to `override-overview.yaml` at 256×144 with zero pending work. JPEG SHA-256 `c4e2c893f69eed4c28b79743010022fbf5926bb36087a5861d92c32300a604dc`. The 50% preset is fully readable. The 75% row starts at y=110.8125 and runs behind the scroller's clipped edge. The bottom marker bounds are x=114–142 and y=118–124. The image still shows a fragment of the 75% caption immediately above the cue, which can look like overlap even if the marker and effective text clip do not intersect. Inspect the effective clip and scroll the row fully into view to distinguish a marker collision from a partial caption during continuous scroll. No machine actions were invoked. The rebuilt geometry confirms zero overlap. The initial 75% row clips from y=110.8125 through y=118, where the reserved marker strip begins. A downward wheel event of 45 browser pixels moves the row to y=80.8125–98.8125. Its whole 18 px row is then visible, and the screenshot shows the complete caption. Back and Stop stay at y=125–143 with unchanged bounds. The initial fragment is the scroller's partial next row. No values were selected and no machine requests were sent. | State | PNG SHA-256 | | --- | --- | | Initial | `6c188f978c451cb113afe71cc003bc29a4ece21ceeb0c9bd8ad334b08233e8e5` | | After wheel scroll | `a47d61f803b9b1ff80b0c138d5f0b260d743cb687979ff2d8414522c86cf0e32` |

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
