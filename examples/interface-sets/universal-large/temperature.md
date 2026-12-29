# Temperature controls — screen design history

**Source:** [temperature.yaml](temperature.yaml) · ID `universal-large-temperature` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `28fc63570cca0d297bbc31ee40155e548e4658492cc9b43abeace3514155fdcb` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Temperature controls hub, leading to hotend and bed presets.

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `navigate` (20), `button` (15), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Temperature controls`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Hotend`, `Heated bed`, `Heaters`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Print preparation > [Temperatures] Temperature controls
- Universal workspace > [Job] Job > [Review before start] Review job > [Thermal controls] Temperature controls
- Universal workspace > [Job] Job > [Tune] Tune job > [Temperatures] Temperature controls

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `heater-presets.yaml`, `heaters.yaml`, `stop.yaml`.

Direct incoming source references (5, not a reachability claim): [job-review.md](job-review.md), [observation-center.md](observation-center.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md), [tune.md](tune.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1393/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+24/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2787/−568).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+546/−3236).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+105/−15).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+115/−65).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+6/−2).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+265/−19).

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

Catalogue case 362. The 800×480 Hotend 24 → 0 °C and Heated bed 22 → 0 °C buttons are balanced, centered and recognizable; the 360 circle also keeps both complete with icons above captions. At 640×172 only the first heater is fully visible with a second row edge. The 256×144 fallback shows workspace facts instead of heater choices. The supplied zeros are simulated reported targets, not absent readings. This hub navigates; it does not set heat. Proposal 1: temperature_view · revise | n22 | Keep the current full-button presentation on the successful circle and compact roots. On wide layouts compare a passive custom-source view with a separate clearly labeled preset button only if it improves recognition without duplicating the values. Gate each view on the matching mapped, known non-null Celsius sample and exact representability; bind target from machine.targets for the same ID only when independently valid. Use separate decoded show_target branches and explicit fallback text for stale/missing data. Supply a11y labels and retain the original heater arguments. | A separate temperature_view would duplicate the already legible combined labels and shrink the clickable area if simply added. It has fixed labels, a maximum of two decimals, and its slash target is not independently qualified as a reported target. Proposal 2: stack · accept | n23 | Use equal-growth heater groups with a small gap, vertically arranged on circles and side by side on short wide rectangles where measured labels fit. Keep icons and labels together; do not split conditional alternatives into simultaneous routes. | Can expose both choices on the 640 bar without weakening the already effective round layout. Proposal 3: empty_state · accept | heaters_link | Show a centered small Temperature unavailable state only when the final n22, n23 and heaters_link conditions all fail. Distinguish reading configuration, configuration error and no mapped heater when supported by profile status. Do not infer failure from a missing temperature alone. | Explains a genuinely empty hub while preserving valid preset routes with missing readings. Proposal 4: scroll_area · accept | n22 | In constrained roots allocate the first continuous viewport to heater choices before secondary workspace information, with fixed Back, Home and Stop. Use the short Temperature title where necessary and reveal complete focused destinations. | Restores a useful first action on micro layouts without pagination. Checks/uncertainties: Check all combinations of extruder and heated_bed, including absent mappings, zero readings and targets, faulty units, stale measurements and targets, and independently varying device counts. The greater-than-one hotend or heater condition must expose heaters_link instead of the single-device buttons. | For the 640 bar compare equal-width side-by-side choices including the longest translated labels and key hints. Check pinned 32/65-pixel Heaters link, safe chords and focus reveal on overflow. Keep Stop, Back and Home distinct. | Trace all three callers and the one-link multi-heater branch; bypass only verified navigation-only detours while preserving return history and heater context. Check no output request on touch or physical activation. | Confirm family selection at 800×600, 1024×600 and larger sizes before treating small previews as supported. | No multi-device or unavailable capture, complete parent predicates or historical sample series are supplied. The gauge, range_slider, line_chart, sparkline and temperature_graph proposals for heater/temperature pages lack a verified range or history here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/temperature.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/temperature.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/temperature.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/temperature.yaml 7 0.0 x 72.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/temperature.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-05
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-05). Historic evidence; reconcile actual current revision before acting.

Temperature controls: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #temperature-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#temperature-3-1). Historic evidence; reconcile actual current revision before acting.

Make Heaters a deliberate destination: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the heater icon and label together on the oversized navigation surfaces. Let Hotend and Heated bed share available space equally with Heaters when configured, removing the height caps that favor the generic destination. Preserve inline controls on short displays, the existing action rails, scrolling and exits. Center the large interface’s state value and bring Progress and its percentage together. The supplied renders show only Heaters, so request populated device and alarm frames to verify coverage, readings, refresh and preset limits. Review whether the single-link page can be bypassed safely with one-step Back to its meaningful parent. Check rail continuity with companion destination frames and Universal Large eligibility against the requested above-800 × 600 threshold. Unpictured roots and populated states remain visually unverified.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Temperature controls: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — temperature.md
Source: [temperature.md](../../../docs/research/screen-reviews/universal-large/temperature.md). Historic evidence; reconcile actual current revision before acting.

# Temperature Historical round browser first frame at 360×360 with the synthetic profile (JPEG `408493100a2c04e1df5b7e3c48fd98731ca8b48f67789284dcb426667fe2ce73`). The heading ellipsizes, but Hotend and Heated bed are both fully visible with the simulated thermal fixture. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `6a757803bd1e90ea518e954b730c22dd43f4f6f76427cbd9aeb794eab17b17d2` for universal-large. Both temperature links fit above the fixed footer. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `5042ee41ab631b97209cc1e57765d1a1c61527c6647fe6b593577171af869347` for universal-large. Both temperature destinations fit above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
