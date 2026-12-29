# Universal workspace — screen design history

**Source:** [home.yaml](home.yaml) · ID `universal-large-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The start screen of this interface, showing machine state and the main tasks. Check that the most frequent actions are obvious.

- Root kind: `container`.
- Component/node kinds in current source: `container` (168), `text` (142), `navigate` (101), `button` (62), `menu_link` (28), `divider` (14), `icon` (8), `progress` (7), `time_remaining` (7), `status_led` (3).
- Current visible labels from authored roots (sample, not a render): `Universal workspace`, `Workspace`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Prepare`, `Files`, `Files on the controller`, `Current job`, `Move`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.door ?? "") == "open"`, `concat(text(machine.door ?? "No reading"), "")`, `machine.interface_profile.status == "ready" ? "No heaters configured" : "Heater configuration unavailable"`, `((machine.spindle.speed.value) ?? null) == null ? "No reading" : (concat(text(machine.spindle.speed.value ?? "—"), " rpm"))`.
- Current variant roots: 7 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5, "min_height": 160}`; `{"when": "machine.interface_profile.printer == true && machine.interface_profile.cnc != true && machine.interface_profile.laser != true && machine.interface_profile.plotter != true && machine.interface_profile.lathe != true", "min_width": 700, "min_h`; `{"when": "machine.interface_profile.cnc == true && machine.interface_profile.printer != true && machine.interface_profile.laser != true && machine.interface_profile.plotter != true && machine.interface_profile.lathe != true", "min_width": 700, "min_h`; `{"when": "machine.interface_profile.laser == true && machine.interface_profile.printer != true && machine.interface_profile.cnc != true && machine.interface_profile.plotter != true && machine.interface_profile.lathe != true", "min_width": 700, "min_h`; `{"when": "machine.interface_profile.plotter == true && machine.interface_profile.printer != true && machine.interface_profile.cnc != true && machine.interface_profile.laser != true && machine.interface_profile.lathe != true", "min_width": 700, "min_h`; `{"when": "machine.interface_profile.lathe == true && machine.interface_profile.printer != true && machine.interface_profile.cnc != true && machine.interface_profile.laser != true && machine.interface_profile.plotter != true", "min_width": 700, "min_h`; `{"when": "((machine.interface_profile.printer == true && machine.interface_profile.cnc == true) || (machine.interface_profile.printer == true && machine.interface_profile.laser == true) || (machine.interface_profile.printer == true && machine.interfa`.

