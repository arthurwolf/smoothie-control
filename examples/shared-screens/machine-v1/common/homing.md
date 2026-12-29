# Reference axes — screen design history

**Source:** [homing.yaml](homing.yaml) · ID `machine-v1-common-homing` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Home each axis and see which axes are currently referenced.

- Root kind: `container`.
- Component/node kinds in current source: `container` (83), `button` (72), `text` (72), `machine_request` (56), `home` (48), `back` (8), `navigate` (8), `query` (8), `icon` (6), `stack` (1).
- Current visible labels from authored roots (sample, not a render): `Reference axes`, `Referencing not permitted`, `X reference not reported`, `Reference X`, `Y reference not reported`, `Reference Y`, `Z reference not reported`, `Reference Z`, `Reference not reported`, `Reference A`, `Reference B`, `Reference C`, `Back`, `Refresh`, `Refresh reference status`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Reference] Reference axes
- CNC: CNC operating modes > [Setup] Milling preparation > [Reference] Reference axes
- Laser: Laser workflow > [Move] Manual movement > [Reference] Reference axes

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (19, not a reachability claim): [milling-preflight.md](../../../interface-sets/cnc/milling-preflight.md), [motion.md](../../../interface-sets/cnc/motion.md), [prepare.md](../../../interface-sets/cnc/prepare.md), [stock.md](../../../interface-sets/cnc/stock.md), [prepare.md](../../../interface-sets/laser/prepare.md), [prepare.md](../../../interface-sets/plotter/prepare.md), [coordinate-center.md](../../../interface-sets/smoothie-glcd/coordinate-center.md), [coordinate-center.md](../../../interface-sets/universal/coordinate-center.md), [leveling.md](../../../interface-sets/universal/leveling.md), [milling-preflight.md](../../../interface-sets/universal/milling-preflight.md), [motion.md](../../../interface-sets/universal/motion.md), [prepare.md](../../../interface-sets/universal/prepare.md), [stock.md](../../../interface-sets/universal/stock.md), [coordinate-center-alt.md](coordinate-center-alt.md), [coordinate-center.md](coordinate-center.md), [leveling.md](leveling.md), [motion-alt.md](motion-alt.md), [motion.md](motion.md). Additional callers use the same source route.

