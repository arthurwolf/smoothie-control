# Manual movement — screen design history

**Source:** [motion.yaml](motion.yaml) · ID `lathe-motion` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `48726e44664233e103aacbd6223407d7a71d0048b2b01e8d09a07137de3b7c18` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Manual movement hub leading to jogging each axis, homing, work coordinates, Z offset and probe.

- Root kind: `container`.
- Component/node kinds in current source: `button` (147), `navigate` (138), `container` (90), `text` (63), `back` (9), `icon` (8), `axis_jog_steps` (3), `axis_pad` (3), `z_control` (3).
- Current visible labels from authored roots (sample, not a render): `Manual movement`, `Jog X`, `Jog Y`, `Jog Z`, `Jog A`, `Jog B`, `Jog C`, `Reference`, `Work system`, `Z offset`, `Probe`, `Exact preset`, `Fine · 0.01 mm`, `Coarse · 1 mm`, `Back`, `XY map`.
- Addressable binding references (sample): `((machine.configured_axes ?? null) == null ? "x" : machine.configured_axes.X)`, `((machine.configured_axes ?? null) == null ? "y" : machine.configured_axes.Y)`, `(machine.configured_axes.X ?? "x")`, `((machine.configured_axes ?? null) == null ? "z" : machine.configured_axes.Z)`, `(screen.motion_xy_wheel.axis_sel ?? 0) == 1 ? "Exact Y" : "Exact"`.
- Current variant roots: 8 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_width": 720, "min_height": 360, "shape": "rect", "priority": 30}`; `{"min_width": 560, "min_height": 440, "shape": "rect", "priority": 31}`; `{"min_width": 720, "min_height": 440, "shape": "rect", "priority": 35}`; `{"max_height": 240, "min_height": 160, "priority": 25}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 37}`.

Authored navigation examples:
- Lathe operating modes > [Move] Manual movement
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Motion / offsets] Manual movement
- Lathe operating modes > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [All preparation] Prepare machine > [Move axes] Manual movement

