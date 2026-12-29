# Machine health — screen design history

**Source:** [health.yaml](health.yaml) · ID `machine-v1-diagnostics-health` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Summary of machine health with links to alarms, connection, storage, network and observations.

- Root kind: `container`.
- Component/node kinds in current source: `button` (64), `navigate` (56), `container` (47), `text` (24), `back` (8), `icon` (7), `tag` (3), `toolbar` (1).
- Current visible labels from authored roots (sample, not a render): `Machine health`, `Machine status`, `Alarm status unavailable`, `Alarms`, `Connection`, `Files`, `Network observations`, `Diagnostics`, `All observations`, `Back`, `Stop`, `Health`, `Link`, `Health checks`.
- Addressable binding references (sample): `(len(machine.alarm_messages) ?? -1) > 0 || substr(lower(machine.machine_state ?? ""), 0, 5) == "alarm"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Settings] Settings and information > [Health] Machine health
- CNC: CNC operating modes > [Settings] Settings and information > [All tasks] All tasks > [Machine health] Machine health
- Marlin: Info screen > [Settings] Settings and information > [All tasks] All tasks > [Machine health] Machine health

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/alarms.yaml`, `connection.yaml`, `jobs.yaml`, `shared/machine-v1/information/live-network.yaml`, `shared/machine-v1/diagnostics/overview.yaml`, `shared/machine-v1/information/overview.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (15, not a reachability claim): [settings.md](../../../interface-sets/cnc/settings.md), [workspace-guide.md](../../../interface-sets/cnc/workspace-guide.md), [settings.md](../../../interface-sets/laser/settings.md), [workspace-guide.md](../../../interface-sets/laser/workspace-guide.md), [settings.md](../../../interface-sets/lathe/settings.md), [workspace-guide.md](../../../interface-sets/lathe/workspace-guide.md), [settings.md](../../../interface-sets/marlin/settings.md), [settings.md](../../../interface-sets/plotter/settings.md), [workspace-guide.md](../../../interface-sets/plotter/workspace-guide.md), [settings.md](../../../interface-sets/printer/settings.md), [settings.md](../../../interface-sets/prusa/settings.md), [settings.md](../../../interface-sets/smoothie-glcd/settings.md), [settings.md](../../../interface-sets/universal/settings.md), [workspace-guide.md](../../../interface-sets/universal/workspace-guide.md), [workspace-guide.md](../common/workspace-guide.md).

Shared body for 9 explicit aliases: [cnc/health-center.yaml](../../../interface-sets/cnc/health-center.md), [laser/health-center.yaml](../../../interface-sets/laser/health-center.md), [lathe/health-center.yaml](../../../interface-sets/lathe/health-center.md), [marlin/health-center.yaml](../../../interface-sets/marlin/health-center.md), [plotter/health-center.yaml](../../../interface-sets/plotter/health-center.md), [printer/health-center.yaml](../../../interface-sets/printer/health-center.md), [prusa/health-center.yaml](../../../interface-sets/prusa/health-center.md), [smoothie-glcd/health-center.yaml](../../../interface-sets/smoothie-glcd/health-center.md), [universal/health-center.yaml](../../../interface-sets/universal/health-center.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2518/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+68/−213).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+443/−338).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+36/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+356/−120).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-18 · Agent report (not independent verification), Codex 01a289d3-3a9d-7ce2-a723-1d30632f0737: examples/shared-screens/machine-v1/diagnostics/health.yaml

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 64. Machine health correctly shows Idle alongside Alarm status unavailable rather than declaring the machine healthy. At 800×480 the Diagnostics row meets the scroll boundary and All observations is initially hidden. At 640×172 only three rows of links are useful on entry. The 360 toolbar fits Alarms, Link and Files plus the three other destinations; 256×144 shows a partial lower row. The historical CNC health alert proposal is useful for actual alarm evidence, unlike adding a permanent error surface to this unknown fixture. Proposal 1: alert · accept | alarm_notice | On roomy roots replace the active error tag with a nonclosable error alert bound to the reported count or Alarm · cause unknown. Use Alarms as the adjacent existing route, or the alert action wired to that same push without duplicating focus. Keep compact tag fallback on constrained roots. Never acknowledge, reset or clear from this summary. | Makes an alarm immediately actionable while retaining the diagnostic destination. Proposal 2: label · revise | n8 | Keep centered wrapping primitive text or use separate measured status groups. Preserve positive-count and alarm-prefix precedence, timestamp and state validation, and use warning text only for unavailable evidence. Keep No alarms reported neutral. Apply the same mutually exclusive logic to roots with only n8. | label's expansion does not center its text and tone cannot be dynamically bound. A single warning-tone label would also color the verified no-alarm case. Proposal 3: panel · accept | Alarms | Use a plain growing panel on 800×480 and 640×172 with three equal-height pairs in existing order: Alarms/Connection, Files/Network observations, Diagnostics/All observations. Use equal peer growth and compact gaps, remeasure pinned caption and icon sizes. Preserve the round toolbar and compact single-column fallback. | Exposes more destinations than the current wide strips without hiding them in tabs. Proposal 4: scroll_area · revise | All observations | Use one vertical fill scroll_area with a descriptive a11y.label beneath the persistent state. Keep the wide paired layout non-scrolling when it fits; otherwise give the rows natural minimum heights. Keep the round toolbar's horizontal region, with room for its padding and every button. Avoid a permanent fade over the last link. | The existing toolbar already owns a horizontally scrolling tools region. Adding a second vertical scroller around a scrolling panel would make touch and focus handling ambiguous. Checks/uncertainties: Test positive alarm counts even with Idle, Alarm and Alarm:… with missing or empty messages, null count, zero timestamp, Unknown, and verified clear. A transition to alarm while scrolled must remain visible. | Ensure exactly one Alarms push, no acknowledgment/reset, and preserve connection.yaml, jobs.yaml, shared live-network, diagnostics overview and information overview across nine hosts. | Compare the 800 and bar paired layouts, full Network observations caption, round toolbar geometry, input badges and translations. Verify final-link reveal, activation and Back by swipe, wheel, encoder, arrows, joystick and two buttons. | No active or clear alarm frame is shown. Alarm detail availability, count freshness and the existing scrolling behavior must be checked independently of the idle screenshot.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/health-center.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Idle and unavailable alarm status both fit, but the bottom diagnostics cue almost touches footer. recommendation: Explicitly identify motion state; reserve scroll affordance before footer.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/health-center.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Light long-bar health view has small low-contrast status and lower diagnostics missing below fold. recommendation: Give alarm-state text more weight, distinguish motion Idle, and signal overflow more clearly.

### Review observation/proposal — shift-notes.html
Source: [shift-notes.html](../../../../docs/research/shift-notes.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/health-center.yaml: None None → None; viewport None×None None, fixture None, baseline source . observed: Idle and alarm unavailable are distinct visible rows, but bottom diagnostics immediately above footer. recommendation: Make stale/unknown status explicit; strengthen scroll cue if more actions available.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/health-center.yaml: 3.49-inch bar, landscape cnc/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/health-center.yaml: 3.49-inch bar, landscape laser/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/health-center.yaml: 3.49-inch bar, landscape lathe/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/health-center.yaml: 3.49-inch bar, landscape marlin/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/health-center.yaml: 3.49-inch bar, landscape plotter/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/health-center.yaml: 3.49-inch bar, landscape printer/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/health-center.yaml: 3.49-inch bar, landscape prusa/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/health-center.yaml: 3.49-inch bar, landscape smoothie-glcd/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/health-center.yaml: 3.49-inch bar, landscape universal/health-center.yaml 5 34.2 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/health-center.yaml: 2.41-inch cnc/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/health-center.yaml: 2.41-inch laser/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/health-center.yaml: 2.41-inch lathe/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/health-center.yaml: 2.41-inch marlin/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/health-center.yaml: 2.41-inch plotter/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/health-center.yaml: 2.41-inch printer/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/health-center.yaml: 2.41-inch prusa/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/health-center.yaml: 2.41-inch smoothie-glcd/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/health-center.yaml: 2.41-inch universal/health-center.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/health-center.yaml: 1.85-inch round cnc/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/health-center.yaml: 1.85-inch round laser/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/health-center.yaml: 1.85-inch round lathe/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/health-center.yaml: 1.85-inch round marlin/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/health-center.yaml: 1.85-inch round plotter/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/health-center.yaml: 1.85-inch round printer/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/health-center.yaml: 1.85-inch round prusa/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/health-center.yaml: 1.85-inch round smoothie-glcd/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/health-center.yaml: 1.85-inch round universal/health-center.yaml 7 16.2 x 4.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/health-center.yaml: 3.49-inch bar, portrait cnc/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/health-center.yaml: 3.49-inch bar, portrait laser/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/health-center.yaml: 3.49-inch bar, portrait lathe/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/health-center.yaml: 3.49-inch bar, portrait marlin/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/health-center.yaml: 3.49-inch bar, portrait plotter/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/health-center.yaml: 3.49-inch bar, portrait printer/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/health-center.yaml: 3.49-inch bar, portrait prusa/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/health-center.yaml: 3.49-inch bar, portrait smoothie-glcd/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/health-center.yaml: 3.49-inch bar, portrait universal/health-center.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s24
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s24). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/health-center.yaml: Machine health: The machine state and alarm count now form one status group. The larger state and heartbeat symbol distinguish this overview from settings.

### Historical comparison or proposal — astra-screen-design.html #health-center-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#health-center-0-2). Historic evidence; reconcile actual current revision before acting.

Health at a glance, diagnostics within reach: Connection · 80 × 60 → 166 × 98 px Center the live machine state and alarm summary as a single visual anchor. Tighten the diagnostic list on square, round and landscape panels so the final observation link is easier to reach. On the narrow portrait bar, turn the cramped Alarms and Connection pair into full-width consecutive actions, use smaller lettering for the truncated network label and distribute the spare height across the five destinations. Keep Back and Stop fixed, preserve the landscape action rail and leave the already balanced Universal Small round layout intact apart from status alignment. Compact unpictured roots receive only conservative status adjustments. The narrow portrait title lacks a symbol, which requires a structural change. Verify active alarms, unavailable and populated observations, refresh behavior, focus reveal, round-edge clearance and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the generator minimum of 600 × 400. Unpictured sizes and states remain unverified.

### Historical comparison or proposal — astra-screen-design.html #health-center-0-6
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#health-center-0-6). Historic evidence; reconcile actual current revision before acting.

Health at a glance, diagnostics within reach: Now fully in view — All observations Center the live machine state and alarm summary as a single visual anchor. Tighten the diagnostic list on square, round and landscape panels so the final observation link is easier to reach. On the narrow portrait bar, turn the cramped Alarms and Connection pair into full-width consecutive actions, use smaller lettering for the truncated network label and distribute the spare height across the five destinations. Keep Back and Stop fixed, preserve the landscape action rail and leave the already balanced Universal Small round layout intact apart from status alignment. Compact unpictured roots receive only conservative status adjustments. The narrow portrait title lacks a symbol, which requires a structural change. Verify active alarms, unavailable and populated observations, refresh behavior, focus reveal, round-edge clearance and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the generator minimum of 600 × 400. Unpictured sizes and states remain unverified.

### Historical comparison or proposal — astra-screen-design.html #health-center-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#health-center-0-1). Historic evidence; reconcile actual current revision before acting.

Health at a glance, diagnostics within reach: Now fully in view — All observations Center the live machine state and alarm summary as a single visual anchor. Tighten the diagnostic list on square, round and landscape panels so the final observation link is easier to reach. On the narrow portrait bar, turn the cramped Alarms and Connection pair into full-width consecutive actions, use smaller lettering for the truncated network label and distribute the spare height across the five destinations. Keep Back and Stop fixed, preserve the landscape action rail and leave the already balanced Universal Small round layout intact apart from status alignment. Compact unpictured roots receive only conservative status adjustments. The narrow portrait title lacks a symbol, which requires a structural change. Verify active alarms, unavailable and populated observations, refresh behavior, focus reveal, round-edge clearance and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the generator minimum of 600 × 400. Unpictured sizes and states remain unverified.

### Historical comparison or proposal — astra-screen-design.html #health-center-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#health-center-0-0). Historic evidence; reconcile actual current revision before acting.

Health at a glance, diagnostics within reach: Now fully in view — All observations Center the live machine state and alarm summary as a single visual anchor. Tighten the diagnostic list on square, round and landscape panels so the final observation link is easier to reach. On the narrow portrait bar, turn the cramped Alarms and Connection pair into full-width consecutive actions, use smaller lettering for the truncated network label and distribute the spare height across the five destinations. Keep Back and Stop fixed, preserve the landscape action rail and leave the already balanced Universal Small round layout intact apart from status alignment. Compact unpictured roots receive only conservative status adjustments. The narrow portrait title lacks a symbol, which requires a structural change. Verify active alarms, unavailable and populated observations, refresh behavior, focus reveal, round-edge clearance and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the generator minimum of 600 × 400. Unpictured sizes and states remain unverified.

### Historical comparison or proposal — astra-screen-design.html #health-center-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#health-center-0-3). Historic evidence; reconcile actual current revision before acting.

Health at a glance, diagnostics within reach: Layout changes · gap, padding, text align Center the live machine state and alarm summary as a single visual anchor. Tighten the diagnostic list on square, round and landscape panels so the final observation link is easier to reach. On the narrow portrait bar, turn the cramped Alarms and Connection pair into full-width consecutive actions, use smaller lettering for the truncated network label and distribute the spare height across the five destinations. Keep Back and Stop fixed, preserve the landscape action rail and leave the already balanced Universal Small round layout intact apart from status alignment. Compact unpictured roots receive only conservative status adjustments. The narrow portrait title lacks a symbol, which requires a structural change. Verify active alarms, unavailable and populated observations, refresh behavior, focus reveal, round-edge clearance and rail continuity with companion frames. Check Universal Large eligibility separately against the requested threshold above 800 × 600 rather than the generator minimum of 600 × 400. Unpictured sizes and states remain unverified.

### Historical comparison or proposal — screen-layout-trials.html #saved46
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved46). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/health-center.yaml: Machine health: Increase the navigation text below the status summary. Keep connection and alarms together.

### Historical comparison or proposal — screen-layout-trials.html #saved46
Source: [screen-layout-trials.html](../../../../docs/research/screen-layout-trials.html#saved46). Historic evidence; reconcile actual current revision before acting.

Machine health: Increase the navigation text below the status summary. Keep connection and alarms together.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-39990626ab63ebbf7669f831
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-39990626ab63ebbf7669f831). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/health-center.yaml: lathe/health-center.yaml: shared/machine-v1/diagnostics/health.yaml · synthetic-connected-idle-v1 Observed: Idle and unavailable alarm status both fit, but the bottom diagnostics cue almost touches footer. Recommendation: Explicitly identify motion state; reserve scroll affordance before footer.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-39990626ab63ebbf7669f831
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-39990626ab63ebbf7669f831). Historic evidence; reconcile actual current revision before acting.

lathe/health-center.yaml: shared/machine-v1/diagnostics/health.yaml · synthetic-connected-idle-v1 Observed: Idle and unavailable alarm status both fit, but the bottom diagnostics cue almost touches footer. Recommendation: Explicitly identify motion state; reserve scroll affordance before footer.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-a0f181ac96a2c3e0aadf71dd
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-a0f181ac96a2c3e0aadf71dd). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/health-center.yaml: plotter/health-center.yaml: shared/machine-v1/diagnostics/health.yaml · synthetic-connected-idle-v1 Observed: Light long-bar health view has small low-contrast status and lower diagnostics missing below fold. Recommendation: Give alarm-state text more weight, distinguish motion Idle, and signal overflow more clearly.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-a0f181ac96a2c3e0aadf71dd
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-a0f181ac96a2c3e0aadf71dd). Historic evidence; reconcile actual current revision before acting.

plotter/health-center.yaml: shared/machine-v1/diagnostics/health.yaml · synthetic-connected-idle-v1 Observed: Light long-bar health view has small low-contrast status and lower diagnostics missing below fold. Recommendation: Give alarm-state text more weight, distinguish motion Idle, and signal overflow more clearly.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-e6b3d54441188ac74e9c3e19
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-e6b3d54441188ac74e9c3e19). Historic evidence; reconcile actual current revision before acting.

universal/health-center.yaml: shared/machine-v1/diagnostics/health.yaml · synthetic-connected-idle-v1 Observed: Idle and alarm unavailable are distinct visible rows, but bottom diagnostics immediately above footer. Recommendation: Make stale/unknown status explicit; strengthen scroll cue if more actions available.

### Historical comparison or proposal — shift-notes.html #iris-r8-screen-e6b3d54441188ac74e9c3e19
Source: [shift-notes.html](../../../../docs/research/shift-notes.html#iris-r8-screen-e6b3d54441188ac74e9c3e19). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/health-center.yaml: universal/health-center.yaml: shared/machine-v1/diagnostics/health.yaml · synthetic-connected-idle-v1 Observed: Idle and alarm unavailable are distinct visible rows, but bottom diagnostics immediately above footer. Recommendation: Make stale/unknown status explicit; strengthen scroll cue if more actions available.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/cnc/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/health-center.yaml: # CNC Health Center Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG, with round and landscape in scaled previews. Exact scene hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The round heading loses “health”, and the connection value is clipped to “connecte” without an ellipsis. Compact shows the full value, but the marker overlaps Machine SD. Both status values and navigation are visible in landscape. See [shared findings](../shared-causes.md) for the round header and scroll marker. Other themes, scrolled, focused and native states remain open where applicable. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/laser/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/health-center.yaml: # Machine health Historical browser capture with a synthetic controller. The connected and Idle cards fit. Compact shows Alarms and Connection, with the Machine SD caption at the scroll edge. Round abbreviates the historical title. Desktop shows all five destinations. | Initial preview | JPEG SHA-256 | | --- | --- | | 256×144 | `a6cd98d2f62a84770ad9830e50c995861ebb6ff3c373d8fcaf62a3189cc0b183` | | 360×360 round | `4770ea6741eba75474fc204a3880d96fe9672fa555635465ef44e735289912d8` | | 1280×720 | `f40c6eac94bf22bb1a1ab8dfdbcba8cadd856487bf20dfd1e53ca7bcdaeb6eb5` | No control was activated. Interaction and other states remain open. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/lathe/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/health-center.yaml: # Machine health Historical browser capture with a synthetic controller. The connected and Idle cards fit. Compact shows Alarms and Connection, with the Machine SD caption at the scroll edge. Round abbreviates the historical title. Desktop shows all five destinations. | Initial preview | JPEG SHA-256 | | --- | --- | | 256×144 | `b4bef397a196bb7ee6132d068dd95efc40461f799758c2f95fc9f82f3c89e49e` | | 360×360 round | `d559f9bc5a82d1c56ca2bf8672048e4c3bb0bbc8d68a1a28f8e013d3d22bb3e4` | | 1280×720 | `14e1ef957b9ecd1264faf0bc15f2f657466620704d681cf4e2d0ac15415db2bc` | No control was activated. Interaction and other states remain open. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/marlin/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/health-center.yaml: # Machine health ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The connected and Idle values and the first two links fit. The next row is partly visible where the historical scroll marker intrudes. Recheck on the rebuilt engine. The round value clipping is tracked separately in the shared cause ledger. No machine action was used. Capture SHA-256 `d3d80f87b609e31121f5c44b0d9669154c9b1191d4edc1dc94aa363424792559`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. Machine health truncates at “Machine…” in the old standard header. The connected and Idle values fit in this typography. Compare the shared title repair on a fresh browser build. No machine action was used. Capture SHA-256 `3e7ae5218c1fb2f4218df49df3c2cfccf8b2e895b14f320d903520ea959e572a`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. The status area, all five links and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `f40c6eac94bf22bb1a1ab8dfdbcba8cadd856487bf20dfd1e53ca7bcdaeb6eb5`. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/plotter/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/health-center.yaml: # Machine health ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The connected and Idle values and the first two links fit. The next row is partly visible where the historical scroll marker intrudes. Recheck on the rebuilt engine. The round value clipping is tracked separately in the shared cause ledger. No machine action was used. Capture SHA-256 `d3d80f87b609e31121f5c44b0d9669154c9b1191d4edc1dc94aa363424792559`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. Machine health truncates at “Machine…” in the old standard header. The connected and Idle values fit in this typography. Compare the shared title repair on a fresh browser build. No machine action was used. Capture SHA-256 `2188af0862c9d91f387dae76c91e16e86434888102028cbc49a8b14694d44c2d`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. The status area, all five links and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `f40c6eac94bf22bb1a1ab8dfdbcba8cadd856487bf20dfd1e53ca7bcdaeb6eb5`. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/printer/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/health-center.yaml: # Health center Source is `examples/interface-sets/printer/health-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `6a5b7b4bcbfdccc1e53b086eee57f38b02b94e45485cc64123ec5e6ee9e3ef3b`). The Connection value is clipped to connecte in the historical frame. Idle, Alarms and Connection remain readable. Check the connected status card in the rebuilt browser. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The rebuilt browser at 360×360 round paints the full connected value and Idle in the initial Machine health frame with a synthetic controller (scene PNG SHA256 `3fdcddfaa4791eba6caaa2be81075e0b13c0bacce85d6d6098cec2191d1f92d4`). The historical truncation did not reproduce with this build and fixture. With no controller, each card displays a complete missing-value marker (scene PNG SHA256 `c6598a773b743daa1b692dd3b90c7b574c53f3842af70c9d9edca31846392249`). The 256×144 browser replay also paints connected with a complete value clip (scene PNG SHA256 `5bab30065ca3e43dd086a0e6629b4701fb5bbd8cd83199ddde1a1e6e1c1dd421`). Historical compact Printer browser replay JPEG SHA-256 `023d683ea0d64868405f59c9a3d1150d417d0cd8ea6cc755bfefd751b4b321d1`. Connected, Idle, Alarms and Connection fit. Machine SD starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `712ba84845f9f7a5db2f44fc1297ac5886dde5a80f3c2bdad3285bb3766a89d4`. Connected, Idle and five navigation choices fit. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/prusa/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/health-center.yaml: # Machine health ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The connected and Idle values and the first two links fit. The next row is partly visible where the historical scroll marker intrudes. Recheck on the rebuilt engine. The round value clipping is tracked separately in the shared cause ledger. No machine action was used. Capture SHA-256 `a6cd98d2f62a84770ad9830e50c995861ebb6ff3c373d8fcaf62a3189cc0b183`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. Machine health truncates at “Machine…” in the old standard header. The connected and Idle values fit in this typography. Compare the shared title repair on a fresh browser build. No machine action was used. Capture SHA-256 `b002d0a3b76c7df989fe72b29f1f7bb8918f56cfdbfd97f811fd1c6b170a9ece`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. The status area, all five links and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `f40c6eac94bf22bb1a1ab8dfdbcba8cadd856487bf20dfd1e53ca7bcdaeb6eb5`. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/smoothie-glcd/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/health-center.yaml: # Machine health ## Historical compact browser review Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. The connected and Idle values and the first two links fit. The next row is partly visible where the historical scroll marker intrudes. Recheck on the rebuilt engine. The round value clipping is tracked separately in the shared cause ledger. No machine action was used. Capture SHA-256 `49ec063726fa5a79789e6f05077705dc40ffb13f35927e6955c4ad73aba5bc68`. ## Historical round browser review Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. Machine health truncates at “Machine…” in the old standard header. The connected and Idle values fit in this typography. Compare the shared title repair on a fresh browser build. No machine action was used. Capture SHA-256 `c96944f74245c05dc00dcdae5d9d3bf8320baeafea28bdbd0a737633d5cec620`. ## Historical desktop overview Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. The status area, all five links and the fixed footer are visible. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `f40c6eac94bf22bb1a1ab8dfdbcba8cadd856487bf20dfd1e53ca7bcdaeb6eb5`. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

