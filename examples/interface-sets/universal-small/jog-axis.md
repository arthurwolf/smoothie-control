# Jog axis — screen design history

**Source:** [jog-axis.yaml](jog-axis.yaml) · ID `universal-small-jog-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b067844efd00607f46159382fdeaf4f84f4f5e3612792a7a534ef605a0e81bd3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis (given as a parameter) by fixed steps. Check the step choice, position readout and the reason shown when jogging is unavailable.

- Root kind: `container`.
- Component/node kinds in current source: `button` (131), `container` (85), `navigate` (70), `text` (38), `axis_jog_steps` (36), `set_state` (28), `jog` (24), `machine_request` (24), `number_input` (24), `back` (9), `icon` (9), `stack` (6).
- Current visible labels from authored roots (sample, not a render): `Jog axis`, `Jog unavailable.`, `Manual movement`, `Back`, `Stop`, `Exact X`, `Exact X, current`, `Exact Y`, `Exact Y, current`, `Exact Z`, `Exact Z, current`, `Exact A`, `Exact A, current`, `Exact B`, `Exact B, current`, `Exact C`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) <= 0 ? "Waiting for status" : "Axis not available"`, `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `screen.precise_delta_x ?? 0`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `screen.precise_delta_y ?? 0`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `screen.precise_delta_z ?? 0`, `((machine.configured_axes ?? null) == null ? "a" : machine.configured_axes.A)`, `(machine.axis_slots.A.axis.unit ?? "") == "degree" ? "Move A by (°)" : "Move A by (mm)"`, `screen.precise_delta_a ?? 0`, `((machine.configured_axes ?? null) == null ? "b" : machine.configured_axes.B)`, `(machine.axis_slots.B.axis.unit ?? "") == "degree" ? "Move B by (°)" : "Move B by (mm)"`.
- Current variant roots: 8 selector records, including: `{"max_height": 159, "priority": 20, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : parameters.axis == \"y\" ? ((at(machine.axes, ((machine.co`; `{"shape": "rect", "min_width": 320, "min_height": 160, "max_height": 199, "priority": 26, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : para`; `{"when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : parameters.axis == \"y\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? nul`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 28}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [X] Jog axis
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup > [Jog focus Z] Jog axis
- Machine dashboard > [Tasks] Turning preparation > [Turning setup] Turning setup > [X · Radial] Jog axis

Outgoing authored navigation targets (sample): `motion.yaml`, `stop.yaml`, `jog-axis.yaml`, `homing.yaml`, `absolute-move.yaml`.

Direct incoming source references (5, not a reachability claim): [coordinate-center.md](coordinate-center.md), [jog-axis.md](jog-axis.md), [laser-focus.md](laser-focus.md), [motion.md](motion.md), [turning.md](turning.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+2788/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4405/−2777).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+142/−174).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1048/−1150).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+61/−53).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+33/−26).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1992/−1533).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · User request, Codex 01a27836-ce75-71b0-9071-6a22e739ab47: - Title-fix replacement applied in: `lathe/jog-axis.yaml`, `universal-small/jog-axis.yaml`, `shared-screens/machine-v1/motion/jog-axis.yaml`, `lathe/move-axis.yaml`, `universal-large/move-axis.yaml`, `shared-screens/machine-v1/motion/move-axis.yaml`. Other jog-axis.yaml files in the interface sets have no "Wait for Idle" string.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: SCPK round trip: 873 screens (41229243 YAML bytes -> 6301777 pack bytes, largest 231172 examples/interface-sets/universal-small/jog-axis.yaml), 21 themes
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/interface-sets/universal-small/jog-axis.yaml:3189: events: {"activate":[{"kind":"navigate","target":"absolute-move.yaml","mode":"push"}]}

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 408. The supplied X/steps samples show disabled 0.1, 1 and 10 mm pairs and No status yet. The 800×480 root leaves a band above Reference X; 360 shows three paired rows but not all helpers; 256×144 shows only the first pair and 640×172 shows two, with continuation cues. This is not evidence that later rows are inaccessible. Existing axis_jog_steps is a better fit than a button_group, joystick, knob or stepper_input: it emits individual signed jog requests and checks directional travel. The exact editor is a separate displacement task, not an adjustable live position. Proposal 1: stat · revise | Jog X / Jog axis | Use conditional fixed-unit stats only for verified known non-null mm or current mapped degree observations whose exact precision fits. Use centered bound text otherwise. Preserve actual source identity and avoid naming an unverified frame. Reclaim the large gap for the reading and move long bar status into the body. | stat has fixed caption and unit, numeric-only value and at most three decimals. It cannot safely render arbitrary frame/unit or unknown text. Proposal 2: alert · revise | Jog axis | Derive short blockers from the effective parent and per-axis eligibility, including missing numeric values, both sign limits and rotary timestamps. Use a nonclosable small warning for stale or blocked motion, normal text for waiting, and compact equivalents on micro. Preserve service authorization; investigate discrepancies between axis_slots, axes and status_machine_axes before changing guards. | The actual step expansion already checks connection, Idle/Jog, job exclusions, jog capability, travel and feed; rotary requires current observations and limits. A message alone cannot reconcile different source validity checks. Proposal 3: segmented_control · revise | jog_distance_mode | Trial a small two-item control on measured wide roots only, with distinct screen bind key, bindings.value returning 'steps' or 'exact' from the effective boolean, and change writing precise_jog from the selected key. Keep the original toggle where the strip does not fit. Preserve replace navigation and exact/preset initialization. | segmented_control stores a string, not the existing boolean. Its cells cannot shrink below label size, and the two-button footer on 144p has little room. Proposal 4: fieldset · revise | precise_delta_x / precise_delta_y / precise_delta_z / precise_delta_a / precise_delta_b / precise_delta_c | Use fixed per-axis legends or an independent dynamic unit label for A–C, and only verified validation error_text. Retain number_input ±10, step 0.01 and separate Move. Audit linear travel against the correct frame and configured bounds; do not assume the work position is the travel-limit source. Keep all rotary and feed checks. | fieldset.legend is not bindable. The supplied linear exact Move predicate does not show the same directional travel calculation as axis_jog_steps. Proposal 5: label · accept | Move X by (mm) / Draft preset | Use clear foreground unit/draft and status labels where the stat cannot render a valid value. Use a contrasting centered exact field and signed preset wording; do not present a non-degree unsupported rotary unit as mm. Show confirmed host rejection or unresolved outcome separately when available. | Avoids a visually valid but misleading draft or unit and preserves exact numerical entry. Proposal 6: scroll_area · revise | n18 / Reference X | Retain one labeled scroll owner for the three pairs and Reference, sizing from visible content only. Use nonshrinking measured rows and unobscured continuation. Keep global exits and any already-fixed helpers outside; preserve signed accessible names and separate icon hit areas. | The existing component has 28–72 px pair heights with 6 px gaps, and default scroll_area fade may obscure a lower sign. Proposal 7: empty_state · accept | unavailable-reason | Center the existing axis-specific unavailable reason and Manual movement action inside the safe area when the selected axis is absent; distinguish waiting for status from unavailable axis. Keep the original motion.yaml push and navigation shell. | Gives a useful exit without auto-opening another motion workflow. Checks/uncertainties: Exercise all 18 axis/entry cases, aliases, lathe-only Y suppression, removed axes, signed bounds, missing limits, invalid units, capability loss and active jobs. | Capture only eligible signed jog intents; nominal 300 for ordinary linear axes, 60 for Z/degree, capped and floored as authored. Preset seeds only X/Y/Z; editing, mode changes, reference navigation and scrolling send nothing. | Check touch cancellation, encoder/two-button traversal, keyboard exact entry, focus recovery, session changes and no replay. | No active, exact, preset or rotary render or verified frame/help route is supplied. Full root and machine-service eligibility need separate inspection.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/jog-axis.yaml 8 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../docs/research/screen-reviews/universal-small/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