Shared body for 8 explicit aliases: [cnc/homing.yaml](../../../interface-sets/cnc/homing.md), [laser/homing.yaml](../../../interface-sets/laser/homing.md), [marlin/homing.yaml](../../../interface-sets/marlin/homing.md), [plotter/homing.yaml](../../../interface-sets/plotter/homing.md), [printer/homing.yaml](../../../interface-sets/printer/homing.md), [prusa/homing.yaml](../../../interface-sets/prusa/homing.md), [smoothie-glcd/homing.yaml](../../../interface-sets/smoothie-glcd/homing.md), [universal/homing.yaml](../../../interface-sets/universal/homing.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3419/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1783/−582).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+137/−86).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+61/−12).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1237/−342).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; rg -n "Simulated print paused|'Paused'|\"Paused\"|Check all corners|of 4|corners checked" demos/3d-printer/source/*.py demos/3d-printer/{home,mesh,leveling,level-point}.yaml | cut -c1-330; echo; rg -n "Checking|referenced" examples/shared-screens/machine-v1/common/homing.yaml | cut -c1-420 | head -8; python3 - <<'E'
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: target: "shared/machine-v1/common/homing.yaml"
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; python3 tools/screen-notes/annotate.py 2>&1 | tail -1; diff -rq /media/arthur/tmp/smoothie-control-shift-fixes/b24/examples examples | wc -l; rg -l "screen notes" examples --glob '*.yaml' | wc -l; rg -l "screen notes" demos --glob '*.yaml' | wc -l; rg -n "screen.notes|annotate" examples/interface-sets/generate.py | head; grep -n -A3 "state_defaults" examples/shared-screens/machine-v1/common/homing.yaml | head
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: examples/shared-screens/machine-v1/common/homing.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd ~/dev/smoothieware/smoothie-control; wc -l examples/interface-sets/cnc/observe-axis.yaml; head -60 examples/interface-sets/cnc/observe-axis.yaml | cut -c1-200; grep -n "Checking…" examples/shared-screens/machine-v1/information/observe-axis.yaml examples/shared-screens/machine-v1/common/homing.yaml | cut -c1-420 | head -5; grep -rn "Checking…" examples/interface-sets/*.py examples/shared-screens/author.py | cut -c1-260; rg -l "Refresh" examples/interface-sets/*/*.yaml examples/shared-screens/**/*.yaml | while read f; do rg -q "Checking" $f || echo $f; done | sed 's|.*/\(.*/\)|\1|' | sort | uniq -c | sort -rn | head -60
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ('await load(driver.send({ kind: "start", interface_id: "printer", entry_screen: "homing.yaml" }))','frame(await load_controller_screen(driver, "printer", "homing.yaml", "shared/machine-v1/common/homing.yaml"))',1),

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 68. At 360 and 256×144 the repeated visible text ends at 'reference not', losing whether the reference was absent or unreported. The circle has substantial unused space below A. At 800×480 X/Y are complete but Z reaches the scroll edge; the 640×172 top Refresh and side exits leave X/Y/Z visible. Each Reference button requests real homing. The historical dropdown_button and multiselect proposals would hide the axis or create a new combined command; neither is appropriate for these per-axis requests. Proposal 1: tag · revise | n8/n11/n14/n17/n20/n23 | Use a compact axis letter plus a neutral bound tag with bindings.text mapping known_homed, known_unhomed and all other values explicitly. Use mutually exclusive static-tone instances only if needed, or centered wrapping primitive text where tags cannot fit. Keep axis identity in accessible context. | tag tone is static and its 20/26 px fixed height cannot wrap. A separate lamp would collapse the distinction between unreferenced and unreported. Proposal 2: label · accept | homing_clearance | Use a foreground clearance message matching the actual timestamp, home capability, machine state and excluded job-state predicates. Separate Job active, No status yet, Referencing unavailable and Wait for Idle as appropriate. Keep independent query.homing availability and manual Refresh feedback. | Explains why an Idle-looking controller can still reject referencing. Proposal 3: stack · accept | Reference X | Use a stretching row stack per configured axis with an aligned status area and an equally sized labeled Reference action. Preserve per-axis typed home axes expressions, configured names and every enable guard. Add distinct themed disabled borders. | Keeps observation and action together, with no new combined operation. Proposal 4: panel · revise | Reference axes | Use a plain column body with explicitly growing, stretch-aligned row children and usable minima for short configurations. Include only verified configured rows. On wide roots compare two ordered columns of status/action pairs with the current single list; when content exceeds available height let the rows take natural height in the vertical viewport. | A growing panel alone does not distribute height to its inner children, and a row panel with overflow:scroll scrolls horizontally. Proposal 5: scroll_area · revise | Reference C | Use one labeled vertical area for overflow, retain the existing separate Refresh position per root and fixed navigation, and disable fade where the runtime cue is present. Ensure a complete focused row can be revealed. | Fill scroll_area has an unshrinking content wrapper and an unconditional fade, so it cannot by itself grow a short list or keep the last action unobscured. Proposal 6: alert · revise | n5 | Use generic homing delivery text unless a verified request context supplies the axis. Separate pending/accepted from nonclosable not-sent/uncertain warnings. Validate captured session/epoch if available and never set machine.homed from acknowledgment. | session.homing_delivery provides no requested-axis or epoch information in the excerpt. Checks/uncertainties: Check absent, sparse and remapped axes X–C, all three reference states, complete translated words and accessible names on all four sizes. | Simulate Idle with active/paused/transition jobs, missing timestamp, denied home and query.homing independently. Confirm one correct single-axis home intent per activation and no duplicate pending request. | Check Refresh only queries homing, touch drags do not activate actions, all physical controls can reach C, and Back/Stop and recovery remain safe. | Parent axis visibility, request correlation and confirmation service behavior are not shown. No enabled or successful reference fixture is supplied.

