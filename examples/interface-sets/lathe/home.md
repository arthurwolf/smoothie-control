# Lathe operating modes — screen design history

**Source:** [home.yaml](home.yaml) · ID `lathe-home` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Start screen of the lathe interface, with machine state and the main tasks (prepare, files, job, move).

- Root kind: `container`.
- Component/node kinds in current source: `container` (126), `text` (100), `button` (49), `navigate` (49), `line` (8), `icon` (7), `canvas` (2).
- Current visible labels from authored roots (sample, not a render): `Lathe operating modes`, `Lathe`, `MACHINE STATE`, `Waiting for status`, `Static lathe illustration, not a live preview`, `Prepare`, `Files`, `Files on the controller`, `Job`, `Current job`, `Move`, `Move axes`, `X position`, `Z position`, `Spindle`, `A position`.
- Addressable binding references (sample): `((machine.spindle.speed.value) ?? null) == null ? "No reading" : (concat(text(machine.spindle.speed.value ?? "—"), " rpm"))`, `(machine.machine_state ?? "unknown") == "unknown" ? "Waiting for status" : text(machine.machine_state)`, `((machine.spindle.speed.value) ?? null) == null ? "—" : (concat(text(machine.spindle.speed.value ?? "—"), " rpm"))`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 27}`.

Authored navigation examples:
- Lathe operating modes is the start screen of this interface.

Outgoing authored navigation targets (sample): `turning-preflight.yaml`, `shared/machine-v1/jobs/controller-files.yaml`, `job.yaml`, `motion.yaml`, `settings.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1464/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+3/−1).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3328/−758).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+54/−170).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1606/−446).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+33/−24).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+34/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1391/−667).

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

Catalogue case 154. At 800×480 Home shows Lathe, Idle, a schematic, four navigation tiles, X 10 mm, Z 30 mm and Spindle No reading. The 360 view fits the primary tasks but Idle is stranded at the left and the readings are small. At 256×144 the first view contains no usable position; the 640×172 bar shows the main three readings and the start of another row. The latter is legitimate overflow if reveal works. This is a launcher with changing job identity, not a tabbed workspace. A rail or bottom_nav would introduce persistent selection unrelated to its existing push history. Proposal 1: heading · accept | n4 / n3 Lathe | Use a centered heading with the existing Home symbol on roomy variants, binding text to a verified configured machine display name when available, otherwise Lathe. Keep the compact and rotated title geometry, use a measured short identity there, and preserve the four task routes and current diagram only where it fits. | Reduces wrong-machine ambiguity without sacrificing the home navigation grid. Proposal 2: status_bar · revise | n9 / n10 MACHINE STATE and compact n6 | Keep a centered primitive state line on short and round roots, with consistent null/empty/unknown/Unknown handling and a positive-status check before presenting Idle as current. On landscape keep the legible state treatment and schematic only where useful. Preserve the mutually exclusive Job controls and their existing state-specific labels; validate known nonnull percent in range and reported percent units before formatting. | status_bar has no center alignment prop for its middle text. Its expansion uses a growing text child, micro typography and a minimum 22 px plus padding; it cannot guarantee the requested centered, prominent state and may consume the 144p reading space. Proposal 3: key_value · accept | n20–n24, n35–n36 and corresponding compact readings | Prioritize mapped X and Z together, with a verified frame label, in compact mono pairs. On 144p recover space by reducing redundant heading/gaps and use inline X/Z ahead of secondary readings. Use the real observation validity and units; show Stale, No reading or unresolved unit rather than a bare controller_length number. Validate spindle freshness and rpm units before display. | Makes primary positions findable without scrolling and avoids presenting stale or unitless values as current. Proposal 4: banner · accept | MACHINE STATE | For a reported active alarm use a nonclosable error banner in the state region with the supported condition and next action; use a short safe-chord message on round. Do not fabricate alarm details, acknowledge or clear it from navigation. | Makes urgent state visible without depending on the operator opening Job; it temporarily consumes status space. Proposal 5: scroll_area · accept | A position / B position / C position / Settings | Keep primary Home controls and X/Z outside a single secondary continuous viewport where feasible; include optional mapped rotary/spindle details and retain Settings access. On the bar and micro remove space reserved for absent rows and reveal complete focused entries. Preserve rail positions. | Prevents clipped optional readings from displacing the primary task; additional axes may require scrolling. Checks/uncertainties: Verify the actual configured name source and operator-entry controller marker. Check startup recovery and loss during navigation without underlying activation; do not add a local connection variant. | Compare X/Z-only, missing/partial mappings, optional A/B/C, signed values and unresolved controller_length. Check the source frame before naming it and spindle rpm versus normalized output. Avoid unverified stale numbers. | On 144p measure whether an inline primary reading pair can fit without reducing the four hit boxes or displacing Settings and Stop. Verify physical reading scroll on the bar and circle, and compare the narrow portrait root separately. | Exercise running at 0/100%, invalid percent, paused, suspended, starting, pause/resume requested and cancelling while Job is focused. Verify the same job push, Files destination, Move, Prepare, Settings and safe Stop navigation. | The name binding, alarm-detail route, spindle validity/unit contract and configuration of the simulated fixture are not provided. The root-level Back/Home shell behavior cannot be inferred from the screenshot.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/home.yaml 4 33.6 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/home.yaml 6 23.6 x 2.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/home.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/home.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/home.yaml 2 52.4 x 6.1

