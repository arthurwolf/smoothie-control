# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `universal-large-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `355940f18a26fa2112f93aac5d4c2fb50540d1246d06717aa2371f679f3d3ad4` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (41), `button` (36), `container` (29), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Installed peripherals`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Precision output controls`, `Hotend`, `Heated bed`, `Cooling fan`, `Spindle`, `Spindles`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `output-editors.yaml`, `heater-presets.yaml`, `fan.yaml`, `spindle.yaml`, `spindles.yaml`, `probe.yaml`, `laser-setup.yaml`, `pen.yaml`, `turning.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [extensions.md](extensions.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1487/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+24/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3141/−614).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+210/−2711).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+125/−41).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+129/−78).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+82/−19).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 344. The 800×480 pane shows Precision output controls, Hotend, Heated bed, Cooling fan and Spindle with later destinations below the fold. The 360 grid compresses the first long caption and other labels into very small type, with unmatched row widths and a full-width Spindle. The 640×172 bar fits Precision output controls and Hotend; 256×144 shows the rail instead. The task is choosing an installed-device workflow, not editing it here. The singular/plural spindle branches differ from the simpler heater and fan links and must not be generalized without checking device identity. Proposal 1: panel · accept | n22–n31 / spindles_link | Use a plain row panel with wrap, small gap and padding. Give Precision output controls a full-width leading row on round; put fitting short peers in equal grow-one, basis-zero cells with measured minima. Keep Spindle and Spindles alternatives in the same logical position. Use distinct bed and hotend destination icons and page-fit all peers including offscreen ones. Preserve both heater arguments and every existing push. | Recovers readable round labels and more landscape destinations without introducing an intermediate picker. Proposal 2: scroll_area · accept | Installed peripherals | Give the filtered body one vertical window, with retained logical focus and a visible overflow cue; do not nest vertical scrolling. Keep Back/Home/Stop outside. Put task links first on constrained fallback layouts. | Maintains access to Probe, Laser controls, Pen / media and Turning setup even when lower rows overflow. Proposal 3: label · revise | Precision output controls | Compute the no-device condition from the final visibility of n23–n31 and spindles_link, including both spindle alternatives. Bind a short foreground label to waiting/error/no reported peripherals, only when warranted. Keep n22 independently reachable and bypass a sole link only at an originating action if its destination, state and Back semantics are proven equivalent. | The settings editor link is unconditional and can be the only useful destination, while spindles_link depends on count even when the spindle profile flag is false. A message based solely on profile Boolean flags would be wrong. Checks/uncertainties: Test all device classes independently, mixed profiles, spindle counts 0, 1, 2 and 16, inconsistent flags and late detection. Verify exactly one spindle route where intended and no orphan conditional cells. | Inspect the two heater arguments, fan default identity, spindle versus spindles, Probe, Laser controls, Pen/media, Turning setup and Mapped output controls routes. No output or job request from this menu. | Compare the round full-width leading row with the original tiny text, enforce measured minima on all remaining peers, and check translated captions, keyboard badges and visible action boundaries. | Test continuous touch/wheel scrolling, keyboard/encoder/joystick/two-button focus to the last visible destination, Back restoration, resize and family-selection boundary. | Only a populated hybrid is shown. Multi-fan and multi-heater navigation behavior at the downstream default targets is not proven. Historical color_picker and toggle_button proposals require an actual color or latched-output control, neither of which is present here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/peripherals.yaml 11 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/peripherals.yaml 11 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/peripherals.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/peripherals.yaml 15 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/peripherals.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-47
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-47). Historic evidence; reconcile actual current revision before acting.

Installed peripherals: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #peripherals-7-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#peripherals-7-1). Historic evidence; reconcile actual current revision before acting.

Give the longest destination the room it needs: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The immediate task is choosing an installed device while keeping Back and Stop accessible. Precision output controls is repeatedly clipped, especially on square displays and short landscape bars. Give it a larger share of its row, keep its icon inline and use smaller lettering where necessary. On narrow portrait displays, turn paired rows into full-width lists so device names remain distinguishable and the enormous gaps between rows disappear. Match button height limits to their rows on larger panels. Compact the Universal Large status column with inline State and Progress readouts while retaining the job filename and independent scrolling. Leave the readable round lists unchanged. The portrait title lacks a symbol, which needs a structural change. Verify conditional Spindles visibility, populated device coverage, focus reveal, rail continuity between destinations and unpictured sizes after rendering. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. These presentation changes cannot enforce that policy or establish runtime behavior.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Installed peripherals: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/universal-large/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# Installed peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2038de49a076eabc8f1aac2825843f0e62207226c5ad1d77aa2ea2b27edb24ef`). The heading truncates. Precision output controls, Hotend and Heated bed fit. The next link meets the historical scroll marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4f1cee318f8a90991bac3417c15ab3d51c638f67388f93e280e1f3a458c39c60` for universal-large. Nine peripheral links fit alongside the status sidebar. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `41617e2aa865b0c43bc83975686bc82478113ea582fdf382491d821f58e3cf0f` for universal-large. Four links fit. Spindle starts at the lower scroll edge while Back and Stop remain visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
