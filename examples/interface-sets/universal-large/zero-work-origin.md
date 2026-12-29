# Zero work origin — screen design history

**Source:** [zero-work-origin.yaml](zero-work-origin.yaml) · ID `universal-large-zero-work-origin` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f069d421f80c911bf8caefa3474af564a63269659497575d3d51c8440d1bdec8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing axes of a chosen work coordinate system (parameter) at the current position.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `machine_request` (36), `set_work_offset` (36), `container` (16), `text` (12), `navigate` (8), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `key_value` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Zero work origin`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Sets the chosen G54 axes to zero here.`, `Active system`, `Zero G54 X and Y`, `Zero G55 X and Y`, `Zero G56 X and Y`, `Zero G57 X and Y`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G55 origin…] Zero work origin
- Universal workspace > [Tasks] Laser preparation > [Focus] Focus setup > [Set G55 Z origin…] Zero work origin
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [G54] Work coordinates > [Set G54 origin…] Zero work origin

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `coordinate-system.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-system.md](coordinate-system.md), [laser-focus.md](laser-focus.md), [work-offset.md](work-offset.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+3478/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+6/−3478).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1391/−1).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+6/−4).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+32/−26).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+397/−240).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 375. The parameterized confirmation differs materially from zero-confirm.yaml: it includes Positions, smaller consequence text and a dynamic heading. At 800×480 the G54 consequence and Wait for status are undersized against the large command rows, and Active system shows an accent No reading. At 360 the third navigation row begins at the scroll boundary. The 640 bar shows context but no command; 256×144 shows shell facts. The twelve supplied system/scope combinations need independent target validation. Proposal 1: key_value · accept | n26 | Keep a foreground Active system pair with the existing 1–9 mapping, showing Stale distinctly from No reading. Make the explicit target in n4 and n23 independently validate G54–G59; never label an unknown route G59. Use normal body contrast for the consequence. | Separates the reported system from the one being edited and prevents misleading fallback identity. Proposal 2: alert · accept | n5 | Present a compact local non-closable blocker beside the confirmation. Evaluate readiness independently of prior session delivery and add explicit Z-scope active-target mismatch text. Keep delivery states pending, not sent, uncertain and accepted separate; do not infer post-zero state. Require review after changes to target, mappings, session or epoch. | Explains why a command is disabled and why a reported frame may not match the target instead of relying on a distant caption. Proposal 3: empty_state · accept | n27 | Compute the final visible command union over n27–n44. For an invalid parameter or scope show a target-specific invalid selection state and prevent dispatch or forwarding an invalid parameter to Positions. For valid targets with no eligible mapped group explain the missing axis configuration while retaining valid navigation. | Prevents an apparently normal G59 confirmation with no matching actions and distinguishes configuration from permission. Proposal 4: scroll_area · accept | n45 | Use a task-first continuous region for the active pair, consequence, filtered zero buttons and a smaller Positions link. Keep exits fixed, improve disabled button edges and use short-bar columns only where the complete frame/axis names remain legible. | Exposes the relevant command before generic rail context and keeps inspection available on smaller layouts. Proposal 5: heading · additional | n4 dynamic confirmation title | Where the single-line title loses the frame, compare a centered h2 heading with bindings.text using an explicit six-member G54–G59 allowlist and a generic Zero work origin fallback. Keep the title icon only where measured to fit and retain the existing compact text root if it fits better. | Avoids a misleading G59 fallback and protects the selected frame's distinguishing characters. Checks/uncertainties: Exercise all six systems with both all and z, plus invalid or missing parameters and malformed scopes. Validate defaults before interpreting omissions. Confirm invalid targets cannot forward to Positions or dispatch. | Cross-check n27–n32 XY, n33–n38 Z and n39–n44 pure-lathe XZ literal indices 1–6. Only valid mapped nonempty identifiers may reach zero_axes. Confirm scope z requires the matching known active index, and all-scope inactive-frame behavior is separately authorized by the controller contract. | Simulate stale reports, unknown timestamp, Alarm, non-Idle, every job exclusion, capability and host denial, pending, uncertain and acknowledged outcomes. Verify session delivery does not conceal a newer blocker or establish completion. | Confirm n45 pushes coordinate-system.yaml with the original validated system. Inspect Back from G55 Positions and distinct G54 entry paths, touch and physical offscreen reach, resize, and actual Universal Large eligibility. | The supplied images cover only G54/all. Parameter schema defaults, current controller restrictions on inactive frames, authorization and delivery correlation are not shown. The historical table or wizard patterns do not fit a specific guarded confirmation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/zero-work-origin.yaml 6 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/zero-work-origin.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/zero-work-origin.yaml 6 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/zero-work-origin.yaml 10 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/zero-work-origin.yaml 6 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #zero-work-origin-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#zero-work-origin-3-0). Historic evidence; reconcile actual current revision before acting.

Keep the active coordinate system in sight: Now fully in view — Motion, Settings, Settings · Fixed workspace rail The operator needs to confirm which work coordinate system will change before choosing an axis group. On the standard square and round displays, the reported system value falls below the visible area. A compact horizontal readout and tighter action spacing recover that space while preserving equal axis buttons and fixed Back and Stop controls. The landscape bar also needs tighter spacing to reveal its third action. On the narrow portrait display, larger axis controls use the available height and a stacked observation icon gives the long label more room, although truncation still needs verification. Center the status on the unpictured small round variant to match its existing active-system line. On Universal Large, place progress beside its percentage label and center the state within its card. Leave the already compact 144p and Universal Small square, round and landscape layouts unchanged. Verify unpictured sizes, enabled and unavailable states, longer active-system values, observation refresh, combined-axis support and rail consistency across destinations. Universal Large needs a separate size-policy review because the requested threshold is above 800 × 600, while the generator minimum is 600 × 400.

### Existing Markdown review (recorded at earlier revision) — zero-work-origin.md
Source: [zero-work-origin.md](../../../docs/research/screen-reviews/universal-large/zero-work-origin.md). Historic evidence; reconcile actual current revision before acting.

# Zero work origin Historical round browser first frame at 360×360 with the synthetic profile (JPEG `bac5c66dbe8e8bf0bb368fca35a264bd40a1c6ae8dc5d8c0c5e3ac76709cf29e`). The captured parameter resolves to G59. The title and all three disabled action labels reflect it consistently. The third action reaches the scroll boundary. Other parameter values are separate matrix cases. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `57a6da299ccd17a82967e77e888849a1cb97084a29c824fc05ebb1be9d0cba2c` for universal-large. The named-axis warning, three G59 action labels, unset observation and Review coordinate observations fit. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `32969582615963edda0b0c55d2b7422582d1724a506f35a598c75edb8e6baec3` for universal-large. The named-axis warning and three subdued zero actions fit. The next row starts at the scroll cue above the fixed Back and Stop footer. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