Authored navigation examples:
- Universal workspace is the start screen of this interface.

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `connection.yaml`, `jobs.yaml`, `stop.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `operation-center.yaml`, `heater-presets.yaml`, `heaters.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+6734/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+170/−26).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+8148/−6685).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+2122/−4590).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1473/−494).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+373/−190).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2441/−1696).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-11-20 · Agent report (not independent verification), Claude c5524cc1-702d-4883-8b83-c8022f746178 item fc98f54b-3be8-43fd-a5a0-8479b0404d5f: - **Document limit:** the largest file, `universal-large/home.yaml`, is 235,018 bytes against the 262,144-byte `max_document_bytes` limit. Converting it adds about 1.2%, still under the limit, but headroom is only about 10%.
- 2026-11-26 · Agent report (not independent verification), Claude agent-a9de3616d8f24af20 item 4666110a-6836-4352-aea1-2d7521070737: - On the ni-vm host the module runs about 100 times slower than native code. The slowest screen (`universal-large/home.yaml`) took 2.9 s against 25 ms native, and memory peaked at 26 pages (1.6 MiB). The 10 s gate on the round board will be tight, possibly not met.
- 2026-11-26 · Session input (authorship unverified), Claude f9491bc6-4d2a-46a0-8d3b-483d32bbaaeb item f8f4b0cd-4184-4962-846d-d9d12f918958: - On the ni-vm host the module runs about 100 times slower than native code. The slowest screen (`universal-large/home.yaml`) took 2.9 s against 25 ms native, and memory peaked at 26 pages (1.6 MiB). The 10 s gate on the round board will be tight, possibly not met.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 312. The Hybrid 800×480 workspace exposes Tasks, Files, Job and Move promptly, but X/Y/Z/A readings are less prominent than the navigation and Settings occupies a separate strip above Back/Home/Stop despite a sidebar link. On 360 the main grid and heater shortcuts fit before the secondary observation boundary, with no primary position group visible. At 640×172 Tasks and Files are cut at the fold; at 256×144 Settings and exits consume nearly everything. The source has materially different profile roots, including a Prepare button opening connection.yaml. The displayed class is not proof of the configured machine name. Proposal 1: heading · revise | n4 | Retain the existing title and class logic unless a verified host identity field is available. On roomy roots use a centered heading with bindings.text for that identity and bindings.subtitle for the existing class where both fit; otherwise retain the class. Rename only the actual connection navigation to Connection and keep profile-specific Prepare and adaptive-tasks conditions intact. Verify the entry controller-policy extension separately. | No configured-machine-name binding is supplied; heading cannot take a dynamic icon asset and its subtitle can consume three extra lines. The Home historical app_bar proposal adds at least 40 px without solving identity or routing. Proposal 2: key_value · accept | n29–n45 axis observations | Use short axis labels and foreground monospaced bound values grouped by actual configured axes; show the verified coordinate frame once. Preserve signed precision and supplied units, distinguish stale, No reading and unresolved controller units. Remove the fallback that displays a non-known controller_length value as current. | Improves scan speed and avoids presenting stale positions as live. Proposal 3: stack · accept | adaptive-tasks / home-choose-file / home-current-job / home-move-axes | Keep two equal-grow rows with basis zero, measured minima and centered icon-caption groups. Reserve state and a compact configured-axis band first where applicable. Normalize exclusive active/inactive Job positions. Consolidate redundant Settings space only after checking shell routes and focus. | Restores complete first actions without shrinking targets or changing active-job navigation. Proposal 4: scroll_area · accept | Spindle / Door | Give secondary device observations a continuous accessible viewport when necessary; keep primary task buttons and relevant configured axes ahead of secondary readings. Audit Universal Large eligibility at 800×600, 1024×600 and above before shipping any compact root; use the appropriate alternate family rather than compressing the rail. | Keeps secondary information reachable while protecting first-view tasks. Proposal 5: status_led · accept | n20_door_light | Bind on, not true, to machine.door == open after checking YAML decoding. Keep warning tone, known-state visibility, explicit door text and an accessible Door open label. Hide lamp for unknown data. | Provides redundant warning without presenting closed as a safety guarantee. Proposal 6: banner · accept | n6 / n9 | Add a compact nonclosable error banner for actual reported alarms or Alarm-prefixed state using the health-center condition. Give it an Alarms action to alarms.yaml, retain known count or unknown-cause wording and preserve the system recovery layer. | Surfaces urgent state before task selection without inventing a readiness check. Proposal 7: key_value · additional | n14/n15 and home-current-job-active | Put Progress and a validated 0–100 percentage on one inline rail row, retaining the guarded linear bar. Apply the same known, nonnull and range test to both Job caption expressions, using Job running when the percentage is unavailable. | Prevents a plausible-looking invalid percentage on the primary Job button while its bar is hidden. Checks/uncertainties: Check each single-role and mixed profile, nonready and unknown cases, every conditional preflight push, controller connection route, Job stage change, Files and Move. No navigation may start work. | Verify configured primary and rotary axes, explicit missing/stale states, controller_length handling, spindle validity/unit, known door status and corrected quoted on binding. Check alarm count and Alarm-prefix warning without implicit acknowledgment. | Preserve direct versus multi-heater routing and arguments. Compare rail geometry across Job/Motion/Settings, keyboard and physical focus continuity, touch targets, resize, offline entry recovery and no replay. | Audit 800×600, 1024×600 and truly larger rectangular eligibility before compact changes. Do not replace the existing menu_link rail with a stateful navigation_rail or carousel. | Only a simulated Hybrid state is shown. Configured identity source, alarm-shell duplication, effective recovery marker, exact profile selectors and the source of the extra Settings strip need inspection.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/home.yaml 2 42.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/home.yaml 6 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/home.yaml 8 0.0 x 21.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/home.yaml 8 52.9 x 4.4