### Existing Markdown review (recorded at earlier revision) — health-center.md
Source: [health-center.md](../../../../docs/research/screen-reviews/universal/health-center.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/health-center.yaml: # Health center Source is `examples/interface-sets/universal/health-center.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `5a5696335965b67c4bee726ad447ac9601d99b30267357f09016a72c3a0fbaad`). The Connection value is clipped to connecte in the historical frame. Idle, Alarms and Connection remain readable. Check the connected status card in the rebuilt browser. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The rebuilt browser at 360×360 round paints the full connected value and Idle in the initial Machine health frame with a synthetic controller (scene PNG SHA256 `85b67242bf9894291beb9c96a5de3e7c870579f8739b7b3c957f231be286a344`). The historical truncation did not reproduce with this build and fixture. The 256×144 browser replay also paints connected with a complete value clip (scene PNG SHA256 `05179daf911b50813c6c41f18c78d3d931b8271c103cdb79723b427cd4a2ce81`). Historical compact Universal browser replay JPEG SHA-256 `28e8885cff143fe78722b06468dcf608b72dae11de8d3c72a73ace14817a040b`. Connection, Idle and two links fit. Machine SD starts at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `712ba84845f9f7a5db2f44fc1297ac5886dde5a80f3c2bdad3285bb3766a89d4`. Connected/idle cards and five destinations fit. The [current Machine health workflow review](../inventory/machine-health-workflow.md) records the disposition and applicable state and navigation evidence.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S4 actual operator navigation
Read-only synthetic lathe, panel-portrait; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R13-S4-F3: Machine health reports Idle and no alarms reported from this fixture; diagnostic categories fit.. See docs/research/shift-notes.html#ref-R13-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S7 actual operator navigation
Read-only synthetic laser, long-bar-portrait; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R14-S7-F3: Machine health reports Idle and No alarms reported; large destinations fill available height.; R14-S7-F5: Back restores Alarms focus.. See docs/research/shift-notes.html#ref-R14-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S3 actual operator navigation
Read-only synthetic lathe, panel-landscape; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R15-S3-F3: Machine health reports no alarms.. See docs/research/shift-notes.html#ref-R15-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S6 actual operator navigation
Read-only synthetic laser, small-panel; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R15-S6-F3: Machine health reports Idle and no alarms.. See docs/research/shift-notes.html#ref-R15-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S16 actual operator navigation
Read-only synthetic lathe, panel-landscape; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R15-S16-F3: Health reports no alarms.; R15-S16-F7: Back highlights Alarms.. See docs/research/shift-notes.html#ref-R15-S16, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R15 R15-S19 actual operator navigation
Read-only synthetic laser, small-panel; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R15-S19-F3: Machine health shows no alarms.; R15-S19-F7: Back highlights Alarms.. See docs/research/shift-notes.html#ref-R15-S19, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R24-S3-F3: Health Idle and No alarms reported; diagnostics accessible.; R24-S3-F8: Back to health; Diagnostics focus restored.. See docs/research/shift-notes.html#ref-R24-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S5 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R24-S5-F3: Health accurately shows Idle and no alarms reported; Alarms link accessible.. See docs/research/shift-notes.html#ref-R24-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S6 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R24-S6-F3: Machine health reports observed state and no alarms reported.; R24-S6-F6: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S6, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S10 actual operator navigation
Synthetic read-only browser preview lathe, wide; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R24-S10-F3: Machine health reports observed state and no alarms reported.; R24-S10-F8: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S10, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S11 actual operator navigation
Synthetic read-only browser preview laser, small-panel; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R24-S11-F3: Machine health reports observed state and no alarms reported.; R24-S11-F8: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S12 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R24-S12-F3: Machine health reports observed state and no alarms reported.; R24-S12-F6: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S13 actual operator navigation
Synthetic read-only browser preview cnc, esp-square; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R24-S13-F3: Machine health reports observed state and no alarms reported.; R24-S13-F6: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S13, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R24 R24-S14 actual operator navigation
Synthetic read-only browser preview lathe, long-bar-portrait; staged YAML SHA-256 206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3. R24-S14-F3: Machine health reports observed state and no alarms reported.; R24-S14-F8: Back restores focus to previous screen and its observed state.. See docs/research/shift-notes.html#ref-R24-S14, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R29 astra-63-1: isolated comparison
Passive warning/readiness presentation only: neutral wrapping and contrast on existing full alarm/detail and combined job status text; active alarm tag to nonclosable error alert on roomy roots, original positive visibility predicate and tone unchanged, no new action. Exact bound expressions, labels, IDs, guards and typed events preserved. Static slice, not separate delivery/status implementation. 0/6 matching static pairs. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. Baseline shows Alarm · cause unknown, not supplied messages; draft rejected by native schema because alert.text is both set and bound. No after, no comparison credit. Baseline shows Idle / No alarms reported. Draft rejected by native schema before render; no healthy-control pass. No production change or workflow approval. Baseline `206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3`; draft `0b5f3e56ff1152bb3ed1ab6d3b78049aab326557f4905b6f5b458b9afb6d2250`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-astra-63-1).

