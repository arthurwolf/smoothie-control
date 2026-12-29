# Set G54 origin — screen design history

**Source:** [zero-confirm.yaml](zero-confirm.yaml) · ID `universal-large-zero-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `1fbf81a7cbe1111c2f49192e857cc88713077df99030d908d65ad151e73a3db9` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing G54 axes at the current position.

- Root kind: `container`.
- Component/node kinds in current source: `container` (14), `text` (14), `button` (10), `machine_request` (6), `navigate` (6), `set_work_offset` (6), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Set G54 origin`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Active system: Unavailable`, `Sets the chosen G54 axes to zero here.`, `Zero G54 X and Y`, `Zero G54 Z`, `Zero G54 X and Z`, `Back`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G54 origin…] Set G54 origin
- Universal workspace > [Tasks] Laser preparation > [Focus] Focus setup > [Set G54 Z origin…] Set G54 origin

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1099/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+76/−20).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2679/−254).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+46/−2751).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+60/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−3).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+158/−61).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/interface-sets/universal-large/zero-confirm.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 371. At 800×480 the G54 target and at-current-position consequence are readable, but Wait for status and an Idle rail conflict visually. Both XY and Z commands are disabled. The circle has a complete XY button and part of Z at the scroll boundary; the bar displays the active-frame line without commands, and micro exposes only the header, blocker and shell. The all and laser-focus z routes require different review, not a combined all-axis command. Proposal 1: key_value · accept | n23 | Use a foreground Active system pair with the existing valid 1–9 mapping and explicit stale/no-reading fallbacks. Keep G54 as the target in title and each command. Show any active-frame mismatch separately; never substitute the active frame for index 1. | Makes target versus active system clear with less wrapping than the current unavailable heading. Proposal 2: alert · revise | n5 | Separate the most relevant current readiness reason from session.work_coordinate_delivery, with nonclosable small warnings for genuine blockers and uncertainty. For scope z require a known active index 1 exactly as authored; distinguish missing versus different active frame. For all, display the actual active frame beside fixed G54 and flag mismatch for controller-contract review. Do not silently retarget, select a frame first, or authorize an unverified inactive-frame operation. Preserve n24's consequence before the final controls. | The existing all-scope guards do not require active G54, whereas scope z does. An alert cannot establish controller support for editing an inactive frame or safely change that policy by itself. Proposal 3: empty_state · accept | n25 | Replace only the command group when final visibility of n25–n27 is empty. Name the unavailable function, such as 'G54 Z not configured' for Z-only, using configuration status to avoid assuming missing mappings during loading. | Explains why no action appears without inventing Y or an all-axis operation. Proposal 4: scroll_area · accept | n26 | Put the frame, consequence and visible command alternatives first in a continuous task viewport. Keep exits fixed, improve themed disabled borders and use compact inline button symbols on short roots. Do not split scopes into pages. | Restores access to the complete Z action on the circle and a useful first decision on the micro panel. Proposal 5: stack · additional | n25/n26/n27 | Group only visible command buttons with measured gaps and nonshrinking target minima. On short wide eligible roots compare one context column beside a command column; on round retain a vertical sequence that reveals full button bounds. | Uses available width without putting distinct command scopes in a joined selector or implying that all must be executed. Checks/uncertainties: Exercise all and z with known G54, G55, extended G59.x, missing/stale/nonintegral frame, missing configuration, XY, Z-only, pure-lathe XZ and hybrid profiles. | In a non-actuating dispatcher check index 1 with only the original mapped XY, Z or XZ array, never empty, duplicated or whitespace-split invalid IDs. Verify Idle, timestamp, job exclusions, capability, host permission and pending guards and no replay on context change. | Check focus and touch isolation between XY and Z, return to each caller, resized overflow and family eligibility at 800×600, 1024×600 and larger. | Inactive-frame behavior, job-versus-zero delivery correlation and fresh position evidence are not shown. The supplied fixed G54 page has no Positions link; do not merge it blindly with the parameterized confirmation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/zero-confirm.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/zero-confirm.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/zero-confirm.yaml 9 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/zero-confirm.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-30
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-30). Historic evidence; reconcile actual current revision before acting.

Set G54 origin: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-large/zero-confirm.yaml · vector-defense · 800 9.62 9.26 +3.8% 37

### Historical comparison or proposal — astra-screen-design.html #zero-confirm-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-confirm-3-0). Historic evidence; reconcile actual current revision before acting.

Make the axis choice the visual center: Now fully in view — Motion, Settings, Settings · Fixed workspace rail Center the job restriction and consequence above the three equal choices so they read as one confirmation sequence. Keep paired-axis icons inline on normal panels to align all three labels, and strengthen the unusually small action labels and footer on Universal Small. Keep compact controls and the landscape action rail intact. On Universal Large, center the machine state within its own card and the confirmation copy over its action column. The pictured active-job restriction conflicts with the Idle sidebar and populated progress, so verify observation refresh and disabled-state behavior separately. Check combined-axis support, especially for lathe, and request companion navigation frames for rail movement. The narrow portrait title lacks a symbol. Unpictured compact roots, enabled actions and other display sizes remain unverified. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Set G54 origin: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../docs/research/screen-reviews/universal-large/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

# universal-large zero confirm ## Compact browser consequence copy Browser viewport 256×144, captured at the browser preview scale as 384×216 pixels. Both warning sentences and all three choices fit. No machine action was exercised. JPEG SHA-256 `ba8081ee7f26707e7e3809abeba790d9de63c04f7770be58718a4772749aa54c`. ## Round browser consequence copy 360×360 round viewport. Both warning sentences fit. The title is truncated in this capture. The third axis choice is below the initial scroll edge. These captures predate the [shared title repair](../shared-causes.md). No machine action was exercised. JPEG SHA-256 `889d67cb72adec4f18e01f4fcc619157e98a73deff1b5c6301aa0f041b12d490`. ## Desktop-width browser consequence overview 1280×720 initial browser viewport, inspected in the scaled overview. The warning and all three zero choices are visible simultaneously. The status sidebar and main content remain distinct. No machine action was exercised. JPEG SHA-256 `86a1a00d5eb486df4fb2ff2af3f203026a9ff780d31484e449702dc82453e1fa`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
