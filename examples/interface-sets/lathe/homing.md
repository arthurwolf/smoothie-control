# Reference axes — screen design history

**Source:** [homing.yaml](homing.yaml) · ID `lathe-homing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9f5f2c8efa592962ddeb84753f749629761a46d78a9e89520309479afd5782ad` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Home each axis and see which axes are currently referenced.

- Root kind: `container`.
- Component/node kinds in current source: `container` (83), `button` (72), `text` (72), `machine_request` (56), `home` (48), `back` (8), `navigate` (8), `query` (8), `icon` (6), `stack` (1).
- Current visible labels from authored roots (sample, not a render): `Reference axes`, `Referencing not permitted`, `X reference not reported`, `Reference X`, `Y reference not reported`, `Reference Y`, `Z reference not reported`, `Reference Z`, `Reference not reported`, `Reference A`, `Reference B`, `Reference C`, `Back`, `Refresh`, `Refresh reference status`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Lathe operating modes > [Move] Manual movement > [Reference] Reference axes
- Lathe operating modes > [Move] Manual movement > [Jog X] Jog axis > [Reference X] Reference axes
- Lathe operating modes > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Reference] Reference axes

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (4, not a reachability claim): [coordinate-center.md](coordinate-center.md), [jog-axis.md](jog-axis.md), [motion.md](motion.md), [prepare.md](prepare.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+624/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3093/−247).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+53/−136).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1782/−580).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+137/−86).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+61/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1237/−343).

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

Catalogue case 155. The critical defect is the cropped X reference not / Y reference not / Z reference not on 360 and 256×144: unknown and explicitly unreferenced become indistinguishable. At 800×480 Z reaches the scroll edge above Refresh; on 640×172 three complete rows fit beneath the upper Refresh. The circular sample includes A, while a pure lathe normally prioritizes X/Z. Do not infer installed axes from this example. Each Reference button directly requests home, unlike the separate Refresh query; multi-select or a dropdown would conceal scope and create unsupported combinations. Proposal 1: key_value · accept | n8, n11, n14, n17, n20, n23 status nodes | Bind each visible axis pair to the same resolved machine.homed key as its command. Use short axis labels and unambiguous Referenced, Not referenced and Not reported values. Stack when needed on short chords and reserve the full measured text height. Do not infer unreferenced from absence. | Removes the visually ambiguous truncated negation and preserves three-state distinction. Proposal 2: stack · accept | Reference X through Reference C | Group each status with its command, aligned at the centers. Size rows from visible content with a small gap. On 800×480 try paired axis groups in two columns if both statuses and action names fit; otherwise use compact single rows to make Z complete. Never reserve hidden-axis rows. | Improves status-to-command association and avoids the clipped Z target. Proposal 3: scroll_area · accept | Reference axes body | Use one vertical fill viewport for axis groups, keeping clearance, Refresh and exits outside. Give it an overflow cue, round-safe inset and focus reveal. Retain the bar's upper Refresh placement and card-free rows. | Keeps all supported axes accessible without squeezing status text into partial lines. Proposal 4: alert · accept | homing_clearance / n5 | Show distinct concise blockers for absent status, alarm, active job, capability and non-Idle state. Keep delivery feedback independent from machine.homed, identifying the reviewed axis when correlation is available. Use nonclosable failure/uncertain alerts and compact text for ordinary waiting. Preserve manual query.homing and its own results. | Explains the next safe decision and avoids treating an accepted request as completion. Proposal 5: slide_to_confirm · revise | Reference X / Y / Z / A / B / C | Treat additional confirmation as a separately evaluated safeguard, not a drop-in substitution. Prefer an inline review naming the captured mapped axis and consequence with a distinct ordinary Confirm Reference X-style button and Cancel accessible to every supported input. Preserve each original home intent and recheck all visibility and enable predicates, mapping, session and epoch at commit. Reject stale context and never queue a retry. Only consider a fixed-label slide variant if equivalent physical completion and reset behavior are proven. | A single shared slide cannot bind an axis-specific label or confirm_label: both are literal strings. It also retains armed state when disabled; timeout does not emit cancel, and the supplied two-button input contract does not establish slider adjustment. The proposed interaction changes the existing command flow. Checks/uncertainties: Check axis presence at the parent level for pure lathe X/Z, hybrid Y, configured rotary axes, null map and partial map. Validate nonempty single IDs before split; an ID must not produce extra axes. | Exercise known_homed, known_unhomed and absent values independently of delivery. Compare pending, acknowledged, not sent, uncertain and host refusal; no acknowledgment changes machine.homed. | Test Idle with current timestamp, every job exclusion, alarm, capability missing/false, query-only support and recovery during review. Refresh must send query_kind homing only, with its own delivery state. | At each supplied size measure complete rows and disabled contrast, swipe-versus-press, wheel/encoder reading, joystick and two-button reveal of the last axis, safe return and fixed Stop access. | The excerpts omit row visibility wrappers and query result correlation. The apparent missing A on the wide first fold may be normal overflow. No enabled or armed state is pictured.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/homing.yaml 3 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/homing.yaml 5 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/homing.yaml 5 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/homing.yaml 5 6.9 x 3.7

### Historical comparison or proposal — astra-screen-design.html #homing-1-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#homing-1-2). Historic evidence; reconcile actual current revision before acting.

