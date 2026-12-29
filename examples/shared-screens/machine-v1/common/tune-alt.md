# Tune job — screen design history

**Source:** [tune-alt.yaml](tune-alt.yaml) · ID `machine-v1-common-tune-alt` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `498d47207054fefbbe85ccc3c1659b22aa568ecea8f62323f8b3ef1c019b3727` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Root kind: `container`.
- Component/node kinds in current source: `button` (99), `navigate` (90), `container` (72), `text` (27), `back` (9), `icon` (9).
- Current visible labels from authored roots (sample, not a render): `Tune job`, `Flow`, `Adjust flow %`, `Presets`, `Feed`, `Adjust feed %`, `Temperatures`, `Fan`, `Fans`, `Switches`, `Live Z adjustment`, `Back`, `Stop`, `Tune`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 8 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"max_width": 479, "priority": 41, "shape": "round", "min_height": 320, "max_height": 479}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Marlin: Info screen > [Tune] Tune job
- Marlin: Info screen > [Menu] Main > [Tune] Tune job
- Printer: Printer dashboard > [Job] Job > [Tune] Tune job

Outgoing authored navigation targets (sample): `shared/machine-v1/overrides/with-extruder/override-adjust.yaml`, `shared/machine-v1/overrides/with-extruder/override-presets.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/outputs/fan.yaml`, `fans.yaml`, `switches.yaml`, `shared/machine-v1/common/babystep.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (6, not a reachability claim): [home.md](../../../interface-sets/marlin/home.md), [main.md](../../../interface-sets/marlin/main.md), [job.md](../../../interface-sets/printer/job.md), [home.md](../../../interface-sets/prusa/home.md), [home.md](../../../interface-sets/smoothie-glcd/home.md), [job.md](job.md).

Shared body for 4 explicit aliases: [marlin/tune.yaml](../../../interface-sets/marlin/tune.md), [printer/tune.yaml](../../../interface-sets/printer/tune.md), [prusa/tune.yaml](../../../interface-sets/prusa/tune.md), [smoothie-glcd/tune.yaml](../../../interface-sets/smoothie-glcd/tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+4073/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+500/−424).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+107/−111).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+55/−55).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-19 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "warning", "path": "examples/shared-screens/machine-v1/common/tune-alt.yaml", "message": "no description in descriptions.yaml"}

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 209. At 800×480 Flow and Feed each have a strong heading but their Adjust and Presets actions blend into a white surface. Temperatures is complete and Fan crosses the scroll edge. The 360 circle already shows the two groups plus Temperatures, Fan and Live Z adjustment. The 256×144 viewport shows only the two override groups; 640×172 reaches Temperatures. Prioritize independently reported percentages and recognizable navigation, not an inline machine editor. Proposal 1: key_value · accept | n12 / n17 / n14 / n19 | Replace isolated Flow and Feed headings with inline pairs labeled Flow and Feed, binding the matching machine.overrides reading only when known, non-null and verified as percentage. Display Stale or No reading otherwise. Keep actual values separate from session drafts and use fixed Edit and Presets captions with target-specific accessible names. Hide the complete Flow group when extruder is absent. | Makes missing telemetry explicit and prevents a changing value from pushing the Edit caption offscreen. Proposal 2: stack · accept | n14–n15 / n19–n20 | Use small-gap stretch rows with equal growing basis-zero buttons, a persistent themed edge or contrasting fill and separate icon-caption groups. On the bar put the paired reading in a leading column and both action buttons alongside it when measured to fit. Keep exact arguments and navigation-only actions. | Makes the two white-on-white internal choices visibly actionable and decreases the height needed on short roots. Proposal 3: panel · revise | n21 / n22 / tune_fans_link / tune_switches_link / n25 | Use a natural-height, non-scrolling wrapping content group with measured half-width minimums or explicit stretch row stacks. Preserve the exact mutually exclusive fan guards, plural local fans.yaml route, independent switches count and temperature predicate. Reflow only visible links, keeping Live Z adjustment as the babystep push. Avoid blank wrapper rows and retain one outer scroll owner. | A fill panel inside scroll_area has zero basis and a shrinking inner wrapper by default. A wrapping row does not automatically establish two equal columns or preserve a conditional Fan/Fans position. Proposal 4: scroll_area · accept | Tune job | Bound the combined body in one vertical viewport with a clear overflow cue, retaining the existing external navigation. Keep compact groups together when revealing focus and preserve position after editor return or resize. | Retains offscreen hardware and Live Z access without arbitrary menu pages. Proposal 5: tag · additional | Flow and Feed status beside their respective reported values | Only where the shared target-specific session delivery contract is verified, show a short noninteractive status such as Pending or Unconfirmed for that override, separately from the numeric report. Keep the group hidden with its existing profile rule and omit the tag where it displaces primary actions. | An operator returning from adjustment can distinguish an outstanding request from the controller's last reading. Checks/uncertainties: Exercise extruder present/absent, bed-only, zero/one/multiple fans and switch counts, including inconsistent profile/count combinations across Marlin, printer, Prusa and GLCD. | Verify each Edit and Presets push preserves override:flow or feed; retain target-specific accessible names and no state write or request from navigation. | Test known zero, above-100%, fractional, stale and unknown observations and return with unsent drafts. Check no false applied state. | Measure normal, disabled and focused edges; traverse offscreen Live Z by touch, wheel, encoder, joystick and buttons, then restore focus and scroll after detours and resize. | Actual populated percentage labels, return-delivery lifetime and profile-specific link availability need evidence. Historical tune slider and bottom-sheet proposals would introduce an editor or modal where this hub already has separate routes; neither is necessary.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tune.yaml: 3.49-inch bar, landscape marlin/tune.yaml 7 33.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tune.yaml: 3.49-inch bar, landscape printer/tune.yaml 7 33.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tune.yaml: 3.49-inch bar, landscape prusa/tune.yaml 7 33.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tune.yaml: 3.49-inch bar, landscape smoothie-glcd/tune.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tune.yaml: 2.41-inch marlin/tune.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tune.yaml: 2.41-inch printer/tune.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tune.yaml: 2.41-inch prusa/tune.yaml 9 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tune.yaml: 2.41-inch smoothie-glcd/tune.yaml 4 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tune.yaml: 1.85-inch round marlin/tune.yaml 9 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tune.yaml: 1.85-inch round printer/tune.yaml 9 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tune.yaml: 1.85-inch round prusa/tune.yaml 9 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tune.yaml: 1.85-inch round smoothie-glcd/tune.yaml 6 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tune.yaml: 3.49-inch bar, portrait marlin/tune.yaml 6 9.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tune.yaml: 3.49-inch bar, portrait printer/tune.yaml 6 9.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tune.yaml: 3.49-inch bar, portrait prusa/tune.yaml 6 9.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tune.yaml: 3.49-inch bar, portrait smoothie-glcd/tune.yaml 4 9.5 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-2
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-2). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tune.yaml: Tune job: The tuning menu adds reported percentages to its override editor links, so the operator sees the current setting before opening an editor. Session transcript line 1672. Tune job shows current reported percentages on the corresponding override editor links. Before route examples/interface-sets/marlin/tune.yaml · source SHA-256 acc3b408189e4b9b47a841d7ae91095bde8329f2a6d10583a71186e0faf9b636 After route examples/interface-sets/marlin/tune.yaml · source SHA-256 4d5b766a23279d93009aaf3c736a8eba17d3159326d3c568200e313da0f27b05 Selected rendered-source diff

### Historical comparison or proposal — panel-random-check.html #s6
Source: [panel-random-check.html](../../../../docs/panel-random-check.html#s6). Historic evidence; reconcile actual current revision before acting.

Tune job: Detail · 397 pixels changed (0.17%) Fan and switch symbols distinguish two rows that previously shared the same arrow.

### Historical comparison or proposal — panel-random-check.html #s6
Source: [panel-random-check.html](../../../../docs/panel-random-check.html#s6). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tune.yaml: Tune job: Detail · 397 pixels changed (0.17%) Fan and switch symbols distinguish two rows that previously shared the same arrow.

### Historical comparison or proposal — astra-screen-design.html #tune-1-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#tune-1-1). Historic evidence; reconcile actual current revision before acting.

Give the live percentage the longer half: Now fully in view — Temperatures Tune job should let the operator read the current override, choose Edit or Presets, and retain immediate access to Back and Stop. The narrow portrait renders truncate the percentage despite substantial unused vertical space. Stack each action pair there with explicit vertical bases. On round displays, give the longer live-value button three fifths of the available row and tighten the card inset, retaining inline presets and scroll. On wide panels, turn each parameter into a single horizontal strip with a consistent heading column and two expanding actions, bringing more adjustments into view without reducing button height. Compact the shortest cards to expose more of the next parameter. Keep the existing landscape action rail and the normal square layouts. The Universal Large sidebar keeps its separate scroll and gains a centered state and inline progress reading. Unpictured roots and sizes remain visually unverified, particularly small circles, long translated labels, physical hints, and the largest displays. Check button surfaces separately because the allowed fields cannot add them. Request companion frames for sidebar movement, populated device and alarm fixtures, live refresh and preset-limit checks, and a Universal Large eligibility review against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../../docs/research/screen-reviews/marlin/tune.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/tune.yaml: # Tune Historical round browser first frame at 360×360 with the synthetic profile (JPEG `70caf05eac052d74b2f5d4ef5aeacae4b9506a3d3d287191b225a0a4b32a1ea3`). The historical title is truncated and the feed labels repeat. See the current label repair in [Shared causes](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2240f24b0bd20e2a138b62badb0486e6770e9ffdaedec372661ddb88b38b44e9` for marlin. The historical first four choices repeat Extrusion flow and Feed override. The [shared caption repair](../shared-causes.md) distinguishes the direct editors from the overview destinations. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e180e2cf50a454a4d8b3c53af730fe411107cf951bab35248a9e6bb044e5135a` for marlin. The running adjustments menu repeats labels in its historical capture. The next route starts at the scroll edge above Back and Stop. No control was activated.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../../docs/research/screen-reviews/printer/tune.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/tune.yaml: # Tune Source is `examples/interface-sets/printer/tune.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `a80bc5b16f813dcaba5c33a3d0a09f180f6c2e2bb1ffadb40af511a184877b9c`). The historical screen has two Feed override links. See the [shared label repair](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `5758691431f9f79374be406bbd3864f2eec3c69537aff52e2538ec4340642c03`. Historical override captions repeat. See the shared generator repair. Historical desktop Printer browser replay JPEG SHA-256 `4b49178f8102161edf5c042da339882177776adabc80d8aebe5a91dbdf3117df`. Historical override labels repeat. See the shared generator repair.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../../docs/research/screen-reviews/prusa/tune.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/tune.yaml: # Tune Historical round browser first frame at 360×360 with the synthetic profile (JPEG `153dcc06b219bd37cd1fd7abb5d29d23fbed9f33a1dc045e21ee63d949e7b70d`). The historical title is truncated and the feed labels repeat. See the current label repair in [Shared causes](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2240f24b0bd20e2a138b62badb0486e6770e9ffdaedec372661ddb88b38b44e9` for prusa. The historical first four choices repeat Extrusion flow and Feed override. The [shared caption repair](../shared-causes.md) distinguishes the direct editors from the overview destinations. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `b698cf878418e2f0514a30dc03e0c85ae8d92268cf499501fab2cc9962725a54` for prusa. The running adjustments menu repeats labels in its historical capture. The next route starts at the scroll edge above Back and Stop. No control was activated.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../../docs/research/screen-reviews/smoothie-glcd/tune.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/tune.yaml: # Tune Historical round browser first frame at 360×360 with the synthetic profile (JPEG `cb06e6f0d3f75e69113074e1cac4d1e0ae90b124e1d9dbf66a2075fa3a790525`). The historical title is truncated and the feed labels repeat. See the current label repair in [Shared causes](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `2240f24b0bd20e2a138b62badb0486e6770e9ffdaedec372661ddb88b38b44e9` for smoothie-glcd. The historical first four choices repeat Extrusion flow and Feed override. The [shared caption repair](../shared-causes.md) distinguishes the direct editors from the overview destinations. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `d3c9c485bff01d251eb884bc48955d38273cc0429b317771a447f977e478af76` for smoothie-glcd. The running adjustments menu repeats labels in its historical capture. The next route starts at the scroll edge above Back and Stop. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