# Jog axis Historical round browser first frame at 360×360 with the synthetic profile (JPEG `baa0b620ce61c7d6194a503595162d95d6356e0e7119a909f0f155d28a76e58c`). The A parameter, unit advisory, current step and first direction are visible. The historic first preset and hint overlap and the largest preset wraps to its own row. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `d9c1eb75ba031f36c13f8e2caa22a382e3a4cf73231526842f7776e818ee02ff` for universal-small. The A position, step presets, signed controls and Home A fit in the full-width layout. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `b4268967b3363f401440385e07b8880f3bd293f1f95337295c77e3a6bc5eddae` for universal-small. The axis position, bounded-step guidance and four presets fit. The first key hint sits beside 0.01. The next card starts at the scroll edge above the fixed Back and Stop actions. No control was activated. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.

### 2026-12-29 · M182 exact editor focus geometry
27/27 across Universal Small, shared laser and lathe, nine sizes each: numeric field and Move both visible after focus, Move enabled only after explicit commit (never activated). Combined area exceeds unrelated control; individual priority remains unresolved in 12 compact cases overall. [Native evidence](../../../docs/research/shift-notes-iris-20261224/M182-EXACT-GEOMETRY-CLOUD-20261229.json). Pixel review open; no source changes.

### 2026-12-29 · A01/A02 wheel Y exact handoff
20/20 current native wheel selectors carry [Y] to Y signed-distance input, with Back restoring actual caller focus. Field and Move heights exceed Reference Y at both roomy sizes, field visible and Move disabled before commit. No movement activation. [Evidence](../../../docs/research/shift-notes-iris-20261224/A01-A02-WHEEL-SELECTED-Y-20261229.json). Pixel prominence open.