### Historical comparison or proposal — panel-changes.html #ranked-20
Source: [panel-changes.html](../../../docs/panel-changes.html#ranked-20). Historic evidence; reconcile actual current revision before acting.

Universal workspace: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #home-10-7
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#home-10-7). Historic evidence; reconcile actual current revision before acting.

A readable machine at a glance: Now fully in view — Door, — · Fixed workspace rail Home should answer whether the machine is ready, what is happening and where to go next, with Stop always available. Center standalone states, turn the very tall narrow action grids into full-width rows, and pair Progress with its percentage. Give the round Prusa menu four equal, shorter rows so Tune and More clear the footer. Reclaim space for coordinates on Hybrid and compact Universal Large, and give the milling work-position line greater prominence where width permits. Preserve short-panel inline controls, scrolling, focus, bindings and exit rails. The narrower layouts trade some tile height for label width and readable values. Unpictured roots and larger displays were assessed from outlines only. Verify signed decimal readings, long filenames, populated devices, alarms, unsupported states and focus reveal after rendering. Request companion destination frames to check rail movement. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Flag Marlin’s redundant Info screen title, its missing portrait title symbol, ambiguous missing-reading dashes, observation refresh, device coverage and combined-axis capabilities for separate review. No behavior or wording changes are included.

### Historical comparison or proposal — shift-notes.html #iris-screen-415c9999ac38a71058a4aa72
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-415c9999ac38a71058a4aa72). Historic evidence; reconcile actual current revision before acting.

Full HD dashboard spends most space on empty tile surfaces: home.yaml → home.yaml · synthetic-connected-idle-v1 · blueprint-dark Observed: 1920×1080: four enormous action tiles, duplicated Job/Settings navigation in rail and main body/footer, while position values and telemetry remain small at the bottom. The rail already has job context. Recommendation: Retain the navigation rail and cap the primary button grid; bring grouped position readings and job/telemetry context into spare space. No need to invent extra information. Narrow version should continue to use its compact arrangement. Component: navigation_rail · candidate; separate large viewport. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-034cd210a5fb9d46c999f5b8
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-034cd210a5fb9d46c999f5b8). Historic evidence; reconcile actual current revision before acting.

Landscape wide navigation repeats job and Settings: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: At 800×480 a useful job context rail plus grouped axis/thermal readings fits. Job appears twice; Settings appears rail and bottom. Repeated navigation consumes height while spindle/door remain only no-reading indicators. Recommendation: Preserve a single discoverable navigation path per destination and use the reclaimed row for status, keeping each control reachable. Compare large and compact views. Component: navigation_rail. Proposal, not validated.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Universal workspace: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/universal-large/home.md). Historic evidence; reconcile actual current revision before acting.

