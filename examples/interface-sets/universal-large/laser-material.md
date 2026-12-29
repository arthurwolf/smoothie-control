# Enclosure status — screen design history

**Source:** [laser-material.yaml](laser-material.yaml) · ID `universal-large-laser-material` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `902f80b6798692751111eb589a29e98a7d9c4532fa60e3f8be18423128f283d0` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Placeholder for laser material setup, which this interface does not provide.

- Root kind: `container`.
- Component/node kinds in current source: `container` (30), `text` (24), `navigate` (11), `menu_link` (8), `button` (6), `divider` (4), `back` (3), `icon` (3), `status_led` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Enclosure status`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Door observation`, `Door open`, `text(machine.door ?? "No reading")`, `Test fire unavailable`, `Back`, `Stop`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`, `(machine.door ?? "") == "open"`, `text(machine.door ?? "No reading")`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Laser preparation > [Enclosure status] Enclosure status
- Universal workspace > [Job] Job > [Review before start] Review job > [Enclosure / material] Enclosure status
- Universal workspace > [Job] Job > [Review before start] Review job > [Focus / origin] Laser setup > [Enclosure status] Enclosure status

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-review.md](job-review.md), [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1529/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+29/−8).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3303/−654).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+534/−3798).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+116/−57).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+87/−27).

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

Catalogue case 320. The actual destination is Enclosure status, not material editing. The 800×480 and 360 views already provide a useful centered Door observation/No reading surface and a separate Test fire unavailable statement. At 640×172 the observation fits but the limitation is below the fold; the 256×144 body shows only generic status. The displayed absence is not a closed-door report. The supplied status_led binding appears under true rather than the documented on property and deserves an authored-versus-decoded comparison. Proposal 1: status_led · accept | n24_door_light | Bind on to machine.door == open, retaining small warning tone, visibility only for recognized known open/closed values, and an accessible Door open label. Confirm the supplied true key is not a decoding artifact; keep textual state visible independently. | Restores a redundant visual warning without interpreting a dark lamp as safe. Proposal 2: label · revise | n23 / n24 / n27 | Keep n23/n24 as centered caption and prominent wrapping primitive text. Normalize null/empty observations to No reading, render recognized open/closed values explicitly and preserve unexpected reports as unknown or clearly reported text. Use a smaller body-role limitation, not a disabled firing control. Match the arrival and entry icon only after checking a packaged appropriate asset. | label supports metric text and a tone, but its inner growing text does not expose text_align; replacing the centered readout could regress its appearance. No door freshness metadata or confirmed enclosure-specific asset is supplied. Proposal 3: stack · accept | Door observation | Center the lamp and state in one measured row, group with the capability limitation in a centered column. On short wide roots use the observation and limitation side by side; allow proper edge inset and retain external exits. | Makes the short read-only task fully visible without oversized blank bands. Proposal 4: scroll_area · accept | Enclosure status | If compact variants remain supported, prioritize the door group over rail facts and give overflow a single labeled vertical reading viewport. Keep its contents reachable without requiring a touch gesture. | Prevents the generic rail from replacing the actual status on micro panels. Checks/uncertainties: Check quoted on binding against the actual registry expansion, open/closed/unknown transitions, unexpected strings and independently reported staleness if available. Keep a textual state beside the nonblinking warning lamp and a meaningful accessible name. | Compare the original wide and round centering with a measured side-by-side bar presentation; check long translated text, bottom chord, light/dark and mirrored layouts. | Traverse passive content by wheel, rotary, joystick and buttons where supported, and return through each of the three entry paths with history intact. Ensure neither viewing nor tapping the lamp issues any request. | Determine supported rectangular family eligibility and use an alternative family for unsupported geometry. | The excerpt cannot establish whether the true key is a YAML serialization artifact or a runtime defect. Door state validity, controller-side protective interlocks and known-state styling are not demonstrated. No test-fire or material command is available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/laser-material.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/laser-material.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/laser-material.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/laser-material.yaml 6 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/laser-material.yaml 4 49.5 x 6.5

### Historical comparison or proposal — astra-screen-design.html #laser-material-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-material-3-1). Historic evidence; reconcile actual current revision before acting.

A centered enclosure status beacon: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The immediate decision is whether a door reading exists and test fire is available. Center the observation, value and availability message as one visual group beneath the title, keeping Back and Stop anchored and scrolling unchanged. Strengthen the value on compact layouts where it currently matches the caption, and give the shortest rectangular display more usable exit buttons. Preserve the existing landscape action rails and large-panel job column. The narrow portrait and small round variants retain conservative typography for long readings. Unpictured short, small-round and large fallback roots need rendering checks, as do populated observations, refresh behavior and companion navigation frames. Review Universal Large eligibility separately against the requested above-800 × 600 threshold and current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — laser-material.md
Source: [laser-material.md](../../../docs/research/screen-reviews/universal-large/laser-material.md). Historic evidence; reconcile actual current revision before acting.

# Laser material Source is `examples/interface-sets/universal-large/laser-material.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `de8ef846b1f112a864fbb6329be5cebb9573ed7ea3da56115dab105a55cd1ee9`). The historical title truncates. The missing door reading and full caution fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The interlock advisory stops after “closed-door”. The unknown Door reading, disabled test control and complete manual-firing restriction fit. [Shared sidebar sizing investigation](console.md#rebuilt-desktop-reproduction). Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `bdfe533dae986af35fc38092ad9c4772d885ce5423ba901749aa291a85698b41`. ## Rebuilt desktop advisory The rebuilt 1280×720 browser shows the complete advisory. The preview exposes this route while the controller remains disconnected. The matched replay uses the same disconnected preview features and 990 px width. The advisory ending and control placement were inspected. The advisory grew from 22.40625 to 44.796875 px and its last line is visible. Before PNG SHA-256 `38acd86481e5e60154a9d43da3be7afe6496ef4b47aff15606082ef91b2846f1`. No control was activated. [Shared repair and build provenance](console.md#verified-desktop-console-repair). Preview PNG SHA-256 `286fd9a43cec9c665ecf28fec3fcf3817d6a95cc039891eaf9fda64d27e70d7a`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `2090d8c3030cbac4f8128495be99243db6c89768da1a9a24e468545c4e70a839` for universal-large. The missing door reading, complete interlock warning and unavailable test row fit. Further content is below the scroll edge. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
