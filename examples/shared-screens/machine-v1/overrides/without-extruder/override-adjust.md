# Override adjustment — screen design history

**Source:** [override-adjust.yaml](override-adjust.yaml) · ID `machine-v1-overrides-without-extruder-override-adjust` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b8115dd35246302651d1697fdc0d47efab36c6165306a4722a9a386f7b0151b4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Change one running override (feed, flow or laser speed, chosen by parameter) in steps.

- Root kind: `container`.
- Component/node kinds in current source: `button` (119), `set_state` (81), `container` (72), `text` (49), `navigate` (42), `icon` (36), `machine_request` (21), `number_input` (21), `set_override` (21), `slider` (18), `back` (14).
- Current visible labels from authored roots (sample, not a render): `Override adjustment`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Now · no reading`, `5%`, `Requested percentage`, `Feed %`, `Flow %`, `Speed %`, `Presets`, `Set request from preset`, `Apply`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed %") : (parameters.override == "flow") ? ("Flow %") : ("Laser %")`, `session.operator_feed_percent ?? 100`, `session.operator_flow_percent ?? 100`, `session.operator_speed_percent ?? 100`, `range_operator_feed_percent`, `range_operator_flow_percent`, `range_operator_speed_percent`, `(parameters.override == "feed") ? ("Set feed %") : (parameters.override == "flow") ? ("Set flow %") : ("Set laser %")`.
- Current variant roots: 13 selector records, including: `{"priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"max_height": 159, "priority": 20, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"min_height": 160, "max_height": 240, "priority": 25, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))"}`; `{"when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "priority": 1}`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "round", "max_width": 319, "min_height": 160, "max_height": 319, "priority": 35, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))) ?? false)"}`; `{"shape": "round", "max_width": 319, "min_height": 177, "max_height": 319, "priority": 36, "when": "!(((parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))) ?? false)"}`; `{"max_width": 319, "priority": 40, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\"))", "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43, "when": "(parameters.override == \"feed\") || ((false) && (parameters.override == \"flow\")) || ((false) && (parameters.override == \"speed\")`.

Authored navigation examples:
- CNC: CNC operating modes > [Job] Job > [Machining monitor] Machining monitor > [Adjust feed] Override adjustment
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment
- Lathe: Lathe operating modes > [Job] Job > [Turning monitor] Turning monitor > [Adjust feed] Override adjustment

Outgoing authored navigation targets (sample): `shared/machine-v1/extensions.yaml`, `shared/machine-v1/connection/discovery.yaml`, `shared/machine-v1/common/stop.yaml`, `shared/machine-v1/overrides/without-extruder/override-presets.yaml`.

Direct incoming source references (3, not a reachability claim): [tune.md](../../common/tune.md), [override-overview.md](override-overview.md), [override-presets.md](override-presets.md).

Shared body for 3 explicit aliases: [cnc/override-adjust.yaml](../../../../interface-sets/cnc/override-adjust.md), [lathe/override-adjust.yaml](../../../../interface-sets/lathe/override-adjust.md), [plotter/override-adjust.yaml](../../../../interface-sets/plotter/override-adjust.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+5697/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+29/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+35/−24).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1820/−518).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 88. The Feed % images show a bold 100 and a mid-track thumb while the status says Now · no reading and Choose a value and Apply is disabled. The visual default is not a selected draft or a machine report. The 800×480 and 640×172 layouts have space to place track and exact value together. The 360 circle needs the existing vertical separation; 256×144 sensibly omits the track. The alternate flow and speed branches must not be exposed merely because their controls exist in the YAML. The historical keypad and knob alternatives do not improve this exact-plus-coarse arrangement. Proposal 1: key_value · revise | override-now-next | Use compact fixed-label Reported and Draft pairs where measured, with target-specific known nonnull report, explicit Stale/No reading and Draft not set for an absent session value. Use centered bound text on short roots. Identify the field's 100 as an initial edit value without seeding session state; derive percentage semantics from the verified override contract. Keep exact entry visibly editable. | key_value's inline expansion spreads its contents and a pair of them may overwhelm the 144p status line. No override-unit field is shown. The current 100 comes from a display fallback, not a stored draft. Proposal 2: slider · accept | range_operator_feed_percent and corresponding eligible override sliders | Use a labeled horizontal track with show_value:false and the existing exact input as the contrasting centered right-hand readout on 800×480 and 640×172. Retain the split vertical arrangement on the circle if track width or field fit fails; retain the working no-track 144p root. Keep change updating the selected session draft only, no commit request. Validate target-specific allowed ranges before relying on the authored 0–200 bounds. | Keeps fast adjustment and exact entry synchronized without adding another dial or sacrificing compact usability. Proposal 3: stack · accept | n10–n18 step actions and n23–n27 Presets/Apply | Give signed shortcuts equal growth, common icon/amount fit and a clear gap. On the wide bar enlarge tiny captions by fitting the complete page, retaining stable exit sizes. Keep Presets visibly distinct from Apply and add the reviewed percentage to Apply when it fits. Preserve feed-only Presets and disabled surface contrast without changing enabled state. | Makes the physical and touch workflow quicker and less ambiguous than two large undifferentiated action strips. Proposal 4: alert · revise | n7 and override-blocked | Use parameter-specific conditional warnings for verified capability conflicts or not_sent/uncertain outcomes, with brief normal text for pending and accepted. Require target/session correlation before attributing old results. Keep global plus target-specific capability, flow/speed opposing exclusions, nonnull in-range draft and pending guards. Retain speed's interface-limited fallback, and do not infer a flow workflow on an ordinary lathe. | A missing capability, target conflict, host refusal and lack of a draft are different. n7's session outcome may survive a controller switch, and an alert is unnecessarily large for routine waiting. Checks/uncertainties: Check CNC, lathe and plotter feed, flow and speed callers against actual selected roots. Confirm Presets stays feed-only and n24 remains false. | Exercise null, 0, 97, 100, 200, out-of-range, stale and mismatched telemetry. Check step-1 drag/detents, ±5 clamps, exact typed values, cancel, preset round trip and resize. | Verify only deliberate authorized Apply emits set_override with the matching target and reviewed session percent. No send from slider change/commit, typing or preset navigation. Test pending, denied, uncertain and acceptance without readback. | Check signed accessible names, physical input and touch fit, long captions and recovery context. | Actual target limits, report-unit schema, effective flow support and correlation of session-wide outcomes are not demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-adjust.yaml: 2.41-inch cnc/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-adjust.yaml: 2.41-inch lathe/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-adjust.yaml: 2.41-inch plotter/override-adjust.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-adjust.yaml: 1.85-inch round cnc/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-adjust.yaml: 1.85-inch round lathe/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-adjust.yaml: 1.85-inch round plotter/override-adjust.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-adjust.yaml: 3.49-inch bar, portrait cnc/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-adjust.yaml: 3.49-inch bar, portrait lathe/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-adjust.yaml: 3.49-inch bar, portrait plotter/override-adjust.yaml 4 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-adjust.yaml: 5-inch cnc/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-adjust.yaml: 5-inch lathe/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-adjust.yaml: 5-inch plotter/override-adjust.yaml 2 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #ranked-06
Source: [panel-changes.html](../../../../../docs/panel-changes.html#ranked-06). Historic evidence; reconcile actual current revision before acting.

Feed override: Drag to set the draft or type the exact value. Apply still sends the request.

### Historical comparison or proposal — astra-screen-design.html #override-adjust-2-1
Source: [astra-screen-design.html](../../../../../docs/research/astra-screen-design.html#override-adjust-2-1). Historic evidence; reconcile actual current revision before acting.

Center the proposed override and rescue the live reading: Presets · 60 × 288 → 166 × 137 px The operator needs to compare the proposed percentage with Now before applying it. Centering the editable number between equal steps makes that comparison easier across supported layouts. On the 172 × 640 portrait bar, Now visibly truncates 100% to 10… while the adjacent controls occupy almost the full height. Stack the reading, Presets and Apply vertically, giving the reading a dedicated full-width band and both actions equal remaining space. Keep the step controls inline and preserve the separate Back and Stop footer. Retain the compact landscape geometry and existing round margins. Center fallback explanations and large fallback tiles without changing their destinations. The unavailable states, compact round roots, alternate override parameters, focused cursor, longer values and unpictured sizes still need rendered verification. Check live observation refresh, valid preset limits, missing device coverage and companion navigation frames separately. Universal Large also needs a size-policy review because the requested threshold is above 800 × 600 while the generator minimum is 600 × 400. No behavior or eligibility changes are included.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Shared · without extruder · Feed override: Drag to set the draft or type the exact value. Apply still sends the request.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../../../docs/research/screen-reviews/cnc/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/override-adjust.yaml: # CNC Override Adjust Reviewed the historical initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md). Feed % fits at each size. Compact and round show the initial value, signed adjustments and Apply %. The field is weakly differentiated from a readout. Landscape also shows reported and requested values and both preset links. No override command was issued. See the [shared findings](../shared-causes.md). Alternate themes, focus, scrolled, disabled and native states remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../../../docs/research/screen-reviews/lathe/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/override-adjust.yaml: # Lathe override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../lathe/adjust-feed.md). SHA-256 `b0177fb1c8c70cece3da5a3c710615c99e8b22e866fd21ef03218c7d247ccbc9`. Alternate states and interactions need separate evidence. Historical compact Lathe browser replay JPEG SHA-256 `e63d98af715ff3a580810c476b31a2fd164b689cbef6e302047abebef2f72e2d`. The requested percentage, two presets and Apply fit. Historical round Lathe browser replay JPEG SHA-256 `6e52f152a6692c208b74f2d539dffa1ed6c4364c75658e24895177b8407220dc`. The percentage, presets and Apply fit.

### Existing Markdown review (recorded at earlier revision) — override-adjust.md
Source: [override-adjust.md](../../../../../docs/research/screen-reviews/plotter/override-adjust.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/override-adjust.yaml: # Plotter override adjust ## Exact browser initial image match at 1280×720 desktop This initial frame matches the JPEG bytes of an [inspected frame](../laser/adjust-feed.md). SHA-256 `ea8a09d8b8a4c5034b5c1b9aa7815d07f3ad7a3b3b11bfa6e531d0197ac7e4c1`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `983cc724ff2fc1288f4489c754390365f98f8e32793319c96700bcb3c8626ffd`). The editor presents the requested percentage, symmetric decrement and increment, and a separate dimmed Apply control. More readouts follow in the scroller. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical compact initial viewport Browser replay JPEG SHA-256 `67e00eb776e39f7bf295f1e82a200d583e3597b830a3c92b1467b6da08d6d584` for plotter. The requested percentage, 100 value, both adjustments and Apply fit above the scroll cue and fixed footer. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R23 R23-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 b8115dd35246302651d1697fdc0d47efab36c6165306a4722a9a386f7b0151b4. R23-S1-F5: Feed view shows Now · 75%, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.; R23-S1-F6: Feed view shows Now · 75%, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.. See docs/research/shift-notes.html#ref-R23-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 b8115dd35246302651d1697fdc0d47efab36c6165306a4722a9a386f7b0151b4. R23-S2-F5: Feed view shows Now · 125%, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.; R23-S2-F6: Feed view shows Now · 125%, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.. See docs/research/shift-notes.html#ref-R23-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 b8115dd35246302651d1697fdc0d47efab36c6165306a4722a9a386f7b0151b4. R23-S3-F5: Feed view shows Now · no reading, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.; R23-S3-F6: Feed view shows Now · no reading, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.. See docs/research/shift-notes.html#ref-R23-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S4 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 b8115dd35246302651d1697fdc0d47efab36c6165306a4722a9a386f7b0151b4. R23-S4-F5: Feed view shows Now · no reading, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.; R23-S4-F6: Feed view shows Now · no reading, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.. See docs/research/shift-notes.html#ref-R23-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 b8115dd35246302651d1697fdc0d47efab36c6165306a4722a9a386f7b0151b4. R23-S5-F5: Feed view shows Now · 95%, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.; R23-S5-F6: Feed view shows Now · 95%, but prominently displays 100 as an unselected draft/default; Apply is visually disabled. This may mislead a reader because the actual reading is much smaller. No action controls operated.. See docs/research/shift-notes.html#ref-R23-S5, exact trace and actual capture. No production change or physical qualification.