### Historical comparison or proposal — shift-notes.html #iris-screen-d15c47e6b106fd9daa06e697
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-screen-d15c47e6b106fd9daa06e697). Historic evidence; reconcile actual current revision before acting.

Two-axis lathe dashboard appropriately omits Y but A is separated: home.yaml → home.yaml · synthetic-connected-idle-v1 · blueprint-dark Observed: 1280 wide lathe shows X, Z, spindle no reading; A in a separate huge row. Regular menu buttons and navigation are clear. Fixture intentionally reports A even if no particular lathe would. Recommendation: Use unit-aware compact axis group and separate spindle status, expand only real configured axes; compare X/Z only and X/Z/A fixtures. Do not assume A exists on every lathe. Component: key_value · candidate; retest machine-specific fixtures. Not shipped or validated.

### Historical comparison or proposal — shift-notes.html #iris-r5-screen-e70c9d3dba5b30643a0b2e9b
Source: [shift-notes.html](../../../docs/research/shift-notes.html#iris-r5-screen-e70c9d3dba5b30643a0b2e9b). Historic evidence; reconcile actual current revision before acting.

Round lathe loses a clear full status ending: home.yaml → home.yaml · synthetic-connected-idle-v1 Observed: X and Z are adjacent and spindle no reading is visible, but bottom status group is clipped at scroll edge immediately above Settings. The A axis from hybrid fixture is not visible; no proof it must appear on real lathe. Recommendation: Keep X/Z grouping and reserve space for complete status/scroll indicator. Test X/Z-only fixture and any explicitly configured rotary axis, not hybrid data. Component: key_value. Proposal, not validated.

### Existing Markdown review (recorded at earlier revision) — home.md
Source: [home.md](../../../docs/research/screen-reviews/lathe/home.md). Historic evidence; reconcile actual current revision before acting.

# Lathe home Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `5cf79b5109a77f5b2c7c32ccfed9a8eb83686198e4b2a71dec41021ad6b071bb`. The title and main actions fit. Initial axis values are cut at the bottom of the scroll region in this historical build. Check the current indicator and the available-axis variation. This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open. Historical compact Lathe browser replay JPEG SHA-256 `2bf1c762c08ef101e6f701d21d8db8b12c6762c7cc7a8def07642b441cf31a51`. Idle, connected and the four primary destinations fit. X and Z readings begin at the scroll edge. Historical round Lathe browser replay JPEG SHA-256 `d861c08b93fbf266a3f47f1d27ba464a7671f62f9d95b0389fc95c1b17b28e51`. Idle, connected and four main destinations fit. Position cards start at the scroll edge. Historical desktop Lathe browser replay JPEG SHA-256 `94e69ec20c11ff138d8169b7e0a13096b70e0b3fde26ef7018af7edee18dac42`. Idle, four destinations and three status cards fit. Missing spindle speed displays a dash and rpm.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S3 actual operator navigation
Read-only synthetic lathe, long-bar-landscape; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R13-S3-F1: Idle and X/Z positions appear alongside four primary actions; the lower Home content scrolls.; R13-S3-F7: Home restores Prepare focus; side navigation remains fixed.. See docs/research/shift-notes.html#ref-R13-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R13 R13-S4 actual operator navigation
Read-only synthetic lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R13-S4-F1: Portrait Home has four tall tiles, X/Z and a no-reading spindle state.; R13-S4-F5: Home restores Settings focus.. See docs/research/shift-notes.html#ref-R13-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S4 actual operator navigation
Read-only synthetic lathe, esp-square; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R14-S4-F1: Lathe home shows X and an unavailable Z readback, no spindle reading; this is an observed fixture result, not an axis validation.; R14-S4-F9: Home restores Settings; Z remains unavailable.. See docs/research/shift-notes.html#ref-R14-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S5 actual operator navigation
Read-only synthetic lathe, 1080p; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R14-S5-F1: Very large primary controls fit; missing Z and spindle readings remain explicit.. See docs/research/shift-notes.html#ref-R14-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S6 actual operator navigation
Read-only synthetic lathe, 144p; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R14-S6-F1: Lathe main actions and Settings are reachable; lower position row is clipped at a scroll boundary.; R14-S6-F5: Back restores Settings selection.. See docs/research/shift-notes.html#ref-R14-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S3 actual operator navigation
Read-only synthetic lathe, panel-landscape; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R15-S3-F1: Wide lathe Home shows X position but unavailable Z and spindle.. See docs/research/shift-notes.html#ref-R15-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S4 actual operator navigation
Read-only synthetic lathe, long-bar-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R15-S4-F1: Lathe Home fits the long upright strip.. See docs/research/shift-notes.html#ref-R15-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S16 actual operator navigation
Read-only synthetic lathe, panel-landscape; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R15-S16-F1: Initial Home shows X 10 mm, Z unavailable.; R15-S16-F9: Home restores Settings and Z reading now appears at 20 mm.. See docs/research/shift-notes.html#ref-R15-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S17 actual operator navigation
Read-only synthetic lathe, long-bar-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R15-S17-F1: Home X 10 mm and Z unavailable.; R15-S17-F9: Home highlights Settings, Z now reads 20 mm.. See docs/research/shift-notes.html#ref-R15-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R16 R16-S5 actual operator navigation
Read-only synthetic lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R16-S5-F1: Portrait Lathe Home shows X and absent Z initially.; R16-S5-F10: Back to Home restores Files; Z has readback 20 mm.. See docs/research/shift-notes.html#ref-R16-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S2 actual operator navigation
Disconnected browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R17-S2-F1: Connection gate covers Home; controller not connected.; R17-S2-F2: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F3: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F4: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F5: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F6: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F7: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F8: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F9: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F10: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F11: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F12: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F13: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F14: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F15: Actual scroll reveals different portions of the connection form, not the requested Settings.; R17-S2-F16: Blocked at the still-open connection gate.. See docs/research/shift-notes.html#ref-R17-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S7 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R17-S7-F1: Family Home on selected panel.; R17-S7-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R17 R17-S17 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R17-S17-F1: Selected panel Home, connected only to the synthetic telemetry fixture.; R17-S17-F10: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R17-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R18-S2-F1: Portrait Lathe Home.; R18-S2-F9: Home restored.. See docs/research/shift-notes.html#ref-R18-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S6 actual operator navigation
Synthetic read-only browser preview lathe, wide; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R18-S6-F1: Selected family Home.; R18-S6-F11: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R18 R18-S12 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R18-S12-F1: Selected family Home.; R18-S12-F11: Actual Back returns to Settings or Home.. See docs/research/shift-notes.html#ref-R18-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R19-S2-F1: Portrait home with X/Z.. See docs/research/shift-notes.html#ref-R19-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S6 actual operator navigation
Synthetic read-only browser preview lathe, esp-square; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R19-S6-F1: Lathe square home.; R19-S6-F8: Returned home.. See docs/research/shift-notes.html#ref-R19-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S8 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R19-S8-F1: Portrait lathe home.; R19-S8-F10: Home.. See docs/research/shift-notes.html#ref-R19-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R19-S14-F1: Small lathe home.; R19-S14-F8: Home.. See docs/research/shift-notes.html#ref-R19-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R20-S2-F1: Actual synthetic home reports Job paused and Hold:0.; R20-S2-F2: Scroll attempt did not change screen; identical frame.; R20-S2-F3: Scroll attempt did not change screen; identical frame.; R20-S2-F4: Scroll attempt did not change screen; identical frame.; R20-S2-F5: Scroll attempt did not change screen; identical frame.; R20-S2-F6: Scroll attempt did not change screen; identical frame.; R20-S2-F7: Scroll attempt did not change screen; identical frame.; R20-S2-F8: Scroll attempt did not change screen; identical frame.; R20-S2-F9: Scroll attempt did not change screen; identical frame.; R20-S2-F10: Scroll attempt did not change screen; identical frame.; R20-S2-F11: Scroll attempt did not change screen; identical frame.; R20-S2-F12: Scroll attempt did not change screen; identical frame.; R20-S2-F13: Scroll attempt did not change screen; identical frame.; R20-S2-F14: Scroll attempt did not change screen; identical frame.; R20-S2-F15: Scroll attempt did not change screen; identical frame.; R20-S2-F16: Scroll attempt did not change screen; identical frame.; R20-S2-F17: Scroll attempt did not change screen; identical frame.; R20-S2-F18: Scroll attempt did not change screen; identical frame.; R20-S2-F19: Scroll attempt did not change screen; identical frame.; R20-S2-F20: Scroll attempt did not change screen; identical frame.; R20-S2-F21: Scroll attempt did not change screen; identical frame.; R20-S2-F22: Scroll attempt did not change screen; identical frame.; R20-S2-F23: Scroll attempt did not change screen; identical frame.; R20-S2-F24: Scroll attempt did not change screen; identical frame.; R20-S2-F25: Scroll attempt did not change screen; identical frame.; R20-S2-F26: Scroll attempt did not change screen; identical frame.; R20-S2-F27: Scroll attempt did not change screen; identical frame.; R20-S2-F28: Scroll attempt did not change screen; identical frame.; R20-S2-F29: Scroll attempt did not change screen; identical frame.; R20-S2-F30: Scroll attempt did not change screen; identical frame.; R20-S2-F31: Scroll attempt did not change screen; identical frame.; R20-S2-F32: Scroll attempt did not change screen; identical frame.; R20-S2-F33: Scroll attempt did not change screen; identical frame.; R20-S2-F34: Blocked endpoint; same screen after all bounded scroll attempts.. See docs/research/shift-notes.html#ref-R20-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S6 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R20-S6-F1: Home reports Hold:0, Job paused.; R20-S6-F6: Home.. See docs/research/shift-notes.html#ref-R20-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S10 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R20-S10-F1: Home 25%.; R20-S10-F6: Home.. See docs/research/shift-notes.html#ref-R20-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R20 R20-S14 actual operator navigation
Synthetic read-only browser preview lathe, esp-square; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R20-S14-F1: Home 25%.; R20-S14-F8: Home.. See docs/research/shift-notes.html#ref-R20-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S4 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R21-S4-F1: Idle lathe X/Z.. See docs/research/shift-notes.html#ref-R21-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S5 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R21-S5-F1: Idle portrait lathe.; R21-S5-F6: Home.. See docs/research/shift-notes.html#ref-R21-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S11 actual operator navigation
Synthetic read-only browser preview lathe, panel-landscape; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R21-S11-F1: Idle lathe.; R21-S11-F9: Home.. See docs/research/shift-notes.html#ref-R21-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S14 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R21-S14-F1: Idle lathe home.; R21-S14-F10: Home.. See docs/research/shift-notes.html#ref-R21-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S6 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R22-S6-F1: Portrait lathe home.; R22-S6-F6: Home.. See docs/research/shift-notes.html#ref-R22-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S16 actual operator navigation
Synthetic read-only browser preview lathe, small-panel; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R22-S16-F1: Lathe home.; R22-S16-F12: Home.. See docs/research/shift-notes.html#ref-R22-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R23 R23-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R23-S2-F1: Home shows running and Job 25%.; R23-S2-F9: Home shows running and Job 25%. Back focus restored.. See docs/research/shift-notes.html#ref-R23-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S2 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R24-S2-F1: Home accurately reflects the synthetic machine state.; R24-S2-F6: Home accurately reflects the synthetic machine state. Focus restored.. See docs/research/shift-notes.html#ref-R24-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S10 actual operator navigation
Synthetic read-only browser preview lathe, wide; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R24-S10-F1: Home shows reported controller state and visible navigation.; R24-S10-F10: Home shows reported controller state and visible navigation. Returned.. See docs/research/shift-notes.html#ref-R24-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S14 actual operator navigation
Synthetic read-only browser preview lathe, long-bar-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R24-S14-F1: Home shows reported controller state and visible navigation.; R24-S14-F10: Home shows reported controller state and visible navigation. Returned.. See docs/research/shift-notes.html#ref-R24-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R25 R25-S11 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 4cad06111002e85e6e672bfb0462d75476b0db9a956c8958f6eee1f5dddc1fbe. R25-S11-F1: Lathe Home shows Idle.; R25-S11-F6: Home restored.. See docs/research/shift-notes.html#ref-R25-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · M189–M191 active-job browsing and denial confinement
12/12 actual native lathe/plotter paths return Home with Stop visible and no refusal. Active selection disabled before request; synthetic idle-to-active selection refusal intercepted in isolation only. Compact inspection lacks reason, tiny denial line clipped; isolated heading restores browse-only/denied visible in 8/8 compact cases with Select and Stop unchanged. Round Home Current job remains clipped; owner/pixel review open. [Evidence and exact proposal](../../../docs/research/shift-notes-iris-20261224/M189-M191-ACTIVE-FILE-BROUSING-20261229.json). No source adoption.

### 2026-12-29 · M190 active-job priority on compact Home
Round 240 Current job was clipped while Files visible. V1 serialization rejected by native parser; v2 changed a nonwinning round variant and was ineffective. V3 exact max-width319 variant orders active Job first, Files second, Prepare third, preserving idle order. 8/8 active journeys on 240 round and 172 tall: Job and Files fully visible, Stop preserved; Prepare focus fully visible; other sizes unchanged. [Evidence and exact proposal](../../../docs/research/shift-notes-iris-20261224/M190-ACTIVE-JOB-PRIMARY-20261229.json). No owner adoption or compositor validation.
