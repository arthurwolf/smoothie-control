# Focus setup — screen design history

**Source:** [laser-focus.yaml](laser-focus.yaml) · ID `universal-laser-focus` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `45d06e4ae18710fedc0a3f2d72e4c9c1b3212f6867db2b1c484771782607389d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set up laser focus by jogging Z and zeroing it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (84), `navigate` (77), `container` (28), `text` (14), `back` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Focus setup`, `Autofocus and framing unavailable`, `Jog focus Z`, `Set G54 Z origin…`, `Set G55 Z origin…`, `Set G56 Z origin…`, `Set G57 Z origin…`, `Set G58 Z origin…`, `Set G59 Z origin…`, `Set G59.1 Z origin…`, `Set G59.2 Z origin…`, `Set G59.3 Z origin…`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Laser preparation > [Focus] Focus setup
- Machine dashboard > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Focus / Z] Focus setup

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/common/zero-confirm.yaml`, `shared/machine-v1/motion/zero-work-origin.yaml`, `zero-g59-1.yaml`, `zero-g59-2.yaml`, `zero-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1065/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2433/−279).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+164/−2027).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+50/−43).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+11/−10).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2309/−378).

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

Catalogue case 480. At 800×480 the only visible task is a large Jog focus Z link beneath an autofocus/framing limitation; 360, 256×144 and 640×172 show that same one-action state with spare space. A missing frame hides all origin alternatives, not necessarily Z jogging. Keep this meaningful context instead of automatically following the lone link. The historical hold_button proposal for laser focus must be rejected: it is touch-only, starts on press, cannot ensure a lost hold ends, and no laser-output request belongs here. z_control would likewise add direct movement instead of navigation. Proposal 1: key_value · accept | n8–n16 | Add a foreground mono active-system pair derived only from known integral work_offset 1–9, mapping 1–6 to G54–G59 and 7–9 to G59.1–G59.3. Use inline on wide roots and stacked within the round safe region. Keep exactly the matching existing origin link visible. | Makes the system affected by a later Z-origin command explicit instead of requiring the operator to infer it from the button. Proposal 2: alert · accept | n6 / n7 | When Z jogging is available but no active system is confirmed, show a small nonclosable warning such as “Z origin unavailable · work system unknown”. Keep the autofocus/framing limitation visually secondary and preserve Jog focus Z with axis:z. | Explains the missing second operation without implying the whole manual focus task is unsupported. Proposal 3: empty_state · revise | Jog focus Z | Compute the fallback from actual final visibility under each root. Show a centered small passive Focus setup reason when neither route is visible. With a known frame but missing Z, retain the existing target-specific confirmation link and identify the missing Z locally; verify its destination rejects invalid mapping rather than changing navigation policy silently. Only say not configured when configuration confirms absence. | Current zero links depend on validated work frame alone, whereas Jog depends on mapped Z. A known frame with no Z can therefore still leave a visible confirmation route. No actions and no usable mapped axes are not identical. Proposal 4: panel · accept | n7 / n8–n16 | Use a plain equal-growth, small-gap panel for visible actions; center the measured short group and its icon-caption units on 800 and the circle, keep inline labels on 144p and the bar. Keep links separately spaced and preserve stable rail coordinates. Do not bypass the lone Jog route while the screen owns frame and feature explanations. | Uses the large empty band without expanding a single strip into the whole screen or losing origin context. Proposal 5: key_value · additional | n7 Jog focus Z | On roomy 800 and 360 bodies trial a compact Reported Z pair adjacent to Jog, only from a verified mapped Z observation with known validity, non-null value and valid unit. Use explicit Stale or No reading and name the coordinate frame if established. Keep it passive. | The spare body can show actual focus-axis context without opening an actuating control or inventing an autofocus position. Checks/uncertainties: Test known integer 1–9, stale, null, fractional and out-of-range frames with and without mapped Z. Confirm G54 shared zero-confirm, G55–59 shared zero-work-origin with system, and each extended local zero-g59-* receive scope:z. | Verify the jog-axis push passes axis:z, both entry paths preserve review context and Back, and no entry, status or scrolling action moves Z, fires a laser or selects a frame. | Inspect translated text, zero/one/two action layouts, rail and round chord bounds with touch, physical focus and recovery. | The active frame and missing Z variants are unseen. The precise Z source/frame and downstream mapped-axis rejection require verification.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/laser-focus.yaml 2 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/laser-focus.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/laser-focus.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/laser-focus.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #laser-focus-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-focus-0-5). Historic evidence; reconcile actual current revision before acting.

