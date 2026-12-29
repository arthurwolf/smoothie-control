# Override controls — screen design history

**Source:** [override-overview.yaml](override-overview.yaml) · ID `universal-large-override-overview` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c0a3b438fe620d8f7eace58c54b52e3e8a38a0f26be4c986e15c7b2fb61a1835` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

See one override's current value and open its adjustment.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `machine_request` (28), `set_override` (28), `container` (20), `text` (17), `navigate` (15), `icon` (9), `menu_link` (4), `back` (3), `divider` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Override controls`, `Waiting for the machine profile.`, `Available tools`, `Machine configuration`, `Back`, `Stop`, `Not available on this controller`, `Reported override unavailable`, `50%`, `75%`, `100%`, `110%`, `125%`, `25%`, `Precision adjustment`, `State`.
- Addressable binding references (sample): `(parameters.override == "feed") ? ("Feed override") : (parameters.override == "flow") ? ("Flow override") : ("Laser power scale")`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.overrid`; `{"when": "(parameters.override == \"feed\") || ((machine.interface_profile.extruder == true) && (parameters.override == \"flow\")) || ((machine.interface_profile.laser == true) && (parameters.override == \"speed\"))", "priority": 1}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Filament setup] Filament > [Print flow] Override controls
- Universal workspace > [Job] Job > [Review before start] Review job > [Focus / origin] Laser setup > [Feed override] Override controls
- Universal workspace > [Job] Job > [Review before start] Review job > [Media setup] Media setup > [Drawing speed] Override controls

Outgoing authored navigation targets (sample): `extensions.yaml`, `discovery.yaml`, `stop.yaml`, `override-adjust.yaml`, `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`.

Direct incoming source references (3, not a reachability claim): [filament.md](filament.md), [laser-setup.md](laser-setup.md), [media.md](media.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3447/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+8650/−3383).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+298/−7018).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+95/−70).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+2/−1).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+108/−46).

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

Catalogue case 341. At 800×480 five muted feed presets occupy roughly half the pane while Reported override unavailable is the only immediate explanation. The 360 view breaks 100%, 110% and 125% across lines, a real caption-fit failure. At 640×172 the preset row is cut by the viewport; 256×144 shows rail facts. Unlike override-presets.yaml these buttons issue direct requests. A persistent local selection highlight, segmented picker or automatic slider commit would misrepresent the operator's action and could obscure unconfirmed delivery. Proposal 1: stat · accept | n9 | Use a centered foreground stat captioned Reported with unit % only for the selected target's known non-null compatible value, choosing decimals that preserve the actual precision. Retain full text for greater precision, Stale and No reading without substituting a preset or draft. Keep the parameter-specific title and verify the meaning of Laser power scale before harmonizing its wording. | Makes current controller evidence the primary decision point rather than a group of potentially inactive presets. Proposal 2: stack · accept | n11–n24 preset buttons | Use centered equal-growth peer rows with fixed gaps and minimum widths measured for 125%. On round roots use a three-plus-two arrangement for feed/flow and two-plus-two for speed, keeping equal individual widths and complete percentages. On wider roots use one proportionate row with the reported figure above it and a neighboring, visually distinct Precision adjustment link below. Keep each existing direct typed action and exclusion predicate; label the group as immediate presets. | Prevents broken percentage labels and distinguishes direct commands from navigation without replacing them with a misleading selected state. Proposal 3: alert · accept | override-blocked, n7 | Bind a small nonclosable alert to verified unsupported/conflicting capabilities and not-sent or uncertain outcomes. Include the flow-versus-speed exclusion currently omitted by override-blocked. Keep pending and accepted visible separately. Diagnose the gray fixture against actual effective enablement and host permission; do not invent a readiness gate or enable buttons for visual contrast. | Explains unavailable actions independently from absent telemetry and avoids a misleading success indication. Proposal 4: scroll_area · accept | Precision adjustment | Place overflowing preset rows and the existing profile-filtered precision route in one vertical viewport, with clear scroll affordance and fixed exits. On the short bar fit the report and at least one complete preset row before secondary content. Do not add internal button scrolling. | Retains quick access to both immediate presets and exact editing despite constrained height. Checks/uncertainties: Inspect all three parameter roots, including invalid/missing override handling rather than falling through to Laser. Verify the controller contract for override.speed before calling it power or speed. Keep profile-filtered precision navigation separate. | For feed and flow test 50/75/100/110/125; for speed test 25/50/75/100. Preserve global and target capability checks, mutual flow/speed exclusion, per-target pending state and suppression of a freshly matching observed value. | Use zero, fractional, stale, missing and off-preset synthetic reports. stat supports only 0–3 decimal places and literal unit/caption; guard its visibility and use full-precision text for other observations. Never update the displayed actual from a session draft. | Check denial, acknowledged unchanged, uncertain outcomes, remapping/session changes and no replay. Inspect exactly one matching set_override per permitted activation and none from Precision adjustment, which pushes override-adjust.yaml with that parameter. | Compare measured 3+2 widths with a balanced four-cell speed arrangement on round, preserve closed percentage labels, separate touch targets, physical focus/scroll and fixed exits. Check 800×600, 1024×600 and larger eligible dimensions. | Only an unavailable feed observation with grey controls is shown. The actual disabling cause, supported per-target limits, and whether the screen has access to host refusal semantics remain unverified. The historical slider proposal belongs in draft adjustment, not these one-tap requests.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/override-overview.yaml 8 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/override-overview.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/override-overview.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/override-overview.yaml 12 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/override-overview.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-23
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-23). Historic evidence; reconcile actual current revision before acting.

Override controls: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Override controls: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — override-overview.md
Source: [override-overview.md](../../../docs/research/screen-reviews/universal-large/override-overview.md). Historic evidence; reconcile actual current revision before acting.

# Feed override Historical round browser first frame at 360×360 with the synthetic profile (JPEG `64fa36dbfe4ddae0376142025eafc5044fc1b9ece04563a73460041cf7d516ee`). The title, Precision adjustment, missing reported percentage and first preset are readable. Additional presets continue below the initial scroller edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `240cd274b7b6dcf1903eb203a8a5c4a6887d081f9f8260cf35ebed2efc9d8c9e` for universal-large. Precision adjustment, the unset reported value, five presets and the request advisory fit beside the status sidebar. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `c95f1d9471bab51b30b6144292503b4d5a4b359de9224e774717cb9fff575745` for universal-large. The precision link, missing report and 50% row fit. The 75% row begins at the scroll cue above the footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
