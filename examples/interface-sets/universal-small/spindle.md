# Spindle — screen design history

**Source:** [spindle.yaml](spindle.yaml) · ID `universal-small-spindle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `aabc34167df13489c774f4d3c2bf065202f8b7056aabe2884e4eddc42ff9df74` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the spindle speed or stop it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (105), `machine_request` (77), `set_output` (77), `text` (44), `container` (43), `stack` (23), `navigate` (21), `back` (7), `empty_state` (7), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Spindle`, `Spindle 0–1`, `Spindle RPM`, `Output mapping`, `Output control not permitted`, `Off`, `500 rpm`, `1000 rpm`, `3000 rpm`, `6000 rpm`, `Off · 0%`, `0 % spindle output`, `10%`, `10 % spindle output`, `25%`, `25 % spindle output`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation > [Turning setup] Turning setup > [Spindle] Spindle
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindle] Spindle
- Machine dashboard > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Spindle] Spindle

Outgoing authored navigation targets (sample): `output-setpoint.yaml`, `stop.yaml`.

Direct incoming source references (4, not a reachability claim): [observation-center.md](observation-center.md), [peripherals.md](peripherals.md), [spindles.md](spindles.md), [turning.md](turning.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2013/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+282/−72).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4401/−756).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1867/−2726).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+823/−1100).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+40/−22).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+53/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1053/−203).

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

Catalogue case 446. The normalized default-spindle simulation shows an editor link and six immediate output choices. At 800×480 the six tiles are generously sized but Off · 0% shares the same treatment as energizing presets. On 360 the three paired rows have large unequal-looking vertical gaps; 256×144 and 640×172 use three columns. The actual output mapping is not visible in these samples. The source resolves a missing explicit slot through the profile fallback, potentially retargeting a command; device-unit resolution for presets also differs from profile-only editor checks. This warrants priority over appearance. A knob would introduce an unverified continuous range and change direct-request semantics; historical slide confirmation needs separate safety review. Proposal 1: key_value · revise | n13/n14 and n9/n10 | Resolve -1 through the profile and explicit 0–15 slots through their actual record. Verify or capture stable ID and unit with session/epoch context before allowing requests; invalidate the review on removal or reorder rather than defaulting silently. Show a short Output pair or wrapping full ID beside the correct unit. Retain editor navigation only when the reviewed device matches the profile output and both unit sources agree, and verify that the editor can retain that identity. Keep spindle_unavailable for true absence or unsupported units. | A raw index is not a stable device identity. The current fallback is appropriate for an intentional default only, and the supplied editor receives an output kind, not a device ID. key_value also cannot hold an arbitrary-length identifier. Proposal 2: stack · accept | spindle_presets_1 / spindle_presets_5 / Off | Retain stretched small-gap rows with equal grow and basis for equivalent nonzero presets. Place the applicable Off action in a stable, distinct bordered target beside the editor on wide roots or on its own compact row, away from energizing choices. Align round rows consistently and refit pinned bar captions. Preserve direct zero actions and separate Stop navigation. | Makes the quickest de-energizing request unmistakable without falsely labeling it a protective stop. Proposal 3: slide_to_confirm · revise | n16–n19 and n22–n26 | Treat deliberate nonzero confirmation as an unresolved behavior/safety requirement, not an approved swap. Preserve the existing guarded request path pending a verified confirmation design. If a separately authorized trial uses slide_to_confirm, stage an inert immutable target/value/unit snapshot, display it outside the static label and check every original gate plus changed context at confirm. Require a demonstrably accessible alternative and reliable cancellation/invalidation before promotion. Off must remain independently available and must invalidate any pending review. | The proposed medium control has a 120 px minimum width and 56 px height, a static label and only confirm/cancel events. Timeout clears internal state without notifying the caller; disabled retains armed state. No lifecycle hooks for automatic safe disarm, authorization binding, target snapshot or equivalent two-button gesture are demonstrated. Changing direct presets to a staged operation is not a cosmetic change. Proposal 4: alert · accept | locked-set-output / n6/n7 / output_delivery_guidance | Use a nonclosable local warning for unsupported, denied or uncertain control. Keep both Setpoint and Off outcomes independently named even when simultaneous, preserving compact matching-outcome handling without dropping the lower-priority request. Acknowledgment must read as request acceptance, not measured speed or confirmed stop. | Prevents conflicting deliveries from falsely implying a stopped spindle. Proposal 5: scroll_area · accept | Spindle preset and review body | Where the reviewed value and feedback overflow, use one continuous labeled viewport for nonzero presets and review detail. Keep target, Off and fixed exits accessible, with visible focus reveal and no button scrollbars. | Fits safe review on micro panels without shrinking critical targets. Checks/uncertainties: Use machine-disabled request capture for default and slots 0–15, missing/reordered devices, conflicting profile and device units, lost capability and authorization, limits, session and epoch changes. Verify no unintended profile fallback. | For eligible activations compare exact 500/1000/3000/6000 rpm and normalized 0.1/0.25/0.5/0.75/1 values; Off sends zero in the resolved unit. Preserve separate zero versus nonzero pending gates and audit conflicting outstanding requests. | Test all delivery pairs, late acknowledgments and uncertainty without claiming measured stop. Check navigation to both exact editors, standalone Stop, touch edges, dragging, keyboard, rotary, joystick, buttons, scrolling and return on all four sizes. | Only device -1 normalized is pictured. Physical identity capture, supported limits, controller interlocks, confirmation requirements and actual runtime disarm behavior are not supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/spindle.yaml 12 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/spindle.yaml 14 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/spindle.yaml 14 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/spindle.yaml 14 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/spindle.yaml 14 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #spindle-2-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#spindle-2-5). Historic evidence; reconcile actual current revision before acting.

