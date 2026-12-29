# Laser setup — screen design history

**Source:** [laser-setup.yaml](laser-setup.yaml) · ID `universal-large-laser-setup` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `fe4aca88a7ddf9e8396df3885e9f844a7088b3e317f1bade9b3294a30c2b8300` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of laser setup tasks (focus, material, power override, origin, file).

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (26), `container` (24), `button` (21), `text` (15), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Laser setup`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Enclosure status`, `Focus / Z`, `Work origin`, `Feed override`, `Select file`, `Back`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Job] Job > [Review before start] Review job > [Focus / origin] Laser setup
- Universal workspace > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Laser controls] Laser setup

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `laser-material.yaml`, `laser-focus.yaml`, `work-offset.yaml`, `override-overview.yaml`, `jobs.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [job-review.md](job-review.md), [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1633/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3324/−725).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+681/−3777).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+133/−83).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+17/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+80/−20).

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

Catalogue case 322. The 800×480 Laser setup view already fits its five aligned links with clear symbols. On 360 Enclosure status, Focus / Z, Work origin and Feed override are complete, while Select file is below the continuation cue. At 640×172 only Enclosure status is fully visible, and at 256×144 the task is displaced by workspace metadata. The historical description mentions power override, but n25 actually calls the feed override; changing its meaning would be a functional error. The screen provides routes, not direct focus, origin or laser-output actions. Proposal 1: stack · accept | n22–n26 / n7–n10 | Retain the readable wide column, with equal grow for final visible rows, stable icon gutters and enclosure symbol matched to Enclosure status. On short wide roots try paired Enclosure status/Focus and Work origin/Feed override, with Select file below. Keep full labels and use common measured page fit rather than inconsistent compact pins. | Preserves fast scanning in the successful wide view while bringing more choices into the short viewport. Proposal 2: key_value · revise | n24 / n8 Work origin | Trial a compact passive Active system key_value on the same row as Work origin only where both remain fully legible. Bind its value to a validated known integral 1–9 conversion, or Stale/No reading. Retain the unmodified button and its hit region; omit the extra pair on constrained roots if it displaces a useful route. | Adding an unconditional status row would create avoidable overflow in the currently fitting wide menu. Work origin opens the system selection workflow, not an immediate command. Proposal 3: scroll_area · revise | Laser setup | Use a single labeled vertical scroll_area only on overflow layouts, sizing fill with measured nonshrinking rows and an unobscured final edge. Keep existing shell exits fixed and retain the compact root's Focus / Z and Feed override labels in full. | The working wide column does not need a replacement scroll container, and the default gradient can mask a fully revealed final row. Checks/uncertainties: Check laser true/false and mixed profiles, including removal while Focus has focus. Only the first two actions disappear; Work origin, Feed override and Select file remain available. | Inspect pushes to laser-material.yaml, laser-focus.yaml, work-offset.yaml, override-overview.yaml with override=feed and jobs.yaml with file_mode=pick. No machine request or implicit start. | Check both caller histories, especially returning to an unchanged or invalidated job review. Test all nine active frames and invalid telemetry while navigating. | Check page fitting against the compact 20/29 px pins, mirrored layout, physical target separation, swipe/rotary/joystick/button reachability and family eligibility. | No populated active work offset is pictured. No test-fire capability, rated power limits or confirmed safe release behavior supports the historical hold_button proposals on Laser setup or Focus.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/laser-setup.yaml 7 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/laser-setup.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/laser-setup.yaml 7 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/laser-setup.yaml 11 0.0 x 8.6

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/laser-setup.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-20
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-20). Historic evidence; reconcile actual current revision before acting.

Laser setup: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #laser-setup-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-setup-3-1). Historic evidence; reconcile actual current revision before acting.

Five setup steps, one uninterrupted scan: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Laser setup should let the operator choose a preparation step or select a file while keeping Back and Stop visible. Tighten the square list so all five 48 px actions fit at 360 px. Give tall portrait lists room to grow, and let wide tiles fill their rows with centered icon-label groups. On the shallow landscape variants, reconcile button minima with row heights and give the longest label more width. Compact the large dashboard's setup column so five actions fit at 800 × 480, center the state and bring progress beside its percentage label. Keep the round layout and compact landscape rail intact where already effective. The 256 × 144 and narrow portrait material labels may still truncate, and the portrait title lacks a symbol that presentation edits cannot add. Verify physical hint clearance, rail movement across destinations, unpictured roots and populated states after rendering. Review Universal Large eligibility separately against the requested threshold above 800 × 600, including its compact fallback and current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Laser setup: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — laser-setup.md
Source: [laser-setup.md](../../../docs/research/screen-reviews/universal-large/laser-setup.md). Historic evidence; reconcile actual current revision before acting.

# Laser setup Source is `examples/interface-sets/universal-large/laser-setup.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `867a0f8bb98e06b407810943c8ea9aaf45c1dbf886500af8a86eb1a1252f1103`). Material and enclosure, Focus / Z and Set origin fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact controls batch 6 256×144 engine viewport, 384×216 retained image, synthetic fixture. All five setup destinations fit, from Material and enclosure through Select file. No control was activated. JPEG SHA-256 `bad65976c7da9204a9bd44e4d863ed55e3c774bbd68a73bc7e8bf7431719e288`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `5443f5a291bbf8d1182e4bc8ab902f2a75cfbb23d299ea41e830e4525c30e40e` for universal-large. All five setup links and both fixed footer actions fit. The status sidebar is visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
