# Mapped output controls — screen design history

**Source:** [output-editors.yaml](output-editors.yaml) · ID `universal-small-output-editors` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `238bab0b7fac6343046fbf7ff659a5c5247efe97729eaf4af85e6feff7e2318d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of precise output controls (hotend, bed, fan, spindle).

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (36), `container` (24), `text` (12), `back` (6), `icon` (4).
- Current visible labels from authored roots (sample, not a render): `Mapped output controls`, `Hotend setpoint`, `Build plate setpoint`, `Cooling setpoint`, `Spindle RPM`, `Spindle normalized`, `No output setpoints available`, `Back`, `Stop`, `Output controls`, `Output setpoints`, `Outputs`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Precision output controls] Mapped output controls

Outgoing authored navigation targets (sample): `output-setpoint.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+828/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+45/−15).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1604/−166).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+47/−475).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+56/−14).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+282/−306).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+12/−9).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 428. The chooser already displays Hotend setpoint, Build plate setpoint, Cooling setpoint and Spindle normalized as four distinct routes in the simulation. On 800×480 the full-width rows are tall; at 360 the approximately 52 px rows fit below a concise Output setpoints heading. The 256×144 targets are shallow but complete, and 640×172 offers unused horizontal room. The source has mutually exclusive RPM and normalized spindle alternatives, not five simultaneous devices. The actual task is selecting a numerical editor, so embedding sliders, toggles or direct output commands here would be inappropriate. Preserve the good prior appearance apart from demonstrated spacing and clarity issues. Proposal 1: heading · revise | Mapped output controls / Output setpoints | Use Output setpoints consistently where measured, retaining the adjustments symbol where it fits and a full accessible task name on the rotated Outputs root. Check the originating n6 in peripherals.yaml before changing its text; keep its exact push and preserve a visible gap between header and first surface. | A heading replacement can change title height and drop the concise rotated bar presentation. No new structural heading is needed on roots whose current title is already clear. Proposal 2: panel · revise | n6–n10 | Trial two measured equal columns at 800/640 with collapse of hidden alternatives; keep existing 360 and micro columns where they fit. Use Fan setpoint and, consistent with the provided editor's 0–1 range, Spindle 0–1 only for normalized output. Preserve both unit, nonempty mapping and slot comparisons. Audit explicit-device loss independently. Bypass at the entry only for a resolved safe navigation with unchanged output argument, no auto-activation and correct Back history. | Wrapping alone does not guarantee paired visible items, and the screen's default spindle fallback can conceal a missing explicit device. A sole editor bypass is not justified by a lone visible button without resolving its target and initial input behavior. Proposal 3: empty_state · accept | n14 | Center a small No output setpoints available state using the exact final OR of all five visibility predicates. Preserve the title and exits. Where the profile positively establishes missing spindle mapping versus an unsupported unit, describe that local reason without implying all hardware is absent. | Turns an empty chooser into a clear result rather than an apparently broken editor. Checks/uncertainties: Test zero, one, several and all supported outputs, including bed-only, missing spindle map, wrong or unknown unit, mismatched or disappearing slot and profile changes while focused. The empty predicate must remain the complement of the five route predicates. | Verify output-setpoint.yaml receives hotend, bed, fan, spindle or spindle-normalized exactly. Ensure reviewed device identity at arrival, no set_output on opening and no stale-device fallback. | Check physical and touch reach, translations, full normalized caption, 256 inset, round chords, 640 grouping and focus restoration on Back/resize. | The supplied route has no explicit device argument. Repeated-device behavior, parent visibility, eligibility of a safe bypass and actual disabled or empty configurations remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/output-editors.yaml 4 69.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/output-editors.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/output-editors.yaml 6 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/output-editors.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/output-editors.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — output-editors.md
Source: [output-editors.md](../../../docs/research/screen-reviews/universal-small/output-editors.md). Historic evidence; reconcile actual current revision before acting.

# Mapped output controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `adb1618c0cb2959de18321cf9693cb299f736d675ab9f4bd357d0d5f11fb0dd3`). The heading truncates, but the explanation and all five editors fit. Spindle RPM and Spindle normalized are separate destinations. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `a6bfaca9bfd3e5306c00dc5a82e7be89e69594e5ab59786edecce3f88bb29c5a` for universal-small. The output overview and all five mapped setpoint links fit. The body takes the full width. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `db210605456b65d0c1ee54d09d51d6dcbcab80794856eff0acb7016efc5509c9` for universal-small. The mapping advisory fits. Hotend setpoint is visible at the lower scroll edge, with the remaining links below it. No control was activated. ## Output editor navigation **Disposition: keep this navigation.** The current connected-idle replay exercised 15 push-and-Back journeys at 640×172, 172×640 and 600×450 through “Build plate setpoint”, “Cooling PWM”, “Hotend setpoint”, “Spindle RPM”, “Spindle normalized”. Back restored this screen instance and the activating control. No machine or plugin requests were emitted. Caller SHA-256 `5380338f159a4d41c39cf81701f1a209512c6a7262403dfbe16eb3c2a3762e67`. See the [editor review](output-setpoint.md) for destination evidence and [coverage ledger](../coverage.md#output-setpoint-feedback) for the disconnected fixtures. Other actions on this screen retain their own review status. ## Configured spindle unit **Disposition: improved, partially verified.** This menu offers the editor for the explicitly configured spindle unit. Source SHA-256 `29b768686c494551431210598013c57f5bc15f46ec1fa87e90d885953b9b2295`. The simulated RPM and normalized profiles each passed entry and Back at 640×172, 172×640 and 600×450. Losing the profile hid both spindle links and moved focus away from the hidden control. Restoring it brought back the matching link. An additional focus replay fully revealed the matching control at 256×144 and 360×360 round before activation. See [coverage and target packs](../coverage.md#output-setpoint-feedback) for the matrix and remaining renderer checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
