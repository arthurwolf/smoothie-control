# Align media — screen design history

**Source:** [media-load.yaml](media-load.yaml) · ID `universal-large-media-load` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0753698bb0604ecbe73d34599a7a2819489af755510df345160ae08a47c63982` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Position the plotter media and set its origin.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `text` (24), `navigate` (17), `button` (12), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Align media`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Manual alignment · no crop-mark sensor control`, `Drawing coordinates unavailable`, `Registration not configured`, `Work origin`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Drawing preparation > [Media] Align media
- Universal workspace > [Job] Job > [Review before start] Review job > [Media setup] Media setup > [Align media] Align media

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `work-offset.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [media.md](media.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1545/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3247/−546).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+564/−3857).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+126/−67).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+11/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+344/−95).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-08 · Session input (authorship unverified), Claude agent-a2f2cb7c65ffd2f59 item 2d12f6c8-c2ff-4651-9cf8-f155f21b4fbd: Baseline for this delta: $S/next (full generator output of the state before this fork's edits; tree matches it for previously applied files). Earlier semantic-diff list between tree and generator output: $S/differ.sem (55 files differ semantically due to others' work, incl. plotter/job-review.yaml, universal-large/media-load.yaml); $S/sem.py is a semantic compare script; recheck tree vs $S/next for every file in the next→new delta before overwriting.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 329. At 800×480 three status lines precede two large centered navigation buttons. The unsupported crop-mark sensor text wraps while Work system unavailable competes with Registration not configured. At 360 Work origin is partly below the viewport, 640×172 shows the limitation and frame status but neither action, and 256×144 shows only general metadata. The next decision is whether to enter Motion or Work origin after seeing the active work frame and any valid drawing coordinates. No crop-mark observations or registration command are supplied. Proposal 1: heading · accept | n23 | Use a foreground h3 with a bound Work G… title using the existing integral 1–9 mapping, otherwise Work system unavailable. Put it before a compact manual-alignment limitation and preserve Registration not configured and the absence of crop-mark sensor control. | Makes the operative frame immediately evident without an alarm or instructional detour. Proposal 2: key_value · accept | n23 | Under a valid frame use X and Y inline pairs, each bound to its existing configured work_axes lookup; retain actual sign/unit, show Stale or No reading independently, and do not invent a missing configured axis. Suppress numerical pairs if the frame cannot be identified. | Separates unavailable axes and avoids losing the second coordinate in wrapping prose. Proposal 3: stack · accept | n25, n26 | Give Motion and Work origin equal grow and basis zero in a centered row where both captions fit; use the existing centered column on narrow roots. Keep navigation only. | Brings both decisions into the short bar's first useful region rather than requiring two tall strips. Proposal 4: scroll_area · revise | Align media | Place the bound Work heading and valid axis pair first, followed by the two existing actions and compact secondary limitation labels. On retained short roots trial a left frame/right actions layout. Use a single labeled vertical scroll_area for remaining overflow, nonshrinking rows, no obscuring fade and stable external exits. | Putting every limitation before the action group repeats the short-bar problem; a scrolling wrapper is unnecessary where the full group fits. Checks/uncertainties: Exercise offsets 1–9, null, fractional, out-of-range and stale. Verify the frame conversion reaches G59.3 and that invalid frames suppress work coordinates rather than displaying machine-axis values. | Check remapped X/Y, a single configured axis, zero, negative and large signed values, mixed reported units and independently stale axes. Legacy lowercase fallback should apply only when the entire configured map is absent. | Inspect motion.yaml and work-offset.yaml pushes without motion or zero requests. Return through Drawing preparation and Media setup to the same originating state, including any captured job review. | Compare translated text and icons, circular bottom chord, touch versus scroll, wheel and physical focus reveal, resize and family eligibility. | Only an unavailable work system is pictured. The configuration evidence for the static crop-mark and registration limitations is not supplied; retain their existing meaning without turning them into inferred sensor telemetry.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/media-load.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/media-load.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/media-load.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/media-load.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/media-load.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-09
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-09). Historic evidence; reconcile actual current revision before acting.

Align media: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #media-load-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#media-load-3-1). Historic evidence; reconcile actual current revision before acting.

Center the setup steps and bring progress onto one line: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Media loading offers Motion and Work origin while registration is unavailable. Center the registration status beneath the paired tiles, center the round display’s oversized left-aligned actions, and give the narrow portrait display larger exits. Keep short landscape rows inline and preserve their right-hand action rail. On Universal Large, place the progress percentage label beside its live value to reclaim vertical space for navigation, and center the state within its own group. Preserve filename space and scrolling. The generic Media title and missing narrow-screen title symbols need a separate wording and asset review. Verify unpictured compact and round roots, configured registration, long job names, rail movement across destinations, and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Align media: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — media-load.md
Source: [media-load.md](../../../docs/research/screen-reviews/universal-large/media-load.md). Historic evidence; reconcile actual current revision before acting.

# Media load Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Round browser initial frame at 360×360 (JPEG `3339d0f1b23acd8d64e7529fe9c486f05991d82356cbfe0cadaf63ec6f166546`). The heading is shortened. All four instruction steps fit, and Move carriage, Set origin, Back and Stop are visible. This capture predates the shared title and scroll-indicator repairs. ## Browser initial 1280×720 desktop The four ordered instructions fit on one line. Both links and the disabled alignment control are clear. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `948c23f44dc625b916c2ff009aca39949c2df00cd63fe25585024cc3eca8cea6`. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../universal-small/media-load.md#historical-compact-browser-followup). No control was activated. JPEG SHA-256 `6c83a97e12521bcff85fe102ceeb4f4c03e474c4f2ef61644f03bb0040cad0cc`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
