# Motion and coordinates — screen design history

**Source:** [coordinate-center.yaml](coordinate-center.yaml) · ID `smoothie-glcd-coordinate-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fc12331f946e7fa27e097a481efbec3fa98d11ec0b4bf19b6b9e3ef4586051d8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu grouping everything about positioning, such as jogging, homing, axis readings, work coordinates and Z offset.

- Root kind: `container`.
- Component/node kinds in current source: `button` (56), `navigate` (48), `container` (43), `back` (8), `text` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Motion and coordinates`, `Jog increment`, `Reference`, `Axis positions`, `Select work system`, `Home Z offset`, `Back`, `Stop`, `Work system`, `Motion`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 26}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_height": 320, "max_height": 479, "max_width": 479, "priority": 41}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 43}`.

Authored navigation examples:
- Watch > [Settings] Settings and information > [All tasks] All tasks > [Motion and coordinates] Motion and coordinates

Outgoing authored navigation targets (sample): `jog-increment.yaml`, `shared/machine-v1/common/homing.yaml`, `shared/machine-v1/motion/axis-info.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/z-offset-alt.yaml`, `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+666/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1860/−206).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+81/−230).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+37/−37).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+13/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+31/−22).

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

Catalogue case 270. The GLCD Motion and coordinates menu already has recognizable destination icons. The 800×480 2+2+1 grid makes Home Z offset wider than its peers; the 360 circle has five clear scan rows. At 256×144 Work syst… is genuinely truncated inside its narrow button while Axis positions has substantially more width. At 640×172 the existing 3+2 arrangement fits all five links between rails, though the icon-caption groups are small. Fix the compact allocation before changing other roots. Proposal 1: stack · accept | Axis positions / Work system | Use stretched row stacks with a small gap, equal grow 1 and basis 0 for the two 144p peers; fit the compact Work system caption in full. At 800×480 try the bar's ordered 3+2 arrangement with equal peers per row and centered icon-caption units; retain the round column. Refit all peer captions together, including the bar, without changing push targets. | Eliminates the truncated frame route and avoids singling out Z offset by width; the wide variant trades some width for balanced grouping. Proposal 2: heading · revise | Motion and coordinates | Keep existing title primitives on compact and rotated roots. Trial a centered foreground heading with the admitted motion icon only on a fitting top-title root where it improves measurable clearance or structural accessibility. Preserve the task name ahead of decoration. | The current heading already fits all four views, including the short Motion label and rotated bar. heading lacks short_text and rotation; a new heading row could consume space without correcting the clipped button. Checks/uncertainties: At 256×144 give the actual Axis positions and Work system peers equal growth and zero basis with sufficient label minima; n8 denotes different destinations across roots. Verify full Work system and icon with key hints, rather than merely reducing font size. | Compare the 800 3+2 trial with the current arrangement under long translations; retain the original if Select work system loses readability. Keep round list targets within both chords and assess the bar's spare space for common page-fitted type. | Verify the five exact pushes: local jog-increment.yaml, common/homing.yaml, motion/axis-info.yaml, motion/work-offset.yaml and common/z-offset-alt.yaml. Reference is navigation, not a Home command; Jog must not bypass the GLCD increment choice. | Check swipe or wheel if genuine overflow arises, directional/rotary/two-button traversal, touch edges, Back and resize from All tasks, and fixed Stop navigation. | No destination arrivals, alternate translations, physical measurements or interaction traces are provided. The existing five navigation choices do not support a jog picker, joystick, or immediate movement component on this menu.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/coordinate-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/coordinate-center.yaml 7 13.5 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/coordinate-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #coordinate-center-4-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#coordinate-center-4-0). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Now fully in view — Home Z offset Motion and coordinates is a destination picker. Keep Jog, Reference axes, Axis positions and the work coordinate selector easy to distinguish, with Home Z offset visible where configured and Back and Stop fixed. Tighten the five-action square lists so the last destination clears the footer. Release the portrait height caps that leave nearly half the narrow display empty. On 144p and short rectangular variants, give Work coordinate system more horizontal space than its shorter neighbour. Center the icon and label together on large grid tiles, including the full-width offset action. Keep the clean round layouts, four-action square and landscape action rails unchanged. In Universal Large, compact the action gaps and place Progress beside its reading while retaining independent scrolling. The narrow portrait label may still truncate, and the unequal micro-panel columns need confirmation with the actual font. Unpictured roots, conditional states, focus reveal, rail continuity between destinations and the largest resolutions remain unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No navigation, readings or bindings change.

### Existing Markdown review (recorded at earlier revision) — coordinate-center.md
Source: [coordinate-center.md](../../../docs/research/screen-reviews/smoothie-glcd/coordinate-center.md). Historic evidence; reconcile actual current revision before acting.

# Smoothie Glcd coordinate center ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/coordinate-center.md). SHA-256 `6e653421556344c91d131ae181d975aea3ce3300eeab8319020abd874a661d14`. Alternate states and interactions need separate evidence. ## Exact browser initial image match at 360×360 round This initial frame matches the JPEG bytes of an [inspected frame](../laser/coordinate-center.md). SHA-256 `3e2aa65d7d7b420acb7eaae4dc5e776edb6015000d3053cb212703cab2ebed25`. Alternate states and interactions need separate evidence. ## Historical desktop motion and operation review 1280×720 engine viewport, scaled browser overview, synthetic fixture. All five motion and coordinate destinations fit. No control was activated. JPEG SHA-256 `97658e36f3e22709e3c44c93c6673767d98fe35568191144b09009f48ee09c30`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B15
Actual synthetic static review at 640×172: Long-bar GLCD Motion makes good use of width with jog increment/reference/axis position on top and work system/home-Z offset below. Side rail Back/Home/Stop remains visible; captions are readable. Positive adaptive layout example. Test input traversal and Back in actual renderer. See docs/research/shift-notes.html#ref-R12-B15.
