# Work coordinates — screen design history

**Source:** [coordinate-system.yaml](coordinate-system.yaml) · ID `universal-large-coordinate-system` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `421e97a502454c4ba24b2454e52c71f0abfbb0b0774c986dd2315c5351745c0c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select one work coordinate system (G54 to G59, passed in as a parameter) and review zeroing its origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (28), `container` (24), `text` (24), `navigate` (18), `machine_request` (12), `set_work_offset` (12), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `tag` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Work coordinates`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Active system: Unavailable`, `Select G54`, `Select G55`, `Select G56`, `Select G57`, `Select G58`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [G54] Work coordinates
- Universal workspace > [Tasks] Drawing preparation > [Drawing origin] Inspect work systems > [G54] Work coordinates
- Universal workspace > [Motion] Manual movement > [Work system] Select work system > [Set G55 origin…] Zero work origin > [Positions] Work coordinates

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `zero-work-origin.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md), [zero-work-origin.md](zero-work-origin.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2821/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4198/−2751).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+77/−3279).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+64/−52).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+47/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+192/−146).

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

Catalogue case 299. This is a parameterized frame detail, not a six-way picker. At 800×480 the readiness line sits above the workspace while the small Active system line belongs to the task, separating related evidence. The 360 G54 view visibly truncates all three No reading values. At 640×172 the selection label is almost entirely below the viewport; 256×144 spends the body on Idle. The existing final-else G59 title is unsafe for malformed parameters even though the six request buttons have explicit visibility checks. Proposal 1: stack · accept | n4, n5, n23, n25–n37 | Validate G54–G59 explicitly; never label an invalid parameter G59. For invalid input retain Work coordinates with an unavailable-target reason and no command. Place active-system body text and readiness inside the task column directly above the one matching Select button, then the separate origin-review link. Keep workspace geometry stable. | Makes current and intended frames comparable and prevents accidental cross-parameter interpretation. Proposal 2: tag · accept | n24 | Use null-safe comparison of validated active integer 1–9 with the requested system. Display the relationship explicitly, including when active is an extended G59.x frame; avoid duplicating an unknown line. | Makes the G54 title distinguishable from an actually applied G54. Proposal 3: alert · revise | n5 | Use independent nonclosable warning and delivery regions. Bind readiness to the exact timestamp, machine-state, excluded-job and capability predicates, distinguishing unreported status from an explicitly stale report. Keep each command's pending and already-active exclusions and display the latter through the relationship indicator. | The current n5 combines delivery and readiness and can mask a current blocker. Unknown machine state alone does not prove stale telemetry. Proposal 4: label · revise | n5, n42, n45, n48 | Use a bound delivery label only for verified request context, retaining pending, acknowledged, not_sent and uncertain meanings. Replace mismatched-frame tiles with one reason; for matching frames use centered wrapping primitive text in equal cells or full-width rows. Resolve each axis through the existing configured map. | No target or epoch is demonstrated alongside work_coordinate_delivery. An ordinary label cannot guarantee the proposed centered value layout. Proposal 5: scroll_area · revise | n23–n48 | Keep distinct vertically ordered actions on wide and round roots. On a fitted short rectangle trial adjacent buttons only with unambiguous command versus navigation styling, gap and complete labels. Use one labeled vertical scroll_area only for actual overflow and preserve shell exits. | The difference between selecting a frame and opening origin review matters more than symmetry between buttons. Checks/uncertainties: For G54 through G59 inspect exactly one visible Select and one origin link, indices 1–6 respectively, and zero-work-origin.yaml with the same system argument. Missing/invalid parameters must fail closed. | Exercise extended active offsets 7–9, unknown, stale, signed positions, configured X/Z only, target changes and late acknowledgments. | Test keyboard, touch, rotary, joystick and buttons, including origin-review return and resize with restored focus. Check rectangular eligibility above 800×600 separately. | Only G54 with missing status is pictured; parent conditions, target correlation and actual command authorization remain unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/coordinate-system.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/coordinate-system.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/coordinate-system.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/coordinate-system.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-27
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-27). Historic evidence; reconcile actual current revision before acting.

Work coordinates: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #coordinate-system-3-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-system-3-0). Historic evidence; reconcile actual current revision before acting.

Three-axis sightline: Now fully in view — Motion, Settings, Settings · Fixed workspace rail Make the active work position easier to compare before reviewing a zero request. Give all three axes one equal-width row on the 144p and large layouts, reclaim clipped readings on the landscape bar, and use the tall narrow panel for three full-width readings with larger values. Center the axis labels and readings together, including the round layouts where the last axis currently sits against the left edge. Reduce oversized action growth on Universal Small while retaining useful touch targets. Preserve disabled selection, review confirmation, scrolling, Back and Stop. The unpictured short rectangular and compact round variants use the same alignment treatment but need rendering checks. Verify long signed decimals, inactive systems, unavailable readings and the largest displays. The large panel also shows conflicting job states and a separated progress percentage, which require binding and wording review. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to assess navigation rail movement.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Work coordinates: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../docs/research/screen-reviews/universal-large/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

# Coordinate system Historical compact browser first frame at 256×144 (JPEG `fae1055edb21157c1a272aae95b5c00f657bfccab40e8927fbd7c513264e2ec5`). The G54 label, zeroing consequence and review action are readable. Select G54 is disabled in the fixture. No coordinate action was invoked. ### Historical Universal Large round initial viewport Browser replay JPEG SHA-256 `1007d0f7e609ddaa93622de5e02549e7d91862534e770f67ec88f36d64fa57c2` for universal-large. Select G54, its zeroing guidance and Review G54 zero request fit. No control was activated. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `1eaf3babdeac12ed4b5bdf9f0d15c2bc7e7c7b6c29fae01a4f1fcd6cf7e26534` for universal-large. The selection and zeroing guidance, review link, unset active system and X/Y/Z work observations fit. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