Center the manual focus workflow: Layout changes · gap, text align Center the icon and label together on the two expansive focus controls, with the unavailable-functions notice centered beneath them. This gives jogging and setting the work origin equal visual weight while keeping their distinct actions and order. The narrow portrait benefits especially from centered labels and a balanced two-line notice. Keep controls inline on short displays and preserve the existing action rails, scrolling, Back and Stop. Give the smallest landscape header slightly more breathing room. On Universal Large, center the state reading and place the progress value alongside its caption to reduce sidebar height. The supplied layout exposes no live Z reading, so observation and refresh need a capability review. The narrow portrait lacks a title symbol, which cannot be added through presentation fields. Verify unpictured roots, conditional controls, rail consistency across destinations and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #laser-focus-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-focus-0-0). Historic evidence; reconcile actual current revision before acting.

Center the manual focus workflow: Layout changes · text align Center the icon and label together on the two expansive focus controls, with the unavailable-functions notice centered beneath them. This gives jogging and setting the work origin equal visual weight while keeping their distinct actions and order. The narrow portrait benefits especially from centered labels and a balanced two-line notice. Keep controls inline on short displays and preserve the existing action rails, scrolling, Back and Stop. Give the smallest landscape header slightly more breathing room. On Universal Large, center the state reading and place the progress value alongside its caption to reduce sidebar height. The supplied layout exposes no live Z reading, so observation and refresh need a capability review. The narrow portrait lacks a title symbol, which cannot be added through presentation fields. Verify unpictured roots, conditional controls, rail consistency across destinations and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #laser-focus-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-focus-0-2). Historic evidence; reconcile actual current revision before acting.

Center the manual focus workflow: Layout changes · text align Center the icon and label together on the two expansive focus controls, with the unavailable-functions notice centered beneath them. This gives jogging and setting the work origin equal visual weight while keeping their distinct actions and order. The narrow portrait benefits especially from centered labels and a balanced two-line notice. Keep controls inline on short displays and preserve the existing action rails, scrolling, Back and Stop. Give the smallest landscape header slightly more breathing room. On Universal Large, center the state reading and place the progress value alongside its caption to reduce sidebar height. The supplied layout exposes no live Z reading, so observation and refresh need a capability review. The narrow portrait lacks a title symbol, which cannot be added through presentation fields. Verify unpictured roots, conditional controls, rail consistency across destinations and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — laser-focus.md
Source: [laser-focus.md](../../../docs/research/screen-reviews/universal/laser-focus.md). Historic evidence; reconcile actual current revision before acting.

# Laser focus Source is `examples/interface-sets/universal/laser-focus.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `b2dbc3dc7ec1c29c2702e6a56f7879262ddd139db8d139afb881212622bf50ca`). The two links and disabled automatic focus control fit. The explanation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `27db77e359ab300853ab94093dac149d95313509d2bd26f6b03fa149accfcf6d`. Two destinations, the subdued automatic action and the explanation fit. Historical desktop Universal browser replay JPEG SHA-256 `9ca69a3021e466984c0d39cc11e92526e39f04cd79cd08e86d13cbfcff09e5b1`. Focus links, disabled routine and explanation fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R17 astra-479-4: isolated comparison
Center the short action/status group rather than leaving empty body space below; retain all conditional navigation and exit geometry. 3/3 matching static pairs. Single visible Jog route and limitation are centered as a group. Existing icon and exits retained; additional frame-specific routes untested. Intentional unchanged short bar. Centered group uses the blank region but note alignment remains left. Only one eligible action is shown, so do not assume all frame-specific routes fit. No production change or workflow approval. Baseline `45d06e4ae18710fedc0a3f2d72e4c9c1b3212f6867db2b1c484771782607389d`; draft `0fa0c418fc3985dc3cf8856827a292c5c520ea5600b60da932e960664d1b0507`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-479-4).