# Universal Large home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `4577ac69ea5b9a2e9fa6769c405b917dded9ef6722bd61f6c19abff822576fee`. The round fallback keeps the major actions and the six observation values visible. Check the neighboring width where the workspace layout becomes active and record focus behavior on the other geometry. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. The [shared CNC title repair](../universal/home.md#shared-cnc-title-repair) includes the CNC-only profile replay at all three browser sizes. ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The four main actions and both footer actions fit. The synthetic multi-capability controller selects the Hybrid heading. No machine action was used. Capture SHA-256 `5caa426e2bc2bee264c720fdbf70bdbc695f06506b06bac644eafa5667e66d76`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. The primary actions fit. The lower axis readouts are at the scroll boundary. The synthetic multi-capability controller selects the Hybrid heading. No machine action was used. Capture SHA-256 `d6359aa54a2f16ad4f8fffed6e5cb54747fd289b1d99d7fc4de3ebbd7a3bfc6b`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. Primary actions and the fixed footer are visible. The desktop layout adds a left status and shortcut rail. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `7737f1180eb7db1c75842c7c1bb757cfbd6038ab98dd76e63dbf1c5af11aee99`. ## Rebuilt compact themes Compared 256×144 initial browser renders for Light, Cyberpunk and Blueprint with a synthetic connected controller. The four main actions and footer remain readable. The multi-capability fixture selects the Hybrid presentation. Interaction and long-content states remain open. - Light JPEG SHA-256 `2186199e03926576c14df6cfe2d4ed5ff2b0cebc964a2f01b1d9a503d9c030c1` - Cyberpunk JPEG SHA-256 `7263b31db1f6ffe42941dcf054e9aa307105e6dfc5ab7f10a916d9ef94086f98` - Blueprint JPEG SHA-256 `12cfd2b08fd98df9fc646fe05c58e1f95bd7d71eddf1626df7d36b3decd414e0`

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S12 actual operator navigation
Read-only synthetic cnc, 4k; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R14-S12-F1: 4K Home shows narrow side rail and oversized action tiles; Coordinates is visible but very small relative to the panel.; R14-S12-F2: Wheel over the central panel made no visible change.; R14-S12-F3: The same panel remains.; R14-S12-F4: Side rail still visible; no hit-confirmed target.; R14-S12-F5: No change from wheel.; R14-S12-F6: No confirmed target reached.; R14-S12-F7: Stopped at Home; no click was sent.. See docs/research/shift-notes.html#ref-R14-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S13 actual operator navigation
Read-only synthetic cnc, 720p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R14-S13-F1: Side rail retains Idle, file, progress and shortcuts while primary actions occupy the main area.. See docs/research/shift-notes.html#ref-R14-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S21 actual operator navigation
Read-only synthetic cnc, 4k; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R14-S21-F1: Exact 4K capture shows Coordinates rendered in the sidebar; the full panel is clipped in host actual-size preview.; R14-S21-F2: Geometry evidence identifies n17.destination as the actual pointer hit; wheel does not change the visible menu.; R14-S21-F3: Same viewport SHA as previous frame.; R14-S21-F4: Same viewport SHA as previous frame.; R14-S21-F5: Same viewport SHA as previous frame.; R14-S21-F6: Same viewport SHA as previous frame.; R14-S21-F7: Stopped without clicking; source registry confirms destination part emits authored activate event.. See docs/research/shift-notes.html#ref-R14-S21, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S22 actual operator navigation
Read-only synthetic cnc, 4k; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R14-S22-F1: Full 4K logical panel fit preview shows Coordinates in the sidebar, with giant Home tiles.; R14-S22-F3: Back returns to Home and restores Coordinates focus.. See docs/research/shift-notes.html#ref-R14-S22, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S10 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R15-S10-F1: Large universal Home has fixed sidebar and four huge action tiles.. See docs/research/shift-notes.html#ref-R15-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S23 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R15-S23-F1: Universal Home fixed sidebar and main tiles.; R15-S23-F7: Home highlights sidebar Settings.. See docs/research/shift-notes.html#ref-R15-S23, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S14 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R16-S14-F1: Selected family Home.. See docs/research/shift-notes.html#ref-R16-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S22 actual operator navigation
Read-only synthetic cnc, 1080p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R16-S22-F1: Wide CNC Home and side rail.; R16-S22-F10: Home restored.. See docs/research/shift-notes.html#ref-R16-S22, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S13 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R17-S13-F1: Selected panel Home, connected only to the synthetic telemetry fixture.; R17-S13-F2: Harness refusal at actual Home before clicking equivalent settings destinations.. See docs/research/shift-notes.html#ref-R17-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S19 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R17-S19-F1: Wide Home with side rail and footer Settings.; R17-S19-F9: Home restored.. See docs/research/shift-notes.html#ref-R17-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S16 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R19-S16-F1: 1080p universal home with sidebar.. See docs/research/shift-notes.html#ref-R19-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S17 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R19-S17-F1: 1080p universal home.; R19-S17-F6: Back to home.. See docs/research/shift-notes.html#ref-R19-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S5 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R22-S5-F1: Universal home.. See docs/research/shift-notes.html#ref-R22-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S14 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R22-S14-F1: Universal home.; R22-S14-F6: Home.. See docs/research/shift-notes.html#ref-R22-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S15 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R22-S15-F1: Wide universal home.; R22-S15-F6: Home.. See docs/research/shift-notes.html#ref-R22-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S17 actual operator navigation
Synthetic read-only browser preview cnc, 1440p; staged YAML SHA-256 dc200bf1787e843eae984d973c2f983023516dbc22c538ee23b2851583103e18. R22-S17-F1: 1440p universal home with A.; R22-S17-F6: Home.. See docs/research/shift-notes.html#ref-R22-S17, exact trace and actual capture. No production change or physical qualification.
