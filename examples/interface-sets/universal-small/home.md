# Machine dashboard — screen design history

**Source:** [home.yaml](home.yaml) · ID `universal-small-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The start screen of this interface, showing machine state and the main tasks. Check that the most frequent actions are obvious.

- Root kind: `container`.
- Component/node kinds in current source: `container` (178), `navigate` (130), `text` (119), `button` (92), `line` (21), `icon` (12), `canvas` (6), `status_led` (6).
- Current visible labels from authored roots (sample, not a render): `Machine dashboard`, `Universal`, `Waiting for status`, `Tasks`, `Files`, `Files on the controller`, `Job`, `Current job`, `Move`, `Move axes`, `Settings`, `Interface settings and machine health`, `Stop`, `Door open`, `Door`, `concat("Door ", text(machine.door))`.
- Addressable binding references (sample): `(machine.door ?? "") == "open"`, `concat("Door ", text(machine.door))`, `machine.interface_profile.status == "ready" ? "No heaters configured" : "Heater configuration unavailable"`, `((machine.spindle.speed.value) ?? null) == null ? "No reading" : (concat(text(machine.spindle.speed.value ?? "—"), " rpm"))`, `concat("Door ", text(machine.door ?? "No reading"))`, `concat(text(machine.door ?? "No reading"), "")`.
- Current variant roots: 11 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"when": "machine.interface_profile.printer == true && machine.interface_profile.cnc != true && machine.interface_profile.laser != true && machine.interface_profile.plotter != true && machine.interface_profile.lathe != true", "min_width": 320, "min_h`; `{"when": "machine.interface_profile.cnc == true && machine.interface_profile.printer != true && machine.interface_profile.laser != true && machine.interface_profile.plotter != true && machine.interface_profile.lathe != true", "min_width": 320, "min_h`; `{"when": "machine.interface_profile.laser == true && machine.interface_profile.printer != true && machine.interface_profile.cnc != true && machine.interface_profile.plotter != true && machine.interface_profile.lathe != true", "min_width": 320, "min_h`; `{"when": "machine.interface_profile.plotter == true && machine.interface_profile.printer != true && machine.interface_profile.cnc != true && machine.interface_profile.laser != true && machine.interface_profile.lathe != true", "min_width": 320, "min_h`; `{"when": "machine.interface_profile.lathe == true && machine.interface_profile.printer != true && machine.interface_profile.cnc != true && machine.interface_profile.laser != true && machine.interface_profile.plotter != true", "min_width": 320, "min_h`; `{"when": "((machine.interface_profile.printer == true && machine.interface_profile.cnc == true) || (machine.interface_profile.printer == true && machine.interface_profile.laser == true) || (machine.interface_profile.printer == true && machine.interfa`; `{"shape": "rect", "min_width": 420, "min_height": 160, "max_height": 240, "priority": 200}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 208}`.

Authored navigation examples:
- Machine dashboard is the start screen of this interface.

