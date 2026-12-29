# Detected hardware — screen design history

**Source:** [discovery.yaml](discovery.yaml) · ID `universal-large-discovery` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `c59962a255aef95d6def7622936f97ddfe7eefcf6567a5cc5d58f34cd9c6a6a8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Reads the controller's configuration and shows which machine types and peripherals were detected. The rest of the interface adapts to this.

- Root kind: `container`.
- Component/node kinds in current source: `text` (57), `container` (27), `navigate` (11), `button` (9), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `machine_request` (3), `query` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Detected hardware`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Reading machine profile`, `Read machine configuration`, `Printer detected`, `CNC detected`, `Laser detected`, `Plotter detected`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `text(machine.interface_profile.source ?? "No reading")`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Settings] Settings and information > [Detect machine] Detected hardware
- Universal workspace > [Prepare] Connection > [Detect] Detected hardware
- Universal workspace > [Tasks] Print preparation > [Detect machine] Detected hardware

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (17, not a reachability claim): [connection.md](connection.md), [diagnostics.md](diagnostics.md), [drawing-preflight.md](drawing-preflight.md), [fan.md](fan.md), [heater-presets.md](heater-presets.md), [laser-preflight.md](laser-preflight.md), [machine-settings.md](machine-settings.md), [milling-preflight.md](milling-preflight.md), [observation-center.md](observation-center.md), [output-setpoint.md](output-setpoint.md), [override-adjust.md](override-adjust.md), [override-overview.md](override-overview.md), [override-presets.md](override-presets.md), [prepare.md](prepare.md), [print-preflight.md](print-preflight.md), [settings.md](settings.md), [turning-preflight.md](turning-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+2723/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+40/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3968/−662).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+194/−4089).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+460/−155).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+592/−1317).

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

Catalogue case 302. The 800×480 and 360 images simultaneously show Configuration support not reported, a disabled Read machine configuration button and positive detections. This can be legitimate: profile availability and permission to issue another query are independent. The wide list repeats detected on every line, while the round view reaches only the first few types. The 640×172 bar barely contains the disabled query; the 256×144 view shows no profile facts. A typed configuration query is the only operational action; detection results are passive and can describe multiple simultaneous processes. Proposal 1: key_value · revise | n22, n36, n37 | Use literal Read support and Profile status labels with separately bound values based on query.machine_config's null/false/true and interface_profile.status. Use a stacked Configuration source pair only for values that fit; otherwise retain character-wrapped text. Normalize empty sources to No reading and avoid claiming a new read succeeded. | key_value accepts an 80-character value and its stacked expansion is start-aligned without guaranteed long-token wrapping. A ready profile does not establish when it was read. Proposal 2: section · accept | n24–n34 | Create noncollapsible Machine types and Peripherals sections with small gaps. On wide task panes place groups beside one another if they fit; one continuous column on narrower roots. Only show results for ready profiles and identify an empty reported group locally. | Removes repetitive scanning while keeping mixed-profile detection visible. Proposal 3: tag · revise | n24–n34 | Use small passive tags with literal device names and visible_when requiring ready and an affirmative flag, inside wrapping stacks. Use separately wrapping text for explicitly false or unreported results as supported by the profile contract. Suppress empty group headings unless paired with a meaningful group result. | Tag text is limited to 30 characters and the component has no closable prop. The original negative summary treats missing flags as false; the meaning of omitted flags is not established. Proposal 4: alert · accept | n22, n23 | Use a nonclosable read-failure alert alongside the existing guarded query button, with a clear retry label when supported. Keep query.machine_config == true and not-loading guards, strengthen disabled outlines and distinguish loading from failed delivery. | Gives a direct recovery path without adding a duplicate query action. Proposal 5: scroll_area · revise | n23–n37 | Reserve a compact status/query region where it fits; keep the results and source in one labeled vertical scroll_area. On constrained roots include the query in that viewport if necessary, with task-first order and external exits. Avoid a fade over the final source line. | Keeping the query and status entirely inside a long list may make an important read failure inaccessible during browsing. Checks/uncertainties: Cross null, false and true support with loading, error, ready and unknown status; test zero, partial, all ten and mixed-role flags and profile replacement. | Inspect exactly one query with query_kind machine_config per activation; no pending repeats, implied success, or automatic retry after reconnect. | Measure translated tags and source, round chords, and accessible reading through the last passive result by touch, wheel, keyboard, encoder and buttons. | The positive detections are simulated. Flag completeness, source length, profile age, independent delivery reporting and larger eligible workspace layouts are not shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/discovery.yaml 3 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/discovery.yaml 3 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/discovery.yaml 3 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/discovery.yaml 7 0.0 x 6.1

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/discovery.yaml 4 49.5 x 6.5

### Existing Markdown review (recorded at earlier revision) — discovery.md
Source: [discovery.md](../../../docs/research/screen-reviews/universal-large/discovery.md). Historic evidence; reconcile actual current revision before acting.

# Machine and peripherals Historical compact browser first frame at 256×144 (JPEG `dc02ddca74bbefcc54d5be110324562fa6cce4a3bb0dfe54278374b9c2ca533c`). The machine capability explanation, Read machine configuration and ready status are legible. The action was not invoked. Historical round browser first frame at 360×360 (JPEG `db4253c2241ed5ea50571dfcf10484137e0b3417d87bab032e5f05a0fb2629ae`). The heading ellipsizes to “Machine an…”. The query fits in one line and the first status row starts at the lower clip. Back and Stop remain separately visible. Interaction was not invoked in this capture. ## Browser initial 1280×720 desktop The lead advisory ends after “command authority still”. The simulated readings are legible, with more below the scroll boundary. [Shared sidebar sizing investigation](console.md#rebuilt-desktop-reproduction). Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `8f6393be30ba8467fbae58f5356af078a9f682ab197e08b87746531cb3d0f7ff`. ## Rebuilt desktop advisory The rebuilt 1280×720 browser shows the complete advisory. The preview exposes this route while the controller remains disconnected. The matched disconnected replay goes from 22.40625 px to 44.796875 px at the same 990 px width. Before PNG SHA-256 `8aee55aab379a50f4ca86f13e1aae8bd0f5d6539247e798233a83ed871d74201`. After PNG SHA-256 `4caa51cda1799db34c2e82e258a1e4420c8e8a8d9e1e0e0a8966ad6a70262acf`. No control was activated. [Shared repair and build provenance](console.md#verified-desktop-console-repair). Preview PNG SHA-256 `97fcbaa23a15d684604db8c1a4fb42a4095560acb576a7aa7e54696d121df07d`. The [current Machine and peripherals review](../inventory/machine-health-workflow.md#machine-and-peripherals) records configuration read availability and Connection round trips.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
