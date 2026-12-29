# Home Z offset — screen design history

**Source:** [z-offset.yaml](z-offset.yaml) · ID `machine-v1-common-z-offset` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `374e268c0b5469be22ced58d8388404d627a243a2371b4428bc005fa391cfe83` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set the home Z offset, applied at the next homing.

- Root kind: `container`.
- Component/node kinds in current source: `container` (41), `text` (34), `button` (32), `navigate` (16), `back` (8), `machine_request` (8), `number_input` (8), `set_state` (8), `set_z_offset` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Home Z offset`, `Home Z offset unavailable`, `Home Z offset in millimetres`, `Apply home Z offset`, `Temporary · not saved`, `Set a work origin`, `Back`, `Stop`, `0 mm`, `concat(text(session.z_offset ?? 0), " mm")`, `Draft home Z offset`, `Home Z`.
- Addressable binding references (sample): `session.z_offset ?? 0`, `concat(text(session.z_offset ?? 0), " mm")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 179, "priority": 20}`; `{"shape": "rect", "min_width": 540, "min_height": 160, "max_height": 220, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Z offset] Home Z offset
- CNC: CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Home Z offset] Home Z offset
- Lathe: Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Home Z offset] Home Z offset

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (4, not a reachability claim): [motion.md](../../../interface-sets/cnc/motion.md), [coordinate-center.md](../../../interface-sets/lathe/coordinate-center.md), [motion.md](../../../interface-sets/lathe/motion.md), [coordinate-center.md](coordinate-center.md).

Shared body for 2 explicit aliases: [cnc/z-offset.yaml](../../../interface-sets/cnc/z-offset.md), [lathe/z-offset.yaml](../../../interface-sets/lathe/z-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2409/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+62/−101).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+36/−30).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+10/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+139/−127).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/shared-screens/machine-v1/common/z-offset.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: diff -rq $S/b26/examples examples | grep -vc theme.yaml; git diff --stat -- examples/shared-screens/machine-v1/common/z-offset.yaml | tail -1; git status --short web native packages examples/interface-sets | grep -v yaml | head -60
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: for f in ('examples/shared-screens/machine-v1/common/z-offset.yaml','examples/interface-sets/cnc/probe.yaml','examples/interface-sets/universal/milling-preflight.yaml','examples/interface-sets/universal/operation-center.yaml'):
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ## examples/shared-screens/machine-v1/common/z-offset.yaml [('smoothie:button-fit', 'page')]

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 109. All four fixtures report Home offset unavailable on this controller and show a disabled Apply, yet the bare white 0 resembles a current offset. The 640×172 bar displays both 0 mm and a separate editable 0; the first comes from the same fallback, not a reading. The 800×480 field is large but lacks an explicit draft identity, and the micro and round layouts have little room for additional labels. This is a temporary home-offset editor, not Z jogging or work-origin zeroing. Proposal 1: fieldset · revise | z_offset; Apply home Z offset | Trial a plain small-gap fieldset with literal Draft home Z (mm) on roomy roots. Keep z_offset as the original number_input, -50 to 50, step 0.1, change→session.z_offset from screen.draft_z_offset. Use an adjacent noninteractive packaged edit symbol and contrasting field. Keep Apply's entire predicate independent, and the work-origin route outside. On micro prefer a compact persistent label. | fieldset adds mandatory medium padding and its disabled binding disables all descendants. A missing command capability does not establish that drafting is prohibited; the exact input's null-versus-zero semantics are essential. Proposal 2: label · revise | n7; n10; bar n9 | Use the enlarged exact field as the sole numeric display and a short Draft not entered versus Draft status derived from session.z_offset being null or present. Keep mm visible, with Applies at next homing and Temporary · not saved independent of eligibility. Preserve intentional zero as distinct from untouched fallback. | A second bound label repeating the edited number recreates the bar's duplicate readout. label does not guarantee centered text. Proposal 3: alert · revise | n5; n7 | Use concise nonclosable warnings for verified blockers where measured to fit. Preserve existing gates and require validation of an actual non-null current Z in mm, reviewed draft bounds and controller context before dispatch. Treat independent sent-value tracking as a contract requirement if unavailable; never claim acceptance means effective or saved. | A freshness/non-null Z guard and delivery-to-value association are not fully represented in the excerpt. Do not fabricate authority or outcome bindings. Proposal 4: stack · accept | z_offset; n9/n12 Apply; n11 | Use a stretch-aligned column for the input and Apply with a measured gap, and separate the work-origin link as secondary navigation. Retain two columns on the 640 bar, keeping draft and Apply on the left and timing/status plus the secondary link on the right. Prefer shorter task-specific labels over shrinking 256 targets. | Keeps the action tied to its value while preserving the useful alternative work-coordinate route. Checks/uncertainties: Check both aliases, null, deliberate zero, ±0.1, ±50, invalid/out-of-range input, exact physical and touch editing, cursor padding and signed value fit. | Exercise all job exclusions, Idle/timestamp, stale or missing Z, capability, authorization, pending and uncertain delivery. Only Apply sends one set_z_offset with the valid reviewed value. | Trace the shown null-clearing action before changing lifecycle. Verify work-offset detour, Back, resize and no replay on changed controller. | The draft-clearing trigger and reported current offset source are absent. Neither z_control nor a slider/stepper replacement preserves this exact entry and future-effect contract.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/z-offset.yaml: 2.41-inch cnc/z-offset.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/z-offset.yaml: 2.41-inch lathe/z-offset.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/z-offset.yaml: 1.85-inch round cnc/z-offset.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/z-offset.yaml: 1.85-inch round lathe/z-offset.yaml 5 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/z-offset.yaml: 3.49-inch bar, portrait cnc/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/z-offset.yaml: 3.49-inch bar, portrait lathe/z-offset.yaml 3 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #z-offset-2-7
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#z-offset-2-7). Historic evidence; reconcile actual current revision before acting.