Keep each axis and its Home action together: Home Z · 80 × 28 → 166 × 44 px Homing starts with identifying an axis whose reference is unknown, then choosing its matching Home action while retaining Back and Stop. Tighten the shared round layout so the fourth axis can clear the footer, and enlarge the Universal Small buttons within their existing rows. On the narrow portrait bar, use the spare height for full-width status and action pairs, with stronger separation between axes and stacked footer icons to make Refresh readable. Center readings in their half of wide rows to shorten the visual distance to the matching action, and give the primary axes consistent emphasis on ordinary landscape panels. Preserve the short landscape rail and compact 144-pixel layout. The unpictured short and miniature round roots remain unchanged because their available clearance is uncertain. Verify round clipping, six-axis scrolling, enabled and disabled states, lathe-specific configurations and focus reveal after rendering. Review the missing portrait title symbol, the Universal Small folder-like symbol, observation refresh and combined-axis capabilities separately. Request companion destination frames for rail movement and check Universal Large eligibility against the requested above-800 × 600 threshold rather than the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../docs/research/screen-reviews/lathe/homing.md). Historic evidence; reconcile actual current revision before acting.

# Homing Source is `examples/interface-sets/lathe/homing.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `83b03e6bddb663b16b65b6f767bcb0ea3bd78db7650271553160317ac49b80ab`). The historical title abbreviates Reference / home. The motion caution and X/Z controls fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `d0e1ef070fc21c556ae29c34521b9a2d5d30c83bea048eaf6196e08f666854e1`. The travel-clearance warning and both home actions fit above the footer. Historical desktop Lathe browser replay JPEG SHA-256 `87244c6c77ce251aa3bb7bc3cefd24c9849a22ec6da5f5878233627517126556`. The travel warning and both homing actions fit. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference. ## Current compact and round browser capture disposition Both retained Chromium images and the authored source match the connected-idle catalogue at 256×144 and 360×360 round. Improve the standard round initial view. “Reference axes” breaks inside Reference and “Refresh” breaks inside the footer button. The round rendering also shows only “X reference”, “Y reference” and “Z reference” where the compact capture explicitly reads “reference unknown” for each axis. Verify the source readback and the round text clips before deciding the wording and layout. The compact view keeps the three unknown states and travel warning visible. Source inspection confirmed that the shared author supplies the full “reference unknown” string in the affected state, including in the round root. The shortened paint therefore loses state information in layout. The generator should keep that status readable alongside each Home control, with the original state bindings and action guards verified across all shared consumers. The shared full-size root now gives the Reference axes heading and footer labels compact one-line treatment where space allows. The heading can still wrap between words. The axis rows use the heading for context and show short, distinct unknown, referenced and unreferenced labels. Retained Lathe pixels confirmed the heading, footer, and visible reference readbacks in Exact chord, Safe square, Corner floats ×1 and ×4. Safe square scrolls the third row into view. Wider family, renderer and state checks remain open. The six-mode Chromium pilot on the regenerated Lathe screen passed the complete heading, all three footer labels and the first two unknown readbacks at 360×360. The corrected verifier checks the text glyph range inside its own box and the engine clip. The other interfaces and five-target packs are in qualification. The connected-idle catalogue refresh verified 22 compact and standard-round images across all eleven interface families. Ten frame hashes changed. The full digest audit found zero stale entries. The five-target ni-build return verified all 55 Reference axes packs against current source and artifact hashes (receipt `029395d9c66a43e1b2af0612f508b05b`). The first all-family replay passed 60 of 66 cases. All six remaining cases used Universal Small’s compact root. Its 360 px capture split Refresh and clipped unknown from the axis readback. The generator now applies the same shorter readback wording and one-line footer policy to non-micro compact roots as well. This needs a new targeted replay and source-matched capture and pack refresh. The Universal Small retry restored the axis readbacks, but Fractal depths one and two still clipped footer captions. The first depth also split the heading. The non-micro compact layout now removes the heading icon, increases the top inset and lifts the footer into a wider chord. The revised geometry still needs a rendered replay. The current Universal Small source passed all six 360×360 round modes after the inset change. Chromium verified the full heading, the first two unknown readbacks and all three footer captions. Source digests match all six returned cases. The latest inset revision matched all 55 ni-build packs across five targets (receipt `17a26fe9a7be4aa5983ec9f7a2415826`). The 22-frame compact and standard-round catalogue refresh verified the current sources and image digests, with one changed frame hash. The all-family, six-mode replay remains in progress. The final 360×360 all-family Chromium replay passed all 66 Exact chord, Safe square and Corner floats cases. The full heading, the first two unknown readbacks and all three rendered footer captions met the replay checks. Source and image digests matched each case. Other machine states and physical panel acceptance remain separately scoped.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R22 R22-S6 actual operator navigation
Synthetic read-only browser preview lathe, panel-portrait; staged YAML SHA-256 9f5f2c8efa592962ddeb84753f749629761a46d78a9e89520309479afd5782ad. R22-S6-F3: X unreferenced and Z referenced, both disabled.; R22-S6-F4: Verified readback and controls.. See docs/research/shift-notes.html#ref-R22-S6, exact trace and actual capture. No production change or physical qualification.


### V08 — Reference request indicator (2026-12-26)

Arthur requested a visible in-icon spinner while a home/reference request is pending, across all applicable families and sizes. See [V08 scoped candidate and coverage](../../../docs/research/v08-reference-spinner.md). Shared typed presentation preserves the existing request, guard, warning, caption and delivery meanings; no inference of physical progress. Candidate staged, not applied or visually verified.
