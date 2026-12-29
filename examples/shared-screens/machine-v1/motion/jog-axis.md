# Jog axis — screen design history

**Source:** [jog-axis.yaml](jog-axis.yaml) · ID `machine-v1-motion-jog-axis` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e7ffe8eb94dd383be0c93957bb2e75d5d970132a9fafb3774256804827eea63c` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Move one axis (given as a parameter) by fixed steps. Check the step choice, position readout and the reason shown when jogging is unavailable.

- Root kind: `container`.
- Component/node kinds in current source: `button` (131), `container` (85), `navigate` (70), `text` (38), `axis_jog_steps` (36), `set_state` (28), `jog` (24), `machine_request` (24), `number_input` (24), `back` (9), `icon` (9), `stack` (6).
- Current visible labels from authored roots (sample, not a render): `Jog axis`, `Jog unavailable.`, `Manual movement`, `Back`, `Stop`, `Exact X`, `Exact X, current`, `Exact Y`, `Exact Y, current`, `Exact Z`, `Exact Z, current`, `Exact A`, `Exact A, current`, `Exact B`, `Exact B, current`, `Exact C`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) <= 0 ? "Waiting for status" : "Axis not available"`, `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `screen.precise_delta_x ?? 0`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `screen.precise_delta_y ?? 0`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `screen.precise_delta_z ?? 0`, `((machine.configured_axes ?? null) == null ? "a" : machine.configured_axes.A)`, `(machine.axis_slots.A.axis.unit ?? "") == "degree" ? "Move A by (°)" : "Move A by (mm)"`, `screen.precise_delta_a ?? 0`, `((machine.configured_axes ?? null) == null ? "b" : machine.configured_axes.B)`, `(machine.axis_slots.B.axis.unit ?? "") == "degree" ? "Move B by (°)" : "Move B by (mm)"`.
- Current variant roots: 8 selector records, including: `{"max_height": 159, "priority": 20, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : parameters.axis == \"y\" ? ((at(machine.axes, ((machine.co`; `{"shape": "rect", "min_width": 320, "min_height": 160, "max_height": 199, "priority": 26, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : para`; `{"when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? null) != null) : parameters.axis == \"y\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"`; `{"priority": 2, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 2}`; `{"max_height": 159, "priority": 3}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 29, "when": "parameters.axis == \"x\" ? ((at(machine.axes, ((machine.configured_axes ?? null) == null ? \"x\" : machine.configured_axes.X)) ?? nul`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 28}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Jog X] Jog axis
- Laser: Laser workflow > [Move] Manual movement > [Jog X] Jog axis
- Printer: Printer dashboard > [Move] Manual movement > [Jog X] Jog axis

Outgoing authored navigation targets (sample): `motion.yaml`, `stop.yaml`, `shared/machine-v1/motion/jog-axis.yaml`, `homing.yaml`, `absolute-move.yaml`.

Direct incoming source references (16, not a reachability claim): [motion.md](../../../interface-sets/cnc/motion.md), [laser-focus.md](../../../interface-sets/laser/laser-focus.md), [coordinate-center.md](../../../interface-sets/universal-large/coordinate-center.md), [laser-focus.md](../../../interface-sets/universal-large/laser-focus.md), [motion.md](../../../interface-sets/universal-large/motion.md), [move-axis.md](../../../interface-sets/universal-large/move-axis.md), [turning.md](../../../interface-sets/universal-large/turning.md), [coordinate-center.md](../../../interface-sets/universal/coordinate-center.md), [laser-focus.md](../../../interface-sets/universal/laser-focus.md), [motion.md](../../../interface-sets/universal/motion.md), [turning.md](../../../interface-sets/universal/turning.md), [coordinate-center-alt.md](../common/coordinate-center-alt.md), [coordinate-center.md](../common/coordinate-center.md), [motion-alt.md](../common/motion-alt.md), [motion.md](../common/motion.md), [jog-axis.md](jog-axis.md).