Give Apply the full width of the offset: Now fully in view — Set a work origin On landscape bars, put the numeric field and Apply on separate full-width rows beneath the millimetre reading. The current split truncates the command and leaves little room for a signed decimal. Compact the adjacent status column so the alternatives have more room, retaining scrolling and the Back and Stop rail. Reduce excessive gaps on standard square, landscape and round layouts where the next action is obscured. On narrow portrait displays, give the editable value more height and separate the controls without stretching them across the entire screen. Leave the readable Universal Small round layout and micro landscape controls alone. The unsupported fixture cannot establish enabled editing, refresh, valid offset limits, focus reveal or whether zero is a genuine reading. Verify those states separately, including the unpictured compact round and intermediate landscape roots. The field still needs a persistent label and edit symbol, which require changes outside the permitted fields. Review the single onward destination on unsupported CNC and lathe screens, obtain companion frames for rail movement, and check Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../../docs/research/screen-reviews/cnc/z-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/z-offset.yaml: # CNC Z offset Historical initial browser replay of `z-offset.yaml` with the synthetic CNC profile and default theme. The [capture matrix](browser-capture-matrix-2.md) records the original scenes at 256×144, 360×360 round and 1280×720. The warning and draft value are visible at all sizes. Compact and landscape display the Apply committed Z offset caption intact. Round initially clips the action below the number input. Verify focus and guarded apply appearance with a synthetic fixture. No coordinate or machine action was activated. Other themes, native rendering and physical input remain open.

### Existing Markdown review (recorded at earlier revision) — z-offset.md
Source: [z-offset.md](../../../../docs/research/screen-reviews/lathe/z-offset.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/z-offset.yaml: # Z offset Source is `examples/interface-sets/lathe/z-offset.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `637f52abfeed12d46d4d58a8c54eb4939d534982a30cb8abe2b6a512525224ca`). The warning and draft value fit. Further actions require scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `9253054afdc93e1291e3cdca6c81759258127e57265aac4d204fcfea9ad1e9ad` for lathe. The initial viewport is byte-identical to the frame documented in the [marlin z-offset review](../marlin/z-offset.md). Interaction is tracked separately. Historical desktop Lathe browser replay JPEG SHA-256 `662f753caabe2f72b4fab358c9fa25b2e659842f9a16e1b86e66b27b881f9497`. The homing and persistence warning, draft and Apply action fit.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S5 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 374e268c0b5469be22ced58d8388404d627a243a2371b4428bc005fa391cfe83. R19-S5-F6: Home-Z draft zero, Apply disabled and Temporary not saved.; R19-S5-F7: Actual keypad typed 2.5.; R19-S5-F8: 2.5 local draft, Apply disabled.; R19-S5-F10: Reopened draft 2.5.; R19-S5-F11: Confirmed unchanged 2.5, Apply disabled.; R19-S5-F12: Keypad zero.; R19-S5-F13: Restored zero, Apply disabled.. See docs/research/shift-notes.html#ref-R19-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S6 actual operator navigation
Synthetic read-only browser preview lathe, esp-square; staged YAML SHA-256 374e268c0b5469be22ced58d8388404d627a243a2371b4428bc005fa391cfe83. R19-S6-F3: Home-Z draft zero; Apply disabled.; R19-S6-F4: Keypad typed -3.2.; R19-S6-F5: Escape left zero and disabled Apply.; R19-S6-F6: Retained zero verified.. See docs/research/shift-notes.html#ref-R19-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · M152 home Z subset / M153 cloud replay
Twenty native engine cases (keyboard Enter and synthetic host touch Done, ten layouts) distinguish text entry from the staged 0.2 mm draft, preserve the draft on Back/reopen and clear it on controller replacement. Apply remains disabled until commit and was never activated. The Draft and homing labels are inside clip bounds. No source change needed for the tested case, no real machine effect or pixel verification. [Exact runtime evidence](../../../../docs/research/shift-notes-iris-20261224/M152-M153-HOME-Z-DRAFT-CLOUD-20261229.json). Heater/fan comparison remains open.
