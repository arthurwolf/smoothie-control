# Spindle — screen design history

**Source:** [spindle.yaml](spindle.yaml) · ID `machine-v1-common-spindle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9e8a432a00d3c8e41e70d5f32ec27e8291e6c76618e42f517ff79526b2e6ad82` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the spindle speed or stop it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (120), `machine_request` (88), `set_output` (88), `text` (50), `container` (49), `stack` (28), `navigate` (24), `back` (8), `empty_state` (8), `icon` (8).
- Current visible labels from authored roots (sample, not a render): `Spindle`, `Spindle 0–1`, `Spindle RPM`, `Output mapping`, `Output control not permitted`, `Off`, `500 rpm`, `1000 rpm`, `3000 rpm`, `6000 rpm`, `Off · 0%`, `0 % spindle output`, `10%`, `10 % spindle output`, `25%`, `25 % spindle output`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Lathe: Lathe operating modes > [Prepare] Turning preparation > [Turning setup] Turning setup > [Spindle] Spindle
- CNC: CNC operating modes > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Spindle] Spindle
- CNC: CNC operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindle] Spindle

Outgoing authored navigation targets (sample): `shared/machine-v1/outputs/without-extruder/output-setpoint.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (9, not a reachability claim): [peripherals.md](../../../interface-sets/cnc/peripherals.md), [spindles.md](../../../interface-sets/cnc/spindles.md), [peripherals.md](../../../interface-sets/laser/peripherals.md), [spindles.md](../../../interface-sets/laser/spindles.md), [peripherals.md](../../../interface-sets/lathe/peripherals.md), [spindles.md](../../../interface-sets/lathe/spindles.md), [turning.md](../../../interface-sets/lathe/turning.md), [peripherals.md](../../../interface-sets/plotter/peripherals.md), [spindles.md](../../../interface-sets/plotter/spindles.md).

Shared body for 4 explicit aliases: [cnc/spindle.yaml](../../../interface-sets/cnc/spindle.md), [laser/spindle.yaml](../../../interface-sets/laser/spindle.md), [lathe/spindle.yaml](../../../interface-sets/lathe/spindle.md), [plotter/spindle.yaml](../../../interface-sets/plotter/spindle.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+5685/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+875/−1088).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+53/−27).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+65/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1097/−232).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 97. The normalized fixture shows a large Spindle 0–1 editor link and six visually equivalent immediate output buttons. At 800×480 and 360 round these form two columns; 256×144 and 640×172 use three. Off · 0% is easy to confuse with a preset. No resolved output identifier or measured speed is visible. More seriously, an absent explicit spindle_slot currently falls back to the profile output. The RPM and normalized branches must remain distinct across CNC, laser, lathe and plotter. Proposal 1: key_value · revise | n13; n14; n9; n10 | Resolve -1 through the profile; for explicit slots require the actual entry and verified identity/unit correspondence, without default substitution. Show Output with the resolved ID and unit using bindings.value, or wrapping text for longer IDs. Keep Edit RPM and Edit 0–1 only for the matching profile output and unit, preserving output=spindle or spindle-normalized. Block conflicting mappings explicitly. | The identity correction is essential, but the existing editor accepts an output argument rather than a demonstrated device argument. key_value has a static label and an 80-character bound value limit. Proposal 2: stack · accept | spindle_presets_1; spindle_presets_5; n15; n21 | Keep zero in a separate visible, labeled, bordered Off row adjacent to the identity and outside the nonzero scrolling region. Arrange the remaining presets in equal-growing row stacks with measured minima and consistent gaps; wrap into additional rows where necessary. Preserve zero's own delivery guard and unit, independent of nonzero pending state. | Makes the de-energizing request easier to find and less likely to be mistaken for a preset; uses another row on small panels. Proposal 3: slide_to_confirm · revise | n16–n19; n22–n26 | Stage a local immutable target/value/unit and controller context, not an output request. Use a warning slide only where adjustment and separate confirmation are proven accessible; otherwise use explicit review, Cancel and named confirmation buttons. Recheck the original guards, limits, authority, context and armed state on final activation. Explicitly invalidate on Off, detour, mapping or interlock change and recovery. Timeout must disarm; do not assume it clears the staged draft. | Deliberate review is warranted for energizing presets, but slide_to_confirm retains armed state when disabled, has no timeout event and does not support every physical input scheme. Its 120px minimum track and 56px medium height constrain micro review. Proposal 4: alert · accept | locked-set-output; n6; n7; output_delivery_guidance | Use small nonclosable error/warning alerts for not-sent, uncertain and verified denial states. Keep separate labeled Setpoint and Off outcomes, including mixed states; preserve pending and accepted copy outside the alert and never translate acceptance into stopped or at speed. | Avoids losing the less severe result to compact priority logic and separates capability from actual permission. Proposal 5: scroll_area · revise | Spindle preset body | Use one labeled fill scroller for editor/preset content, replacing it with review content while reviewing. Reserve Off and shell first, use short persistent outcome text, and keep the reviewed identity visible with confirmation. Avoid a nested sheet scroller. | Fixed status, Off, review and exits can exhaust 144px; the review cannot be pushed below an inaccessible viewport. Checks/uncertainties: Exercise -1 and every slot 0–15, absent/reordered mappings, mismatched units, and all four callers. Verify normalized 0.1/0.25/0.5/0.75/1 versus RPM 500/1000/3000/6000. | In simulation verify selection, drag and cancellation send nothing; only final confirmation sends one matching set_output. Off remains independently guarded, never a substitute for Stop. | Check simultaneous Setpoint and Off outcomes, pending repetition, uncertain delivery, denied authorization, physical-input fallback, resize and Back. | No RPM render, controller limits, per-request correlation or exact-editor context contract is shown. Historical knob proposals here and on Tune cannot safely replace exact entry or authorize immediate output changes.

### Historical comparison or proposal — component-adoption-gallery.html #spindle-percent
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#spindle-percent). Historic evidence; reconcile actual current revision before acting.

Choose a fraction of full output: Earlier version. The screen source has changed since this capture. All six percentages fit on the circle. Off is labelled at zero and the numeric editor stays above the presets. Test 096 checks the zero request for both units, the selected output and a missing mapping. The action definitions and enable conditions match across all 25 layouts.

### Historical comparison or proposal — component-adoption-gallery.html #spindle-rail
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#spindle-rail). Historic evidence; reconcile actual current revision before acting.

Reach the highest speeds on the long panel: Earlier version. The screen source has changed since this capture. The editor stays above two rows of three percentage presets. The last row used to fall below the scroll boundary. In speed mode the same space holds five presets. Simulation test 096 checks both units and the visible bounds of each preset after resize. The 170 long-panel renders exercise the percentage layout.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/spindle.yaml: 3.49-inch bar, landscape cnc/spindle.yaml 12 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/spindle.yaml: 3.49-inch bar, landscape lathe/spindle.yaml 12 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/spindle.yaml: 2.41-inch cnc/spindle.yaml 14 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/spindle.yaml: 2.41-inch lathe/spindle.yaml 14 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/spindle.yaml: 1.85-inch round cnc/spindle.yaml 14 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/spindle.yaml: 1.85-inch round lathe/spindle.yaml 14 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/spindle.yaml: 3.49-inch bar, portrait cnc/spindle.yaml 14 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/spindle.yaml: 3.49-inch bar, portrait lathe/spindle.yaml 14 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s18
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s18). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/spindle.yaml: Spindle: A rotation symbol identifies the spindle. It distinguishes this output from tool selection while preserving the visible mapping and speed controls.

### Historical comparison or proposal — astra-screen-design.html #spindle-1-6
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#spindle-1-6). Historic evidence; reconcile actual current revision before acting.

Give spindle presets the space spent on mapping: Now fully in view — Off, 500 rpm Make Output mapping a compact inline label and value on wide and short displays, freeing vertical space for speed choices while keeping the selected spindle identifiable. Tighten the unusually large preset gaps on the landscape bar and reduce mapping padding on the smallest displays. Keep narrow portrait and round mappings stacked to protect long values. On Universal Large, center the machine state and put progress beside its percentage heading. Preserve disabled speed presets, scrolling, Back and Stop. The pictured fixture shows enabled percentage controls below disabled speed choices. Check device capabilities, valid preset limits and live feedback before changing that behavior. Unpictured compact variants, long mapping names, populated device and alarm states, rail continuity between destinations and the largest displays need verification. Review Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum.

### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../../docs/research/screen-reviews/cnc/spindle.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/spindle.yaml: # Spindle Historical initial browser replay of `spindle.yaml` through the synthetic CNC profile. The [capture matrix](browser-capture-matrix-2.md) identifies the original default-theme scenes at 256×144, 360×360 round and 1280×720. Both setpoint links appear in all geometries. On landscape the RPM quick buttons appear alongside a normalized-output advisory for the synthetic mapping, so verify whether disabled controls are clear in both actual unit variants. Review lower content and mode guards without issuing output commands. Other themes, native rendering and physical input remain open. The two setpoint destinations use the [shared spindle editor captions](../host/spindle-editor-captions.md). ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `6ee910dca97593f225c7dac303856ee5ce2deed08940e080736566e92ba4e4aa`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `b497a6c7290745bb2d86a316f0c017084c192ca221ce68b1173f25aa23d4d2c2`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../../docs/research/screen-reviews/laser/spindle.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/spindle.yaml: # Spindle The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `c589d7005ad4d365486b571b126d54678799b085e5fdec9e5f65492dc8cbc74d` | [Reviewed frame](../prusa/spindle.md) | Historical 144p browser replay JPEG SHA-256 `987079fb99cd161fa93223c9dd8ef8506de21971b807f4956a911ff8a4729610` for laser. The initial viewport is byte-identical to the frame documented in the [plotter spindle review](../plotter/spindle.md). Interaction is tracked separately. Historical desktop Laser browser replay JPEG SHA-256 `c3fb3c0bdd8d8909519bc0b6e95e3db28a36f61ff21f93e54c0868bfed035b81`. Both editor routes, output mapping, subdued presets and normalized-output guidance fit above the footer. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `4de96c8635e29837c311a6e59c7400f24068b6aee57502a331a46bf4412fab03`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `7a52182d7067f36135e25764702a9715637df1e2b97eee75afed767125698682`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../../docs/research/screen-reviews/lathe/spindle.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/spindle.yaml: # Spindle Source is `examples/interface-sets/lathe/spindle.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6365e63aa950c32493d46d224e1d6a0b7269871c176a196638f1b19e95c96d56`). The historical RPM editor caption omits its units. See the [shared caption repair](../host/spindle-editor-captions.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `987079fb99cd161fa93223c9dd8ef8506de21971b807f4956a911ff8a4729610` for lathe. The initial viewport is byte-identical to the frame documented in the [plotter spindle review](../plotter/spindle.md). Interaction is tracked separately. Historical desktop Lathe browser replay JPEG SHA-256 `a852ff21b128ddc25e08c47cad9ec801e3501f97cf13273b03aa38fed21a8317`. Both editor links, subdued presets and normalized output guidance fit. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `547d841192a8550546603240e623d12fee70059f2554cc3a0bb51d4f87a68e56`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `3835a19a178f1a52a335264614d3aa5f3aad962bddf501c692b51cac642468b6`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../../docs/research/screen-reviews/plotter/spindle.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/spindle.yaml: # Spindle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `a5308398dc138f5b3429197228078816c2956dd51c4159a3c961e8c57370a6b5`). The normalized and RPM editors use similar Numeric setpoint labels. The normalized label wraps to two lines. The warning about the explicit output mapping continues below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The two setpoint destinations use the [shared spindle editor captions](../host/spindle-editor-captions.md). ### Historical desktop initial viewport Browser replay JPEG SHA-256 `01b430f8822fb23afdddb7e76b0341a3528353b5fe1aa82b592aad418929fe34` for plotter. Both numeric editors, the RPM choices, and the normalized-output warning fit. Further normalized choices continue below the initial edge. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `987079fb99cd161fa93223c9dd8ef8506de21971b807f4956a911ff8a4729610` for plotter. Both setpoint routes and the complete output-mapping warning fit. The mapping card begins at the scroll edge above Back and Stop. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `2e10c6c3f525bbb0b68ec7e63c493bf0487515730cfe94728c9b2d1649776fbe`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `65fb04095087230d7343fa9ec72d24e4199ef66763ffa0b761243bfc9f82d7df`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R21 R21-S4 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 9e8a432a00d3c8e41e70d5f32ec27e8291e6c76618e42f517ff79526b2e6ad82. R21-S4-F5: Spindle not configured, Output control not permitted.; R21-S4-F6: Blocked assertion for unavailable mapping.. See docs/research/shift-notes.html#ref-R21-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S11 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 9e8a432a00d3c8e41e70d5f32ec27e8291e6c76618e42f517ff79526b2e6ad82. R21-S11-F5: Spindle not configured and output not permitted.; R21-S11-F6: Verified detected-spindle flag distinct from absent operational mapping.. See docs/research/shift-notes.html#ref-R21-S11, exact trace and actual capture. No production change or physical qualification.