Shared body for 9 explicit aliases: [cnc/jog-axis.yaml](../../../interface-sets/cnc/jog-axis.md), [laser/jog-axis.yaml](../../../interface-sets/laser/jog-axis.md), [marlin/jog-axis.yaml](../../../interface-sets/marlin/jog-axis.md), [plotter/jog-axis.yaml](../../../interface-sets/plotter/jog-axis.md), [printer/jog-axis.yaml](../../../interface-sets/printer/jog-axis.md), [prusa/jog-axis.yaml](../../../interface-sets/prusa/jog-axis.md), [smoothie-glcd/jog-axis.yaml](../../../interface-sets/smoothie-glcd/jog-axis.md), [universal-large/jog-axis.yaml](../../../interface-sets/universal-large/jog-axis.md), [universal/jog-axis.yaml](../../../interface-sets/universal/jog-axis.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+4384/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1048/−1150).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+58/−50).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+33/−26).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1990/−1531).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-09 · Session input (authorship unverified), Claude 9ba034a7-866d-43b2-b5af-aaa5b0fc309c item c4bfabe4-763d-4159-96f1-b9ad0ee8ce67: - `native/core/qualification/runtime_cases.cpp` (EDITED): removed the old assertion that a parameterized destination is rejected; added test "shared relocation forwards the caller's arguments" (caller button navigates `jog-axis.yaml` with `{axis:"y"}`, alias to `shared/machine-v1/motion/jog-axis.yaml`, checks forwarded args, screen opens, stack depth 2). NOT YET COMPILED.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: target: "shared/machine-v1/motion/jog-axis.yaml"
- 2026-12-15 · User request, Codex 01a27836-ce75-71b0-9071-6a22e739ab47: - The bench embeds the web app as `/control/?embed=1&display=…&interface=…&ws=…&axes=XYZ&outputs=…` (`web/src/embed.ts`). The 5" screen most likely uses the `universal`, `universal-small` or `universal-large` interface set. Their `motion.yaml` holds the "XY jog wheel" (`axis_pad`, id `motion_xy_wheel`) with `visible_when` requiring `machine_state == "Idle"`, known mm axis slots, no active job and `capabilities.jog`. It also holds Jog X/Y buttons that navigate to `shared/machine-v1/motion/jog-axis.yaml`.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: command: cd /home/arthur/dev/smoothieware/smoothie-control && rg -l "Wait for Idle" examples demos contracts native firmware/main packages --glob '!*.json' 2>/dev/null | head -20; rg -n "Wait for Idle" examples/shared-screens/machine-v1/motion/jog-axis.yaml | head -3 | cut -c1-300
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/shared-screens/machine-v1/motion/jog-axis.yaml
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: command: find examples demos -name 'jog-axis*.yaml' | head; rg -n "Wait for Idle" examples/interface-sets/*.py | head -5 | cut -c1-240; rg -c "Wait for Idle" examples/shared-screens/machine-v1/motion/jog-axis.yaml; sed -n 134,137p examples/shared-screens/machine-v1/motion/jog-axis.yaml | cut -c1-200
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; sed -n 71p packages/core/src/test/216-operator-heater-integration.test.ts; sed -n 276,290p packages/core/src/test/214-operator-move-entry-integration.test.ts | cut -c1-200; F=examples/shared-screens/machine-v1/motion/jog-axis.yaml; grep -n "Draft preset" $F | head -3; grep -n "preset" $F | head -40 | cut -c1-200; git diff HEAD --stat -- $F; grep -n "Draft preset" -r examples/interface-sets/*.py contracts/components/machine/*.yaml | cut -c1-260
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: 4450: events: {"activate":[{"kind":"navigate","target":"shared/machine-v1/motion/jog-axis.yaml","mode":"replace","arguments":{"axis":{"expr":"parameters.axis"},"entry":"preset"}}]}
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; F=examples/shared-screens/machine-v1/motion/jog-axis.yaml; sed -n 4600,4665p $F; echo ==== HEAD; git show HEAD:$F | grep -n 'parameters.entry == "preset"' -B6 -A8 | head -50; sed -n 70,100p examples/interface-sets/final_structure.py; grep -n "live_z_delivery" examples/interface-sets/*.py | cut -c1-240 | head
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; F=examples/shared-screens/machine-v1/motion/jog-axis.yaml; git show HEAD:$F | grep -n 'on_enter' -A22; git log --format='%h %ad %s' --date=short -3 -- $F; grep -n 'entry == "preset"\|precise_delta' examples/interface-sets/*.py | cut -c1-260; grep -n "precise_delta\|== null" packages/core/src/test/214-operator-move-entry-integration.test.ts | head; sed -n 1412,1432p examples/interface-sets/generate.py | cut -c1-260; git diff HEAD -- examples/interface-sets/generate.py | grep -n "precise_delta\|preset" | cut -c1-240
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; sed -n 512,545p examples/interface-sets/generate.py | cut -c1-330; sed -n 2180,2200p examples/interface-sets/generate.py | cut -c1-260; F=examples/shared-screens/machine-v1/motion/jog-axis.yaml; grep -n "^state_defaults" -A14 $F; grep -n "precise_delta_x" $F | head; grep -n "live_z_ready *=" -A14 examples/interface-sets/generate.py | cut -c1-300; ls packages/core/src/test/zz* 2>&1; sed -n 228,282p packages/core/src/test/214-operator-move-entry-integration.test.ts
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - "shared/machine-v1/motion/jog-axis.yaml"

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 74. The simulated X/steps views show No status yet. At 800×480 all three disabled pairs fit but the 72 px rows leave a gap before Reference X. At 360 three pairs fill the body while Reference and mode access need investigation. At 256×144 only 0.1 mm is initially visible; at 640×172 0.1 and 1 mm fit beside Exact and XY map. The fixed steps actuate directly; exact entry stages a signed delta. The historical stepper_input or button_group substitutions would lose typed entry or the per-direction jog gates. Proposal 1: axis_jog_steps · accept | n18/n25/n32/n39/n40/n47/n48/n55/n56 | Retain the configured axis bindings and three step pairs. Preserve 300 feed for X/Y and linear A/B/C, 60 for Z and degree axes. Use equal growing paired hit boxes, clear themed disabled outlines and filled rounded-square signs with unsigned amounts and actual units; ensure accessible names retain direction. Confirm component-generated children enforce the existing motion guards and configured limits; resolve missing parity in the component/runtime rather than inventing unsupported disabled props. | Preserves direct bounded motion while improving sign recognition and avoiding inconsistent interlocks. Proposal 2: panel · revise | Jog axis | Budget the visible step group between 96 and 228 px as appropriate, without exceeding the expanded row cap. Center a fitted group or use spare height for the real position and access to Reference. Keep bar utilities outside the step viewport. On 144p prioritize safe minima and scrolling over fitting three small targets. | axis_jog_steps has three growing rows capped at 72 px, with 28 px minima and 6 px gaps, so the group cannot absorb arbitrary extra space. A plain panel defaults to clip and its inner content can still leave the gap. Proposal 3: label · accept | n3/n4 | Keep Jog plus selected axis as a stable short title. Bind a separate foreground position label using the actual slot and frame when verified. For rotary axes require current known degree sample at the mapped status_machine_axes key and matching observed_at; display explicit missing/stale/wrong-unit text. Do not render an unverified number with mm or °. | Shows what is known even when a separate permission condition blocks motion. Proposal 4: alert · accept | unavailable-reason | For a present but blocked axis show the highest applicable concise local clearance reason, preserving job exclusions, Idle/Jog conditions, timestamp and jog permission. In exact mode include missing rotary capability, bounds, feed or out-of-range result when applicable. Keep ordinary no-status copy compact; never turn a reason into a bypass. | Explains why Move or a step is disabled without confusing a missing reading with an unavailable axis. Proposal 5: empty_state · accept | Manual movement | Only in the genuinely unavailable branch center a small state naming the requested Jog axis and distinguishing Waiting for status from Axis not available. Route its action to the existing motion.yaml push, retaining Back and Stop. | Provides a corrective route without hiding normally available disabled controls prematurely. Proposal 6: toolbar · accept | X / Y / Z / A / B / C | Place the existing individually filtered axis buttons in a small text toolbar with an accessible axis-navigation label. Preserve current-axis indication, no-op current action and replace navigation with entry:exact for another axis. Scroll the strip horizontally only if needed. | Exposes configured axis switching without a fixed unfiltered choice set. Proposal 7: segmented_control · accept | jog_distance_mode | Use compact Steps and Exact segments where both fit, binding selected key to the existing precise_jog/entry truth and mapping change to the boolean screen state. Keep the original labeled mode action as constrained fallback. Preserve the exact number_input range −10…10, 0.01 step, signed draft, separate Move and XYZ-only preset seeding. | Shows which mode is active without replacing precise entry or triggering a move. Proposal 8: scroll_area · revise | Reference X / XY map | Keep one labeled vertical viewport for the measured step/exact branch and supplemental links when necessary, fade:false where a runtime cue is present. Reserve mode and urgent exits outside when feasible. Preserve existing Reference pushes and XY map visibility. Retain the axis-specific draft, scroll and focus after detours. | Wrapping the entire task in another scrolling area could hide mode access and intercept adjustment. A passive fade may obscure a signed button. Checks/uncertainties: Exercise every x/y/z/a/b/c × steps/exact/preset combination across the supplied hosts, excluding unsupported Universal Large geometries. Validate invalid arguments instead of falling through to Jog C. Test pure lathe Y suppression and hybrid profiles. | Check expanded fixed-step guards: connected, Idle/Jog, timestamp, excluded jobs, jog capability, mapped mm reading or current rotary report, limits and representable feed. Verify signed 0.1/1/10 requests, capped 300 or 60 feed, including linear A/B/C machine-frame travel checks. | For segmented mode use literal steps/exact keys, controlled value derived from precise_jog/entry, and change writing the boolean only. Keep number_input −10…10 step 0.01, zero disabled, and XYZ-only positive preset seeding when draft absent. No request from editing or mode/axis changes. | Test rotary observed_at, null values, bounds, exact linear limit enforcement by service, denied requests and changed contexts. Verify touch scroll and physical traversal never cause a jog. | Exact, rotary, axis-switching and unavailable roots are unseen. The fixed-step template does not explicitly require a nonnull linear value when travel bounds are absent; runtime enforcement requires confirmation.

### Historical comparison or proposal — component-adoption-gallery.html #jog-bar
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#jog-bar). Historic evidence; reconcile actual current revision before acting.

Set an exact X distance on a long display: Earlier version. The screen source has changed since this capture. Placing the axis label beside the entry leaves the entire Use +0.1 mm button in view below Reference X. Jog test 251 opens exact entry by button and taps the preset across ten interfaces. The editor reads 0.1 and sends no machine request.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jog-axis.yaml: 3.49-inch bar, landscape cnc/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jog-axis.yaml: 3.49-inch bar, landscape laser/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: 3.49-inch bar, landscape marlin/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jog-axis.yaml: 3.49-inch bar, landscape plotter/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jog-axis.yaml: 3.49-inch bar, landscape printer/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jog-axis.yaml: 3.49-inch bar, landscape prusa/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jog-axis.yaml: 3.49-inch bar, landscape smoothie-glcd/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal-large/jog-axis.yaml: 3.49-inch bar, landscape universal-large/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jog-axis.yaml: 3.49-inch bar, landscape universal/jog-axis.yaml 9 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jog-axis.yaml: 2.41-inch cnc/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jog-axis.yaml: 2.41-inch laser/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: 2.41-inch marlin/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jog-axis.yaml: 2.41-inch plotter/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jog-axis.yaml: 2.41-inch printer/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jog-axis.yaml: 2.41-inch prusa/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jog-axis.yaml: 2.41-inch smoothie-glcd/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal-large/jog-axis.yaml: 2.41-inch universal-large/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jog-axis.yaml: 2.41-inch universal/jog-axis.yaml 8 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jog-axis.yaml: 1.85-inch round cnc/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jog-axis.yaml: 1.85-inch round laser/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: 1.85-inch round marlin/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jog-axis.yaml: 1.85-inch round plotter/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jog-axis.yaml: 1.85-inch round printer/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jog-axis.yaml: 1.85-inch round prusa/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jog-axis.yaml: 1.85-inch round smoothie-glcd/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal-large/jog-axis.yaml: 1.85-inch round universal-large/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jog-axis.yaml: 1.85-inch round universal/jog-axis.yaml 8 12.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jog-axis.yaml: 3.49-inch bar, portrait cnc/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jog-axis.yaml: 3.49-inch bar, portrait laser/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: 3.49-inch bar, portrait marlin/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jog-axis.yaml: 3.49-inch bar, portrait plotter/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jog-axis.yaml: 3.49-inch bar, portrait printer/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jog-axis.yaml: 3.49-inch bar, portrait prusa/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jog-axis.yaml: 3.49-inch bar, portrait smoothie-glcd/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal-large/jog-axis.yaml: 3.49-inch bar, portrait universal-large/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jog-axis.yaml: 3.49-inch bar, portrait universal/jog-axis.yaml 8 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jog-axis.yaml: 5-inch cnc/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jog-axis.yaml: 5-inch laser/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: 5-inch marlin/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jog-axis.yaml: 5-inch plotter/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jog-axis.yaml: 5-inch printer/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jog-axis.yaml: 5-inch prusa/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jog-axis.yaml: 5-inch smoothie-glcd/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal-large/jog-axis.yaml: 5-inch universal-large/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jog-axis.yaml: 5-inch universal/jog-axis.yaml 8 53.6 x 3.8

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-6
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-6). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jog-axis.yaml: Exact distance entry: The roomy movement screen gains a dedicated signed-distance editor with axis selection. Exact entry is optional for routine jogging. Earlier workflow shown on Jog axis . Session transcript line 94228. Roomy movement screens offer direct exact-distance entry with a choice of available axes; fine and coarse positioning respect configured speed limits. Before route examples/interface-sets/printer/jog-x.yaml · source SHA-256 1f3a7faa355d0ea067d27232a64c36f36375b57dfcd0384f7a2314dd4ec328e0 After route examples/interface-sets/printer/jog-axis.yaml · source SHA-256 9c2a0a33821a265be34de3a1361f136c7b5ae2c23512369efdf7343b1a8fd7e0

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: marlin/jog-axis.yaml roobot · 600 px 186.31 188.14 +1.831

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: marlin/jog-axis.yaml · roobot · 600 × 450 187.42 182.03 +2.9%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: marlin/jog-axis.yaml · roobot · 600 167.27 160.85 +3.8% 39

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jog-axis.yaml: laser/jog-axis.yaml · vector-defense · 800 165.89 160.35 +3.3% 35

### Historical comparison or proposal — astra-screen-design.html #jog-axis-0-6
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#jog-axis-0-6). Historic evidence; reconcile actual current revision before acting.

Give signed jog steps the full height of the bar: Now fully in view — Home X On the 640 × 172 jog screen, move Exact and Map into a compact left column beside the signed steps. This recovers vertical space for Home while retaining the separate Back and Stop rail. On regular panels, give the step groups a share of spare height so Home and shortcuts no longer dominate the round screen. Center unavailable messages and their onward buttons without centering overflowing scroll containers. Keep the 144p layout and short rectangular variant unchanged because their movement area is already constrained. The supplied renders show only active-job X jogging. Verify step-widget growth, narrow portrait labels, large panels, exact-entry mode, other axes and unavailable states in companion renders. Check rail continuity across destinations, one-step Back from unavailable screens, live position refresh and configured step limits separately. Review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #jog-axis-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#jog-axis-0-3). Historic evidence; reconcile actual current revision before acting.

Give signed jog steps the full height of the bar: Layout changes · grow, text align On the 640 × 172 jog screen, move Exact and Map into a compact left column beside the signed steps. This recovers vertical space for Home while retaining the separate Back and Stop rail. On regular panels, give the step groups a share of spare height so Home and shortcuts no longer dominate the round screen. Center unavailable messages and their onward buttons without centering overflowing scroll containers. Keep the 144p layout and short rectangular variant unchanged because their movement area is already constrained. The supplied renders show only active-job X jogging. Verify step-widget growth, narrow portrait labels, large panels, exact-entry mode, other axes and unavailable states in companion renders. Check rail continuity across destinations, one-step Back from unavailable screens, live position refresh and configured step limits separately. Review Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum.

### Historical comparison or proposal — screen-layout-trials.html #saved45
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved45). Historic evidence; reconcile actual current revision before acting.

Jog axis: Strengthen Home, Exact and Map. The component still owns the smaller distance controls, which need a separate component review.

### Historical comparison or proposal — screen-layout-trials.html #saved45
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved45). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jog-axis.yaml: Jog axis: Strengthen Home, Exact and Map. The component still owns the smaller distance controls, which need a separate component review.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/cnc/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/jog-axis.yaml: # CNC Jog Axis Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact frames are resized to target dimensions from the harness JPEG. Round and landscape were reviewed in scaled previews. Reproduction and exact scene hashes are in the [browser capture matrix](browser-capture-matrix.md). The alias resolves to Jog A in the fixture, including its position and axis units. The compact step pills wrap, and the round scroll marker overlaps the clipped next row. Landscape shows the full control set. No motion was requested. See [shared findings](../shared-causes.md) for round headings and scroll indicator placement. Alternate themes, focus, scrolled and native states remain open where applicable. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/laser/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/jog-axis.yaml: # Jog axis The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `2ae94cd95e940d530ac97150f7786107f06ee4bb6d880bf2593735064b778282` | [Reviewed frame](../marlin/jog-a.md) | Historical 144p browser replay JPEG SHA-256 `d8684657e1211eaf5bd238e7c92f4e13521cb398044d9e7ac163f34a0081bedb` for laser. The initial viewport is byte-identical to the frame documented in the [marlin jog-a review](../marlin/jog-a.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `ef30fbc5f017c310fdb643287d52548d90fd3b1787e8eef4e832924c81babf9c` for laser. The initial viewport is byte-identical to the frame documented in the [marlin jog-a review](../marlin/jog-a.md). Interaction is tracked separately. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/marlin/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/jog-axis.yaml: # Jog axis Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2ae94cd95e940d530ac97150f7786107f06ee4bb6d880bf2593735064b778282`). The captured parameter is A, with unit advisory and four presets. The historical cap partly covers 0.01. The [separate Jog A review](jog-a.md) records the current focused browser result where available. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/jog-a.md#browser-initial-1280720-desktop). SHA-256 `ef30fbc5f017c310fdb643287d52548d90fd3b1787e8eef4e832924c81babf9c`. Alternate states and interaction require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `4d1c6994d86c1bb0bbd6a4fa6a8e91bb64e961ab4d773632a2525c96b107c2a7` for marlin. The axis position, bounded-step guidance and four presets fit. The first key hint sits beside 0.01. The next card starts at the scroll edge above the fixed Back and Stop actions. No control was activated. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/plotter/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/jog-axis.yaml: # Jog axis Historical round browser first frame at 360×360 with the synthetic profile (JPEG `79aacc4b53dab819ec211036e74dbcee5d18bf61c8b0dff012612864f61a6b8c`). The captured parameter is A, with unit advisory and four presets. The historical cap partly covers 0.01. The [separate Jog A review](jog-a.md) records the current focused browser result where available. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/jog-a.md#browser-initial-1280720-desktop). SHA-256 `ef30fbc5f017c310fdb643287d52548d90fd3b1787e8eef4e832924c81babf9c`. Alternate states and interaction require separate evidence. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../smoothie-glcd/jog-a.md#rebuilt-browser-comparison). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `d8684657e1211eaf5bd238e7c92f4e13521cb398044d9e7ac163f34a0081bedb`. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/printer/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/jog-axis.yaml: # Jog axis Source is `examples/interface-sets/printer/jog-axis.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `b11ba53ec81c135c7487a90530ae0df8d76c35dd17ef1d788e520ad7dd3d89bd`). The A position and units guidance fit. The historical key hint overlaps the first preset. See the [shared preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `e5d46c3fe417d052a61acd9371a5e81056d61153ef2eb3722d9512e35a14c9ab`. The A reading and four numeric presets fit. The step card begins at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `dbffc50fd403cdbd6405d40fea392f55c8902f41175ae0994b015aef6a5ba2a4`. The reading, step presets and movement controls fit. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/prusa/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/jog-axis.yaml: # Jog axis Historical round browser first frame at 360×360 with the synthetic profile (JPEG `941d954263656c83e0cc4a5cc090c0ff2720c75efd6169b84f7fc35b50a57fdd`). The captured parameter is A, with unit advisory and four presets. The historical cap partly covers 0.01. The [separate Jog A review](jog-a.md) records the current focused browser result where available. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/jog-a.md#browser-initial-1280720-desktop). SHA-256 `ef30fbc5f017c310fdb643287d52548d90fd3b1787e8eef4e832924c81babf9c`. Alternate states and interaction require separate evidence. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../smoothie-glcd/jog-a.md#rebuilt-browser-comparison). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `d8684657e1211eaf5bd238e7c92f4e13521cb398044d9e7ac163f34a0081bedb`. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/smoothie-glcd/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/jog-axis.yaml: # Jog axis Historical round browser first frame at 360×360 with the synthetic profile (JPEG `a368f2e82bfd79890e0dcc46c58c24bcfa7e89ad732fd4f3818051c09e79316d`). The captured parameter is A, with unit advisory and four presets. The historical cap partly covers 0.01. The [separate Jog A review](jog-a.md) records the current focused browser result where available. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/jog-a.md#browser-initial-1280720-desktop). SHA-256 `ef30fbc5f017c310fdb643287d52548d90fd3b1787e8eef4e832924c81babf9c`. Alternate states and interaction require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `34a475135ef585df1f142fa894de9d73b042557ce6f0c82f111c69e9615cad05` for smoothie-glcd. The axis position, bounded-step guidance and four presets fit. The first key hint sits beside 0.01. The next card starts at the scroll edge above the fixed Back and Stop actions. No control was activated. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/universal/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/jog-axis.yaml: # Jog axis Source is `examples/interface-sets/universal/jog-axis.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a5af441c3fc920b0aa33eac6e99fe43922667aea242608d6c22a3b405e9c9c4d`). The A position and configured unit guidance fit. The historical key hint overlaps the first preset. See the [shared preset repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `38b15eb93a2761d28d89001565cd4748971d1711d4b9e5b320159db60232b4c1`. The axis reading and four presets fit. The step card starts at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `dbffc50fd403cdbd6405d40fea392f55c8902f41175ae0994b015aef6a5ba2a4`. Axis position, step options, jog directions and Home fit. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

### Existing Markdown review (recorded at earlier revision) — jog-axis.md
Source: [jog-axis.md](../../../../docs/research/screen-reviews/universal-large/jog-axis.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal-large/jog-axis.yaml: # Jog axis Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8283382ad30c27983eba3b73ce4c20b5de5b387f3e034d70de4f8599d12c4638`). The captured parameter is A, with unit advisory and four presets. The historical cap partly covers 0.01. The [separate Jog A review](jog-a.md) records the current focused browser result where available. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `a50a67a9c35d4b6951ce907fc87f35761249ea6c9b826d50dcdf739d3834b6f7` for universal-large. The A position, step presets, signed controls and Home A fit beside the sidebar. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `61e730f72037af238784915e02e9d311b7b6e1a87cf07d5abfda1424b09b65a3` for universal-large. The axis position, bounded-step guidance and four presets fit. The first key hint sits beside 0.01. The next card starts at the scroll edge above the fixed Back and Stop actions. No control was activated. ## Current exact-distance mode Disposition: improve. The shared jog source now preserves focus when switching between Exact and Steps. The [movement qualification](../inventory/motion-workflow.md#exact-jog-focus-restoration) records the source-matched runtime, pack and configuration coverage. Earlier captured layouts are retained as history.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-29 · M177 safety-sensitive laser swipe replay
Original synthetic 800 × 480 coordinates, exact native engine and exact browser pointer adapter. Normalized core scroll 4/4 and adapter geometry/wheel targeting 8/8, stable Jog Y and Back, zero movement intents. Direct raw-core bypass and forced blank DOM-target counterfactual do not scroll; a subsequent fresh tap emits an intercepted synthetic jog, never delivered. Actual frame start target is Jog X button n36. Real compositor hit testing remains open and no physical machine test is authorized. [Exact replay and limitations](../../../../docs/research/shift-notes-iris-20261224/M177-LASER-RAW-HOST-CLOUD-20261229.json). No shared source changes.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.

### 2026-12-29 · M182 exact editor focus geometry
27/27 across Universal Small, shared laser and lathe, nine sizes each: numeric field and Move both visible after focus, Move enabled only after explicit commit (never activated). Combined area exceeds unrelated control; individual priority remains unresolved in 12 compact cases overall. [Native evidence](../../../../docs/research/shift-notes-iris-20261224/M182-EXACT-GEOMETRY-CLOUD-20261229.json). Pixel review open; no source changes.

### 2026-12-29 · M183 laser Z direct step magnitude and mode
The current laser route replaces the older fine/coarse selected step with individual 0.1, 1 and 10 mm controls in both directions. Nine layouts switch into signed exact-distance entry and back; 54/54 direct step controls fully visible after focus, zero movement activation. Some initial compact controls remain clipped and mode naming/pixel acceptance open. [Native receipt](../../../../docs/research/shift-notes-iris-20261224/M183-LASER-STEP-MODE-20261229.json). No source changes.

### 2026-12-29 · A01/A02 wheel Y exact handoff
20/20 current native wheel selectors carry [Y] to Y signed-distance input, with Back restoring actual caller focus. Field and Move heights exceed Reference Y at both roomy sizes, field visible and Move disabled before commit. No movement activation. [Evidence](../../../../docs/research/shift-notes-iris-20261224/A01-A02-WHEEL-SELECTED-Y-20261229.json). Pixel prominence open.