Outgoing authored navigation targets (sample): `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `operation-center.yaml`, `jobs.yaml`, `job.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`, `heater-presets.yaml`, `heaters.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+4167/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+112/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3753/−4139).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+6781/−3791).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+4165/−6730).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+85/−76).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+28/−9).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1866/−1327).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-09 · Agent report (not independent verification), Claude 959b3cc0-6075-4b02-8bfc-a0dfb63d9a3e item 9dae2f99-570e-4fc8-97cd-6e6b9c6538a9: I checked whether Task 18 can land yet, and it can't. 80 example documents are still above the 160 KB headroom target. The largest are `universal/run-cnc.yaml` at 260,296 bytes, `universal-small/run-cnc.yaml` at 259,387, `laser/run-laser.yaml` at 259,047 and `universal-small/home.yaml` at 257,624. Task 18 makes the generator fail above that target, so it has to wait for the tasks that shrink these screens. I recorded the order in the plan's section 5: Task 15, then Tasks 19–22, then Task 18.
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/interface-sets/universal-small/home.yaml:91: layout: {"shrink":0,"grow":1,"basis":0,"min_width":0}

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 401. The simulated Hybrid dashboard uses a clear four-button Tasks/Files/Job/Move grid. At 800×480 the small MACHINE STATE/Idle and decorative diagram take space above compact positions, heater routes, spindle and door observations. On 360 only the first XY row is visible before the scroll cue and Settings. Micro shows the core grid and exits; the 640×172 bar shows heater links and incomplete Spindle/Door facts but no visible Settings in its first frame. The real ownership of urgent state and configured machine identity matters more than adding dashboard widgets. Proposal 1: heading · accept | n4 / Universal | Use a centered short heading bound to the configured machine name when a verified name source exists, retaining the profile type as secondary context or fallback. Preserve a compact rotated title on the long bar. Keep the controller-required policy on this operator entry only. | Helps identify the controlled machine rather than just its class; longer names require measured fallback. Proposal 2: status_bar · revise | MACHINE STATE / n6 | Keep the short centered foreground state in a measured stack, using a medium status_bar only on roomy roots where the actual expansion improves grouping. Bind its text to qualified reported mode, place only the applicable known door indicator in a slot and give the region an a11y label. Preserve Settings as its existing separate push, including the bar's n31, and keep Stop outside observation scrolling. | status_bar's small role is micro and its text is a growing primitive, not automatically centered. Its end slot also takes a growing share. Replacing the header across all roots could make the core state less legible and does not supply Settings navigation. Proposal 3: status_led · accept | home_door_door_light / home_door | Bind the documented on property to door == open, explicitly quoting the YAML key. Show the warning lamp only for known open/closed reports, paired with Door open or Door closed; show No reading without a lamp otherwise. | Adds recognizable warning emphasis without treating an unknown door as safe. Proposal 4: banner · accept | n6 | Where a verified alarm signal is available and not already rendered by the shell, place a small nonclosable error banner in the safe content region with reported condition and action to Alarms. Use the known alarm-state/message evidence, not merely a non-Idle state. | Makes risk visible before opening another task; costs a line only during an alarm. Proposal 5: stat · revise | X position / Y position / Z position / A position | Use centered exact text with reported units as the default. Trial small centered stat only in statically verified unit/precision branches with known non-null values, separate fallback nodes and short literal axis captions. Do not convert controller_length or assume a work frame. Group only actual configured primaries and put rotary observations below when necessary. | stat requires numeric value, fixed unit and decimals limited to three. The axis_slots.axis frame and supported controller_length convention are not established, and generic stats can lose precision or fall back to an apparent zero. Proposal 6: label · accept | n21 / n24 / n27 / Spindle | Replace ambiguous dashes with distinct Stale, No reading or unsupported-unit labels. Remove validity-bypassing controller_length display; resolve frame and human units before presenting values. Validate spindle freshness before adding rpm. | Prevent stale or unitless data appearing authoritative beside live values. Proposal 7: stack · accept | adaptive-tasks / home-current-job-active / home-move-axes | Retain the equal two-by-two button grid and its conditional routes; compact the information rows below it, grouping configured primary axes before secondary observations. Avoid a decorative diagram taking space on 360. On 640 choose complete observation rows instead of clipped spindle/door captions. | Keeps direct task access while exposing more actionable machine context. Proposal 8: scroll_area · accept | Spindle / Door | Use a single continuous observation viewport below the persistent dashboard essentials when content overflows. Retain scroll and focused heater link after navigation; keep physical navigation unclipped. | Makes secondary information reachable without hiding urgent status or primary routes. Proposal 9: key_value · additional | home-current-job-active progress | When running and space permits, use a short inline Progress reading next to the job group, or retain the existing Job percentage caption instead of duplicating it. Apply the same non-null known 0–100 guard before rounding and preserve the original active-state caption fallback. | Prevents misleading out-of-range or missing percentages while keeping the active job route identifiable. Checks/uncertainties: Check all profile-specific roots, configured name source and Hybrid fallback. Verify exactly one Tasks push to the appropriate preparation or operation-center and exactly one active/inactive Job link. Test all seven playback states and zero/one/multiple heater routing. | Verify quoted on binding for door, text for unknown/open/closed, no inferred interlock, and real alarm handling without duplicate shell alerts. Exercise stale axes, missing spindle or non-rpm reporting. | Verify entry-level controller recovery, blocked underlying controls and safe restoration. Compare touch and physical traversal to Settings and every observation route on micro, circle and both bar orientations; check 800×480 with long signed values and a populated alarm. | Machine-name binding, actual alarm-shell ownership, clock source and supported observation updates are not supplied. Historical Home app-bar, drawer, rail, bottom-nav, carousel and speed-dial proposals would sacrifice direct conditional routes or state without demonstrated benefit.

