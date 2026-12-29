# Milling preparation — screen design history

**Source:** [milling-preflight.yaml](milling-preflight.yaml) · ID `universal-small-milling-preflight` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `eab09f5f277799fa4b2b8240d68d9ff7783c68c29833eecc5e8c2bf970321e37` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Preparation menu for a milling or routing job, covering homing, origin, tool and file choice.

- Root kind: `container`.
- Component/node kinds in current source: `button` (42), `navigate` (35), `container` (32), `text` (14), `back` (7), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Milling preparation`, `Machine type not detected`, `Detect machine`, `Reference`, `Select work system`, `Choose file`, `Choose file and return`, `Back`, `Stop`, `Mill prep`, `Milling prep`, `Work system`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Milling preparation
- Machine dashboard > [Tasks] Choose operation > [Milling / routing] Milling preparation
- Machine dashboard > [Settings] Settings and information > [All tasks] All tasks > [Preparation library] Milling preparation

Outgoing authored navigation targets (sample): `discovery.yaml`, `homing.yaml`, `work-offset.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [home.md](home.md), [operation-center.md](operation-center.md), [preflight-center.md](preflight-center.md), [prepare.md](prepare.md), [workspace-guide.md](workspace-guide.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1530/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2569/−666).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+202/−2158).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+27/−21).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+19/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+310/−35).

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

Catalogue case 421. The 800×480 menu already has three balanced centered actions with ample edge clearance. The 360 version fits a two-line title and three stacked-symbol controls inside the chords. All three inline choices fit 256×144, though Reference appears smaller; 640×172 combines a centered Reference with left-aligned Work system and Choose file. This is a navigation hub, not a checklist. The source does not expose a direct tool or stock action despite the descriptive note, nor evidence for an ordered wizard. The recorded cnc session/epoch visit is not a homing or setup confirmation. Proposal 1: alert · accept | prepare-machine-unknown / prepare-detect | In the non-ready branch use a nonclosable small warning alert with concise machine-type text and action_text Detect machine. Wire action to the existing discovery.yaml push; use the original separate button if measured alert action fit fails. Preserve other route guards and the task title. | Connects the reason and correction without making detection look like successful preparation. Proposal 2: panel · accept | Reference, n7, n8 | Normalize the three actions in a stretched plain panel. Keep the readable large and round arrangements. On 640 center all groups, use equal upper cells and a centered lower Choose file; test three equal columns if the longest caption fits. Refit micro Reference with its peers, retaining distinct symbols. | Balances equivalent navigation targets without replacing them with a gated sequence. Proposal 3: scroll_area · accept | Milling preparation body | Where the non-ready condition overflows, use one continuous vertical viewport for the alert and destinations, with external fixed exits. Return focus to the calling branch after detection. | Prevents the profile correction from squeezing the file picker below usable target size. Checks/uncertainties: Compare ready, unknown, loading and error profiles from the dashboard, operation chooser and preparation library. Keep prepare-machine-unknown and prepare-detect eligibility identical. The alert action belongs under its text in the actual expansion; require usable measured bounds or retain the separate detection button. | Use a plain filling panel with equal actual button growth, not just a growing parent. At 640 compare three measured columns to the current two-plus-one layout with full Select work system accessible wording. Preserve existing good 800 and round geometry unless a comparison demonstrates improvement. | At 256 and 360 test increased text, hardware hints and physical focus reveal through the nonready branch. Keep one vertical scroll owner if necessary and avoid a fade covering Choose file. Check touch, mouse wheel, keyboard, rotary, directional and two-button access. | Verify Reference pushes homing.yaml, work-system selection pushes work-offset.yaml and file choice pushes jobs.yaml with file_mode pick. Detect machine only pushes discovery.yaml. Check Back on each return, unchanged Stop route and the cnc:session_id:connection_epoch viewed token. No request should be generated by menu navigation. | Only the ready-looking three-link presentation is rendered. Exact nonready status vocabulary, parent visibility, device-specific font fit, availability of tool configuration and whether stock.yaml should be reachable are unresolved. The existing menu cannot establish physical preparation or machine authorization.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/milling-preflight.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/milling-preflight.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/milling-preflight.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/milling-preflight.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #milling-preflight-2-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#milling-preflight-2-0). Historic evidence; reconcile actual current revision before acting.

Give the coordinate step room to breathe: Stop · 174 × 28 → 171 × 36 px Milling preparation is a three-way choice between referencing, setting work coordinates and selecting a program. Keep Back and Stop immediately accessible. On the narrow portrait bar, stack the icons and use smaller labels to address the visibly truncated coordinate name. On the landscape bar, center the three action groups within their existing rows while retaining the exit rail. Give the shortest panel a clearer title gap and taller exits. Add separation on the compact square and unpictured compact round layouts. On Universal Large, center the machine state and pair Progress with its reading horizontally to reclaim space for navigation. Preserve the clean standard panels and full-size round layout. The narrow label fit, unpictured roots and larger resolutions need rendered verification. Check the missing title symbols on narrow portrait and compact round, physical hint overlap on round Stop, and rail continuity with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No wording, bindings, routes or safety behavior changed.

### Historical comparison or proposal — screen-layout-trials.html #saved22
Source: [screen-layout-trials.html](../../../docs/research/screen-layout-trials.html#saved22). Historic evidence; reconcile actual current revision before acting.

Milling preparation: Short labels were stranded in tall rows. Center each icon and name together.

### Existing Markdown review (recorded at earlier revision) — milling-preflight.md
Source: [milling-preflight.md](../../../docs/research/screen-reviews/universal-small/milling-preflight.md). Historic evidence; reconcile actual current revision before acting.

# Milling preflight Source is `examples/interface-sets/universal-small/milling-preflight.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `a39b81b7290e0d7530dbd191e15ca9cc2ab78193dff97622bd4b32f02c023514`). The historical title truncates. Setup, Workholding and Reference fit. Coordinates reaches the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `a165684f56e25fe856abf4311c134100689a7d0934632ce8a80482e7cc368134` for universal-small. All three preparation checks and four links fit above the fixed footer. The body takes the full width. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `54d38b58dcdd50b18d25452df019929cb77876ded0d5e7f0eb463dc538a46284` for universal-small. The historical title repeats. The introduction and first preparation check fit. Later checks continue below the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
