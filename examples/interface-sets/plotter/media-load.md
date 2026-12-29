# Align media — screen design history

**Source:** [media-load.yaml](media-load.yaml) · ID `plotter-media-load` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5d503713f5831d6e50397a1d6e750726e424da41526a20a28608c23c6572747b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Position the plotter media and set its origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (32), `container` (32), `text` (32), `navigate` (24), `back` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Align media`, `Manual alignment · no crop-mark sensor control`, `Drawing coordinates unavailable`, `Registration not configured`, `Motion`, `Work origin`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Plot workflow > [Prepare] Drawing preparation > [Media] Align media
- Plot workflow > [Files] Files > [Review] Review job > [Media setup] Media setup > [Align media] Align media

Outgoing authored navigation targets (sample): `shared/machine-v1/common/motion.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [drawing-preflight.md](drawing-preflight.md), [media.md](media.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+606/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1347/−163).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+50/−326).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+55/−45).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+703/−211).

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

Catalogue case 225. Align media spends three conspicuous lines on Manual alignment · no crop-mark sensor control, Work system unavailable and Registration not configured. At 800×480 both Motion and Work origin are large; the 360 circle has spare space beneath them. At 256×144 both barely fit after wrapping, while the 640×172 bar shows only Motion initially. The decision is whether to inspect or change drawing coordinates through the existing routes, not to run automatic registration. Proposal 1: label · revise | n6 / n12 | Keep only an immediate, verified state such as Manual alignment · registration not configured, or separate Manual alignment and Registration not configured if those represent distinct current facts. Use wrapping primitive foreground text where necessary. Place the active work frame and coordinates ahead of this state. Do not claim a measured crop-mark condition or expose a detection control. | A statement explaining what the interface does not control is obsolete instructional copy. label also has no exposed wrapping field; the original two text statements are static rather than sensor observations. Proposal 2: key_value · accept | n7 | Show the validated active G-code frame first; beneath it provide inline mono X and Y pairs using existing configured work_axes mappings and reported units. If the frame is invalid show Work system unavailable once; distinguish stale or missing mapped positions individually and omit unconfigured axes. | Keeps the exact drawing coordinates readable and avoids conflating a missing frame with a missing axis. Proposal 3: stack · accept | n9 / n10 | Use two equal grow-one, basis-zero action peers with a visible gap on 800 and 640, centered icon-caption groups; keep full-width rows on the circle and 144p if necessary. Preserve existing shared motion.yaml and work-offset.yaml pushes. | Makes both alignment exits visible on the short bar without embedding direct motion controls. Proposal 4: scroll_area · accept | Work origin | Where measured content genuinely exceeds the body, retain one continuous vertical viewport with a clear cue and physical focus reveal. Keep Back/Home/Stop fixed; center only fitting content. | Provides fallback for long values without losing access to origin or creating pages. Checks/uncertainties: Use known integral work offsets 1–9, stale/missing/malformed values, remapped X/Y, known zero, missing units and large signed observations. Omit truly absent axes; never silently substitute machine.axes or assume mm. | Compare complete useful content at 800, 640, 360 and 256 including long translations, physical hints and both themes. Check that the two bar actions remain separated after rail reservation. | Simulate Motion pushing shared/machine-v1/common/motion.yaml and Work origin pushing shared/machine-v1/motion/work-offset.yaml. Neither activation requests alignment, jog or origin changes. | Return from Drawing preparation and Media setup within Review; check fresh observations, focus and scroll retention using touch, wheel, joystick, rotary and buttons. | The supplied sample does not establish whether a registration capability exists on other profiles, or whether the two static limitation statements are current. No observed media geometry, crop-mark data or registration sensor is supplied for a heatmap, chart or moving schematic.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape plotter/media-load.yaml 2 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/media-load.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/media-load.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/media-load.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s14
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s14). Historic evidence; reconcile actual current revision before acting.

Media: A sheet identifies the media task. The message names registration as the missing configuration, separate from motion and origin.

### Existing Markdown review (recorded at earlier revision) — media-load.md
Source: [media-load.md](../../../docs/research/screen-reviews/plotter/media-load.md). Historic evidence; reconcile actual current revision before acting.

