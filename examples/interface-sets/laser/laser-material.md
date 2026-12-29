# Enclosure status — screen design history

**Source:** [laser-material.yaml](laser-material.yaml) · ID `laser-laser-material` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `d3d54dd7abf15ad1f3216e749271628809ae7b04d3eca7447fd62818b9ddb9e2` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Placeholder for laser material setup, which this interface does not provide.

- Root kind: `container`.
- Component/node kinds in current source: `container` (48), `text` (32), `button` (16), `back` (8), `navigate` (8), `status_led` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Enclosure status`, `Door observation`, `Door open`, `text(machine.door ?? "No reading")`, `Test fire unavailable`, `Back`, `Stop`, `Enclosure`.
- Addressable binding references (sample): `(machine.door ?? "") == "open"`, `text(machine.door ?? "No reading")`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Laser workflow > [Prepare] Laser preparation > [Enclosure status] Enclosure status
- Laser workflow > [Files] Files > [Review] Review job > [Enclosure / material] Enclosure status
- Laser workflow > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Enclosure status] Enclosure status

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-review.md](job-review.md), [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+594/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+21/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1215/−135).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+28/−280).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+56/−32).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+29/−53).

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

Catalogue case 126. The effective task is Enclosure status, not material editing. The 800×480 view already has a rounded surface with a muted centered Door observation caption and a large No reading value. The 360 circle, micro and bar preserve that order with Test fire unavailable beneath it. All show substantial unused space below the short group. No lamp is visible in the supplied unknown state, so the apparent true binding cannot be validated visually. The page has genuine telemetry context and must not be removed as a prose placeholder. Proposal 1: status_led · accept | n8_door_light | Bind on to the exact machine.door == open comparison instead of true. Preserve the known open/closed visibility test and warning tone, add meaningful accessible identity, and keep an explicit adjacent word. Do not blink or show a dark lamp for unknown. | Makes the lamp agree with the supplied state without suggesting a safety-rated interlock. Proposal 2: label · revise | n7 / n8 | Preserve the centered, wrapping primitive caption and prominent value, using Door as the short name. Normalize absent, empty and unrecognized readings to No reading; mark stale only if a verified freshness signal exists. Keep Test fire unavailable as lower-priority passive text. Match the review entry caption to Enclosure status. | The library label has no text_align prop; its expanded growing text could lose the current centered value. machine.door is shown as a scalar, not a validity-bearing object. Proposal 3: stack · accept | Door observation / Test fire unavailable | Center a short column of the observation surface and the unavailable-function note in the remaining height on wide and round roots. Keep readable gaps, safe chords, edge insets and the current exit band; use a tight group on micro and bar. | Uses surplus height to make the primary observation easy to locate, without inventing controls. Checks/uncertainties: Check quoted bindings.on against the exact open value in both native and Wasm expansion, with a meaningful accessible label. Verify open, closed, missing, empty, unexpected and verified stale reports; no dark lamp for an unknown report. | Measure centered caption/value pairing and notice contrast in light and dark variants at 800×480, round 360, 256×144 and 640×172. Verify the title and bottom/side shell remain within bounds. | Follow laser preparation, Review job and Laser setup entry histories. Check touch, keyboard, rotary, joystick and two-button access to Back, Home and Stop confirmation without a hidden gesture. | Confirm no output request, test-fire trigger, implied enclosure clearance, or automatic job authorization. | The serialized true key might reflect YAML coercion in the supplied extraction rather than the authored file. Door freshness and alarm association are not demonstrated. No material editor or authoritative safety-interlock state is supplied.

### Historical comparison or proposal — component-adoption-gallery.html #door-enclosure
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#door-enclosure). Historic evidence; reconcile actual current revision before acting.

Inspect the enclosure with test fire unavailable: The lamp and its text share the centre of the enclosure panel. An unknown observation has no lamp. The paired renders preserve the original command targets. Alarm test 206 checks open, closed and unknown states. The lamp reports an input and has no interlock function.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/laser-material.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/laser-material.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/laser-material.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s10
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s10). Historic evidence; reconcile actual current revision before acting.

Material and enclosure: A stack identifies material. The door field states when it has no reading. The restriction names test fire instead of implying that the whole page is unsupported.

### Existing Markdown review (recorded at earlier revision) — laser-material.md
Source: [laser-material.md](../../../docs/research/screen-reviews/laser/laser-material.md). Historic evidence; reconcile actual current revision before acting.

# Laser material Source is `examples/interface-sets/laser/laser-material.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `b4802e3af7860883c207936d428cb7289faf5fb5e7288b68bdd0e647cf67b6d3`). The historical title truncates. The missing Door observation and the full material and interlock warning fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Laser browser replay JPEG SHA-256 `b7beab00e555d2b1c7626955cd59e951754caa57cae6596bb39e381c02915fb9`. The missing door observation, enclosure warning and subdued Test fire / laser power action fit. Historical desktop Laser browser replay JPEG SHA-256 `32f5d304f79cf494c138b117bdbe6192a57297ab73f9d254e845e69b64e26b43`. The door observation, guidance, subdued output action and policy explanation fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S5 actual operator navigation
Read-only synthetic laser, esp-round; staged YAML SHA-256 d3d54dd7abf15ad1f3216e749271628809ae7b04d3eca7447fd62818b9ddb9e2. R13-S5-F3: Enclosure explicitly reports No reading and Test fire unavailable.. See docs/research/shift-notes.html#ref-R13-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R15 astra-125-2: isolated comparison
Use the shorter Door caption while retaining the existing reported value and its validity logic. 3/3 matching static pairs. Door is clearer and shorter; No reading and Test fire unavailable retain their exact positions. Door fits; no loss of No reading or Test fire unavailable. Short caption is adequate at large size; observation and disabled capability remain explicit. No input validation changed. No production change or workflow approval. Baseline `d3d54dd7abf15ad1f3216e749271628809ae7b04d3eca7447fd62818b9ddb9e2`; draft `d9f1d9267e3a2d57e6adb2abf031ab6c156db8758c2502069b89d7d23abaeced`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r15-astra-125-2).

