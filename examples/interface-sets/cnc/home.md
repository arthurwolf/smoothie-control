# CNC operating modes — screen design history

**Source:** [home.yaml](home.yaml) · ID `cnc-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Start screen of the CNC interface, with machine state, work position and the operating modes (jog, setup, programs, current job).

- Root kind: `container`.
- Component/node kinds in current source: `container` (85), `text` (79), `button` (49), `navigate` (49), `line` (8), `icon` (7), `canvas` (2).
- Current visible labels from authored roots (sample, not a render): `CNC operating modes`, `CNC`, `MACHINE STATE`, `Waiting for status`, `Static cnc illustration, not a live preview`, `Work position · X —  Y —  Z —`, `Jog`, `Setup`, `Files`, `Files on the controller`, `Job`, `Current job`, `A position`, `B position`, `C position`, `Spindle`.
- Addressable binding references (sample): `((machine.spindle.speed.value) ?? null) == null ? "No reading" : (concat(text(machine.spindle.speed.value ?? "—"), " rpm"))`, `(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for status" : text(machine.machine_state)`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- CNC operating modes is the start screen of this interface.

Outgoing authored navigation targets (sample): `motion.yaml`, `milling-preflight.yaml`, `shared/machine-v1/jobs/file-browser.yaml`, `job.yaml`, `settings.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1566/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+3/−1).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2121/−881).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+53/−166).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1041/−54).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+106/−42).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+28/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+716/−148).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-11-20 · Session input (authorship unverified), Claude agent-af31c56818ea1b64f item 411d0a66-c9cc-4956-a2bf-31e4f084b3cb: - `cnc/home.yaml` with `theme: "theme.yaml"`, `frame: "shared/frames/round.yaml"`, and buttons navigating to `jog.yaml` and `shared/gestures-v1/settings.yaml`
- 2026-11-20 · Session input (authorship unverified), Claude agent-af31c56818ea1b64f item ce30c5d1-ad9e-414f-8317-eb95178dd675: Coordinator: your host suite p3c-host (monitor 561, receipt 9c03b67215354467abbcea52fd4a6d77) failed with exit 1: screen_compiler cases 5 passed, 3 failed ("cnc/home.yaml:6:3 invalid_content Missing id" in records_theme_and_library_dependencies_with_sha and missing_dependency_is_a_diagnostic). That looks like the snapshot taken before your fixture fix. Please rerun `host --suite all` from the current tree (literal arguments, detached), confirm it passes, clear the dead monitor 561, and continue to your final report. If the same cases still fail in the rerun, fix them.
- 2026-11-24 · Session input (authorship unverified), Claude agent-a9fd27f15a4b344f2 item 90376f8c-6d74-4b83-8b39-1dc96f0af8c0: - The Fixture subscribes checked.invalidate to files. It contains cnc/frame.yaml, cnc/home.yaml (frame: "frame.yaml") and cnc/plain.yaml with fixed mtimes. Helpers: device_compile, pc_compile (writes the pack and FORMAT directly), and load (runs the worker before returning).
- 2026-11-24 · Session input (authorship unverified), Claude agent-ac0d6a89e74be3ef0 item 63a49be4-31af-4887-bc36-904ac50e280b: - **`firmware/tests/host/sd_shell.test.cpp`**: a case in the --machine block. It checks the passthrough of `storage status`, `compile cnc/home.yaml` and `checked clear`; an ERR passthrough; and the human output.
- 2026-12-08 · Session input (authorship unverified), Claude 9f6f03c0-6360-41c1-a695-2b8379f86b99 item bd7c4006-0e29-4c1f-bc95-05ce641a8fca: uashed second row, universal-large split layout (duplicate state block removed, pane tiles grow, larger tile labels), Marlin title wrapping on 240 round, clipped "Main menu". Remaining defect found in the final sheets: `cnc/home.yaml` on the 240 small-round display: "Current job" label clipped at the right edge, footer "Settings" clipped to "Settin", work-position line wraps to two lines, Spindle tile cut by the footer (it scrolls). Also on Prusa round-360 the last row is partly hidden behind the footer (scrolling, acceptable). Cause: the 240 round display uses the compact (31

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 67. CNC Home gives the right first choices: Jog, Setup, Files and Job. At 800×480 the schematic occupies space beside an isolated Idle, while the work coordinates are concatenated below; A position is visible and the next reading meets the scroll edge. The 360 grid fits A and Spindle, and 256×144 exposes no secondary values initially. The 640×172 rail shows Back/Home/Stop but not Settings. The controller_length fallback can render retained invalid positions without a validity check. These simulated coordinates are not evidence of a live controller. Proposal 1: heading · revise | CNC | Use a verified configured name only after confirming the binding contract; otherwise retain CNC. For horizontal roots use a centered h2/h3 heading if measured to fit, preserving the packaged icon; keep the rotated primitive. Use one Work heading and centered status, normalize empty/unknown spellings, and check the controller requirement at the entry only. | No configured-machine-name field or entry extensions are supplied. heading does not rotate and its icon is decode-time only. Proposal 2: stack · accept | n13 / Work position | Replace the single concatenation with a stretching horizontal stack of equal growing configured primary-axis groups, aligned under Work. Omit absent axes, including Y on two-axis profiles. Reserve sign and unit space, preserving actual text precision and keeping all primary axes on entry. | Improves quick coordinate comparison, especially on 360 and 144p. Proposal 3: label · revise | Work position | Use centered text or measured grouped labels with size-specific roles. Require known validity, nonnull value and verified human units for every axis; otherwise use Stale, No reading or Unit unknown. Preserve exact signed text and do not assume mm. | Metric label is not inherently centered and may exceed the 144p cell. The source fallback currently permits invalid controller_length observations. Proposal 4: panel · accept | Jog / Setup / Files / Job | Retain the 2×2 route order and existing active/inactive Job guards. Use equal growing peers, visible themed borders and inset gaps. Reclaim decorative schematic space for state and secondary facts on wide layouts. Ensure Settings has a visible reachable position on the bar without displacing Stop. | Keeps the familiar primary routes while recovering clipped information. Proposal 5: key_value · revise | A position / B position / C position / Spindle | Use independent mono value pairs for actual configured A/B/C slots and spindle, with explicit stale/missing states. Convert degree to ° only for that reported unit and use rpm only when contract-confirmed. Let groups wrap or use a text fallback rather than truncating. | Spindle speed currently appends rpm without demonstrating a unit/validity field. key_value does not wrap long values automatically. Proposal 6: scroll_area · revise | Settings | Keep Settings fixed where presently accessible. Use one labeled secondary viewport only where needed, preserving title, work coordinates, core actions and urgent exits. Allocate a visible bar Settings target if measured to fit, otherwise ensure deterministic focus reveal. | Settings is already outside the visible partial secondary row at 800×480 and 144p; moving it into a scrolling section would regress access. Proposal 7: banner · additional | Machine state group | For an established alarm state or positive reported count use a compact nonclosable error banner with short bound text and an accessible alarm-region name; retain the actual machine mode and existing safe routes. | Preserves urgent evidence on Home instead of letting an ordinary Idle or active-job caption conceal it. Checks/uncertainties: Check configured two/three-axis and rotary configurations, aliases, negative values, no spindle, state changes, and all active/inactive Job branches including invalid percentages. | Verify exact four pushes, Settings and Stop, no automatic job start or motion, and restoration across touch, keyboard, encoder and button detours. | Check system recovery, layout boundaries, native fonts and long translations. | The name binding, startup policy, secondary scroll owner, bar Settings availability and alarm fixtures are not supplied.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/home.yaml 4 32.0 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/home.yaml 6 23.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch cnc/home.yaml 2 52.4 x 6.1

### Historical comparison or proposal — astra-screen-design.html #home-2-6
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#home-2-6). Historic evidence; reconcile actual current revision before acting.

A readable machine at a glance: Now fully in view — Spindle, Unknown Home should answer whether the machine is ready, what is happening and where to go next, with Stop always available. Center standalone states, turn the very tall narrow action grids into full-width rows, and pair Progress with its percentage. Give the round Prusa menu four equal, shorter rows so Tune and More clear the footer. Reclaim space for coordinates on Hybrid and compact Universal Large, and give the milling work-position line greater prominence where width permits. Preserve short-panel inline controls, scrolling, focus, bindings and exit rails. The narrower layouts trade some tile height for label width and readable values. Unpictured roots and larger displays were assessed from outlines only. Verify signed decimal readings, long filenames, populated devices, alarms, unsupported states and focus reveal after rendering. Request companion destination frames to check rail movement. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. Flag Marlin’s redundant Info screen title, its missing portrait title symbol, ambiguous missing-reading dashes, observation refresh, device coverage and combined-axis capabilities for separate review. No behavior or wording changes are included.

### Historical comparison or proposal — shift-notes.html #iris-screen-3c90dbc2afd500149597d2fd
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-3c90dbc2afd500149597d2fd). Historic evidence; reconcile actual current revision before acting.

Rotary axis is separated from the work-position heading: home.yaml → home.yaml · synthetic-connected-idle-v1 · blueprint-dark Observed: X/Y/Z grouped clearly at the top, A separately below the main buttons displays 40 degree. Jog and Setup are readable; four main controls have equal surfaces. Recommendation: Use a shared work-position group that includes configured rotary axes with °, and clearly distinguish each frame. Keep spindle no-reading separate rather than inventing RPM. Component: key_value · candidate; reading-only. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-cb4ba9513beaa7a7b93d1d05
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-cb4ba9513beaa7a7b93d1d05). Historic evidence; reconcile actual current revision before acting.

Round CNC groups XYZ but separates rotary and spindle: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: All four destinations are readable. A position uses the word degree, separate from work XYZ. Spindle No reading fits; Back/Home/Stop sit in narrow chord. Recommendation: Use one compact work-position group with rotary unit ° and preserve the explicit missing spindle reading. Component: key_value. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/cnc/home.md). Historic evidence; reconcile actual current revision before acting.

# CNC Home Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The round marker overlaps the clipped X and Y position readings while compact overlaps the lower card edge. The first four task links and both footer actions are visible in all three views. See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable. At 360×360 with simulated Cross controls, the focus hint for the static CNC schematic occupies local x=70–86 and y=22–38. It crosses the accent line at x=76, y=34–38. Reproduced before moving focus and with several focusable Home buttons. The same artwork/hint issue affects the [Special presses illustration](../shared/gesture-help.md). The demo and shared Wi-Fi canvases did not receive a hint under the tested focus targets. The matched rebuilt browser used the disconnected CNC Home at 360×360 with the Cross input scheme. The schematic remained an enabled focus target. With Prepare focused, the old up-key cap crossed the right edge of the schematic. The new frame leaves that line unobstructed and retains the hints on Files and Job. The PNG pair is `7ccce42a8c56882ccb7ee896e1cd4dcb576d80b25268b88068dd12f292261481` and `9decb7bff12687d0bb4a9c80fe7049f509222f58ab0027b1e7aeb88e36cd376c`. Browser qualification passed 6,722 checks across all 11 families (receipt `2dd4f6ccf2e6418a8076fa91a7764583`).

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S1 actual operator navigation
Read-only synthetic cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R13-S1-F1: Idle, XYZ and four major actions are legible; spindle is explicitly No reading.; R13-S1-F5: Back restores the Setup highlight on Home.. See docs/research/shift-notes.html#ref-R13-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S2 actual operator navigation
Read-only synthetic cnc, esp-round; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R13-S2-F1: Round Home contains position, four main controls, reading and navigation inside the panel.; R13-S2-F8: Home highlights Settings again, with the four large controls visible.. See docs/research/shift-notes.html#ref-R13-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S1 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R14-S1-F1: Home position wraps onto a second line; Job is below the initial viewport.; R14-S1-F2: Scrolling exposes Job and Files; the position strip is now partly offscreen.. See docs/research/shift-notes.html#ref-R14-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S2 actual operator navigation
Read-only synthetic cnc, 1440p; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R14-S2-F1: Four giant Home tiles dominate the panel; readbacks and navigation occupy very thin strips.; R14-S2-F7: Back restores Settings focus on Home.. See docs/research/shift-notes.html#ref-R14-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S3 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R14-S3-F1: Single column primary actions fit with work coordinates wrapping between axes.; R14-S3-F5: Back restores Settings focus.. See docs/research/shift-notes.html#ref-R14-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S1 actual operator navigation
Read-only synthetic cnc, panel-portrait; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R15-S1-F1: Portrait CNC Home fits main actions and readbacks.. See docs/research/shift-notes.html#ref-R15-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S2 actual operator navigation
Read-only synthetic cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R15-S2-F1: Square CNC Home wraps the position line and shows the lower scroll boundary.. See docs/research/shift-notes.html#ref-R15-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S14 actual operator navigation
Read-only synthetic cnc, panel-portrait; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R15-S14-F1: Portrait CNC Home fits.; R15-S14-F9: Home restores Settings.. See docs/research/shift-notes.html#ref-R15-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S15 actual operator navigation
Read-only synthetic cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R15-S15-F1: Square Home position wraps.; R15-S15-F11: Home highlights Settings.. See docs/research/shift-notes.html#ref-R15-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S4 actual operator navigation
Read-only synthetic cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R16-S4-F1: Landscape CNC Home.; R16-S4-F6: Back returns to CNC Home with Files highlighted.. See docs/research/shift-notes.html#ref-R16-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S15 actual operator navigation
Read-only synthetic cnc, 144p; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R16-S15-F1: Tiny CNC Home.; R16-S15-F2: Scrolled to Job.; R16-S15-F11: Home restored.. See docs/research/shift-notes.html#ref-R16-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S1 actual operator navigation
Disconnected browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R17-S1-F1: Connection gate covers Home; controller not connected.; R17-S1-F2: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F3: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F4: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F5: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F6: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F7: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F8: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F9: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F10: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F11: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F12: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F13: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F14: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F15: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S1-F16: Blocked at the still-open connection gate.. See docs/research/shift-notes.html#ref-R17-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S5 actual operator navigation
Disconnected browser preview cnc, 1080p; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R17-S5-F1: Connection gate covers Home; controller not connected.; R17-S5-F2: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F3: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F4: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F5: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F6: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F7: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F8: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F9: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F10: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F11: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F12: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F13: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F14: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F15: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S5-F16: Blocked at the still-open connection gate.. See docs/research/shift-notes.html#ref-R17-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S6 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R17-S6-F1: Family Home on selected panel.; R17-S6-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S10 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R17-S10-F1: Family Home on selected panel.; R17-S10-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S15 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R17-S15-F1: Selected panel Home, connected only to the synthetic telemetry fixture.; R17-S15-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R18-S1-F1: CNC Home.; R18-S1-F10: CNC Home restored.. See docs/research/shift-notes.html#ref-R18-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R18-S5-F1: Selected family Home.; R18-S5-F7: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S9 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R18-S9-F1: Selected family Home.; R18-S9-F11: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R19-S1-F1: Idle home; work positions visible.. See docs/research/shift-notes.html#ref-R19-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S5 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R19-S5-F1: CNC home.; R19-S5-F15: Returned home.. See docs/research/shift-notes.html#ref-R19-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R19-S7-F1: Idle home.; R19-S7-F13: Home.. See docs/research/shift-notes.html#ref-R19-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S11 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R19-S11-F1: CNC home.; R19-S11-F6: Home.. See docs/research/shift-notes.html#ref-R19-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R19-S13-F1: CNC square home, position wraps.; R19-S13-F6: Home.. See docs/research/shift-notes.html#ref-R19-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S1-F1: Actual synthetic home reports Job 25% and Run.; R20-S1-F2: Scroll attempt did not change screen; identical frame.; R20-S1-F3: Scroll attempt did not change screen; identical frame.; R20-S1-F4: Scroll attempt did not change screen; identical frame.; R20-S1-F5: Scroll attempt did not change screen; identical frame.; R20-S1-F6: Scroll attempt did not change screen; identical frame.; R20-S1-F7: Scroll attempt did not change screen; identical frame.; R20-S1-F8: Scroll attempt did not change screen; identical frame.; R20-S1-F9: Scroll attempt did not change screen; identical frame.; R20-S1-F10: Scroll attempt did not change screen; identical frame.; R20-S1-F11: Scroll attempt did not change screen; identical frame.; R20-S1-F12: Scroll attempt did not change screen; identical frame.; R20-S1-F13: Scroll attempt did not change screen; identical frame.; R20-S1-F14: Scroll attempt did not change screen; identical frame.; R20-S1-F15: Scroll attempt did not change screen; identical frame.; R20-S1-F16: Scroll attempt did not change screen; identical frame.; R20-S1-F17: Scroll attempt did not change screen; identical frame.; R20-S1-F18: Scroll attempt did not change screen; identical frame.; R20-S1-F19: Scroll attempt did not change screen; identical frame.; R20-S1-F20: Scroll attempt did not change screen; identical frame.; R20-S1-F21: Scroll attempt did not change screen; identical frame.; R20-S1-F22: Scroll attempt did not change screen; identical frame.; R20-S1-F23: Scroll attempt did not change screen; identical frame.; R20-S1-F24: Scroll attempt did not change screen; identical frame.; R20-S1-F25: Scroll attempt did not change screen; identical frame.; R20-S1-F26: Scroll attempt did not change screen; identical frame.; R20-S1-F27: Scroll attempt did not change screen; identical frame.; R20-S1-F28: Scroll attempt did not change screen; identical frame.; R20-S1-F29: Scroll attempt did not change screen; identical frame.; R20-S1-F30: Scroll attempt did not change screen; identical frame.; R20-S1-F31: Scroll attempt did not change screen; identical frame.; R20-S1-F32: Scroll attempt did not change screen; identical frame.; R20-S1-F33: Scroll attempt did not change screen; identical frame.; R20-S1-F34: Blocked endpoint; same screen after all bounded scroll attempts.. See docs/research/shift-notes.html#ref-R20-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S5 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S5-F1: Home highlights 25% job.. See docs/research/shift-notes.html#ref-R20-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S9 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S9-F1: Home with job 25%.. See docs/research/shift-notes.html#ref-R20-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S13 actual operator navigation
Synthetic read-only browser preview cnc, long-bar-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S13-F1: Alarm overlay on long-bar panel.; R20-S13-F2: Bounded scroll attempt did not expose requested control.; R20-S13-F3: Bounded scroll attempt did not expose requested control.; R20-S13-F4: Bounded scroll attempt did not expose requested control.; R20-S13-F5: Bounded scroll attempt did not expose requested control.; R20-S13-F6: Bounded scroll attempt did not expose requested control.; R20-S13-F7: Bounded scroll attempt did not expose requested control.; R20-S13-F8: Bounded scroll attempt did not expose requested control.; R20-S13-F9: Bounded scroll attempt did not expose requested control.; R20-S13-F10: Bounded scroll attempt did not expose requested control.; R20-S13-F11: Bounded scroll attempt did not expose requested control.; R20-S13-F12: Bounded scroll attempt did not expose requested control.; R20-S13-F13: Bounded scroll attempt did not expose requested control.; R20-S13-F14: Bounded scroll attempt did not expose requested control.; R20-S13-F15: Bounded scroll attempt did not expose requested control.; R20-S13-F16: Bounded scroll attempt did not expose requested control.; R20-S13-F17: Bounded scroll attempt did not expose requested control.; R20-S13-F18: Bounded scroll attempt did not expose requested control.; R20-S13-F19: Bounded scroll attempt did not expose requested control.; R20-S13-F20: Bounded scroll attempt did not expose requested control.; R20-S13-F21: Bounded scroll attempt did not expose requested control.; R20-S13-F22: Bounded scroll attempt did not expose requested control.; R20-S13-F23: Bounded scroll attempt did not expose requested control.; R20-S13-F24: Bounded scroll attempt did not expose requested control.; R20-S13-F25: Bounded scroll attempt did not expose requested control.; R20-S13-F26: Bounded scroll attempt did not expose requested control.; R20-S13-F27: Bounded scroll attempt did not expose requested control.; R20-S13-F28: Bounded scroll attempt did not expose requested control.; R20-S13-F29: Bounded scroll attempt did not expose requested control.; R20-S13-F30: Bounded scroll attempt did not expose requested control.; R20-S13-F31: Bounded scroll attempt did not expose requested control.; R20-S13-F32: Bounded scroll attempt did not expose requested control.; R20-S13-F33: Bounded scroll attempt did not expose requested control.; R20-S13-F34: Blocked endpoint; no unsafe control invoked.. See docs/research/shift-notes.html#ref-R20-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S17 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S17-F1: Home reports job 25%.. See docs/research/shift-notes.html#ref-R20-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S18 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S18-F1: Home reports job 25%.. See docs/research/shift-notes.html#ref-R20-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S20 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S20-F1: Home 25%.. See docs/research/shift-notes.html#ref-R20-S20, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S21 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S21-F1: Home 25%.; R20-S21-F7: Home.. See docs/research/shift-notes.html#ref-R20-S21, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S23 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R20-S23-F1: CNC home: reported Run and Job 25%.; R20-S23-F8: Back to home.. See docs/research/shift-notes.html#ref-R20-S23, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R21-S1-F1: Idle CNC home.; R21-S1-F6: Home.. See docs/research/shift-notes.html#ref-R21-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S12 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R21-S12-F1: Square CNC home.; R21-S12-F9: Home.. See docs/research/shift-notes.html#ref-R21-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R22-S1-F1: Idle CNC home.; R22-S1-F6: Home.. See docs/research/shift-notes.html#ref-R22-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S3 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R22-S3-F1: Square CNC home.; R22-S3-F6: Home.. See docs/research/shift-notes.html#ref-R22-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S4 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R22-S4-F1: Small CNC home.; R22-S4-F9: Home.. See docs/research/shift-notes.html#ref-R22-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S7 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R22-S7-F1: Wide CNC home with A position 40 mm.. See docs/research/shift-notes.html#ref-R22-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S10 actual operator navigation
Synthetic read-only browser preview cnc, panel-portrait; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R22-S10-F1: Portrait CNC home.; R22-S10-F6: Home.. See docs/research/shift-notes.html#ref-R22-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S11 actual operator navigation
Synthetic read-only browser preview cnc, long-bar-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R22-S11-F1: Long-bar CNC home.; R22-S11-F15: Home.. See docs/research/shift-notes.html#ref-R22-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S12 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R22-S12-F1: CNC home.; R22-S12-F8: Home.. See docs/research/shift-notes.html#ref-R22-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S18 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R22-S18-F1: Wide CNC home with A position.; R22-S18-F6: Home.. See docs/research/shift-notes.html#ref-R22-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R23-S1-F1: Home shows running and Job 25%.; R23-S1-F9: Home shows running and Job 25%. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S4 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R23-S4-F1: Home shows running and Job 25%.; R23-S4-F9: Home shows running and Job 25%. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R23-S5-F1: Home shows running and Job 25%.; R23-S5-F9: Home shows running and Job 25%. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R24-S1-F1: Home accurately reflects the synthetic machine state.; R24-S1-F6: Home accurately reflects the synthetic machine state. Focus restored.. See docs/research/shift-notes.html#ref-R24-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R24-S5-F1: Home accurately reflects the synthetic machine state.. See docs/research/shift-notes.html#ref-R24-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S6 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R24-S6-F1: Home initially Waiting for status, then status received through ordinary polling.; R24-S6-F8: Home shows reported controller state and visible navigation. Idle now.. See docs/research/shift-notes.html#ref-R24-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S7 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R24-S7-F1: Home shows reported controller state and visible navigation.; R24-S7-F8: Home shows reported controller state and visible navigation.. See docs/research/shift-notes.html#ref-R24-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R24-S13-F1: Home shows reported controller state and visible navigation.; R24-S13-F8: Home shows reported controller state and visible navigation.. See docs/research/shift-notes.html#ref-R24-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S10 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R25-S10-F1: CNC Home Idle.. See docs/research/shift-notes.html#ref-R25-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 23144d0143a8a295fbb718874a282f4086fba226f65c0ea1cbb0e33664461f7b. R25-S13-F1: Home position wraps lone mm onto second line.; R25-S13-F9: Home restored.. See docs/research/shift-notes.html#ref-R25-S13, exact trace and actual capture. No production change or physical qualification.
