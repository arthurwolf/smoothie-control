# Tune job — screen design history

**Source:** [tune.yaml](tune.yaml) · ID `universal-large-tune` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `162e148209080a94ffb715a7185e1e43664f5825ff12a9e69008a782d4da4302` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Adjust a running job (feed, flow or laser overrides, temperatures, fan, live Z).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (28), `button` (26), `container` (26), `text` (14), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Tune job`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Laser power`, `Adjust laser %`, `Presets`, `Flow`, `Adjust flow %`, `Feed`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Tune] Tune job
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [Tune] Tune job

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `override-adjust.yaml`, `override-presets.yaml`, `temperature.yaml`, `fan.yaml`, `fans.yaml`, `switches.yaml`, `babystep.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [extensions.md](extensions.md), [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1483/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+72/−24).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+5340/−703).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+65/−4974).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+98/−90).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+54/−29).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+53/−23).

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

Catalogue case 365. The 800×480 pane already groups Laser power, Flow and Feed, but their Adjust and Presets labels sit on the same white surface with little indication that they are separate targets. Temperatures and the beginning of Fan follow. The circle fits Laser and Flow; 640×172 shows a heading and only fragments of its actions. The 256×144 fallback exposes Idle/File first. The simultaneous laser and extrusion groups are a simulated mixed profile, not evidence that every machine supports both. Proposal 1: card · accept | n23 | Use one small-padding card per visible Laser power, Flow and Feed group. Keep the whole group under its original profile predicate, including the heading. Give Edit and Presets separate themed button surfaces or borders and preserve the speed, flow and feed arguments independently. | Makes adjacent actions look actionable without losing the link between parameter and presets; avoids a new modal workflow. Proposal 2: key_value · accept | n35 | Use a foreground inline parameter/value pair for each reported override, including the percent unit only after confirming its controller contract. Show Stale or No reading independently of the editor. Keep fixed action captions and accessible names such as Edit feed and Feed presets. | Shows actual values before editing and prevents telemetry changes from moving controls. Proposal 3: stack · accept | n25 | Use paired action rows with equal growth, basis zero, usable minima and a visible gap. At 640×172 try a single horizontal group with the reported pair followed by Edit and Presets, while circles keep the pair above the buttons. Refit symbols consistently across visible and offscreen peers. | Fits a complete first decision instead of the current cut-off buttons; wider labels may still require a stacked group. Proposal 4: scroll_area · accept | n37 | Place all eligible override groups and remaining Temperatures, Fan/Fans, Switches and Live Z links in one task-first scrolling region. Keep fixed exits and preserve distinct fan-count conditions, session drafts in destination editors and return position. | Makes every adjustment route accessible without reproducing its controls or safety gates on the hub. Proposal 5: divider · additional | Boundary between override groups and n37/tune_fans_link/tune_switches_link/n41 | Where a single plain surface is retained, use one small horizontal divider only when at least one secondary destination is visible. Preserve the original alternatives and leave the override buttons in card.children row stacks, not the card's right-packed nonshrinking actions slot. | Separates numeric editing routes from device and Live Z destinations without introducing a modal or extra heading. Checks/uncertainties: Confirm the actual mapping of machine.overrides.speed to laser power and the reported units and ranges for speed, flow and feed separately. Test known zero, large values, stale/null readings and focus stability during updates. Do not invent percentage limits or show a session draft as applied. | Check all three Edit pushes to override-adjust.yaml and Presets pushes to override-presets.yaml with speed, flow and feed respectively. Keep laser and extruder conditions on the whole corresponding groups and Feed's existing availability. | Test printer, bed-only, laser, ordinary lathe, hybrid and incomplete profiles, zero/one/many fans, mapped switches and printer-only babystep. Confirm Fan/Fans remain exclusive and preserve device identity and valid drafts on return. | Compare complete bar targets, touch separation, mirrored layout, offscreen keyboard/encoder/joystick/two-button reach, native font fitting and fixed exits. Verify actual Universal Large boundary selection separately. | No changing overrides, populated fan inventory or enabled command state is shown. The historical bottom-sheet, knob and slider proposals for Tune/override pages would duplicate editors here; knob and slider commit on physical adjustment, which is not the hub's navigation contract.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/tune.yaml 12 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/tune.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/tune.yaml 12 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/tune.yaml 16 0.0 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/tune.yaml 12 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-19
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-19). Historic evidence; reconcile actual current revision before acting.

Tune job: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #tune-5-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#tune-5-0). Historic evidence; reconcile actual current revision before acting.

Give the live percentage the longer half: Now fully in view — Settings, Settings · Fixed workspace rail Tune job should let the operator read the current override, choose Edit or Presets, and retain immediate access to Back and Stop. The narrow portrait renders truncate the percentage despite substantial unused vertical space. Stack each action pair there with explicit vertical bases. On round displays, give the longer live-value button three fifths of the available row and tighten the card inset, retaining inline presets and scroll. On wide panels, turn each parameter into a single horizontal strip with a consistent heading column and two expanding actions, bringing more adjustments into view without reducing button height. Compact the shortest cards to expose more of the next parameter. Keep the existing landscape action rail and the normal square layouts. The Universal Large sidebar keeps its separate scroll and gains a centered state and inline progress reading. Unpictured roots and sizes remain visually unverified, particularly small circles, long translated labels, physical hints, and the largest displays. Check button surfaces separately because the allowed fields cannot add them. Request companion frames for sidebar movement, populated device and alarm fixtures, live refresh and preset-limit checks, and a Universal Large eligibility review against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Tune job: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../docs/research/screen-reviews/universal-large/tune.md). Historic evidence; reconcile actual current revision before acting.

# Tune Historical round browser first frame at 360×360 with the synthetic profile (JPEG `12f883b0a151ba32866eb193dcc93f812c1149a1de802b12f2d4d7538d132b87`). The historical title is truncated and the feed labels repeat. See the current label repair in [Shared causes](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `0012397059ed641ed3a5e25f0857d8efe9076be456c5d312681df595ec8c4abf` for universal-large. The historical menu repeats captions for different destinations. See the [shared Running adjustments repair](../cnc/tune.md). The fixed footer fits. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `31cfab70176672bc005a8fafa665e7aef5e2955df1c1f3d3eb185380e2c03495` for universal-large. The running adjustments menu repeats labels in its historical capture. The next route starts at the scroll edge above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
