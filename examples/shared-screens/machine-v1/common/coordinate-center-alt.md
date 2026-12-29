# Motion and coordinates — screen design history

**Source:** [coordinate-center-alt.yaml](coordinate-center-alt.yaml) · ID `machine-v1-common-coordinate-center-alt` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ea831c612c92800e40ea1e98f786c9406d353024bc7719020576dff9b9769efc` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

No description yet: add one in tools/screen-notes/descriptions.yaml.

- Root kind: `container`.
- Component/node kinds in current source: `button` (48), `container` (40), `navigate` (40), `back` (8), `text` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Motion and coordinates`, `Jog X`, `Reference`, `Axis positions`, `Select work system`, `Back`, `Stop`, `Work system`, `Motion`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Laser: Laser workflow > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/axis-info.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [workspace-guide.md](../../../interface-sets/laser/workspace-guide.md), [workspace-guide.md](../../../interface-sets/plotter/workspace-guide.md).

Shared body for 2 explicit aliases: [laser/coordinate-center.yaml](../../../interface-sets/laser/coordinate-center.md), [plotter/coordinate-center.yaml](../../../interface-sets/plotter/coordinate-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1971/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+23/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+95/−22).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "warning", "path": "examples/shared-screens/machine-v1/common/coordinate-center-alt.yaml", "message": "no description in descriptions.yaml"}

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

Catalogue case 115. The 800×480 laser fixture is a successful 2×2 launcher with centered stacked icons, large labels and useful gaps. The 360 circle already presents a readable inset list. At 256×144 the lower row is asymmetric: Axis positions occupies about two thirds, Work system uses a small stacked symbol and a cramped label. The 640×172 tiles have generous areas but unusually small left-aligned content. Jog X is conditional; the other three destinations are direct navigation. This is not the handwheel or immediate movement page. Proposal 1: panel · revise | n6–n9 | Keep the 800 layout as a regression control and retain the round list. At 256 trial two explicit stretch rows with equal basis-zero children and a measured minimum for Work system; allow the current uneven split if equal widths truncate. At 640 center/refit existing peers. When X is hidden, reflow three navigation choices without empty cells, maintaining source order and the original push arguments. | A generic wrapping panel would trade the proven wide grid for uncertain wrapping and cannot guarantee two equal tracks merely from grow. The compact root's Work system ID differs. The circle is a left-aligned list, not a centered-caption grid. Proposal 2: stack · accept | Motion / Jog X / Reference / Axis positions / Work system | Use centered, equally growing row groups for the short bar and micro with common caption fitting and adequate insets; center each tall button's symbol and caption as a unit. Retain inline treatment on short rows and original navigation sizing. Map the Work system node by its resolved action, since n8 varies by root. | Uses empty bar space for meaningful type without sacrificing distinct symbols or changing the task order. Proposal 3: scroll_area · accept | Motion and coordinates | For overflowing list variants use a single vertical fill area between the title and exits, with a trailing cue and complete focus reveal. Do not add an independent scroller to each tile or nest in a scrolling panel. | Preserves readable actions when translations exceed the current four-row circle layout. Checks/uncertainties: Compare laser and plotter aliases and the direct destination, X present, absent, remapped and missing from an otherwise existing configured_axes map. Verify pure-lathe radial naming only under its original condition. | Check Jog X→jog-axis.yaml with axis=x, Reference→homing.yaml, Axis positions→axis-info.yaml and Work system→work-offset.yaml. Activation opens the task, not an axis request or homing cycle. | Inspect long localized captions, key hints, common page fitting, focus order and adjacent touch bounds at all four sizes and variant boundaries. | Test physical traversal, swipe and wheel only on overflow, Back to All tasks, resize and fixed Stop/Home access. | The three-choice layout and populated alternate profile are unseen. The reason this alternate center exposes only Jog X is not documented; adding Y/Z, axis_pad or joystick would change task scope and potentially introduce motion.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-center.yaml: 2.41-inch laser/coordinate-center.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-center.yaml: 2.41-inch plotter/coordinate-center.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-center.yaml: 1.85-inch round laser/coordinate-center.yaml 2 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-center.yaml: 1.85-inch round plotter/coordinate-center.yaml 2 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-center.yaml: 3.49-inch bar, portrait laser/coordinate-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-center.yaml: 3.49-inch bar, portrait plotter/coordinate-center.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../../docs/research/screen-reviews/laser/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-center.yaml: # Laser coordinate center ## Browser initial 256×144 The first four navigation links fit before the footer. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `1099a2cb1fae3eafe540a38a64c921a8556d50c79c484980afe05db4f9401a6c`. ## Browser initial 360×360 round Three navigation links fit. The next link starts at the scroll boundary. The historical heading ellipsizes. See the [shared standard title repair](../host/round-header-fit.md). [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `3e2aa65d7d7b420acb7eaae4dc5e776edb6015000d3053cb212703cab2ebed25`. Historical 720p browser replay JPEG SHA-256 `444480a980cb37e949a6cb88086684fc3736d34efc4fabc18bd7331acb195712` for laser. The initial viewport is byte-identical to the frame documented in the [plotter coordinate-center review](../plotter/coordinate-center.md). Interaction is tracked separately.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../../docs/research/screen-reviews/plotter/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-center.yaml: # Plotter coordinate center ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/coordinate-center.md). SHA-256 `1099a2cb1fae3eafe540a38a64c921a8556d50c79c484980afe05db4f9401a6c`. Alternate states and interactions need separate evidence. ## Historical round browser overview 360×360 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected initial frame](../marlin/coordinate-center.md#historical-round-browser-overview). No control was activated. JPEG SHA-256 `4991541fa3c75edbd45fd202ef24d53e89b171d52ece585144ba35d26d1f18b7`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `444480a980cb37e949a6cb88086684fc3736d34efc4fabc18bd7331acb195712` for plotter. All four Motion and coordinates links fit. No control was activated.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
