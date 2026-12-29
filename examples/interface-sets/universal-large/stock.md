# Stock and workholding — screen design history

**Source:** [stock.yaml](stock.yaml) · ID `universal-large-stock` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e30658329250600cc834c9c1c99e7f4be1f8d25171f4e79fe465536cfc75fb92` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of stock and workholding setup for a milling job.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `container` (24), `button` (21), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Stock and workholding`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Homing`, `Tools`, `Work origin`, `Probe`, `Choose file`, `Choose file and return`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- No route found: no on-screen link in the current interface leads here.

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `homing.yaml`, `tools.yaml`, `work-offset.yaml`, `probe.yaml`, `jobs.yaml`, `stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1629/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3780/−717).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+676/−4234).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+133/−83).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+84/−18).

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

Catalogue case 359. No current on-screen entry is identified for Stock and workholding. The 800×480 preview already presents five balanced icon-and-label links: Homing, Tools, Work origin, Probe and Choose file. The 360 circle shows four and a continuation cue; 640×172 shows Homing and the next edge. The 256×144 fallback shows only the shell preamble. These are setup destinations, not stock dimensions or a workholding editor. An unreachable preview is not evidence of a missing operator workflow. Proposal 1: panel · revise | n22–n26 | Retain the wide single column as baseline. Trace package links, aliases, direct bookmarks and milling-preflight before deciding whether the local body is redundant. If retained on a supported short rectangle, compare explicit equal-growth row stacks for Homing/Tools and Work origin/eligible Probe, with Choose file in a measured peer-height row. Collapse a missing Probe cleanly. Keep the original 18/26-pixel variants only where measured to fit; do not add new entry routes without a distinct task. | Reachability must be resolved before a redesign. A wrapping panel does not guarantee two equal columns, and the current wide list already has complete, usable targets. Replacing it merely to adopt a component is unwarranted. Proposal 2: scroll_area · accept | Choose file | For retained overflow variants use one labeled vertical viewport, top-aligned when long with a visible scroll cue. Keep Back/Home/Stop outside and put setup actions before workspace facts in compact fallback layouts. Preserve current pick navigation and return context. | Makes the last route available without hiding it on a second page or shrinking all controls. Checks/uncertainties: Compare the ordered navigation graph and arguments with milling preparation, including homing.yaml, tools.yaml, work-offset.yaml, conditional probe.yaml and jobs.yaml with file_mode pick. No navigation may actuate, home, probe or start a job. | Inspect the Probe-disabled profile, long translated Work origin label, mirrored order, light/dark button edges and safe chord. Reach Choose file by touch, wheel, encoder, joystick and buttons; return with focus and scroll intact. | Check direct-entry Back behavior without assuming history. Review Universal Large eligibility at and above the requested workspace threshold rather than treating micro screenshots as shipping commitments. | No actual caller, alias ownership or external bookmark inventory is provided. The historical CNC stock textarea proposal has no supported note field, persistence action or stock data here; adding a textarea would invent a task.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/stock.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/stock.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/stock.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/stock.yaml 11 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/stock.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-39
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-39). Historic evidence; reconcile actual current revision before acting.

Stock and workholding: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #stock-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#stock-3-1). Historic evidence; reconcile actual current revision before acting.

Five setup choices in one glance: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Make Programs fully visible alongside the other four stock setup destinations on the 360 × 360 square and 800 × 480 large panel. Tighten list spacing before reducing touch heights. On tall portrait displays, let the five choices share the unused space above Back and Stop. Center icon-label pairs on broad landscape tiles so Programs reads as a deliberate full-width destination. Keep the compact square, round, 144p and landscape rail layouts unchanged. The unpictured short rectangular variants retain scrolling, with smaller minimum rows on the standard versions to accommodate the 180-pixel lower bound. The unpictured small round and large fallback layouts remain unverified. Check large-interface eligibility separately against the requested threshold above 800 × 600, particularly the compact 600 × 450 and 640 × 480 consumers. Companion destination frames are needed to verify rail consistency. The large panel's job status and progress bindings remain untouched.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Stock and workholding: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — stock.md
Source: [stock.md](../../../docs/research/screen-reviews/universal-large/stock.md). Historic evidence; reconcile actual current revision before acting.

# Stock Source is `examples/interface-sets/universal-large/stock.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `8b346bb290020a1b87c15af2a1ca4c0927454e8c00e2419b3e0cd8f647047293`). The historical title truncates. Reference machine, Choose tool and Set work origin fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `c8d62770dae6ed5cec2dc6ba94a16afc87f6a7838a30e1a30d500bc51e5f07dc` for universal-large. All five workholding destinations and both footer actions fit. The status sidebar is visible. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `e66d11b9eff5a3d68d0c1c71964cddbda6dd6633c9362b7eb109c992eec22856` for universal-large. All five stock and workholding destinations fit above Back and Stop. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
