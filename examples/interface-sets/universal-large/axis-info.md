# Axis positions — screen design history

**Source:** [axis-info.yaml](axis-info.yaml) · ID `universal-large-axis-info` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8541f3c40a853d528a87d6fa80362cc2170fd668df65a7f53ade51379c752b86` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Read-only overview of axis positions and homing state, with the current job and its progress.

- Root kind: `container`.
- Component/node kinds in current source: `text` (44), `container` (30), `button` (18), `navigate` (17), `menu_link` (4), `back` (2), `banner` (2), `divider` (2), `icon` (2), `machine_request` (2), `refresh_status` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Axis positions`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Position is stale`, `X machine`, `Reference not reported`, `Y machine`, `Z machine`, `A machine`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Coordinates] Axis positions
- Universal workspace > [Job] Job > [Coordinates] Axis positions
- Universal workspace > [Motion] Manual movement > [Coordinates] Axis positions

Outgoing authored navigation targets (sample): `job.yaml`, `motion.yaml`, `settings.yaml`, `observe-axis.yaml`, `stop.yaml`.

Direct incoming source references (83, not a reachability claim): [alarms.md](alarms.md), [babystep.md](babystep.md), [connection-review.md](connection-review.md), [connection.md](connection.md), [console.md](console.md), [coordinate-center.md](coordinate-center.md), [coordinate-g59-1.md](coordinate-g59-1.md), [coordinate-g59-2.md](coordinate-g59-2.md), [coordinate-g59-3.md](coordinate-g59-3.md), [coordinate-system.md](coordinate-system.md), [coordinate-systems.md](coordinate-systems.md), [diagnostics.md](diagnostics.md), [discovery.md](discovery.md), [drawing-preflight.md](drawing-preflight.md), [extensions.md](extensions.md), [fan.md](fan.md), [fans.md](fans.md), [filament.md](filament.md). Additional callers use the same source route.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2023/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+60/−12).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+48/−16).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4611/−1205).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+224/−3581).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+654/−838).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+110/−71).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+200/−62).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 289. At 800×480 the Coordinates rail is selected, but the machine readings and their eye buttons are separated by a large blank band. All four Reference not reported lines end in apparent clipping. Position is stale coexists with apparently current 10/20/30 mm and 40 degree figures. The 360 example cuts labels, the angular unit and reference state; at 640×172 only captions appear and at 256×144 rail facts take precedence. Universal Large eligibility must be reviewed separately. The current controller_length fallback can expose a stale numeric value without its unit. Proposal 1: banner · revise | position_stale | Retain the nonclosable small warning banner with required a11y label; OR together stale checks only for eligible mapped XYZABC axes, matching profile eligibility. Require known validity, non-null value and verified unit per reading; show Stale or No reading locally instead of the raw fallback. Keep an approved information icon and only a verified contextual help action. | The original stale condition covers XYZ only. Extending it blindly can include hidden axes, and a fallback controller_length value is not necessarily a verified physical unit. Proposal 2: heading · accept | n25, n29, n33, n37, n41, n45 | Use one centered Machine heading and short axis letters, with machine-frame accessible names. Preserve actual mapped units and the pure-lathe exclusions. | Recovers width for digits and reference information rather than repeating the frame. Proposal 3: stack · accept | n25–n54 | Group each letter, signed reading, reference text and matching observe-axis button in a centered column with a small gap. Equal-grow visible peers only; arrange XYZ first and ABC in a second row where necessary. Remove the growing blank intermediary and reserve Refresh and exits. | Reduces eye travel and increases usable value size without changing routing. Proposal 4: label · revise | n27, n31, n35, n39, n43, n47 | Use measured wrapped primitive text or a label only where the entire localized output fits. Keep Referenced, Not referenced and Reference not reported semantically distinct, with full accessible wording and no inference from position validity. | label has no wrap or max_lines props for its generated text, and the one-line reference nodes visibly truncate. Proposal 5: scroll_area · revise | n49–n55 | On eligible roots preserve the fixed menu_link rail and one labeled observation viewport only when genuine overflow remains. Reserve Refresh and exits where possible. Prioritize XYZ, then eligible ABC, and verify the existing observation channel separately. | The workspace family is intended for larger rectangles; compact preview defects must not drive a squeezed shared rail. A scroll_area does not supply observation refresh. Proposal 6: empty_state · additional | n25–n54 | Show a compact No axes available result only after all configured/profile visibility tests fail. Keep Refresh and exits reachable. | Separates no configured axes from a mapped axis with a missing reading. Checks/uncertainties: Audit 800×600, 1024×600 and larger eligibility and paired captures across Job/Motion/Settings. Preserve current Coordinates menu_link's empty activation, not a new self-push. | Simulate XZ-only, hybrid, remapped and six-axis configurations; test each axis stale separately, mixed units, zero, signed precision and controller_length. Use the existing x/y/z/a/b/c arguments for observe-axis.yaml. | Verify touch, wheel, keyboard, encoder, joystick and button reveal, detail return, refresh_status pending/not_sent/uncertain and no jog/homing. Check configurable observation refresh support before relying on automatic updates. | The qualifying large workspace, stale sample provenance, approved help route, unit contract and physical focus behavior are unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/axis-info.yaml 8 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/axis-info.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/axis-info.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/axis-info.yaml 12 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/axis-info.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-16
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-16). Historic evidence; reconcile actual current revision before acting.

Axis positions: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Axis positions: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — axis-info.md
Source: [axis-info.md](../../../docs/research/screen-reviews/universal-large/axis-info.md). Historic evidence; reconcile actual current revision before acting.

# Axis observations Historical compact browser first frame at 256×144 (JPEG `09a4e8464a916fbd19bb20797d95ddf7da178c9423550f3d8a641ff6f6f86843`). All four reported-axis links fit. Coordinate values continue below the scroll boundary. ## Historical desktop browser overview 1280×720 engine viewport, scaled preview, synthetic controller fixture. Axis selectors are stacked above three machine position readings and unknown homing states. The lowest visible homing row reaches the scroll boundary, with a cue above the fixed footer. No control was activated. JPEG SHA-256 `abf9c21ca975e621ef79f6d7ae12366d793e67dd33d01a9394a228599c77494e`. ## Historical round alarm and axis review 360×360 engine viewport, historical browser preview, synthetic fixture. The historical title truncates to “Axis…”. X, Y and Z are visible. The scroll cue overlaps the small portion of the following row. [Shared title and scroll findings](../shared-causes.md). No control was activated. JPEG SHA-256 `eacbc34b025c72cb3fb3a04a2bee2726315d994262ecb89d0c9f3b6b5712edae`. The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S22 actual operator navigation
Read-only synthetic cnc, 4k; staged YAML SHA-256 8541f3c40a853d528a87d6fa80362cc2170fd668df65a7f53ade51379c752b86. R14-S22-F2: Clicking the visible generated destination reaches Axis positions; sidebar selection is highlighted, state readbacks are unavailable, and the page shows X/Y/Z detail destinations and Refresh. No other control clicked.. See docs/research/shift-notes.html#ref-R14-S22, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S16 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 8541f3c40a853d528a87d6fa80362cc2170fd668df65a7f53ade51379c752b86. R19-S16-F2: Axis positions: stale banner, machine XYZ readings.. See docs/research/shift-notes.html#ref-R19-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S17 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 8541f3c40a853d528a87d6fa80362cc2170fd668df65a7f53ade51379c752b86. R19-S17-F2: Coordinates shows machine XYZ and stale banner.; R19-S17-F5: Actual Back returns to axis catalogue.. See docs/research/shift-notes.html#ref-R19-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S5 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 8541f3c40a853d528a87d6fa80362cc2170fd668df65a7f53ade51379c752b86. R22-S5-F2: Axis positions, X/Y/Z observations and stale-position banner.. See docs/research/shift-notes.html#ref-R22-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S14 actual operator navigation
Synthetic read-only browser preview cnc, 1080p; staged YAML SHA-256 8541f3c40a853d528a87d6fa80362cc2170fd668df65a7f53ade51379c752b86. R22-S14-F2: Axis list with stale warning.; R22-S14-F5: Back to axis list.. See docs/research/shift-notes.html#ref-R22-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S15 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 8541f3c40a853d528a87d6fa80362cc2170fd668df65a7f53ade51379c752b86. R22-S15-F2: Axis catalogue.; R22-S15-F5: Back to axis list.. See docs/research/shift-notes.html#ref-R22-S15, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S17 actual operator navigation
Synthetic read-only browser preview cnc, 1440p; staged YAML SHA-256 8541f3c40a853d528a87d6fa80362cc2170fd668df65a7f53ade51379c752b86. R22-S17-F2: Axis list four axes.; R22-S17-F5: Axis list.. See docs/research/shift-notes.html#ref-R22-S17, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R28 astra-288-4: isolated comparison
Passive axis facts only: wrapped known/stale/missing readings, foreground measured text and reference tag to primitive text. Exact binding expressions, IDs, guards, typed actions and source wording retained. No coordinate resolver change, no machine actions. 3/3 matching static pairs. Primitive reference label saves a little height but Unhomed still clips, and other labels/values clip. Reject as complete fix. Pixel-identical: reference tags below visible scroll region, along with values. No useful entry fit. Reference texts all fit and lose redundant outlines, but X/A units still truncate. Partial only. No production change or workflow approval. Baseline `c2d9931882cb119b84100180227c6378c31dc9195042369e81e767821e3e12d7`; draft `32caa2421b640a9ad3b0fa8da1470be67fffadb71f3d26ffc668423d7a9d3c6d`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r28-astra-288-4).
