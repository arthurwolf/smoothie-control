# Jog increment — screen design history

**Source:** [jog-increment.yaml](jog-increment.yaml) · ID `smoothie-glcd-jog-increment` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `89f262581a17d53fe909469fe16864d22883953fdbddbcabdfd1f14c78dfdc77` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Smoothieware GLCD-style choice of jog step size before moving.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `container` (38), `navigate` (35), `set_state` (28), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Jog increment`, `10 mm`, `1 mm`, `0.1 mm`, `0.01 mm`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Watch > [Menu] Main menu > [Jog] Jog increment
- Watch > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates > [Jog increment] Jog increment

Outgoing authored navigation targets (sample): `shared/machine-v1/common/motion-alt.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [coordinate-center.md](coordinate-center.md), [main.md](main.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1395/−138).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+81/−196).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+173/−124).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+25/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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

Catalogue case 279. The GLCD increment chooser already has four direct, distinguishable choices in descending order. The 800×480 grid and 640×172 bar use stacked movement icons above the amounts; the 360 circle has four generous inline rows and the 256×144 grid retains the important decimal places. The same arrow symbol can suggest movement, but activation actually stores a numeric session increment and opens Manual movement. No controller command belongs here. Proposal 1: stack · accept | 10 mm / 1 mm / 0.1 mm / 0.01 mm | Keep the descending order, two equal-width growing peers per row on rectangular roots and a stretched column on the circle. Center each icon-caption unit; on the bar compare inline versus stacked fit to enlarge the common decimal type. Preserve edge gaps and give pale normal surfaces a discernible themed border. Resolve the differing n5–n8 and n6–n9 node sets by variant. | Preserves direct, accurate choice and maximizes decimal distinction without the cramped joined segments of a button group. Proposal 2: label · revise | Jog increment | Where clearance is measured, use a quiet bound label such as Session step: 0.1 mm only for a supported stored value of 10, 1, 0.1 or 0.01. Keep the title centered and do not initialize, change or round the underlying value for display. Omit the label on cramped roots if it displaces a choice. | session.jog_step denotes a local preference and may be seeded by another screen. Current alone can imply a controller-reported setting, and the source does not prove how motion-alt consumes it. Checks/uncertainties: Compare the bar's inline versus stacked common fit using 0.01 mm as the longest amount. Check the 17/15 px compact overrides, decimal visibility, unit proximity, themed edges, edge insets, circle chords and physical key gutters. | Resolve n5–n8 versus n6–n9 by actual selected root. Activate each choice and repeat the same one using touch, keyboard, rotary, joystick and two buttons. Expect exactly one numeric session.jog_step write followed by one motion-alt.yaml push and no jog or home request. | Check both Main menu and Motion and coordinates entries, unset and preexisting session values, Back from Manual movement, retained focus through resize and the downstream increment used by supported linear actions. Preserve independent rotary units and exact entry. | Reject the historical button_group and stepper_input substitutions here unless they preserve direct choice and navigation: group keys are text and stepper arithmetic is uniform, unlike these four magnitudes. | The downstream motion screen's session-step consumption, accessible interpretation of repeated icons, and physical decimal legibility are not shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/jog-increment.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/jog-increment.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/jog-increment.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #jog-increment-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#jog-increment-0-4). Historic evidence; reconcile actual current revision before acting.

Make the millimetres the landmark: Stop · 80 × 28 → 80 × 40 px Choosing a jog increment depends on distinguishing decimal places immediately. Enlarge the four values on the narrow portrait display, where tall tiles currently contain tiny labels, and strengthen the title and exit row. On large panels, explicitly stack and center the movement symbols with section-sized values, and align the footer seam with the preset grid. Give the shortest display a little more separation and taller exits while retaining equal preset space. Keep the balanced square, round and landscape rail layouts unchanged. The unpictured 180–240 px variant retains inline controls to protect its minimum height. Larger resolutions and the unpictured variant need rendered verification. The portrait title lacks a symbol, which cannot be added through presentation fields.

### Historical comparison or proposal — astra-screen-design.html #jog-increment-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#jog-increment-0-2). Historic evidence; reconcile actual current revision before acting.

Make the millimetres the landmark: Layout changes · gap, icon stack, text align, text role Choosing a jog increment depends on distinguishing decimal places immediately. Enlarge the four values on the narrow portrait display, where tall tiles currently contain tiny labels, and strengthen the title and exit row. On large panels, explicitly stack and center the movement symbols with section-sized values, and align the footer seam with the preset grid. Give the shortest display a little more separation and taller exits while retaining equal preset space. Keep the balanced square, round and landscape rail layouts unchanged. The unpictured 180–240 px variant retains inline controls to protect its minimum height. Larger resolutions and the unpictured variant need rendered verification. The portrait title lacks a symbol, which cannot be added through presentation fields.

### Historical comparison or proposal — astra-screen-design.html #jog-increment-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#jog-increment-0-5). Historic evidence; reconcile actual current revision before acting.

Make the millimetres the landmark: Layout changes · gap, height Choosing a jog increment depends on distinguishing decimal places immediately. Enlarge the four values on the narrow portrait display, where tall tiles currently contain tiny labels, and strengthen the title and exit row. On large panels, explicitly stack and center the movement symbols with section-sized values, and align the footer seam with the preset grid. Give the shortest display a little more separation and taller exits while retaining equal preset space. Keep the balanced square, round and landscape rail layouts unchanged. The unpictured 180–240 px variant retains inline controls to protect its minimum height. Larger resolutions and the unpictured variant need rendered verification. The portrait title lacks a symbol, which cannot be added through presentation fields.

### Historical comparison or proposal — screen-layout-trials.html #saved17
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved17). Historic evidence; reconcile actual current revision before acting.

Jog increment: Every tile had the same symbol. Larger distances make the four increments easier to distinguish.

### Existing Markdown review (recorded at earlier revision) — jog-increment.md
Source: [jog-increment.md](../../../docs/research/screen-reviews/smoothie-glcd/jog-increment.md). Historic evidence; reconcile actual current revision before acting.

# Jog increment Historical round browser first frame at 360×360 with the synthetic profile (JPEG `3276a61baa5b6583f1dfb8b4e1d5d8ff84091d69d0bd49634cedbb9a7e9af962`). The historical title reads Jog…. The first three increment targets are readable and separated. The fourth needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4c2c04e0db1e86ef0615d995f0beea03355d82194ac1e8bdfb78369fe1f14ee6` for smoothie-glcd. All four step sizes and both fixed footer actions fit. The first hint sits at the far right and clears the label. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `d3dbd0c65c9fc7d03f9f8eb44b128982655a303f92a8fa9cd1b329f1ef189e35` for smoothie-glcd. All four jog increments and both footer actions fit. The first key hint sits at the far right of its row. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