### Historical comparison or proposal — component-adoption-gallery.html #homing-narrow-footer
Source: [component-adoption-gallery.html](../../../../docs/component-adoption-gallery.html#homing-narrow-footer). Historic evidence; reconcile actual current revision before acting.

Reach navigation while checking axis references: Refresh sits above Back, Home and Stop. The navigation buttons now show their labels and all 44 pixels of their height, up from 13. Ten interfaces share this result. Each registered all three simulated navigation presses and focus moved from Back to Home. No machine commands were issued. See homing-footer.json in the review. See baseline-replay.jsonl for the matched renders.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/homing.yaml: 3.49-inch bar, landscape cnc/homing.yaml 6 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/homing.yaml: 3.49-inch bar, landscape laser/homing.yaml 5 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/homing.yaml: 3.49-inch bar, landscape marlin/homing.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/homing.yaml: 3.49-inch bar, landscape plotter/homing.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/homing.yaml: 3.49-inch bar, landscape printer/homing.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/homing.yaml: 3.49-inch bar, landscape prusa/homing.yaml 4 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/homing.yaml: 3.49-inch bar, landscape smoothie-glcd/homing.yaml 6 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/homing.yaml: 3.49-inch bar, landscape universal/homing.yaml 6 34.4 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/homing.yaml: 2.41-inch cnc/homing.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/homing.yaml: 2.41-inch laser/homing.yaml 7 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/homing.yaml: 2.41-inch marlin/homing.yaml 6 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/homing.yaml: 2.41-inch plotter/homing.yaml 6 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/homing.yaml: 2.41-inch printer/homing.yaml 6 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/homing.yaml: 2.41-inch prusa/homing.yaml 6 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/homing.yaml: 2.41-inch smoothie-glcd/homing.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/homing.yaml: 2.41-inch universal/homing.yaml 8 15.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/homing.yaml: 1.85-inch round cnc/homing.yaml 8 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/homing.yaml: 1.85-inch round laser/homing.yaml 7 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/homing.yaml: 1.85-inch round marlin/homing.yaml 6 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/homing.yaml: 1.85-inch round plotter/homing.yaml 6 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/homing.yaml: 1.85-inch round printer/homing.yaml 6 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/homing.yaml: 1.85-inch round prusa/homing.yaml 6 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/homing.yaml: 1.85-inch round smoothie-glcd/homing.yaml 8 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/homing.yaml: 1.85-inch round universal/homing.yaml 8 6.8 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/homing.yaml: 3.49-inch bar, portrait cnc/homing.yaml 8 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/homing.yaml: 3.49-inch bar, portrait laser/homing.yaml 7 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/homing.yaml: 3.49-inch bar, portrait marlin/homing.yaml 6 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/homing.yaml: 3.49-inch bar, portrait plotter/homing.yaml 6 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/homing.yaml: 3.49-inch bar, portrait printer/homing.yaml 6 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/homing.yaml: 3.49-inch bar, portrait prusa/homing.yaml 6 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/homing.yaml: 3.49-inch bar, portrait smoothie-glcd/homing.yaml 8 6.9 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/homing.yaml: 3.49-inch bar, portrait universal/homing.yaml 8 6.9 x 3.7

### Historical comparison or proposal — operator-screen-comparisons.html #comparison-11
Source: [operator-screen-comparisons.html](../../../../docs/demo/operator-screen-comparisons.html#comparison-11). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/homing.yaml: Reference axes: Reference controls use configured axis identifiers for both reported status and the requested Home action. A renamed axis retains its corresponding command. Session transcript line 27610. Reference axes, machine status and probe and calibration screens use the configured axis identifiers. Homing sends the selected configured axis, and position readings show their reported units. Before route examples/interface-sets/cnc/homing.yaml · source SHA-256 9a1f659b71d8f577b70d35a18f4683c92022e5622a6008035c68130ba10fb302 After route examples/interface-sets/cnc/homing.yaml · source SHA-256 2ab5614965b58bce9b03d7015ab00755dfd53036ff95cca7a6c4f843f472587f

### Historical comparison or proposal — research-screen-comparisons.html #comparison-19
Source: [research-screen-comparisons.html](../../../../docs/demo/research-screen-comparisons.html#comparison-19). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/homing.yaml: Reference axes: Reference axes keeps reference status beside the corresponding Home action and fits the Refresh caption on one line. Session transcript line 91081. Reference axes keeps the axis status readable beside each Home action and fits the Refresh footer label on one line in full-size layouts. Before route examples/interface-sets/cnc/homing.yaml · source SHA-256 9a1f659b71d8f577b70d35a18f4683c92022e5622a6008035c68130ba10fb302 After route examples/interface-sets/cnc/homing.yaml · source SHA-256 2ab5614965b58bce9b03d7015ab00755dfd53036ff95cca7a6c4f843f472587f

### Historical comparison or proposal — panel-design-study.html #s8
Source: [panel-design-study.html](../../../../docs/panel-design-study.html#s8). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/homing.yaml: Reference axes: The home symbol ties the heading to the axis commands. Each reading and its button share a row that can grow into the spare height.

### Historical comparison or proposal — astra-screen-design.html #homing-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#homing-0-2). Historic evidence; reconcile actual current revision before acting.

Keep each axis and its Home action together: Home Z · 80 × 28 → 166 × 44 px Homing starts with identifying an axis whose reference is unknown, then choosing its matching Home action while retaining Back and Stop. Tighten the shared round layout so the fourth axis can clear the footer, and enlarge the Universal Small buttons within their existing rows. On the narrow portrait bar, use the spare height for full-width status and action pairs, with stronger separation between axes and stacked footer icons to make Refresh readable. Center readings in their half of wide rows to shorten the visual distance to the matching action, and give the primary axes consistent emphasis on ordinary landscape panels. Preserve the short landscape rail and compact 144-pixel layout. The unpictured short and miniature round roots remain unchanged because their available clearance is uncertain. Verify round clipping, six-axis scrolling, enabled and disabled states, lathe-specific configurations and focus reveal after rendering. Review the missing portrait title symbol, the Universal Small folder-like symbol, observation refresh and combined-axis capabilities separately. Request companion destination frames for rail movement and check Universal Large eligibility against the requested above-800 × 600 threshold rather than the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #homing-0-0
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#homing-0-0). Historic evidence; reconcile actual current revision before acting.

Keep each axis and its Home action together: Now fully in view — A reference unknown, Home A Homing starts with identifying an axis whose reference is unknown, then choosing its matching Home action while retaining Back and Stop. Tighten the shared round layout so the fourth axis can clear the footer, and enlarge the Universal Small buttons within their existing rows. On the narrow portrait bar, use the spare height for full-width status and action pairs, with stronger separation between axes and stacked footer icons to make Refresh readable. Center readings in their half of wide rows to shorten the visual distance to the matching action, and give the primary axes consistent emphasis on ordinary landscape panels. Preserve the short landscape rail and compact 144-pixel layout. The unpictured short and miniature round roots remain unchanged because their available clearance is uncertain. Verify round clipping, six-axis scrolling, enabled and disabled states, lathe-specific configurations and focus reveal after rendering. Review the missing portrait title symbol, the Universal Small folder-like symbol, observation refresh and combined-axis capabilities separately. Request companion destination frames for rail movement and check Universal Large eligibility against the requested above-800 × 600 threshold rather than the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #homing-0-1
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#homing-0-1). Historic evidence; reconcile actual current revision before acting.

Keep each axis and its Home action together: Layout changes · text align, text role Homing starts with identifying an axis whose reference is unknown, then choosing its matching Home action while retaining Back and Stop. Tighten the shared round layout so the fourth axis can clear the footer, and enlarge the Universal Small buttons within their existing rows. On the narrow portrait bar, use the spare height for full-width status and action pairs, with stronger separation between axes and stacked footer icons to make Refresh readable. Center readings in their half of wide rows to shorten the visual distance to the matching action, and give the primary axes consistent emphasis on ordinary landscape panels. Preserve the short landscape rail and compact 144-pixel layout. The unpictured short and miniature round roots remain unchanged because their available clearance is uncertain. Verify round clipping, six-axis scrolling, enabled and disabled states, lathe-specific configurations and focus reveal after rendering. Review the missing portrait title symbol, the Universal Small folder-like symbol, observation refresh and combined-axis capabilities separately. Request companion destination frames for rail movement and check Universal Large eligibility against the requested above-800 × 600 threshold rather than the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../../docs/research/screen-reviews/cnc/homing.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/homing.yaml: # CNC Homing Reviewed the initial default-theme browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG. Round and landscape were checked in scaled previews. Exact hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). Round truncates Reference / home and places the marker over the bottom of Home Y. Compact and landscape show Home X, Y and Z. No homing action was sent. See the [shared findings](../shared-causes.md) for the round heading and scroll marker. Alternate themes, scrolled, focused and native states remain open where applicable. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../../docs/research/screen-reviews/laser/homing.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/homing.yaml: # Homing Source is `examples/interface-sets/laser/homing.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `3067439682782bad1308d38571fbd3c440bb696f9766bcbb6d423fa7a5d098a6`). The historical title abbreviates Reference / home. The motion caution and X/Y controls fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `ae3f344fb20633a614346ec9fca981ac5aaad297e28e58e037dd545d9142f631` for laser. The initial viewport is byte-identical to the frame documented in the [marlin homing review](../marlin/homing.md). Interaction is tracked separately. Historical 720p browser replay JPEG SHA-256 `ae9efa5764c205766176166500afb4b632c7576222900f41dad230f066193c08` for laser. The initial viewport is byte-identical to the frame documented in the [marlin homing review](../marlin/homing.md). Interaction is tracked separately. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../../docs/research/screen-reviews/marlin/homing.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/homing.yaml: # Reference / home Historical round browser first frame at 360×360 with the synthetic profile (JPEG `444324757c699f44dae07dd4cfe7445c9db85a00e9cf5f5092fe6b638730477c`). The header ends at “Reference /…”. The travel-clearance warning and Home X fit. Home Y is partly visible and the next axis is below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/homing.md#browser-initial-256144-compact). SHA-256 `ae3f344fb20633a614346ec9fca981ac5aaad297e28e58e037dd545d9142f631`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/homing.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `ae9efa5764c205766176166500afb4b632c7576222900f41dad230f066193c08`. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../../docs/research/screen-reviews/plotter/homing.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/homing.yaml: # Reference / home Historical round browser first frame at 360×360 with the synthetic profile (JPEG `a7bb4a495e5e745c8c6ab52eb2250beafa60e744b8b06d1ade3b2408fb705353`). The header ends at “Reference /…”. The travel-clearance warning and Home X fit. Home Y is partly visible and the next axis is below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/homing.md#browser-initial-256144-compact). SHA-256 `ae3f344fb20633a614346ec9fca981ac5aaad297e28e58e037dd545d9142f631`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/homing.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `ae9efa5764c205766176166500afb4b632c7576222900f41dad230f066193c08`. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../../docs/research/screen-reviews/printer/homing.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/homing.yaml: # Homing Source is `examples/interface-sets/printer/homing.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `1282be1a0df05fdbed419ce15b9dd897b1d652bc12c6b64a6f28cf867678fe34`). The physical-movement warning and Home X fit. Home Y reaches the scrolling boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `bef61f9c14bf2a4e1e3b5f235237c460a9b9c4f59c0c8e8ef2b2d61c7cc73e79`. The travel warning and all three home actions fit. Historical desktop Printer browser replay JPEG SHA-256 `3984be81c5b4bbad43e27ca5ed4abfa381a757396854e44e48514839002da01f`. The clearance warning and all three home actions fit. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../../docs/research/screen-reviews/prusa/homing.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/homing.yaml: # Reference / home Historical round browser first frame at 360×360 with the synthetic profile (JPEG `27367b59384980b548705c55a14000ed7aef2e15e5fb025a92d4ab3d28b839e2`). The header ends at “Reference /…”. The travel-clearance warning and Home X fit. Home Y is partly visible and the next axis is below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 256×144 The retained compact JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/homing.md#browser-initial-256144-compact). SHA-256 `ae3f344fb20633a614346ec9fca981ac5aaad297e28e58e037dd545d9142f631`. This assessment covers the historical initial view. Interaction requires separate evidence. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/homing.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `ae9efa5764c205766176166500afb4b632c7576222900f41dad230f066193c08`. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../../docs/research/screen-reviews/smoothie-glcd/homing.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/homing.yaml: # Reference / home Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7524a75365a798a6023a5b316cd6372c045196f06022a50c50d1f3b9e706ca39`). The header ends at “Reference /…”. The travel-clearance warning and Home X fit. Home Y is partly visible and the next axis is below the body clip. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Browser initial 256×144 compact The homing warning wraps cleanly above three separately spaced axis requests. All three labels and both fixed footer controls fit. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `ae3f344fb20633a614346ec9fca981ac5aaad297e28e58e037dd545d9142f631`. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The travel advisory and X, Y and Z rows are distinct and fit above the fixed footer. No control was activated. JPEG SHA-256 `ae9efa5764c205766176166500afb4b632c7576222900f41dad230f066193c08`. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

### Existing Markdown review (recorded at earlier revision) — homing.md
Source: [homing.md](../../../../docs/research/screen-reviews/universal/homing.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/homing.yaml: # Homing Source is `examples/interface-sets/universal/homing.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `2ea70e82939fb256dc5ad89a14fe304534efa13412f41bab8677212073fc75da`). The physical-movement warning and Home X fit. Home Y reaches the scrolling boundary. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `bef61f9c14bf2a4e1e3b5f235237c460a9b9c4f59c0c8e8ef2b2d61c7cc73e79`. Travel warning and all three home actions fit. Historical desktop Universal browser replay JPEG SHA-256 `3984be81c5b4bbad43e27ca5ed4abfa381a757396854e44e48514839002da01f`. Warning and all three Home choices fit. The [current Reference axes review](../inventory/motion-workflow.md#reference-axes) records simulated request delivery and the retained reported reference.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S11 actual operator navigation
Synthetic read-only browser preview cnc, small-panel; staged YAML SHA-256 0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620. R19-S11-F3: Reference axes: X/Y/Z unreported, disabled.; R19-S11-F4: Read-only assertion verified.. See docs/research/shift-notes.html#ref-R19-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S12 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620. R19-S12-F3: X and Y only; Reference buttons disabled.; R19-S12-F4: XY-only read-only assertion verified.. See docs/research/shift-notes.html#ref-R19-S12, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620. R22-S1-F3: X/Z referenced, Y unreferenced, all Reference controls disabled.; R22-S1-F4: Verified categorical flags and disabled actions.. See docs/research/shift-notes.html#ref-R22-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S2 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620. R22-S2-F3: X unknown caption clipped; Y referenced; Reference buttons disabled.; R22-S2-F4: Verified actual unknown X, known Y.. See docs/research/shift-notes.html#ref-R22-S2, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S7 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620. R22-S7-F3: Actual A not referenced, XYZ referenced.; R22-S7-F4: Blocked wording mismatch; actual four-axis screen preserved.. See docs/research/shift-notes.html#ref-R22-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S8 actual operator navigation
Synthetic read-only browser preview plotter, long-bar-landscape; staged YAML SHA-256 0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620. R22-S8-F3: Both X and Y unreferenced.; R22-S8-F4: Confirmed categorical state and disabled buttons.. See docs/research/shift-notes.html#ref-R22-S8, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S9 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620. R22-S9-F3: X referenced, Y unreferenced, Z partial caption.; R22-S9-F4: Verified unknown Z and disabled controls; visual clipping noted.. See docs/research/shift-notes.html#ref-R22-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R22 R22-S18 actual operator navigation
Synthetic read-only browser preview cnc, wide; staged YAML SHA-256 0a50fbc0c87b7051a86aa544527e448f2dddfa14efef6168bbb645c262723620. R22-S18-F3: Reference list four axes, A not referenced.; R22-S18-F4: Reference flags and disabled controls verified.. See docs/research/shift-notes.html#ref-R22-S18, exact trace and actual capture. No production change or physical qualification.


### V08 — Reference request indicator (2026-12-26)

Arthur requested a visible in-icon spinner while a home/reference request is pending, across all applicable families and sizes. See [V08 scoped candidate and coverage](../../../../docs/research/v08-reference-spinner.md). Shared typed presentation preserves the existing request, guard, warning, caption and delivery meanings; no inference of physical progress. Candidate staged, not applied or visually verified.