### 2026-12-25 R29R astra-63-1: isolated comparison
Exact rejected R29 draft, remove only conflicting literal alert.text; original binding text and visibility, error tone and nonclosable flag remain. No action or production change. 9/9 matching static pairs. Pixel-identical compact fallback. Reported alarms: 2 fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical compact fallback. Alarm · cause unknown fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. Pixel-identical compact fallback. Reported alarms: 2 fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical compact fallback. Alarm · cause unknown fully visible, no new close or action. Existing narrow navigation or Stop clipping remains unchanged. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. Actual nonclosable error alert now displays Reported alarms: 2 in bold left-aligned text. Alarms remains separate and Stop visible, but additional height clips Diagnostics in initial viewport. Do not approve shared-wide variant without adjusting space. Actual nonclosable error alert now displays Alarm · cause unknown in bold left-aligned text. Alarms remains separate and Stop visible, but additional height clips Diagnostics in initial viewport. Do not approve shared-wide variant without adjusting space. Pixel-identical healthy control. Idle and No alarms reported shown, no active alert or Stop shown. Existing lower navigation may be below viewport. No production change or workflow approval. Baseline `206249ae1fb2c5431f310b5626d2217a901dfe1ac11f5981449a15d7663028c3`; draft `06903de354d1573003193e1178f97b4e08b927aa1c4c3cfd9b0df70a073e2944`. [Exact side-by-side evidence](../../../../docs/research/astra-visual-pilot-2026-12-24.html#r29-repair-astra-63-1).
