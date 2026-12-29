# Tool — screen design history

**Source:** [tool-detail.yaml](tool-detail.yaml) · ID `universal-small-tool-detail` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `297209765a7b69b08306965a838cc01ccade8c9ea43eb9df7ea9f746d3cb1334` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Request a tool change to the chosen tool (parameter) and see which tool is reported.

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `text` (39), `container` (36), `machine_request` (28), `set_tool` (28), `navigate` (14), `back` (7), `icon` (7), `alert` (2).
- Current visible labels from authored roots (sample, not a render): `Tool`, `Reported tool`, `No reading`, `Selection may move the machine.`, `Tool change not permitted`, `Request tool 0`, `Request tool 1`, `Request tool 2`, `Request tool 3`, `Work coordinate systems`, `Back`, `Stop`, `Reported: no data`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_height": 160, "max_height": 240, "min_width": 420, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation > [Tool selection] Tool selection > [T0 details] Tool

Outgoing authored navigation targets (sample): `coordinate-systems.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [tools.md](tools.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+1017/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2821/−288).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+31/−567).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+30/−26).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+262/−320).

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

Catalogue case 453. Tool 0 is the requested target, not the reported tool. All four examples say No reading and show a disabled Request tool 0, but that missing report is not by itself an exclusion in the supplied action. At 800×480 the warning is visible but its text is tiny compared with Work coordinate systems; the 360 layout leaves room below the group. At 256×144 and 640×172 the warning is plain and the bar command caption very small. The historical tools/tool-detail listbox proposal does not fit a parameter-specific consequential request, and textarea has no editable note contract here. Proposal 1: alert · accept | n10 | Use a small nonclosable warning directly before the request on every root where it fits; on the micro root keep a complete strong warning if a 36px alert would obscure the command. Preserve the consequence 'Selection may move the machine.' | Keeps the consequence visible instead of treating it as metadata; costs some compact height. Proposal 2: key_value · accept | n9 | Use an inline foreground Reported tool pair in a bounded centered group, retaining the known connected nonnegative T-number check and separate Stale/No reading fallbacks. Use a short inline label on the compact root, not a simulated T0. | Keeps reported tool distinct from the title's requested tool with less scanning than a split full-width pair. Proposal 3: label · revise | locked-tool | Explicitly validate the four string arguments in every title branch; use Tool unavailable otherwise and expose no request. Bind a short separate reason from timestamp, machine state, excluded job states, tool capability, pending and the known matching report. Keep the original literal set_tool branches and their guards unchanged. Identify accepted as request acceptance, preserve unknown outcomes, and show target-specific results only with verified request/session correlation. | The readiness logic has more branches than the present locked-tool copy suggests. The title currently falls through to Tool 3 for any unexpected argument. Session delivery has no demonstrated target correlation, and a general capability failure cannot prove host denial. Proposal 4: stack · accept | n11 | Center the measured report/warning/request group in spare vertical space on 800 and 360. Keep the coordinate-system push visibly secondary with a gap; give the disabled command a discernible themed edge. Retain the compact rail and footer. | Makes review and actuation one readable unit without hiding navigation in a dialog. Checks/uncertainties: Review all four targets with matching and different reports, known T0, larger numbers, missing, stale and negative readings and invalid parameters. Verify the report pair stays adjacent and includes the T prefix only for valid observations. | In non-actuating fixtures compare each request against the respective literal integer 0–3 under Idle/fresh timestamp, capability and all seven job exclusions. Test repeated activation, host denial, pending, late acknowledgment and uncertainty. | Measure consequence, readiness and command simultaneously at 256×144 and the circle, including long translations. Check return from coordinate-systems.yaml, Back, Stop, touch release, encoder, joystick and physical focus after recovery. | The supplied fixture does not establish the reason for disablement, valid tool inventory, whether inactive targets remain physically installed, or the session result's originating tool.

### Historical comparison or proposal — component-adoption-gallery.html #view8
Source: [component-adoption-gallery.html](../../../docs/component-adoption-gallery.html#view8). Historic evidence; reconcile actual current revision before acting.

Select a tool · small workspace: The warning fits above the disabled request on the round panel.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/tool-detail.yaml 3 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/tool-detail.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/tool-detail.yaml 5 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/tool-detail.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/tool-detail.yaml 2 53.6 x 3.8

### Historical comparison or proposal — astra-screen-design.html #tool-detail-1-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#tool-detail-1-5). Historic evidence; reconcile actual current revision before acting.

Pair the reported tool with the request: Work coordinate systems · 243 × 46 → 243 × 62 px Center the reported tool and movement warning above the request on spacious layouts, making the distinction between the requested tool and the unavailable live reading easier to scan. Center navigation icon-label pairs on broad tiles. Give the narrow portrait layout taller, equally sized actions to reclaim its conspicuous empty lower half. On Universal Small round, distribute spare height among actions while retaining the footer clearance. Keep the shortest layouts and unpictured compact variants unchanged because their scrolling and edge clearance are unverified. Preserve disabled requests and both exits. Verify populated tool readings, additional requests, observation refresh, focus reveal and rail continuity with companion frames. Check Universal Large eligibility above 800 × 600 separately from the generator’s 600 × 400 minimum. The largest resolutions remain unpictured and need visual verification.

### Existing Markdown review (recorded at earlier revision) — tool-detail.md
Source: [tool-detail.md](../../../docs/research/screen-reviews/universal-small/tool-detail.md). Historic evidence; reconcile actual current revision before acting.

# Tool detail Historical round browser first frame at 360×360 with the synthetic profile (JPEG `15494d651c2c5205d0acc2e69b83fc278499b6d40f1ba171970ecf94f5199b3c`). The warnings, disabled action, missing reported value, Inspect tooling and Work coordinate systems fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/tool-3.md#browser-initial-256144-compact). SHA-256 `54f25e7536902245c0703f50fab7d24324c0cf5bc16764f19336c9871ca78b89`. Scrolled positions and action behavior require separate evidence. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `05a605d4eaf4bc9f696a4326147eec6de8edd9e1d628daf27b55dbbb6dfd994d` for universal-small. The physical setup warnings, muted Tool 3 request, unset reported tool reading and both related links fit. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#tool-choice-and-detail) for source-matched captures and simulated interaction results. ## Current short-display disposition Improve. The controller-reported tool and the check and motion warning appear before Request. The [shared tool workflow review](../inventory/motion-workflow.md#tool-choice-and-detail) records the current source, simulation, browser and pack evidence.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
