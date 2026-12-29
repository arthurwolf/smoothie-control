# G59.1 — screen design history

**Source:** [coordinate-g59-1.yaml](coordinate-g59-1.yaml) · ID `smoothie-glcd-coordinate-g59-1` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b389e34f80f9e5fa41a79fe7053b1b17496dc032581127f76b70edbfdfea9f9e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select or inspect work coordinate system G59.1.

- Root kind: `container`.
- Component/node kinds in current source: `text` (64), `container` (63), `button` (28), `navigate` (14), `back` (7), `icon` (7), `machine_request` (7), `set_work_offset` (7), `alert` (3), `tag` (3).
- Current visible labels from authored roots (sample, not a render): `G59.1`, `Active system: Unavailable`, `Work system change not permitted`, `Select G59.1`, `Set G59.1 origin…`, `X position`, `Y position`, `Z position`, `Back`, `Stop`, `Not the active system`.
- Addressable binding references (sample): `(machine.timestamp ?? 0) > 0 && (machine.capabilities.work_offset ?? false) != true`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [G59.1] G59.1
- Watch > [Menu] Main menu > [Probe] Probe and reference > [Inspect work systems] Inspect work systems > [G59.1] G59.1
- Watch > [Menu] Main menu > [Prepare] Prepare machine > [Work origin] Select work system > [Set G59.1 origin…] Zero G59.1 > [Positions] G59.1

Outgoing authored navigation targets (sample): `zero-g59-1.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [zero-g59-1.md](zero-g59-1.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+3348/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+49/−66).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+3/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+477/−295).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 271. GLCD G59.1 is reached from Prepare, Probe inspection and Positions. At 800×480 the disabled Select and large Set G59.1 origin… precede three short dash tiles; 360 round uses X/Y then Z with a spare band. At 256×144 and 640×172 the same information is tightly stacked. No reading does not establish an inactive frame, and the source's n7 condition does not visibly produce a tag in this example. Proposal 1: label · revise | n6 | Keep the centered primitive n6 with body foreground styling and the known integral 1–9 mapping to G54–G59.3. Add explicit stale/no-reading branches and retain G59.1 as the independent inspected title. Use a label only where its measured alignment is equivalent. | The existing n6 is already centered. label's growing inner text does not expose text_align, so a replacement could lose centering and collide with an adjacent tag. Proposal 2: tag · accept | n7 | Use explicit null-safe visibility for known non-7 and unknown cases. Show G59.1 inactive only for a different known frame; use a concise unknown state where not already expressed by n6. Keep compact text fallback when the tag cannot fit. | Clarifies why target positions are suppressed without duplicating the active line. Proposal 3: key_value · accept | n14–n21 | Use mono, foreground X/Y/Z pairs for configured axes only when G59.1 is active; preserve exact work_axes lookup and units. Use Stale, No reading or Unit missing locally; otherwise replace the row with one reason that G59.1 positions require the active frame. | Avoids interpreting dashes as zero or another frame's positions; textual fallbacks take more space than digits. Proposal 4: stack · accept | n8 / n10 | Put frame and readings above separate action surfaces. Use equal growing action peers on 800×480 and 640×172 when measured text fits; retain distinct vertical buttons on the circle and compact rectangle. | Improves inspection and preserves the difference between Select and opening origin review. Proposal 5: alert · accept | locked_work_offset | Keep a nonclosable local warning for unsupported changes; add mutually exclusive compact reasons for blocked job/readiness and pending delivery, using confirmed delivery states for refusal or uncertainty. Retain every n8 guard and the index-7 request. | Explains the gray command without assuming lack of permission from a missing reading. Proposal 6: scroll_area · additional | n6–n21 | For genuine overflow use one labeled vertical fill area with nonshrinking contexts, readings and actions, fade:false where it interferes. Keep the existing footer or side rail outside. | Makes long reasons and signed values readable without compressing Select or the origin link. Checks/uncertainties: Check active 7, known-other 6/8, 0, 10, fractional, null and stale. Show a single frame-level reason when work positions cannot be attributed to G59.1. | Use XZ-only and remapped profiles, known zero, large signed values, missing units and sensor outages. Preserve configured work_axes lookup, not machine_axes; never use a stat to round an exact variable-unit observation. | Simulate missing timestamp, non-Idle, all excluded job states, capability, authority, already-active and pending gates. Only n8 issues set_work_offset index 7 without zero_axes; n10 pushes zero-g59-1.yaml. | Check encoder, two buttons, joystick, keyboard, wheel and touch from all three histories, including return from origin review, scroll restoration, translated captions and chord/rail clearance. | No populated observation, actual n7 visibility cause, captured delivery identity or physical non-touch reading is demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/coordinate-g59-1.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/coordinate-g59-1.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/coordinate-g59-1.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/coordinate-g59-1.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