### Historical comparison or proposal — component-adoption-gallery.html #micro-door
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#micro-door). Historic evidence; reconcile actual current revision before acting.

Check the door from the task menu: The short panel shows the reported door state beside Idle without displacing Tasks, Files, Job or Move. The before and after frames expose the same actions. The amber mark reports an observation only. It has no interlock function.

### Historical comparison or proposal — component-adoption-gallery.html #round-door
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#round-door). Historic evidence; reconcile actual current revision before acting.

Check the enclosure before choosing a task: The door reading takes the place of the Machine state heading. Idle keeps its own line across the narrow top of the circle. The before and after frames expose the same actions. The amber mark reports an observation only. It has no interlock function.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/home.yaml 4 33.6 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/home.yaml 10 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/home.yaml 6 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/home.yaml 6 53.6 x 3.8

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-19
Source: [operator-screen-comparisons.html](../../../docs/demo/operator-screen-comparisons.html#comparison-19). Historic evidence; reconcile actual current revision before acting.

Machine dashboard: The dashboard shows connection state when offline or reconnecting. Stable shortcut identities retain focus when a profile refresh changes the dashboard layout. Session transcript line 54130. Machine dashboards show connection status while offline or reconnecting. Narrow Universal dashboards show the detected machine role when it becomes available. Universal dashboards retain focus on Move axes, Choose file and Current job when a detected profile changes the layout and the shortcut stays available. Before route examples/interface-sets/universal-small/home.yaml · source SHA-256 a39423716df1fb2f40227aee279b63650a8fc9e1299e60b43156ebb715b7623c After route examples/interface-sets/universal-small/home.yaml · source SHA-256 5597ad631698c3ed84d31bbb32b8d582a5dcff99a9c536698711e10c50675b75 Selected rendered-source diff

### Historical comparison or proposal — research-screen-comparisons.html #comparison-3
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-3). Historic evidence; reconcile actual current revision before acting.

Machine dashboard: The tall narrow Home layout gives primary shortcuts larger touch targets and room for active-job captions. Session transcript line 26657. The three Universal Home layouts use shorter compact shortcuts. On tall, narrow panels, larger touch targets leave room for active-job captions. Before route examples/interface-sets/universal-small/home.yaml · source SHA-256 a39423716df1fb2f40227aee279b63650a8fc9e1299e60b43156ebb715b7623c After route examples/interface-sets/universal-small/home.yaml · source SHA-256 5597ad631698c3ed84d31bbb32b8d582a5dcff99a9c536698711e10c50675b75 Selected rendered-source diff

### Historical comparison or proposal — shift-notes.html #iris-screen-a08a55c1504a6d34d99230d5
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-a08a55c1504a6d34d99230d5). Historic evidence; reconcile actual current revision before acting.

Short landscape clips both status values: home.yaml → home.yaml · synthetic-connected-idle-v1 · material-dark Observed: 640×172 bar: Spindle and Door labels visible at the bottom but their values are hidden at the scroll edge. Horizontal orientation places Back/Home/Stop on the right, clear despite compact height. Recommendation: Use a two-line compact status strip that fits the value with its label, or show a single explicit overflow summary rather than half tiles. Retest both short bar orientations and focus reveal. Component: key_value · draft render candidate. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-848e38773e80833e686c4443
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-848e38773e80833e686c4443). Historic evidence; reconcile actual current revision before acting.

Square Hybrid truncates the status list after A: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: At 360×360, X/Y and Z/A visible, while heaters, door and spindle are absent from the initial panel; narrow down hint overlaps the bottom row. This is a scroll state, not proof readings cannot be reached. Recommendation: Make additional status explicitly discoverable; fit compact data in one scroll area with complete rows, test wheel/key reveal. Component: status_bar. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/universal-small/home.md). Historic evidence; reconcile actual current revision before acting.

