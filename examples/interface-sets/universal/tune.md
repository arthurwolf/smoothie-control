# Tune job — screen design history

**Source:** [tune.yaml](tune.yaml) · ID `universal-tune` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `56e0a4ffd73292a6129ec2488abc5b19ab27ae33190273f3ded19e8ca04ea3c7` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Adjust a running job (feed, flow or laser overrides, temperatures, fan, live Z).

- Root kind: `container`.
- Component/node kinds in current source: `button` (117), `navigate` (108), `container` (90), `text` (36), `back` (9), `icon` (9).
- Current visible labels from authored roots (sample, not a render): `Tune job`, `Laser power`, `Adjust laser %`, `Presets`, `Flow`, `Adjust flow %`, `Feed`, `Adjust feed %`, `Temperatures`, `Fan`, `Fans`, `Switches`, `Live Z adjustment`, `Back`, `Stop`, `Tune`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 8 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"max_width": 479, "priority": 41, "shape": "round", "min_height": 320, "max_height": 479}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Machine dashboard > [Job] Job > [Tune] Tune job
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Tune] Tune job

Outgoing authored navigation targets (sample): `override-adjust.yaml`, `override-presets.yaml`, `shared/machine-v1/common/temperature-alt.yaml`, `shared/machine-v1/outputs/fan.yaml`, `fans.yaml`, `switches.yaml`, `babystep.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [job.md](job.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+927/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4664/−437).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+138/−356).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+500/−424).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+151/−157).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+22/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+82/−82).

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

Catalogue case 508. The 800×480 Tune job render has a disproportionately tall Laser power group with a two-line heading, low-contrast action boundaries and only the beginning of Feed visible. On 360 round all three override groups plus Temperatures and Fan fit initially. On 256×144 and 640×172 the Feed heading starts at the scroll edge, which is acceptable only if its actions reveal completely. No reported override values are visible. This is an editor directory: embedding sliders, knobs or a bottom sheet would add draft/commit paths without evidence of controller-specific ranges. Laser override must not be confused with measured laser power. Proposal 1: card · revise | n7 / n12 / n17 | Use a small-padding outlined card only as a single surface per eligible parameter. Put a bound key_value and an align:stretch row of the original buttons in children, not in the trailing actions slot. Eliminate duplicate parameter headings. Give the measured label area enough width or place it above the row. Use Laser scale only after confirming speed semantics; gate the whole laser and flow group using their respective existing predicates. | The 800 wrap is consistent with inadequate heading width, not necessarily a height defect. card.title is literal; its extra header and actions slot defaults can recreate the excessive height and uneven button widths. Proposal 2: key_value · accept | n9 / n14 / n19 | Move reported percentage out of the Edit caption into the corresponding inline pair. Validate known non-null readings and the controller's percent unit contract; show Stale or No reading otherwise. Use the actual supported mapping for laser speed only after verification. Do not present an editor draft as applied. | Keeps action names stable while reported values change and makes missing readings explicit. Proposal 3: stack · accept | Adjust laser % / Adjust flow % / Adjust feed % / Presets | Use a horizontal stack on 800 and 640 with a measured parameter area and two equally growing buttons. Stack the pair below its name/value on the circle and 144p. Keep the exact override-adjust and override-presets arguments speed, flow and feed; give repeated controls parameter-qualified accessible names. Refit page peers together. | Eliminates redundant labels within buttons and makes the correct action pair easier to hit than white text-only regions. Proposal 4: scroll_area · accept | n21 / n22 / tune_fans_link / tune_switches_link / n25 | Keep the cards and device routes in one vertical fill viewport with an overflow cue and fixed exits. Use visible rows only when measuring height. Preserve the distinction between the single-fan route, Fans picker, mapped Switches and printer-only Live Z. | Keeps all tuning routes reachable without pages or a second device submenu. Checks/uncertainties: Inspect simultaneous, exclusive and absent laser/extruder profiles, ordinary lathe, heated-bed-only and printer-only cases. Check that no hidden parameter reserves height. | Validate each machine.overrides value and unit against its own contract, including zero, above-100 valid overrides, stale and unavailable. No assumed 0–100 clamp or readback from a draft. | Verify all six adjust/preset pushes and arguments speed, flow and feed by resolved root, not shifting node numbers. Repeated Presets buttons need parameter-specific accessible names. | Check zero/one fan with profile true versus multiple devices, mapped Switches, temperature and Live Z gates. Traverse last link by touch, wheel, encoder, joystick, keyboard and buttons; Back and resize restore focus and scroll. | Compare themed borders, pinned compact sizes and full Feed-row visibility on 800 and the short bar; navigation must send no machine requests. | Actual speed meaning, override limits, full parent sizing and behavior of the zero-device fan fallback are not established.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/tune.yaml 10 33.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/tune.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/tune.yaml 12 13.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/tune.yaml 8 9.5 x 3.7

### Historical comparison or proposal — astra-screen-design.html #tune-0-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#tune-0-1). Historic evidence; reconcile actual current revision before acting.

Give the live percentage the longer half: Layout changes · align, basis, direction, gap, grow, padding Tune job should let the operator read the current override, choose Edit or Presets, and retain immediate access to Back and Stop. The narrow portrait renders truncate the percentage despite substantial unused vertical space. Stack each action pair there with explicit vertical bases. On round displays, give the longer live-value button three fifths of the available row and tighten the card inset, retaining inline presets and scroll. On wide panels, turn each parameter into a single horizontal strip with a consistent heading column and two expanding actions, bringing more adjustments into view without reducing button height. Compact the shortest cards to expose more of the next parameter. Keep the existing landscape action rail and the normal square layouts. The Universal Large sidebar keeps its separate scroll and gains a centered state and inline progress reading. Unpictured roots and sizes remain visually unverified, particularly small circles, long translated labels, physical hints, and the largest displays. Check button surfaces separately because the allowed fields cannot add them. Request companion frames for sidebar movement, populated device and alarm fixtures, live refresh and preset-limit checks, and a Universal Large eligibility review against the requested threshold above 800 × 600 versus the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — tune.md
Source: [tune.md](../../../docs/research/screen-reviews/universal/tune.md). Historic evidence; reconcile actual current revision before acting.

# Tune Source is `examples/interface-sets/universal/tune.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6a95d9f681d5a56ed62a520ea0dd38ec050b5e210e44c9860f1219cc71126e43`). Laser power scale, Extrusion flow and Feed override fit. Lower links need scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `0d27a6a837d43af529c936da03354296ecf25c2b065022e140c38fbed6e2d72e`. Feed override repeats among running adjustments; distinguish only with confirmed binding evidence. Historical desktop Universal browser replay JPEG SHA-256 `598bbcc5c22bdf2980480c72b0b61b6d1678c971b7345f890d527b1ef368eb03`. Three adjustment labels repeat in this historical frame; inspect generator bindings before changing the labels. Current source trace: the first three links go directly to adjustment with the `speed`, `flow`, and `feed` arguments and use the explicit captions “Adjust laser %”, “Adjust flow %”, and “Adjust feed %”. The later links retain the overview captions and open the corresponding `override-overview.yaml` argument. The caption distinction comes from `examples/interface-sets/design_system.py` and is present in the generated Universal YAML. Confirm these captions and both navigation paths in a current browser replay. The archived duplicate labels describe the earlier rendering. The rebuilt browser archive contains byte-identical Universal Tune YAML (SHA-256 `a6f1e95f39ebd0d1132b33178045dfd9ebf41af9b4de5cf700feb5f163ed1d79`). A headless Chrome replay lost its browser target before recording a result. The independent Electron replay exited 143 before emitting a frame. The packaged captions and arguments are verified by readback. Rendered captions and navigation remain open; use the isolated remote browser replay route for the next attempt. The [shared caption repair replay](../cnc/tune.md#shared-generator-repair) already includes Universal at 256×144, 360×360 round and 1280×720. All six captions were distinct in that replay, and both Feed links navigated to their respective destinations at each size. This supplies rendered and interaction evidence from the repair snapshot. The latest-bundle attempts above leave a fresh runtime comparison and explicit Flow and Laser click checks open. The isolated Playwright Chromium headless shell reached the current 1280×720 Tune scene (PNG `0e95e306e0218c15ee03110bd297327bb2c46514e7c1ec4ead7f05f7a8e6be0f`) and clicked Adjust laser %. It opened `override-adjust.yaml` and displayed Laser scale %, confirming the bound speed argument. The next case timed out waiting for Adjust flow %. Check the synthetic profile's detected extruder capability and reveal the offscreen control before retrying. The replay connected only to a disposable loopback fixture. The missing Flow controls were due to the synthetic machine configuration. A hotend temperature setting alone does not declare an extruder. With `extruder.hotend.enable true` in the loopback fixture, the current YAML replay passed all 18 navigation cases: each of the three direct adjustment links and each of the three overview links at 256×144, 360×360 round and 1280×720. Destination paths and rendered headings confirmed the speed, flow and feed arguments. The replay clicked menu links only.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