# Media load Historical browser capture from the [supplementary interface corpus](../inventory/six-families-browser.md). Round browser initial frame at 360×360 (JPEG `85dc0e9d907d149b906bc28e6ed76d9db0d1e7980677a4f87af89c3e863cb99d`). The heading is shortened. All four instruction steps fit, and Move carriage, Set origin, Back and Stop are visible. This capture predates the shared title and scroll-indicator repairs. ## Historical compact browser followup 256×144 engine viewport, retained 384×216 preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../universal-small/media-load.md#historical-compact-browser-followup). No control was activated. JPEG SHA-256 `6c83a97e12521bcff85fe102ceeb4f4c03e474c4f2ef61644f03bb0040cad0cc`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `3001b097c1bddc2a2c966e1252ee80de677134ad5fb4ba3fd9b19f9888fbc0fe` for plotter. The four-step instruction, two manual links, unavailable automatic alignment row and capability explanation fit. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 R12 R12-B11
Actual synthetic static review at 480×800: Portrait Align media screen clearly distinguishes manual alignment, unavailable work system and registration not configured. Two compact action rows leave most of the screen unused, but no action is clipped. Check whether a real alignment explanation or status-card would aid the operator; avoid adding fictional machine values. See docs/research/shift-notes.html#ref-R12-B11.

### 2026-12-25 · astra-224-1 R12 matched visual evidence
Concise text improves tiny and round fits and preserves unavailable/unconfigured status. It also removes explicit no-sensor language, and work-frame ordering was not changed. Require capability-specific semantic review and actual scrolling before approval. See docs/research/astra-visual-pilot-2026-12-24.html#astra-224-1-r12; exact before/draft YAML and pair ledger retained. No source change.

### 2026-12-25 · R13 R13-S6 actual operator navigation
Read-only synthetic plotter, panel-portrait; staged YAML SHA-256 5d503713f5831d6e50397a1d6e750726e424da41526a20a28608c23c6572747b. R13-S6-F3: Align media states manual alignment, unavailable work system and registration not configured.; R13-S6-F5: Back selects Work origin in Align media.. See docs/research/shift-notes.html#ref-R13-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R17 astra-224-3: isolated comparison
Put the two existing route actions side by side on large and bar roots, equal width, with a common row and unchanged order; keep round column unchanged. 3/3 matching static pairs. Intentional unchanged circle: both navigation buttons and all three status lines fit already. Both Motion and Work origin are now visible simultaneously where Work origin was below the scroll fold. However the shared row background hides the boundary between the two actions; refine transparent wrapper before considering approval. Both action captions fit one row; the shared surface makes them look like one big control and unused space remains below. Keep separate outlines. No production change or workflow approval. Baseline `5d503713f5831d6e50397a1d6e750726e424da41526a20a28608c23c6572747b`; draft `8d341ff2ff58b56d8805c08c9388b802ce846779c0efd4142e8e2c7f51d21d9e`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-224-3).

### 2026-12-25 R18 astra-224-3: separate media controls and read-only actual UI proof
R17 merged-looking wrapper replaced with transparent surface plus 12 logical-pixel gap. Both routes now visible without scrolling; original Work origin required scroll/focus reveal. The gap separates the controls and Cross focus/return works. Two visibly distinct equal-width tiles with readable icon/caption, all status text retained. The original already showed both routes; the new layout leaves more spare height. Cross focus/return works. Both before/after on 640×172 and 800×480 completed actual UI Cross traversal (Down/Up vs Right/Left), Enter on n10/n9, Work origin and Motion, Back restored exact n10/n9, and returned Home, with read-only isolated plotter fixture. No commands other than approved observations; no production changes, physical proof or full locale/input approval. Baseline `5d503713f5831d6e50397a1d6e750726e424da41526a20a28608c23c6572747b`; draft `a485fb2f7e0fad0a2e4444a1468b0d370469543f44faccf5854efd672e53b8cf`. [Paired screenshots, videos and logs](../../../docs/research/astra-visual-pilot-2026-12-24.html#r18-astra-224-3).

### 2026-12-25 · R21 R21-S2 actual operator navigation
Synthetic read-only browser preview plotter, panel-landscape; staged YAML SHA-256 5d503713f5831d6e50397a1d6e750726e424da41526a20a28608c23c6572747b. R21-S2-F3: Align media: manual, G55 10/20, registration not configured.; R21-S2-F4: Confirmed G55 media context.; R21-S2-F7: Back to Align media.. See docs/research/shift-notes.html#ref-R21-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R21 R21-S13 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 5d503713f5831d6e50397a1d6e750726e424da41526a20a28608c23c6572747b. R21-S13-F3: Alignment limits visible; unknown work system.; R21-S13-F4: Unknown modal and limitations verified.. See docs/research/shift-notes.html#ref-R21-S13, exact trace and actual capture. No production change or physical qualification.
