# Tools and coordinates — screen design history

**Source:** [machine-settings.yaml](machine-settings.yaml) · ID `universal-large-machine-settings` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `a7995c27237e076ea30f0253fde0ee015612bcc4495d15bdd6f613faac628109` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu for machine setup (configuration readback, tools, work coordinates).

- Root kind: `container`.
- Component/node kinds in current source: `container` (24), `navigate` (20), `button` (15), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Tools and coordinates`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Detected hardware`, `Open machine configuration readback`, `Tool selection`, `Work system`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [Tools and coordinates] Tools and coordinates

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `discovery.yaml`, `tools.yaml`, `work-offset.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [settings.md](settings.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1091/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+16/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1700/−404).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+41/−1442).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+114/−64).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+7/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+88/−25).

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

Catalogue case 328. At 800×480 the three centered destinations are already clear and equally prominent. The 360 version also shows all three, although Detected hardware is visibly smaller than Tool selection and Work system. At 640×172 the first destination fits and the second begins at the viewport edge. At 256×144 a two-line title and the workspace block leave no useful setup link in view. These are three distinct destinations, not expandable settings groups or selection alternatives. Proposal 1: panel · accept | n23–n25 | Keep the centered single column on spacious roots. For any supported short landscape root use a plain row panel with wrap, small gaps, equal grow and usable minimum widths; try three peers across, falling back to two plus a centered third. Refit all three text roles together including Detected hardware, preserving icons and push targets. | Shows more setup routes immediately without flattening them into an icon strip. Longer translations may require another row. Proposal 2: scroll_area · revise | Tools and coordinates | Retain the complete title wherever it fits and use a concise task-specific alternative such as Tools / coordinates only where necessary. For retained constrained layouts use one labeled vertical scroll_area with nonshrinking button rows, no redundant fade over the final row and fixed exits. Place setup links before ancillary workspace facts. | The compact short_text Tools loses the coordinate-system purpose. The existing round view and wide column do not need a new scrolling wrapper. Checks/uncertainties: Compare the present single column with equal measured short-bar peers and a two-plus-one fallback; preserve common page-wide button roles and sufficient padding for the longest translation, physical hints and icons. | Inspect exact pushes from n23 to discovery.yaml, n24 to tools.yaml and n25 to work-offset.yaml. Ensure Work system does not select a frame automatically, and Detect hardware does not issue a query on navigation. | Test touch, wheel, keyboard, encoder, joystick and two-button reach to Work system, return through Settings, focus restoration, rotation and resize. | Check 800×600 and 1024×600 boundaries, a genuinely larger rectangular workspace and the supported alternative family before treating small previews as production defects. | The machine-settings historical accordion, fieldset, section and panel comparisons do not establish a need for disclosure here. An accordion would add a header press to each simple route; the supplied idle images do not show capability or root-selection changes.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/machine-settings.yaml 5 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/machine-settings.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/machine-settings.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/machine-settings.yaml 9 0.0 x 23.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/machine-settings.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #machine-settings-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#machine-settings-2-1). Historic evidence; reconcile actual current revision before acting.

Three clear destinations and a compact live readout: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Machine setup is a choice between three peer destinations. Center their icons and labels together on roomy tiles, retaining inline labels on short displays and the existing Back and Stop positions. Give the narrow portrait tiles stacked icons to use their substantial vertical space. On Universal Large, center the state and place Progress beside its percentage value, recovering rail space for navigation while keeping the job filename on its own line. Preserve the compact 144p list, round layouts and unpictured short rectangular layout where horizontal clearance is uncertain. The narrow portrait title lacks a symbol and the smallest round title is generic, both outside the permitted edits. Verify unpictured roots, long state values, physical key hints and rail continuity across destinations with companion frames. Review Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum. No runtime or additional size verification was available.

### Existing Markdown review (recorded at earlier revision) — machine-settings.md
Source: [machine-settings.md](../../../docs/research/screen-reviews/universal-large/machine-settings.md). Historic evidence; reconcile actual current revision before acting.

# Machine settings Historical round browser first frame at 360×360 with the synthetic profile (JPEG `45cfa5d1a141eba9f4b7c84de4083918140266267f4fce631152f666e7c1c9d2`). The heading truncates. Read installed configuration, Tool selection and Work coordinates fit with a partly visible disabled configuration write action below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The historical sidebar layout clips the advisory immediately after “reviewed maintenance”. No control was activated. [Related current console reproduction](console.md#rebuilt-desktop-reproduction). JPEG SHA-256 `5a02e829aeb268f5120fe8c194d668018ce0f67e1cbf9aaeb1543c8ee4f42d8e`. ## Matched rebuilt desktop replay The same disconnected 1280×720 browser replay grows the 990 px advisory from 22.40625 to 44.796875 px. Its complete second line is visible. The footer and sidebar remain in place. No control was activated. [Shared repair and build provenance](console.md#verified-desktop-console-repair). Before PNG SHA-256 `5f781cf2bfccf63a04312cd3201f3eada280f4f44f3b2a21833a0ea3e2569d92`. After PNG SHA-256 `0ce29ba75b4296bc1a77924caeb7b7018c3d52fc74d9139013ce86b2cdb89b7b`. ## Historical compact controls batch 8 256×144 engine viewport, 384×216 retained image, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/machine-settings.md#historical-compact-controls-batch-8). No control was activated. JPEG SHA-256 `8ff04e19a00c975d7c030e41a9d5bd7561d318737bc5f272e0b3ff856afd14b1`.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
