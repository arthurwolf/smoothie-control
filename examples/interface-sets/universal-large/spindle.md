# Spindle — screen design history

**Source:** [spindle.yaml](spindle.yaml) · ID `universal-large-spindle` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `7e59158d1595eb994d45b725cac0a6f1e82c14ae0c05dcaee6e53c431460ad8f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the spindle speed or stop it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (30), `machine_request` (22), `set_output` (22), `container` (18), `text` (18), `navigate` (10), `stack` (10), `menu_link` (4), `back` (2), `divider` (2), `empty_state` (2), `icon` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Spindle`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Spindle 0–1`, `Spindle RPM`, `Output mapping`, `Output control not permitted`, `Off`, `500 rpm`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Turning preparation > [Turning setup] Turning setup > [Spindle] Spindle
- Universal workspace > [Job] Job > [Machine observations] Status > [Details] Readings and controls > [Spindle] Spindle
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindle] Spindle

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `output-setpoint.yaml`, `stop.yaml`.

Direct incoming source references (4, not a reachability claim): [observation-center.md](observation-center.md), [peripherals.md](peripherals.md), [spindles.md](spindles.md), [turning.md](turning.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2769/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+376/−96).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+24/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4588/−886).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1444/−5811).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+243/−954).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+65/−28).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+98/−36).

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

Catalogue case 356. At 800×480 and on the 360 circle, Spindle 0–1 opens an editor but Off · 0% and five neighboring percentages are direct output requests. Their nearly identical visual weight obscures the difference between navigation, zeroing and energizing. The bar exposes only the editor and the top of a preset row; the micro preview shows only State/File. The simulated percentages are choices, not proof of actual spindle speed. The indexed fallback to the default output is a more serious issue than styling. Proposal 1: key_value · revise | n29 / n30 | Normalize omitted device only to the documented default -1. For 0–15 require an existing spindle_slot entry with a nonempty stable ID, validated spindle membership and compatible device unit. Display that ID and rpm or normalized 0–1 before controls, using wrapped text for long identifiers. Reject disagreement rather than falling back; restrict each existing editor push to its matching default output and unit. Capture identity, session and epoch for revalidation. | The proposed identity protection is necessary, but key_value has an 80-character value limit and neither the current default route nor slot-unit fallback proves that a selected device is still the intended spindle. Proposal 2: slide_to_confirm · revise | n32–n35 / n38–n42 | Treat this as a workflow change requiring command-contract review. Capture a local proposal only, show target/value/unit and an explicit Cancel/Confirm path usable without dragging. Use the slide only where its 120-pixel minimum track, 56-pixel medium height and adjustment input are proven. Bind disabled to verified guards; independently invalidate proposal and arming on context change, timeout, Off or departure. Only final guarded confirmation may dispatch the original literal value and unit. Preserve immediate independent Off. | A deliberate nonzero review is justified, but slide_to_confirm retains armed state when disabled, its timeout emits no cancel, and physical adjustment support and host permission/limit evidence are not established. It cannot itself guarantee the requested safety behavior. Proposal 3: stack · accept | spindle_presets_1 / spindle_presets_5 | Keep equal-growth gapped nonzero rows with measured minima. Place a distinct labeled Spindle off control next to the target above the rows in both unit branches. Retain the profile-matched editor route and separate global Stop… navigation; use a visible themed border for Off. | Makes the zero request easy to find rather than visually interchangeable with an energizing preset. Proposal 4: alert · accept | n6 / n7 / locked-set-output | Use nonclosable local alerts for denied/uncertain outcomes with separate zero and setpoint wording. Keep pending and accepted lines explicit and do not claim stopped or running without an observation. Separate unavailable capability from reported host denial. | Preserves the distinction between request acceptance and equipment state. Proposal 5: scroll_area · revise | Spindle RPM / Spindle 0–1 | Prioritize supported large workspaces. For valid short roots keep an identifiable Off and exits fixed, with one labeled vertical viewport for the editor, nonzero choices and review. Use separate review layout if necessary; never bury the target or confirm an offscreen proposal. | A fixed target, Off, confirmation and footer cannot all be assumed to fit a 144-pixel screen. Checks/uncertainties: Use non-actuating fixtures for default and slots 0–15, sparse/reordered devices, mismatched normalized/rpm metadata and removed slots. Check exact 500/1000/3000/6000 rpm and 0.1/0.25/0.5/0.75/1 normalized payloads, and zero with the corresponding unit. | Exercise pending Set versus Off, uncertain and out-of-order replies, host denial, rapid inputs, cancellation, expiration, session/epoch changes and no replay. Verify physical Select and safe Back throughout. | Compare actual eligibility and geometries, enabled/disabled edges and touch separation. Reject the historical knob here: its per-detent commit is not reviewed spindle actuation. | Controller limits, freshness, host concurrency and authorization signals, service confirmation, captured-context lifecycle and non-touch arming are not established by the excerpts.

### Historical comparison or proposal — component-adoption-gallery.html #spindle-rpm
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#spindle-rpm). Historic evidence; reconcile actual current revision before acting.

Set spindle speed in revolutions per minute: Earlier version. The screen source has changed since this capture. Off has a full row above the four speed choices. The numeric editor and navigation rail remain available. Test 096 checks the zero request for both units, the selected output and a missing mapping. The action definitions and enable conditions match across all 25 layouts.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/spindle.yaml 14 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/spindle.yaml 14 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/spindle.yaml 14 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/spindle.yaml 18 0.0 x 6.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/spindle.yaml 18 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #spindle-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#spindle-3-0). Historic evidence; reconcile actual current revision before acting.

Give spindle presets the space spent on mapping: Now fully in view — Settings, Settings · Fixed workspace rail Make Output mapping a compact inline label and value on wide and short displays, freeing vertical space for speed choices while keeping the selected spindle identifiable. Tighten the unusually large preset gaps on the landscape bar and reduce mapping padding on the smallest displays. Keep narrow portrait and round mappings stacked to protect long values. On Universal Large, center the machine state and put progress beside its percentage heading. Preserve disabled speed presets, scrolling, Back and Stop. The pictured fixture shows enabled percentage controls below disabled speed choices. Check device capabilities, valid preset limits and live feedback before changing that behavior. Unpictured compact variants, long mapping names, populated device and alarm states, rail continuity between destinations and the largest displays need verification. Review Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum.

### Existing Markdown review (recorded at earlier revision) — spindle.md
Source: [spindle.md](../../../docs/research/screen-reviews/universal-large/spindle.md). Historic evidence; reconcile actual current revision before acting.

# Spindle Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8f3dc6a82a3f5373a74b84c1d97a71d29af0bdee2e5ce8f6e32b1d5d25e3f16c`). The normalized and RPM editors use similar Numeric setpoint labels. The normalized label wraps to two lines. The warning about the explicit output mapping continues below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The two setpoint destinations use the [shared spindle editor captions](../host/spindle-editor-captions.md). ## Browser initial 1280×720 desktop The historical normalized mapping shows disabled RPM choices above the beginning of the percentage group. Check the current output Reference redesign before attributing this arrangement to the rebuilt interface. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `fd6049edf4634fc2e7104fcab4e49f7c0a43c8352aed321de76e11f806be5903`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `aebeed94e56ced29869eff7830a3bb169ad57fba3c927b7c97d09c90436692f6` for universal-large. Both setpoint routes and the complete output-mapping warning fit. The mapping card begins at the scroll edge above Back and Stop. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 6 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Spindle 0–1”, “Spindle RPM”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `04fe0d63fcead3832ec24a1f822aac5abc3198d3aeb493b894946cc003647459`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `b2a41d85f0b9102005a447176151fec0f49f949a874b9d5a8eb596208efbd4da`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. The dedicated menu showed the matching control in the simulated replay immediately after load. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks. The [current output preset review](../inventory/machine-health-workflow.md#quick-output-presets) records simulated delivery, independent Off and the panel layouts.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
