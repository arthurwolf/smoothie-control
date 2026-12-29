# Software stop — screen design history

**Source:** [stop.yaml](stop.yaml) · ID `machine-v1-common-stop` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `b5064a61917b5fc66b61c7d75cbbd4e24e34d44f0966b86b2b1969f86592bcf1` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

The software stop confirmation screen reached from the Stop button on almost every page. It is not a physical emergency stop.

- Root kind: `container`.
- Component/node kinds in current source: `container` (32), `text` (32), `button` (24), `back` (8), `machine_request` (8), `navigate` (8), `stop` (8), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Software stop`, `Machine state unknown`, `Software stop, not an E-stop.`, `Inspect alarms`, `Back`, `Stop`, `Send stop now`, `Not an E-stop.`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 240}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Stop] Software stop
- CNC: CNC operating modes > [Jog] Manual movement > [Stop] Software stop
- CNC: CNC operating modes > [Setup] Milling preparation > [Stop] Software stop

Outgoing authored navigation targets (sample): `shared/machine-v1/diagnostics/alarms.yaml`.

Direct incoming source references (273, not a reachability claim): [coordinate-g59-1.md](../../../interface-sets/cnc/coordinate-g59-1.md), [coordinate-g59-2.md](../../../interface-sets/cnc/coordinate-g59-2.md), [coordinate-g59-3.md](../../../interface-sets/cnc/coordinate-g59-3.md), [fans.md](../../../interface-sets/cnc/fans.md), [file-actions.md](../../../interface-sets/cnc/file-actions.md), [heaters.md](../../../interface-sets/cnc/heaters.md), [home.md](../../../interface-sets/cnc/home.md), [job-review.md](../../../interface-sets/cnc/job-review.md), [job.md](../../../interface-sets/cnc/job.md), [milling-preflight.md](../../../interface-sets/cnc/milling-preflight.md), [motion.md](../../../interface-sets/cnc/motion.md), [peripherals.md](../../../interface-sets/cnc/peripherals.md), [prepare.md](../../../interface-sets/cnc/prepare.md), [settings.md](../../../interface-sets/cnc/settings.md), [spindles.md](../../../interface-sets/cnc/spindles.md), [stock.md](../../../interface-sets/cnc/stock.md), [switches.md](../../../interface-sets/cnc/switches.md), [workspace-guide.md](../../../interface-sets/cnc/workspace-guide.md). Additional callers use the same source route.

Shared body for 9 explicit aliases: [cnc/stop.yaml](../../../interface-sets/cnc/stop.md), [laser/stop.yaml](../../../interface-sets/laser/stop.md), [lathe/stop.yaml](../../../interface-sets/lathe/stop.md), [marlin/stop.yaml](../../../interface-sets/marlin/stop.md), [plotter/stop.yaml](../../../interface-sets/plotter/stop.md), [printer/stop.yaml](../../../interface-sets/printer/stop.md), [prusa/stop.yaml](../../../interface-sets/prusa/stop.md), [smoothie-glcd/stop.yaml](../../../interface-sets/smoothie-glcd/stop.md), [universal/stop.yaml](../../../interface-sets/universal/stop.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+1664/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+44/−23).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+16/−6).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+72/−40).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n14 'Stop' [heigh=40 grow=1 basis=0] ['shared/machine-v1/common/stop.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n19 'Stop' [heigh=40 grow=1 basis=0] ['shared/machine-v1/common/stop.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n13 'Stop' [heigh=40 grow=1 basis=0] ['shared/machine-v1/common/stop.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n17 'Stop' [heigh=40 grow=1 basis=0] ['shared/machine-v1/common/stop.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n14 'Stop' [heigh=28 grow=1 basis=0] ['shared/machine-v1/common/stop.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n26 'Stop' [heigh=40 grow=1 basis=0] ['shared/machine-v1/common/stop.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n31 'Stop' [heigh=40 grow=1 basis=0] ['shared/machine-v1/common/stop.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/stop.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: "target": "shared/machine-v1/common/stop.yaml",
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: m=re.search(r"^PREFIX = .*\n",s,re.M);s=s[:m.end()]+"STOP_PAGE = 'shared/machine-v1/common/stop.yaml'\n"+s[m.end():]
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: STOP='{activate: [{kind: navigate, target: shared/machine-v1/common/stop.yaml, mode: push}]}'
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: self.assertTrue((ROOT / 'examples/shared-screens/machine-v1/common/stop.yaml').is_file())
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; grep -n '"Back"' -A22 examples/shared-screens/machine-v1/common/stop.yaml | grep -n "fit\|size\|role" | tail -4; python3 - <<'E'
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - `firmware/tests/tooling/test_shared_screen_authoring.py`: allows exactly the target `shared/machine-v1/common/stop.yaml` (asserts file exists); finds recheck button by id.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: Received: "missing shared/machine-v1/common/stop.yaml"
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: print(re.findall(r'target: "?([^"\n]+)',open('examples/shared-screens/machine-v1/common/stop.yaml').read()))
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: {"type": "error", "family": "universal-small", "operation": "manifest", "error": "required_content omits machine task dependencies", "missing": ["connection.yaml", "shared/icons/alert-triangle.png", "shared/icons/arrow-left.png", "shared/icons/player-stop.png", "shared/icons/plug-connected.png", "shared/icons/refresh.png", "shared/icons/search.png", "shared/machine-v1/common/stop.yaml", "shared/machine-v1/connection/discovery.yaml", "shared/machine-v1/diagnostics/alarms.yaml"]}
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: target: "shared/machine-v1/common/stop.yaml"
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/author.py:22:STOP_PAGE = 'shared/machine-v1/common/stop.yaml'
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - `examples/shared-screens/author.py`: in `bar_root` both buttons now have `extensions={'smoothie:button-fit': 'fixed'}` and text role `button` (same size); `STOP_PAGE = 'stop.yaml'` (was `shared/machine-v1/common/stop.yaml`).

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 101. This shared page is already the software-stop confirmation, not the machine's protective stop. At 800×480 Inspect alarms dominates the center while Send stop is disabled in the footer. On the 360 circle its caption is visibly reduced to Sen…, a real button-label fit defect rather than list overflow. At 256×144 the limitation and disabled action are legible but tightly packed; 640×172 retains a useful dedicated right rail. Idle and Software Stop unavailable are simulated states, not evidence of stopped equipment. Proposal 1: alert · revise | n7 | Use one titleless nonclosable warning/error alert for the applicable unavailable or failed outcome on roomy roots; use wrapping foreground text where constrained. Keep accepted with Check motion and outputs, pending and unresolved status visible; show a continuing capability block if distinct. Preserve the stop capability gate, host policy and existing deliberate repeat semantics pending verification. | A persistent alert is appropriate, but the small alert uses caption text and reserves at least 36px. Duplicating the limitation, delivery outcome and capability warning could crowd the short roots. The current stop predicate has no pending lock. Proposal 2: stack · accept | operator_stop; n6–n9; n11 | Use a centered measured status/action stack and reduce excess emphasis on Inspect alarms. On 360 move the bottom action row into a wider safe chord or give Send stop a dedicated full readable row directly above Back/Home, preserving logical action order and clear separation. Keep the rectangular and bar command locations stable. Strengthen disabled border/text within the disabled theme role, without making it appear available. | Restores the full command label and usable target, preferable to an icon-only replacement or another confirmation gesture. Proposal 3: label · revise | n6; n8 | Retain centered wrapping text for the limitation and reported state where required, with body contrast and short Not an E-stop on compact roots. Use a validated observation freshness source for stale wording; otherwise preserve Waiting for status for absent/unknown reports. Keep command outcomes separate. | label has no centering or wrap control, and its actual text child is not automatically centered. No explicit machine-state age field appears here. Checks/uncertainties: Check the actual resolved Send stop caption rather than assuming the source text Stop is what paints. Test full enabled and disabled captions, hit bounds and focus on both circle chords and all rectangular sizes. | Across all nine hosts simulate capability true/false/absent, Idle, Run, Hold, Alarm, pending, not_sent, uncertain and acknowledged with continuing motion or output reports. | Opening Stop, Back, Home and Inspect alarms must not issue stop. Only explicit operator_stop activation may request the existing stop intent; check denial and interrupted recovery without replay. | Check touch, keyboard, encoder, joystick and two-button access without long press, drag or extra modal. | Enabled appearance, host repeat policy and confirmed motion/output observations are not shown. Historical icon_button and sheet proposals for Stop and cancellation would lose explicit labeling or duplicate an existing confirmation route.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/stop.yaml: 3.49-inch bar, landscape cnc/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/stop.yaml: 3.49-inch bar, landscape laser/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/stop.yaml: 3.49-inch bar, landscape lathe/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/stop.yaml: 3.49-inch bar, landscape marlin/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/stop.yaml: 3.49-inch bar, landscape plotter/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/stop.yaml: 3.49-inch bar, landscape printer/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/stop.yaml: 3.49-inch bar, landscape prusa/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/stop.yaml: 3.49-inch bar, landscape smoothie-glcd/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/stop.yaml: 3.49-inch bar, landscape universal/stop.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/stop.yaml: 2.41-inch cnc/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/stop.yaml: 2.41-inch laser/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/stop.yaml: 2.41-inch lathe/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/stop.yaml: 2.41-inch marlin/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/stop.yaml: 2.41-inch plotter/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/stop.yaml: 2.41-inch printer/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/stop.yaml: 2.41-inch prusa/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/stop.yaml: 2.41-inch smoothie-glcd/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/stop.yaml: 2.41-inch universal/stop.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/stop.yaml: 1.85-inch round cnc/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/stop.yaml: 1.85-inch round laser/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/stop.yaml: 1.85-inch round lathe/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/stop.yaml: 1.85-inch round marlin/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/stop.yaml: 1.85-inch round plotter/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/stop.yaml: 1.85-inch round printer/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/stop.yaml: 1.85-inch round prusa/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/stop.yaml: 1.85-inch round smoothie-glcd/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/stop.yaml: 1.85-inch round universal/stop.yaml 3 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/stop.yaml: 3.49-inch bar, portrait cnc/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/stop.yaml: 3.49-inch bar, portrait laser/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/stop.yaml: 3.49-inch bar, portrait lathe/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/stop.yaml: 3.49-inch bar, portrait marlin/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/stop.yaml: 3.49-inch bar, portrait plotter/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/stop.yaml: 3.49-inch bar, portrait printer/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/stop.yaml: 3.49-inch bar, portrait prusa/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/stop.yaml: 3.49-inch bar, portrait smoothie-glcd/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/stop.yaml: 3.49-inch bar, portrait universal/stop.yaml 2 10.7 x 3.7

### Historical comparison or proposal — research-screen-comparisons.html #comparison-8
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-8). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/stop.yaml: Software stop: The compact Stop screen fits the hardware emergency-stop guidance without scrolling and keeps the software command distinct from controller state. Session transcript line 89128. The compact round Software Stop screen shows the physical emergency stop guidance without scrolling. Before route examples/interface-sets/cnc/stop.yaml · source SHA-256 e7c7b5580f5ec89b370454bb3c9ba41ffca7fca876999bfafe70b0e0db94bbda After route examples/interface-sets/cnc/stop.yaml · source SHA-256 b5140882ad237aadce14c91d33f0a252fef0a1872ef9e5d11037d7e1196e8bd8 Selected rendered-source diff

### Historical comparison or proposal — astra-screen-design.html #stop-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#stop-0-0). Historic evidence; reconcile actual current revision before acting.

Make stop availability the focal point: Stop · 169 × 40 → 169 × 56 px Center the machine state, connection status and safety distinction beneath the title. Give Back and Stop more useful height while reducing the oversized alarm shortcut, especially on Universal Small and the narrow portrait display. Keep the short landscape rail and compact scrolling layouts intact. The narrow portrait and small round titles lack symbols, which requires a structural change. Verify enabled Stop, active alarms, longer status messages, unpictured compact roots and round-edge clearance with companion renders. Check rail consistency across destinations and Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. Only the unavailable Idle state is pictured.

### Historical comparison or proposal — astra-screen-design.html #stop-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#stop-0-1). Historic evidence; reconcile actual current revision before acting.

Make stop availability the focal point: Stop · 385 × 56 → 385 × 76 px Center the machine state, connection status and safety distinction beneath the title. Give Back and Stop more useful height while reducing the oversized alarm shortcut, especially on Universal Small and the narrow portrait display. Keep the short landscape rail and compact scrolling layouts intact. The narrow portrait and small round titles lack symbols, which requires a structural change. Verify enabled Stop, active alarms, longer status messages, unpictured compact roots and round-edge clearance with companion renders. Check rail consistency across destinations and Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. Only the unavailable Idle state is pictured.

### Historical comparison or proposal — astra-screen-design.html #stop-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#stop-0-3). Historic evidence; reconcile actual current revision before acting.

Make stop availability the focal point: Stop · 80 × 28 → 80 × 48 px Center the machine state, connection status and safety distinction beneath the title. Give Back and Stop more useful height while reducing the oversized alarm shortcut, especially on Universal Small and the narrow portrait display. Keep the short landscape rail and compact scrolling layouts intact. The narrow portrait and small round titles lack symbols, which requires a structural change. Verify enabled Stop, active alarms, longer status messages, unpictured compact roots and round-edge clearance with companion renders. Check rail consistency across destinations and Universal Large eligibility above 800 × 600 against the current 600 × 400 generator minimum. Only the unavailable Idle state is pictured.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/cnc/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/stop.yaml: # Stop request Historical initial browser replay of `stop.yaml` through the synthetic CNC profile. The [capture matrix](browser-capture-matrix-2.md) identifies the original default-theme scenes at 256×144, 360×360 round and 1280×720. The advisory explains the software stop and directs the operator to physical emergency stop when required. Round truncates the title and splits the disabled Stop now footer into two lines. Verify readability with all input hints and confirmed disabled/enabled visuals in a synthetic fixture. This review performed no stop action. Other themes, native rendering and physical input remain open. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/laser/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/stop.yaml: # Stop Source is `examples/interface-sets/laser/stop.yaml`. The historical 360×360 round browser capture is byte-identical to the [reviewed round frame](../smoothie-glcd/stop.md) for the same route in Smoothieware GLCD (JPEG SHA256 `8e290c2aa1a86eea552ee5b3da1408044191f36b721a335e2df1e179c143da40`). Visible findings from that round first frame apply here. Other sizes, states, actions and current-renderer checks remain open. Historical 144p browser replay JPEG SHA-256 `a1132251538d8858f5e57b6a867d38a253176b3aee377926ad04d7f192451cc7` for laser. The initial viewport is byte-identical to the frame documented in the [marlin stop review](../marlin/stop.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `cfb7a27619423461e14727acac436a51d16d8b2c5960dc455632d965c126c9c0` for laser. The initial viewport is byte-identical to the frame documented in the [marlin stop review](../marlin/stop.md). Interaction is tracked separately. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/lathe/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/stop.yaml: # Stop Source is `examples/interface-sets/lathe/stop.yaml`. The historical 360×360 round browser capture is byte-identical to the [reviewed round frame](../universal-large/stop.md) for the same route in Universal Large (JPEG SHA256 `a3a334273c8346fc685303283f9de5ebcd5fcbbfc850dc555df363c6de4b0785`). Visible findings from that round first frame apply here. Other sizes, states, actions and current-renderer checks remain open. Historical 144p browser replay JPEG SHA-256 `a1132251538d8858f5e57b6a867d38a253176b3aee377926ad04d7f192451cc7` for lathe. The initial viewport is byte-identical to the frame documented in the [marlin stop review](../marlin/stop.md). Interaction is tracked separately. Historical desktop Lathe browser replay JPEG SHA-256 `10aa63119c4c3b1459cd1b701b55f51b673b5374d1f25cb0ddd71e0851ff5fdd`. The physical-stop warning, subdued software-stop actions and Inspect alarms fit. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/marlin/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/stop.yaml: # Stop request Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8e290c2aa1a86eea552ee5b3da1408044191f36b721a335e2df1e179c143da40`). The complete software-stop safety explanation and both dimmed stop actions render. The footer action wraps onto two lines and remains legible. Inspect alarms is a distinct navigation action. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/stop.md#browser-initial-256144-compact). SHA-256 `a1132251538d8858f5e57b6a867d38a253176b3aee377926ad04d7f192451cc7`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. The distinction between a software request and a safety-rated emergency stop fits. The body and footer request affordances are visibly subdued in the fixture. Inspect alarms is visible. No control was activated. JPEG SHA-256 `cfb7a27619423461e14727acac436a51d16d8b2c5960dc455632d965c126c9c0`. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/plotter/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/stop.yaml: # Stop request Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8e290c2aa1a86eea552ee5b3da1408044191f36b721a335e2df1e179c143da40`). The complete software-stop safety explanation and both dimmed stop actions render. The footer action wraps onto two lines and remains legible. Inspect alarms is a distinct navigation action. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/stop.md#browser-initial-256144-compact). SHA-256 `a1132251538d8858f5e57b6a867d38a253176b3aee377926ad04d7f192451cc7`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/stop.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `cfb7a27619423461e14727acac436a51d16d8b2c5960dc455632d965c126c9c0`. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/printer/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/stop.yaml: # Stop Source is `examples/interface-sets/printer/stop.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `bc25a9998f1cae9ecda9a2d5fcceb71b0de50be31563d85f83f31defc0bcd813`). The emergency stop warning, disabled Send stop now, Back and disabled Stop now fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `bfab1b4398804f19d6f15860f87718517e1caab98addb75ce05d1cd8d342b3c1`. The physical emergency-stop warning and Inspect alarms fit. Both software-stop actions are subdued. Historical desktop Printer browser replay JPEG SHA-256 `e418ca0821d76e9679d7eb4363c218899343fa5bda4ff3908b7fcf216434d1d0`. The physical emergency-stop warning and Inspect alarms fit. Software-stop actions are subdued. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/prusa/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/stop.yaml: # Stop request Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8e290c2aa1a86eea552ee5b3da1408044191f36b721a335e2df1e179c143da40`). The complete software-stop safety explanation and both dimmed stop actions render. The footer action wraps onto two lines and remains legible. Inspect alarms is a distinct navigation action. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/stop.md#browser-initial-256144-compact). SHA-256 `a1132251538d8858f5e57b6a867d38a253176b3aee377926ad04d7f192451cc7`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/stop.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `cfb7a27619423461e14727acac436a51d16d8b2c5960dc455632d965c126c9c0`. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/smoothie-glcd/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/stop.yaml: # Stop request Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8e290c2aa1a86eea552ee5b3da1408044191f36b721a335e2df1e179c143da40`). The complete software-stop safety explanation and both dimmed stop actions render. The footer action wraps onto two lines and remains legible. Inspect alarms is a distinct navigation action. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 256×144 compact The three-line instruction about using the physical emergency stop when required is fully visible. Both software Stop requests appear disabled. Inspect alarms and Back remain readable. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `a1132251538d8858f5e57b6a867d38a253176b3aee377926ad04d7f192451cc7`. ## Historical desktop output and tool review 1280×720 engine viewport, scaled overview, synthetic fixture. Byte-identical to the [inspected initial frame](../marlin/stop.md#historical-desktop-output-and-tool-review). No control was activated. JPEG SHA-256 `cfb7a27619423461e14727acac436a51d16d8b2c5960dc455632d965c126c9c0`. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

### Existing Markdown review (recorded at earlier revision) — stop.md
Source: [stop.md](../../../../docs/research/screen-reviews/universal/stop.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/stop.yaml: # Stop Source is `examples/interface-sets/universal/stop.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `c4b899c0a1573397412be218756031b986d71dbadaa6fdde8f99f8555c3204cf`). The safety warning and both disabled stop actions fit. Back remains accessible. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `bfab1b4398804f19d6f15860f87718517e1caab98addb75ce05d1cd8d342b3c1`. Safety notice wraps tightly but fits; both stop requests appear subdued in this fixture. Historical desktop Universal browser replay JPEG SHA-256 `e418ca0821d76e9679d7eb4363c218899343fa5bda4ff3908b7fcf216434d1d0`. Safety notice fits; historical view repeats the software stop request. The [current job workflow evidence](../inventory/job-workflows.md#active-job-and-software-stop-initial-frames) records the shared repair, applicable consumer checks and remaining verification.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