### 2026-12-25 R17 astra-125-3: isolated comparison
Center the observation and limitation vertically on large and round roots; preserve outer title, exits, scroll and all visible state. 3/3 matching static pairs. The door reading and unavailable note now sit together in the center of the circle. Both still explicit; title and exit positions unchanged. Intentional unchanged short bar, both state and limitation visible with original rail. Centered body looks more balanced and preserves exact No reading and Test fire unavailable text. Other observations and long locales still need checking. No production change or workflow approval. Baseline `d3d54dd7abf15ad1f3216e749271628809ae7b04d3eca7447fd62818b9ddb9e2`; draft `245535373c9e8eae3cc002616538454c7ddae251525d7d9a40b7a3d1037946be`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-125-3).

### 2026-12-25 · R21 R21-S9 actual operator navigation
Synthetic read-only browser preview laser, esp-square; staged YAML SHA-256 d3d54dd7abf15ad1f3216e749271628809ae7b04d3eca7447fd62818b9ddb9e2. R21-S9-F3: Enclosure door No reading, test fire unavailable.; R21-S9-F4: Confirmed unavailable state.. See docs/research/shift-notes.html#ref-R21-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-29 · A10/A11 enclosure status and Home reading
Current native 35/36 actual journeys; 640 × 172 open warning consumes horizontal root and Prepare width0, focus cannot land. Compact 256/240 door card also clipped. Isolated V3 moves existing warning into central scroll and adds compact top state Door unknown/closed/open: 36/36 correct Enclosure states and Back, open 640 controls full width, unchanged closed/unknown/absent frame. V2 wrapper rejected for closed-reading regression. [Evidence and proposal](../../../docs/research/shift-notes-iris-20261224/A10-A11-LASER-DOOR-CLOUD-20261229.json). Current source unchanged; real compositor/rotated title and owner review pending.