# Universal Small home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `dcae36de79c48d0bd4d230feb5be7caaf0606aee09e81dab89aa005bdea5dacd`. The Hybrid title, actions and the first four observation values fit in the visible body. The old marker sits at the bottom of the observation tiles. Verify focus, scrolling and no-profile behavior. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. The [shared CNC title repair](../universal/home.md#shared-cnc-title-repair) includes the CNC-only profile replay at all three browser sizes. ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The four main actions and both footer actions fit. The synthetic multi-capability controller selects the Hybrid heading. No machine action was used. Capture SHA-256 `5caa426e2bc2bee264c720fdbf70bdbc695f06506b06bac644eafa5667e66d76`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. Both schematic and primary actions fit. The initial scroll window ends at the secondary readout cards. The synthetic multi-capability controller selects the Hybrid heading. No machine action was used. Capture SHA-256 `870926da865068f08303f5bd308b23a8c0c51fd1f548633303dde5f3c0f199ef`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. Primary actions and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `07eb5764a5af4bf94798e5bf4878d2f6e373f7dc99a87b92cfd5ae7911835bb7`. ## Rebuilt compact themes Compared 256×144 initial browser renders for Light, Cyberpunk and Blueprint with a synthetic connected controller. The four main actions and footer remain readable. The multi-capability fixture selects the Hybrid presentation. Interaction and long-content states remain open. - Light JPEG SHA-256 `2186199e03926576c14df6cfe2d4ed5ff2b0cebc964a2f01b1d9a503d9c030c1` - Cyberpunk JPEG SHA-256 `7263b31db1f6ffe42941dcf054e9aa307105e6dfc5ab7f10a916d9ef94086f98` - Blueprint JPEG SHA-256 `12cfd2b08fd98df9fc646fe05c58e1f95bd7d71eddf1626df7d36b3decd414e0`

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R15 R15-S9 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R15-S9-F1: Tiny universal Home identifies CNC and fits Settings.. See docs/research/shift-notes.html#ref-R15-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S22 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R15-S22-F1: Tiny universal Home fits Settings.; R15-S22-F9: Home restores Settings.. See docs/research/shift-notes.html#ref-R15-S22, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S13 actual operator navigation
Read-only synthetic cnc, esp-round; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R16-S13-F1: Selected family Home.. See docs/research/shift-notes.html#ref-R16-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S17 actual operator navigation
Read-only synthetic cnc, long-bar-landscape; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R16-S17-F1: Wide bar Home.; R16-S17-F4: Home restored.. See docs/research/shift-notes.html#ref-R16-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S21 actual operator navigation
Read-only synthetic cnc, esp-round; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R16-S21-F1: Round CNC Home.; R16-S21-F9: Home restored.. See docs/research/shift-notes.html#ref-R16-S21, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S11 actual operator navigation
Synthetic read-only browser preview cnc, esp-round; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R17-S11-F1: Selected panel Home, connected only to the synthetic telemetry fixture.; R17-S11-F2: Harness refusal at actual Home before clicking equivalent settings destinations.. See docs/research/shift-notes.html#ref-R17-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S16 actual operator navigation
Synthetic read-only browser preview cnc, 144p; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R17-S16-F1: Selected panel Home, connected only to the synthetic telemetry fixture.; R17-S16-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S18 actual operator navigation
Synthetic read-only browser preview cnc, esp-round; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R17-S18-F1: Round Home, correctly rendered CNC.; R17-S18-F2: Home remains after attempted navigation; no preference tested.. See docs/research/shift-notes.html#ref-R17-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S20 actual operator navigation
Synthetic read-only browser preview cnc, esp-round; staged YAML SHA-256 a2219af4ecff685f34756388f052c8898fa8df93a4325f74ad9b00c006735724. R17-S20-F1: Round CNC Home.; R17-S20-F10: Home restored.. See docs/research/shift-notes.html#ref-R17-S20, exact trace and actual capture. No production change or physical qualification.
