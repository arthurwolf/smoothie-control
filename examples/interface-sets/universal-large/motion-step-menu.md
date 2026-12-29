# Positioning — screen design history

**Source:** [motion-step-menu.yaml](motion-step-menu.yaml) · ID `universal-large-motion-step-menu` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b637239f5f5300b5a5c20ccae1b704241260b391643500f11fb6b275f2798846` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which axis to move in fine or travel steps (mode chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `container` (22), `navigate` (18), `button` (16), `text` (12), `menu_link` (4), `back` (2), `divider` (2), `icon` (2), `progress` (1), `time_remaining` (1).
- Current visible labels from authored roots (sample, not a render): `Positioning`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `0.01 mm per step`, `No axes reported`, `Back`, `Stop`.
- Addressable binding references (sample): `(parameters.mode == "fine") ? ("Fine motion") : ("Coarse motion")`, `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(parameters.mode == "fine") ? ("0.01 mm per step") : ("1 mm per step")`.
- Current variant roots: 1 selector records, including: `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Motion] Manual movement > [Fine · 0.01 mm] Positioning

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `move-axis.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [motion.md](motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+1565/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3689/−671).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+57/−3592).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+184/−18).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+110/−187).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+17/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+45/−9).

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

Catalogue case 332. The supplied fine-mode 800×480 and 360 layouts show a strong 0.01 mm per step label and four equally sized X/Y/Z/A destinations. That message is ambiguous when A is rotary. At 640×172 the title and increment occupy most of the task region and only button fragments remain. At 256×144 even the increment is displaced by generic metadata. Each destination pushes move-axis.yaml with a logical axis and mode; choosing an axis is not a jog or a change to the session exact-distance preset. Proposal 1: label · revise | n22 | Retain centered primitive increment text or a measured centered heading. Validate mode as fine/coarse before assigning 0.01 or 1 mm. Qualify the increment as Linear where linear and degree destinations coexist, identify rotary destinations explicitly, and omit a millimeter increment when only rotary routes are present. Unknown mode or unresolved units must not create an implied coarse move. | The label component cannot directly center or wrap its inner text, and the existing fine/else expression treats every invalid mode as coarse. A rotary-only screen must not display a misleading linear increment. Proposal 2: panel · accept | n24–n29 | Use a plain wrapping panel with equal growing peers and small gaps. Keep the effective wide and round two-column layout; use enough columns on short bars for complete single-letter buttons. Only visible children contribute height. Preserve each current mapping, Y/A lathe filter and axis/mode push argument. | Makes the first actionable row visible without replacing conditional links with a static selector. Proposal 3: empty_state · accept | n30 | Replace only the existing no-visible-axes text with a small centered No axes reported empty_state using exactly n30's final predicate. Retain the mode title; omit speculative recovery actions. | Makes intentional absence distinguishable from an empty grid. Proposal 4: scroll_area · accept | Fine motion | Wrap overflow axis rows in one vertical fill viewport with fixed exits; keep the increment visible where practical. In compact eligible roots prioritize the axis grid over workspace metadata. | Allows all six axes to remain accessible without paging or shrinking targets. Checks/uncertainties: Test each axis independently and in zero, one, four and six-axis profiles, including configured IDs differing from logical letters. Preserve the exact Y and A pure-lathe filters without applying them to B/C indiscriminately. | Inspect both modes and all destination arguments, and verify the downstream direct action or rotary route agrees with the displayed unit. Confirm no jog request occurs when choosing a destination. | Check the compact 23/34 px pins, focused versus selected appearance, first complete bar row, touch, wheel, encoder, joystick and two-button access to C; return with the same mode and scroll. | Verify no-axis empty state and late configuration transitions. Evaluate bypass only if the increment and mode context remain intact at the destination; audit large-family eligibility separately. | Only fine mode and four axes are rendered. A button_group cannot reproduce conditional visibility through its literal items, while stepper_input would edit a number rather than choose a destination; neither historical proposal is a functional substitute.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/motion-step-menu.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/motion-step-menu.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/motion-step-menu.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/motion-step-menu.yaml 11 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/motion-step-menu.yaml 6 52.9 x 5.4

### Historical comparison or proposal — panel-changes.html #sample-14
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-14). Historic evidence; reconcile actual current revision before acting.

Positioning: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #motion-step-menu-4-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#motion-step-menu-4-0). Historic evidence; reconcile actual current revision before acting.

Center the step, enlarge the axis choices: Now fully in view — Settings, Settings · Fixed workspace rail Make the step distance a shared heading over equally weighted axis tiles. Center the inline icon and axis letter together, leaving physical key hints at the edge. Raise both grid and row height limits so two visible rows can use more of the empty space, particularly on portrait bars and the large interface. Keep growth bounded on very tall displays, preserve scrolling and fixed exits, and retain the compact round layout's conservative heights. Put Progress and its reading on one line in the large sidebar. The unpictured short and compact round variants, six-axis and empty states, physical hint clearance and largest displays need render verification. Check Universal Large eligibility above 800 × 600 separately from the generator's 600 × 400 minimum, and compare companion destinations for sidebar movement.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Positioning: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../docs/research/screen-reviews/universal-large/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

# Fine motion default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2f650e28efe9d5dbb5d56181a285fad5965728da3032a4fc6a4eaaa201c52ac3`). The generic route opens Fine motion. The 0.01 increment explanation and X/Y/Z/A links fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact browser overview 256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/motion-step-menu.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `345d2e1719464230722ad2eb1fde8fb1ef78609a31cf4a953e4be7282ae1b068`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e74d4f6297722e62b1c740e3563cfc18345f12fe715da96391f859452ffa8b56` for universal-large. Fine positioning and its four axis links fit beside the status sidebar. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