Give spindle presets the space spent on mapping: Now fully in view — 500 rpm Make Output mapping a compact inline label and value on wide and short displays, freeing vertical space for speed choices while keeping the selected spindle identifiable. Tighten the unusually large preset gaps on the landscape bar and reduce mapping padding on the smallest displays. Keep narrow portrait and round mappings stacked to protect long values. On Universal Large, center the machine state and put progress beside its percentage heading. Preserve disabled speed presets, scrolling, Back and Stop. The pictured fixture shows enabled percentage controls below disabled speed choices. Check device capabilities, valid preset limits and live feedback before changing that behavior. Unpictured compact variants, long mapping names, populated device and alarm states, rail continuity between destinations and the largest displays need verification. Review Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum.

### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../docs/research/screen-reviews/universal-small/spindle.md). Historic evidence; reconcile actual current revision before acting.

# Spindle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `de4b46c1047b567c597e0c4cac8d7fcfdbe091be06a88d342900a85d43ae570d`). Both numeric editor labels fit, but they are difficult to distinguish by unit. The mapping warning and output name fit. The off and RPM presets are visibly disabled. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The two setpoint destinations use the [shared spindle editor captions](../host/spindle-editor-captions.md). ### Historical desktop initial viewport Browser replay JPEG SHA-256 `019ccd50be2b6f005509b566177e549e93869f2f67fcdcf746a16025afee2d9a` for universal-small. Both numeric links and all RPM and normalized rows fit in the full-width body. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `b786002e2fcebd128d7fda51530a3de89fd57b622c9386da7cf43ea5f86e86bc` for universal-small. Both setpoint routes and the complete output-mapping warning fit. The mapping card begins at the scroll edge above Back and Stop. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `75dd7540a80a7bf68eeed97b1ff72d68345d9c3b6f2c7526188b7629cd70c60c`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `3b5c8f6ccb80eac0d9e65d710ee9dce0a757e172e757d54c18ac025e7caedaa3`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
