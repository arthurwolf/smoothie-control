# Choose operation — screen design history

**Source:** [operation-center.yaml](operation-center.yaml) · ID `universal-large-operation-center` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `f0199b790c46766affc57506308ede1250ff0607aebfb5c121a8ba04cc75036a` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which kind of work to prepare (printing, milling, laser, plotting, turning), filtered by detected machine.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (29), `button` (24), `container` (24), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Choose operation`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Waiting for the machine profile.`, `Available tools`, `Printing`, `Milling / routing`, `Laser`, `Plotting`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Choose operation

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `extensions.yaml`, `print-preflight.yaml`, `milling-preflight.yaml`, `laser-preflight.yaml`, `drawing-preflight.yaml`, `turning-preflight.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [home.md](home.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1203/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2711/−383).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+69/−2250).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+113/−63).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+26/−10).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+72/−14).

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

Catalogue case 337. The 800×480 Choose operation menu is readable, but five identical clipboard icons do little to distinguish Printing, Milling / routing, Laser, Plotting and Turning. On 360 the first three fit and Plotting crosses the viewport edge; Turning is below. On 640×172 Printing is the only complete choice, and at 256×144 the generic rail appears first. Operation visibility requires a ready profile and the appropriate flag. This screen is a process launcher, not a persistent mode selection or preparation checklist. Proposal 1: empty_state · accept | n22, n23 | Use mutually exclusive small empty_state variants with the existing waiting, profile-read failure and ready/no-operations conditions. Only the last gets action_text Available tools pushing extensions.yaml. Center the action with its label, retain Choose operation and all exits, and never auto-open this meaningful fallback. | Explains why there is no operation without mistaking a failed profile read for an empty machine. Proposal 2: panel · accept | n24–n28 | Keep the wide list's readable alignment. Use visible-child wrapping rows on short wide roots, with equal growth and sufficient width for Milling / routing. Replace repeated clipboards with the matching task-specific preparation symbols consistently at both ends of each route. For a stable ready profile with exactly one safe preparation link, evaluate entry-level bypass preserving history and destination session setup; do not navigate merely because an open list changes. | Speeds recognition and reduces unnecessary taps while preserving explicit choice on multi-process machines. Proposal 3: scroll_area · revise | Choose operation | Retain the fitting wide column, with its existing order and targets. On retained overflow roots use one labeled vertical fill scroll_area with nonshrinking rows, a clear final edge and fixed Back/Home/Stop. Place the first available task before ancillary facts. Keep the centered empty-state branch outside the populated scrolling column. | A scrolling window is appropriate for overflow, but the existing five-row wide column already fits. The scroll_area fade is not dynamically tied to whether more content remains. Checks/uncertainties: Exercise all 32 role-flag combinations with ready status, plus unknown/loading/error and late profile updates. No-operations alone offers Available tools→extensions.yaml; waiting and errors must not be treated as an empty ready profile. | Check Home's existing adaptive-tasks single-role bypass before adding another. Test direct entry, cycles, Back to the last meaningful screen and changes to an already open list without automatic navigation. | Inspect exact pushes to print-, milling-, laser-, drawing- and turning-preflight.yaml and the destination-specific last-viewed state; no machine request is triggered by selecting an operation. | Check common button fitting against compact pins, unique packaged symbols, translation, touch drag, keyboard/rotary/joystick/button access through Turning, resize and supported family eligibility. | Only the all-role simulated layout is shown. The actual profile-selection root and availability of matching task-specific icon assets are unknown. Radio groups, tabs and a stateful picker would misrepresent navigation as persistent machine mode.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/operation-center.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/operation-center.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/operation-center.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/operation-center.yaml 11 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/operation-center.yaml 4 49.5 x 6.5

### Historical comparison or proposal — research-screen-comparisons.html #comparison-22
Source: [research-screen-comparisons.html](../../../docs/demo/research-screen-comparisons.html#comparison-22). Historic evidence; reconcile actual current revision before acting.

Choose operation: Universal operation selection gives the reason choices are unavailable and directs the operator to Connection or Available tools until discovery is ready. Session transcript line 58045. Universal preparation menus explain why operation choices are unavailable and link to Connection or Available tools. They show operation choices once the current controller profile is ready. Before route examples/interface-sets/universal-large/operation-center.yaml · source SHA-256 ba211b266a3e4855d2671ab699152424f293ab55b531ed2328049714439bc420 After route examples/interface-sets/universal-large/operation-center.yaml · source SHA-256 02b15335755d62dc0e610ce08f8215373924b89c2d3c6f8974ef14a30cb7b82c

### Historical comparison or proposal — panel-changes.html #sample-48
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-48). Historic evidence; reconcile actual current revision before acting.

Choose operation: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #operation-center-2-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#operation-center-2-1). Historic evidence; reconcile actual current revision before acting.

Make Turning a first-glance choice: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail The immediate decision is which configured operation to open, with Back and Stop always available. Tighter row spacing brings Turning fully into view on the 360-pixel square and both 800 × 480 layouts without shrinking their touch targets. Higher equal-growth limits reclaim the large empty strip on the narrow portrait bar and reduce wasted space on taller panels. The large interface also puts Progress and its value on one line to recover space for navigation, and centers the state heading and value together. The shortest landscape and round layouts already show all five choices, so their geometry stays unchanged. Preserve scrolling for additional tools and profile states. The unpictured compact rectangular, compact round and large fallback layouts need render verification, as do the tallest displays, waiting state and conditional tools. The narrow portrait and compact round titles lack symbols, which presentation edits cannot add. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to verify action-rail placement across destinations.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Choose operation: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — operation-center.md
Source: [operation-center.md](../../../docs/research/screen-reviews/universal-large/operation-center.md). Historic evidence; reconcile actual current revision before acting.

# Choose operation Historical round browser first frame at 360×360 with the synthetic profile (JPEG `2bdd340446e7042669b2cb5f7516f994eb31471198686f93b25175e43f265620`). The title ends at “Choose…”. Printing, Milling / routing and Laser fit. Further operations and the explanation are below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The rebuilt browser theme matrix uses the synthetic qualification profile. Reviewed Material, Cyberpunk, Light and Blueprint at 360×360 round, 256×144 rectangular, and 360×360 round within a 390 px browser viewport. The first three operation links and the complete title are readable in all four palettes on the round panel. At 256×144, the fifth destination, Turning, is partly visible at the lower scroll marker in each palette. The chosen operation and its reveal require an interaction replay. | Browser preview | Material JPEG SHA-256 | Cyberpunk JPEG SHA-256 | Light JPEG SHA-256 | Blueprint JPEG SHA-256 | | --- | --- | --- | --- | --- | | Round | `8b5830cce861ed19ab4e5bf008b8cc447b136aa9a563d8ecf2863c84782940e3` | `9e3802676015d0586bd9a1c929da8d20da49c404b05d33ce5555da4b955bb602` | `a236c83b3c86e37b06e87ac59949bc449805368805bfc7abdf3a139e799382c4` | `09dd8f7fe4648193cbdccf6116f12da1e670e256b8f9267529248bdee99b9a2e` | | Compact rectangle | `33674d8492e5c330e1f1447aec0c40205208d2682ffbe963d3218d87b077e921` | `82d53acba90ed8e31a7d993af4866e0ac93dfa403ba8f47ec9a3dcd61af16be5` | `d0b1df7745829865eaca14726f59e97d96005fd71fab4524d2ff0087865f0e34` | `5c51246cda40ab589e432fdd13bdd45b2921ef5e5a502638a29c557226f9508d` | | Narrow browser, round panel | `85879c07395b5296ff439a9b66106e756c5726a6286bfbc5cc1e962139c15955` | `a6e19523aa994d6a261e7e19a3045cc0b2e580df57242b1be11ee1d8d28c3691` | `e7dba1194bddc0f76341cb6c08d98fc5d483598d6bda8bc31f8cf4131a3b4ca3` | `208ea7838f90fa46a14f48f59923a9cec6f62dd26061225650f304389e0bbbf2` | ## Browser initial 1280×720 desktop Five operation links and the discovery-versus-command-authority advisory all fit. Historical synthetic fixture. No control was activated. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `020569f4a6b5db9375e726e980358814931bc8d5867af97233c5557fae15b62f`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `8621dd1eba0e6875b2f614faa91df3e82328832e0e76493b2bb39ae2ded00c78` for universal-large. Four operation links fit. Turning starts at the scroll edge above the fixed footer. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
