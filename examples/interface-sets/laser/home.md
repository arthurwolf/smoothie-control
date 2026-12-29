# Laser workflow — screen design history

**Source:** [home.yaml](home.yaml) · ID `laser-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Start screen of the laser interface, with machine state and the main tasks (prepare, files, job, move).

- Root kind: `container`.
- Component/node kinds in current source: `container` (139), `text` (112), `button` (49), `navigate` (49), `icon` (7), `status_led` (7), `line` (6), `canvas` (2).
- Current visible labels from authored roots (sample, not a render): `Laser workflow`, `Laser`, `Door open`, `concat("Door ", text(machine.door ?? "No reading"))`, `Waiting for status`, `Static laser illustration, not a live preview`, `Prepare`, `Files`, `Files on the controller`, `Job`, `Current job`, `Move`, `Move axes`, `X position`, `Y position`, `Z position`.
- Addressable binding references (sample): `(machine.door ?? "") == "open"`, `concat("Door ", text(machine.door ?? "No reading"))`, `concat(text(machine.door ?? "No reading"), "")`, `(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for status" : text(machine.machine_state)`, `concat(text(machine.door ?? "—"), "")`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Laser workflow is the start screen of this interface.

Outgoing authored navigation targets (sample): `laser-preflight.yaml`, `shared/machine-v1/jobs/file-browser.yaml`, `job.yaml`, `shared/machine-v1/common/motion.yaml`, `settings.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1547/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+3/−1).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3773/−836).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+61/−185).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1759/−586).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+42/−33).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+34/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1354/−667).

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

Catalogue case 122. The simulated Laser Home shows Idle and four direct task tiles. At 800×480 the symbols over Prepare/Files/Job/Move are tiny relative to the captions; X/Y/Z and Door are visible, with more content suggested below. Round exposes part of A position at the scroll boundary. At 256×144 the task grid is visible but practically no coordinate or door context is initially readable. The 640×172 bar shows X/Y/Z and Door, with Settings not initially apparent. The static diagram is not telemetry. The door LED binding appears as true rather than on, and the controller_length fallback can expose an invalid value. Proposal 1: heading · revise | n4 / Laser | Use a centered heading on roomy roots only after validating the profile identity source, fallback Laser, retaining the title on unavailable states. Use the existing compact and rotated text where better. Reduce or remove the static diagram before sacrificing identity, door or position information. | No concrete configured machine-name binding is supplied. heading cannot rotate and its h1 icon/text can consume the compact title band. Proposal 2: status_bar · revise | MACHINE STATE / n10 / Door | Trial a labeled small strip with only short machine state and door text on rectangles. Reserve measured width for both; retain compact wrapping text if it fails. Keep the wide Idle readout prominent and use safe chords on round. Do not duplicate the same door fact below. | status_bar uses micro or caption type and its text and end slots both grow. It cannot guarantee legible status and door context in a 256px strip. Proposal 3: status_led · accept | n39_door_light | Bind on to the existing exact open comparison, with warning tone and a meaningful accessible label; show only for known open/closed reports and pair with Door open or Door closed. Use explicit No reading for absent or stale observations without a lit/dark inference. | Corrects the potential binding mismatch without treating a dark indicator as proof of safety. Proposal 4: banner · revise | Door / machine state | For a verified alarm use a nonclosable named banner where it replaces ordinary status, preserving Stop. For door open emphasize the existing explicit word and warning lamp; use a separate banner only where justified and not duplicative. | Stacking an additional 28px minimum banner on micro can bury primary tasks and duplicate the door indicator. Door open is not proof of an interlock or alarm. Proposal 5: label · revise | n6 / n10 / Job | Normalize missing/unknown machine state and preserve both mutually exclusive Job button branches. Display progress only for known, non-null, percent-unit values in 0–100. Keep named active states and distinct push to job.yaml; do not default a missing value to zero. | The percentage condition lacks the reported percent-unit check, and label is not a replacement for an interactive Job button. Proposal 6: key_value · accept | n20–n36 axis observations | Use short X/Y/Z and configured A/B/C pairs with exact signed values and validated reported units. Resolve controller_length through the verified unit contract; never expose stale values through its fallback. Show No reading or Stale and label the actual coordinate frame only when verified. | Makes the first axis group more legible without inventing units or extra axes. Proposal 7: panel · revise | Prepare / Files / Job / Move | Preserve explicit equal row groups with measured gaps and full key gutters. Refit icon and caption peers together. On micro trial one condensed primary context line; keep essential tasks and exits visible before adding optional axes. | A wrapping panel alone does not ensure 2×2 equal tracks, and compact task accessibility must not be lost to extra readings. Proposal 8: stack · accept | Settings / Stop / primary axes | Keep primary axes together in compact equal-width groups ahead of optional axes. Reserve a visible Settings route on the bar and keep Stop on the established rail; use the existing bottom area elsewhere. | Prevents additional axes from displacing the settings route and essential context. Proposal 9: scroll_area · accept | A position–C position | Provide a single bounded continuous viewport for overflow, including readable passive observations; avoid nesting with the task grid. Preserve urgent status and exits outside it. | Keeps optional readings accessible without paging or compressing every tile. Checks/uncertainties: Check machine identity, unknown, alarm, door open/closed/absent, and exact quoted on binding in native and Wasm expansion. Retain the controller-required entry policy and system recovery. | Test all job transitions, percentage boundaries, long labels, configured axes and stale readings. Verify physical access to passive overflow and Settings on the bar. | Confirm Prepare, Files, Job, Move, Settings and Stop are navigation only; preserve focus across active Job replacement and Back. | No configured-name field, door freshness metadata or enabled alarm fixture is shown. Historical drawer, rail, bottom_nav, carousel and speed_dial proposals would hide tasks or introduce false selection state; no verified clock source is supplied.

### Historical comparison or proposal — component-adoption-gallery.html #square-door
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#square-door). Historic evidence; reconcile actual current revision before acting.

Watch the door and three axes together: The enclosure reading moves above Idle. X, Y and Z stay visible below the four task buttons. The before and after frames expose the same actions. The amber mark reports an observation only. It has no interlock function.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/home.yaml 4 33.6 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/home.yaml 6 23.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch laser/home.yaml 2 52.4 x 6.1

### Historical comparison or proposal — shift-notes.html #iris-screen-7971284421d1d42c4f17f2aa
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-7971284421d1d42c4f17f2aa). Historic evidence; reconcile actual current revision before acting.

Unknown door state is visually subordinate to Idle: home.yaml → home.yaml · synthetic-connected-idle-v1 · cyberpunk-dark Observed: Portrait laser home reads “Door No reading” in small text centered at top; large Idle and four enormous actions dominate. The unknown door reading is visible but not integrated with machine readiness. Recommendation: Use a persistent compact status banner for unavailable door feedback; distinguish Idle from verified readiness, never change protection or claim a safe state. Compare to actual alarm screen with the same fixture. Component: banner · draft render requested. Not shipped or validated.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/laser/home.md). Historic evidence; reconcile actual current revision before acting.

# Laser home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `7122ece7d0f6197bf8e364ddf06a6d2148fea6706f18181fb191d32abcb5f020`. The primary actions and title are legible. The old scroll marker and aperture interrupt the first position values. Check the current scene with a laser-only and disconnected fixture. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. Historical compact Laser browser replay JPEG SHA-256 `7c5bcea3055c8e92037b1f83352024d5ff467316c2edc8eadde994aa4275799d`. Idle and connected are legible. Prepare, Files, Job and Move fit. Position cards are partially visible above Setup and Stop. Historical round Laser browser replay JPEG SHA-256 `4b48a926d9d337dece23b11d3e5028d040e3e4c950f8af4f3e623d3890e04678`. Idle, connected and four primary destinations fit. The historical schematic carries a key hint and the position cards begin near the scroll edge. Historical desktop Laser browser replay JPEG SHA-256 `a0e06d7572617500c35d40a64ac23a17b930b03813e733c3eaf1c71512c93a06`. Home shows Idle, four primary destinations and four status cards above the fixed footer.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S5 actual operator navigation
Read-only synthetic laser, esp-round; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R13-S5-F1: Home displays the door No reading and touch-navigation controls within the circle.; R13-S5-F7: Home restores Prepare selection.. See docs/research/shift-notes.html#ref-R13-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S7 actual operator navigation
Read-only synthetic laser, long-bar-portrait; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R14-S7-F1: Home fits all four main controls, position, door and navigation.; R14-S7-F7: Home restores Settings selection.. See docs/research/shift-notes.html#ref-R14-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S8 actual operator navigation
Read-only synthetic laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R14-S8-F1: Very wide Home shows four oversized actions, XYZ and door No reading.. See docs/research/shift-notes.html#ref-R14-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S5 actual operator navigation
Read-only synthetic laser, 144p; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R15-S5-F1: Tiny laser Home exposes Settings below main controls.. See docs/research/shift-notes.html#ref-R15-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S6 actual operator navigation
Read-only synthetic laser, small-panel; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R15-S6-F1: Laser Home shows door No reading and XYZ.. See docs/research/shift-notes.html#ref-R15-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S18 actual operator navigation
Read-only synthetic laser, 144p; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R15-S18-F1: Tiny Home offers Settings.; R15-S18-F9: Home restores Settings.. See docs/research/shift-notes.html#ref-R15-S18, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S19 actual operator navigation
Read-only synthetic laser, small-panel; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R15-S19-F1: Laser home shows door No reading.; R15-S19-F9: Home highlights Settings.. See docs/research/shift-notes.html#ref-R15-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S6 actual operator navigation
Read-only synthetic laser, esp-square; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R16-S6-F1: Square Laser Home with XYZ and door No reading.. See docs/research/shift-notes.html#ref-R16-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S7 actual operator navigation
Read-only synthetic laser, esp-square; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R16-S7-F1: Selected family Home.. See docs/research/shift-notes.html#ref-R16-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S16 actual operator navigation
Read-only synthetic laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R16-S16-F1: Selected family Home.. See docs/research/shift-notes.html#ref-R16-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S19 actual operator navigation
Read-only synthetic laser, esp-square; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R16-S19-F1: Square Laser Home.; R16-S19-F9: Home restored.. See docs/research/shift-notes.html#ref-R16-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S23 actual operator navigation
Read-only synthetic laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R16-S23-F1: Wide Laser Home.; R16-S23-F11: Home restored.. See docs/research/shift-notes.html#ref-R16-S23, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S3 actual operator navigation
Disconnected browser preview laser, small-panel; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R17-S3-F1: Connection gate covers Home; controller not connected.; R17-S3-F2: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F3: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F4: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F5: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F6: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F7: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F8: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F9: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F10: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F11: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F12: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F13: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F14: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F15: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S3-F16: Blocked at the still-open connection gate.. See docs/research/shift-notes.html#ref-R17-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S8 actual operator navigation
Synthetic read-only browser preview laser, small-panel; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R17-S8-F1: Family Home on selected panel.; R17-S8-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S12 actual operator navigation
Synthetic read-only browser preview laser, long-bar-portrait; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R17-S12-F1: Selected panel Home, connected only to the synthetic telemetry fixture.; R17-S12-F9: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S3 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R18-S3-F1: Square Laser Home.; R18-S3-F10: Home restored.. See docs/research/shift-notes.html#ref-R18-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S7 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R18-S7-F1: Selected family Home.; R18-S7-F12: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S10 actual operator navigation
Synthetic read-only browser preview laser, 144p; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R18-S10-F1: Selected family Home.. See docs/research/shift-notes.html#ref-R18-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S14 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R18-S14-F1: Laser Home.; R18-S14-F15: Home restored.. See docs/research/shift-notes.html#ref-R18-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S16 actual operator navigation
Synthetic read-only browser preview laser, 144p; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R18-S16-F1: Tiny Laser Home.; R18-S16-F12: Home restored.. See docs/research/shift-notes.html#ref-R18-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R19-S4-F1: Wide laser home; door No reading.. See docs/research/shift-notes.html#ref-R19-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S10 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R19-S10-F1: Wide laser home.; R19-S10-F10: Home.. See docs/research/shift-notes.html#ref-R19-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R19-S15-F1: Laser portrait home.; R19-S15-F13: Home.. See docs/research/shift-notes.html#ref-R19-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S3 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R20-S3-F1: Actual synthetic home reports Job 25% and Run.; R20-S3-F2: Scroll attempt did not change screen; identical frame.; R20-S3-F3: Scroll attempt did not change screen; identical frame.; R20-S3-F4: Scroll attempt did not change screen; identical frame.; R20-S3-F5: Scroll attempt did not change screen; identical frame.; R20-S3-F6: Scroll attempt did not change screen; identical frame.; R20-S3-F7: Scroll attempt did not change screen; identical frame.; R20-S3-F8: Scroll attempt did not change screen; identical frame.; R20-S3-F9: Scroll attempt did not change screen; identical frame.; R20-S3-F10: Scroll attempt did not change screen; identical frame.; R20-S3-F11: Scroll attempt did not change screen; identical frame.; R20-S3-F12: Scroll attempt did not change screen; identical frame.; R20-S3-F13: Scroll attempt did not change screen; identical frame.; R20-S3-F14: Scroll attempt did not change screen; identical frame.; R20-S3-F15: Scroll attempt did not change screen; identical frame.; R20-S3-F16: Scroll attempt did not change screen; identical frame.; R20-S3-F17: Scroll attempt did not change screen; identical frame.; R20-S3-F18: Scroll attempt did not change screen; identical frame.; R20-S3-F19: Scroll attempt did not change screen; identical frame.; R20-S3-F20: Scroll attempt did not change screen; identical frame.; R20-S3-F21: Scroll attempt did not change screen; identical frame.; R20-S3-F22: Scroll attempt did not change screen; identical frame.; R20-S3-F23: Scroll attempt did not change screen; identical frame.; R20-S3-F24: Scroll attempt did not change screen; identical frame.; R20-S3-F25: Scroll attempt did not change screen; identical frame.; R20-S3-F26: Scroll attempt did not change screen; identical frame.; R20-S3-F27: Scroll attempt did not change screen; identical frame.; R20-S3-F28: Scroll attempt did not change screen; identical frame.; R20-S3-F29: Scroll attempt did not change screen; identical frame.; R20-S3-F30: Scroll attempt did not change screen; identical frame.; R20-S3-F31: Scroll attempt did not change screen; identical frame.; R20-S3-F32: Scroll attempt did not change screen; identical frame.; R20-S3-F33: Scroll attempt did not change screen; identical frame.; R20-S3-F34: Blocked endpoint; same screen after all bounded scroll attempts.. See docs/research/shift-notes.html#ref-R20-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S7 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R20-S7-F1: Wide home 25%.; R20-S7-F6: Home.. See docs/research/shift-notes.html#ref-R20-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S12 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R20-S12-F1: Home machine Run, generic Job.; R20-S12-F7: Home.. See docs/research/shift-notes.html#ref-R20-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S15 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R20-S15-F1: Home Hold:0.; R20-S15-F6: Home.. See docs/research/shift-notes.html#ref-R20-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S7 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R21-S7-F1: Wide laser home, door No reading.; R21-S7-F6: Home.. See docs/research/shift-notes.html#ref-R21-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S9 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R21-S9-F1: Square laser home, door No reading.; R21-S9-F6: Home.. See docs/research/shift-notes.html#ref-R21-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S10 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R21-S10-F1: Portrait laser home.; R21-S10-F6: Home.. See docs/research/shift-notes.html#ref-R21-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S9 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R22-S9-F1: Portrait laser home.; R22-S9-F6: Home.. See docs/research/shift-notes.html#ref-R22-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R24-S4-F1: Home accurately reflects the synthetic machine state.; R24-S4-F8: Home accurately reflects the synthetic machine state. Focus restored.. See docs/research/shift-notes.html#ref-R24-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S9 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R24-S9-F1: Home shows reported controller state and visible navigation.; R24-S9-F6: Home shows reported controller state and visible navigation. Returned from job.. See docs/research/shift-notes.html#ref-R24-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S11 actual operator navigation
Synthetic read-only browser preview laser, small-panel; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R24-S11-F1: Home shows reported controller state and visible navigation.; R24-S11-F10: Home shows reported controller state and visible navigation. Returned.. See docs/research/shift-notes.html#ref-R24-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S12 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R24-S12-F1: Home shows reported controller state and visible navigation.; R24-S12-F8: Home shows reported controller state and visible navigation.. See docs/research/shift-notes.html#ref-R24-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S14 actual operator navigation
Synthetic read-only browser preview laser, panel-landscape; staged YAML SHA-256 c24d302a018a353c000349cb991f2295fa1463530516cfef4a0f50b89a8c2312. R25-S14-F1: Home Idle, door No reading.; R25-S14-F10: Home restored.. See docs/research/shift-notes.html#ref-R25-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · A10/A11 enclosure status and Home reading
Current native 35/36 actual journeys; 640 × 172 open warning consumes horizontal root and Prepare width0, focus cannot land. Compact 256/240 door card also clipped. Isolated V3 moves existing warning into central scroll and adds compact top state Door unknown/closed/open: 36/36 correct Enclosure states and Back, open 640 controls full width, unchanged closed/unknown/absent frame. V2 wrapper rejected for closed-reading regression. [Evidence and proposal](../../../docs/research/shift-notes-iris-20261224/A10-A11-LASER-DOOR-CLOUD-20261229.json). Current source unchanged; real compositor/rotated title and owner review pending.