Outgoing authored navigation targets (sample): `jog-axis.yaml`, `homing.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/z-offset.yaml`, `shared/machine-v1/common/probe.yaml`, `shared/machine-v1/preferences.yaml`, `motion-step-menu.yaml`, `shared/machine-v1/common/absolute-move.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [home.md](home.md), [jog-axis.md](jog-axis.md), [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+981/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+54/−18).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+4342/−483).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+160/−367).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+32/−58).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+68/−62).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+155/−22).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+3940/−4732).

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

Catalogue case 161. The wide view has a significant contradiction: Waiting for status, Z 30.00 mm inside z_control and No reading for Z in Current position. The component internally falls back to machine.axes even when a bound value is null. The 800×480 wheel and Z cluster also push Jog X into the scroll boundary. The 360 and 256×144 menus and 640×172 rail view show X/Y/Z/A and XY map, evidence of the fixture rather than a pure X/Z lathe. The latter should retain radial and longitudinal semantics. Do not substitute the historical joystick: it sends independent release-time jog requests, has literal axis IDs and materially different safeguards. Proposal 1: z_control · accept | motion_z_control | Use a single validated mapped Z observation for both the component value and motion_position_z. Require current usable status, known nonnull mm and verified frame; when unavailable do not let a fallback numeric height paint as current. Use a conditional nonactuating unavailable treatment if the component falls back internally. Keep direct_steps, feed 60, max_step 10, show_home false and the original job/capability guards. Validate configured travel limits rather than treating the default minimum as machine policy. | Removes the visible 30.00 mm versus No reading contradiction and prevents reliance on a stale height. An unavailable placeholder loses a numeric display but is preferable to false precision. Proposal 2: axis_jog_steps · accept | motion_x_title / motion_x_steps | In the pure-lathe root resolve X exactly as the other mapped axis routes, falling back to lowercase only when the map itself is absent. Show the radial group only for an applicable X; gate operation with the full current status, job, jog capability, valid mm, feed and travel checks. Preserve feed 300 and paired signed distances. Retain the mixed-profile axis_pad separately. | Avoids offering an orphaned radial command or using an unintended default X on a partial map. Proposal 3: key_value · accept | motion_position_x through motion_position_c | Use compact inline pairs for mapped axes, with the same existing validity and unit checks and explicit Stale/No reading text. Lead with the configured primary axes and label the actual coordinate frame after confirming its source. On compact roots put X/Z observations beside their corresponding links when measured space permits; never synthesize Y or another axis. | Improves axis-to-action association and makes inconsistencies between controls and telemetry immediately visible. Proposal 4: stack · accept | Jog X–C / Reference / Work system / Z offset / Probe | Use wrapping measured rows with equal growing visible axis links and no basis reserved for filtered axes. On 640×172 pair short related utility links before accepting overflow; on 800×480 use available width beneath the wheel for complete navigation targets. Keep the named lathe-only Radial and Longitudinal alternatives and distinct push arguments. | Recovers complete routes instead of wasting a full strip on a lone short axis. Translation and chord constraints may require reverting to single rows. Proposal 5: scroll_area · accept | Jog X through Coarse · 1 mm | Use one vertical task viewport with an explicit overflow cue and fully revealed focused rows. Preserve the fixed Exact/XY map region where authored and the existing exit rail. Keep drag scrolling distinct from active pad input; avoid same-direction nested scroll areas. | Makes clipped and offscreen navigation discoverable without shrinking movement controls or moving Stop. Proposal 6: alert · revise | n9 Active axis / n11 / n14 Jog unavailable | Calculate separate XY, radial-X and Z blockers from each group's actual mapped presence, known nonnull mm observations, timestamp, jog capability, job exclusions and Idle/Jog state. Use nonclosable short warnings for actionable failures and plain text otherwise. Keep the selected wheel axis visible separately. Derive Exact's caption from the same resolution expression as its push; when selected Y disappears disable or require explicit reselection, never silently redirect. | The wheel's enabled_when includes broader guards than its internal press/adjust logic, and the existing blocker can diagnose only X staleness. A single generic message or reassignment of a lost Y selection to X could mislead the operator. Checks/uncertainties: For 800 verify z_control direct_steps, show_home false, 60 feed, max_step and confirm_above 10, localized missing-data placeholder and no stale numeric fallback. Test floor and both travel limits independently. | Check pure X/Z and mixed XY, missing map versus missing slot, remapped axis IDs, numeric zero and A/B/C. Verify pad touch direction, 0.1/1/10 rings and encoder detents capped at five, feed 300 with configured caps. The actual pad uses > confirm_above; 10 is not a two-touch step at threshold 10. | Exercise blocked job states, permission refusal, alarm, stale observation, session replacement and focus changes. No pad request may arise from a scrolling gesture or navigation. | On 360/256/640 inspect safe hit targets, complete last-row reveal, Exact preset, Fine/Coarse arguments, conditional Probe and XY map, scroll restoration and fixed Stop. | Actual root-selection conditions, the validated coordinate frame and machine-specific Z floor are not supplied. No ready pure-lathe or enabled pad view is present.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/motion.yaml 9 34.5 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/motion.yaml 18 11.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/motion.yaml 11 8.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/motion.yaml 3 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch lathe/motion.yaml 18 26.1 x 5.4

### Existing Markdown review (recorded at earlier revision) — motion.md
Source: [motion.md](../../../docs/research/screen-reviews/lathe/motion.md). Historic evidence; reconcile actual current revision before acting.

# Motion Source is `examples/interface-sets/lathe/motion.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `22054b5957bdb02b3fbaf5a3175fca0fceee49c9c9fd62620b82db8e68d7a3c5`). The historical title truncates. Fine positioning, Travel positioning and Jog X fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `9ecabff1dfdb0e17210a616b533dc091c4c95a018e5ff0a703eee2bd7e4a98c6`. Four movement destinations fit. Home axes starts at the scroll cue. Historical desktop Lathe browser replay JPEG SHA-256 `72734516abc532c8056e7a8049714a28e25b9cd81f8e253b70a0ab4c0e102aee`. All eight movement destinations fit. ## Current compact and round browser capture disposition The retained 256×144 and 360×360 round Chromium images and the authored source match the current connected-idle catalogue. Improve the 360 px round initial view. The heading paints as “Manual move…” and the footer caption splits “Absolute” inside the word. The compact view retains the full heading, and both views keep Back and Stop visible. Check the owning shared menu generator and every applicable family before promoting a repair. The shared generator now uses the compact title role and a single-line Move to caption in full-size Motion roots. The accessible name and Absolute move destination are preserved. At 360×360 in Exact chord, Chromium verified the full heading and all three painted footer labels in every bundled family. Universal Small retains its compact Map caption and passed the same rendered check. All eleven returned images and authored sources matched the run digests. Other round modes, the browser catalogue refresh and five-target pack readback remain pending. A 360×360 Lathe replay across alternate layouts showed the heading and Move to throughout. Safe square passed all footer checks. Back split inside the word in all four Fractal depths. A follow-up applies the same one-line caption rules to all three full-size Motion footer buttons. That revision needs fresh rendered, catalogue and pack evidence. The revised Lathe footer passed the five alternate-mode Chromium replays at 360×360. The heading and all three rendered captions matched the authored labels and fit their text clips. The final connected-idle catalogue refresh matched the current sources and image digests for all 22 compact and standard-round frames across eleven families. Ten frame hashes changed. The final ni-build return verified all 55 Motion packs across eleven families and five targets. Each embedded source digest and returned artifact hash matched (build receipt `840feb1a5d064e0eb8e9c852f35bf52e`). The full round replay passed 64 of 66 cases. Both failures were in Universal Small’s compact layout, where the corner-float placement narrowed footer labels. The shared compact Motion root now uses the same inset and single-line caption treatment verified on Reference axes. The Universal Small retry passed all six 360×360 round modes in Chromium. Each screenshot digest matched its retained image and each case matched the current compact Motion source. The all-family replay is running again against the authored layouts. The [current catalogue refresh](../inventory/motion-workflow.md#work-coordinate-detail-active-readback) verifies the compact and standard-round images for all eleven roots. The post-inset pack return matched all 55 Motion packs as part of the 440-pack verification shared with Work coordinate details.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S6 actual operator navigation
Synthetic read-only browser preview lathe, esp-square; staged YAML SHA-256 48726e44664233e103aacbd6223407d7a71d0048b2b01e8d09a07137de3b7c18. R19-S6-F2: Movement list with Z offset visible.; R19-S6-F7: Back to movement.. See docs/research/shift-notes.html#ref-R19-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S6 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 48726e44664233e103aacbd6223407d7a71d0048b2b01e8d09a07137de3b7c18. R22-S6-F2: Movement menu with radial/longitudinal.; R22-S6-F5: Movement.. See docs/research/shift-notes.html#ref-R22-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · M180/M181 exact navigation replay
All eleven families at 800 × 480, default X and missing-X fallback (Y or lathe Z): 22/22 Exact shortcut and same-axis menu plus distance-mode toggle show identical signed field and bounds, with Back restoring actual originating focus. No physical or synthetic move/apply activation. Selected-Y toggle, compact and pixel acceptance still open. [Actual native replay](../../../docs/research/shift-notes-iris-20261224/M180-M181-EXACT-ROUTES-CLOUD-20261229.json). No source changes.

### 2026-12-29 · A14 radial / longitudinal vocabulary
Actual Turning setup full words 9/9, first Move menu only 3/9; six compact show X/Z. Isolated V3 adds X Radial and Z Long. (full Z Longitudinal on 640 bar), using existing lathe profile guard and removing generic icon for width. 36/36 focus-visible, roomy and Turning records unchanged. [Evidence and proposal](../../../docs/research/shift-notes-iris-20261224/A14-LATHE-AXIS-VOCABULARY-CLOUD-20261229.json). No movement activated; owner/pixels/accessibility elaboration open.
