# More controls — screen design history

**Source:** [extensions.yaml](extensions.yaml) · ID `machine-v1-extensions` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `97e5db9bca3113a49d677a77023861eb20ebc5175d15711ade9e3ab554a79018` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Catch-all menu of other tasks (status, jobs, preparation, motion, peripherals, tuning, settings).

- Root kind: `container`.
- Component/node kinds in current source: `button` (80), `navigate` (72), `container` (55), `back` (8), `text` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `More controls`, `All tasks`, `Status`, `Files`, `Files on the controller`, `All preparation`, `Motion / offsets`, `Installed peripherals`, `Tune`, `Settings`, `Back`, `Stop`, `Peripherals`, `Tools`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 240}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Prusa: Home > [More controls] More controls
- Printer: Printer dashboard > [Hotend] Heater presets > [Available tools] More controls
- Smoothie GLCD: Watch > [Menu] Main menu > [More controls] More controls

Outgoing authored navigation targets (sample): `workspace-guide.yaml`, `status.yaml`, `jobs.yaml`, `prepare.yaml`, `motion.yaml`, `peripherals.yaml`, `tune.yaml`, `settings.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (20, not a reachability claim): [override-adjust.md](../../interface-sets/laser/override-adjust.md), [override-overview.md](../../interface-sets/laser/override-overview.md), [override-presets.md](../../interface-sets/laser/override-presets.md), [configuration.md](../../interface-sets/marlin/configuration.md), [home.md](../../interface-sets/prusa/home.md), [main.md](../../interface-sets/smoothie-glcd/main.md), [operation-center.md](../../interface-sets/universal/operation-center.md), [override-adjust.md](../../interface-sets/universal/override-adjust.md), [override-overview.md](../../interface-sets/universal/override-overview.md), [override-presets.md](../../interface-sets/universal/override-presets.md), [preflight-center.md](../../interface-sets/universal/preflight-center.md), [fan.md](outputs/fan.md), [heater-presets.md](outputs/with-extruder/heater-presets.md), [heater-presets.md](outputs/without-extruder/heater-presets.md), [override-adjust.md](overrides/with-extruder/override-adjust.md), [override-overview.md](overrides/with-extruder/override-overview.md), [override-presets.md](overrides/with-extruder/override-presets.md), [override-adjust.md](overrides/without-extruder/override-adjust.md). Additional callers use the same source route.

Shared body for 9 explicit aliases: [cnc/extensions.yaml](../../interface-sets/cnc/extensions.md), [laser/extensions.yaml](../../interface-sets/laser/extensions.md), [lathe/extensions.yaml](../../interface-sets/lathe/extensions.md), [marlin/extensions.yaml](../../interface-sets/marlin/extensions.md), [plotter/extensions.yaml](../../interface-sets/plotter/extensions.md), [printer/extensions.yaml](../../interface-sets/printer/extensions.md), [prusa/extensions.yaml](../../interface-sets/prusa/extensions.md), [smoothie-glcd/extensions.yaml](../../interface-sets/smoothie-glcd/extensions.md), [universal/extensions.yaml](../../interface-sets/universal/extensions.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+3125/−0).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+93/−302).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+24/−21).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+9/−8).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+55/−35).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n9 'Available tools' [basis=46 min_h=46 max_h=2000 grow=1] V:!(parameters.override != "speed" && ((machine.interface_profile.status ?? "unknown") == "error")) ['shared/machine-v1/extensions.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n10 'Available tools' [basis=46 min_h=46 max_h=2000 grow=1] V:!((machine.interface_profile.status ?? "unknown") == "error") ['shared/machine-v1/extensions.yaml']
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: button n9 'Available tools' [basis=46 min_h=46 max_h=2000 grow=1] V:!((machine.interface_profile.status ?? "unknown") == "error") ['shared/machine-v1/extensions.yaml']

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 60. This is a well-populated navigation hub. At 800×480 all eight destinations fit in four evenly spaced two-column rows; at 360 the ordered single column is dense but complete. Even 256×144 shows eight choices, using Peripherals instead of Installed peripherals. The 640×172 3/3/2 layout uses its last row sensibly. There is no visible clipping requiring a new layer of navigation. The historical settings accordion or a drawer would conceal frequent routes. menu_link's 48 px row, chevron and fixed text would reduce the compact first view. Proposal 1: panel · revise | More controls | Retain existing body geometry where it fits. If a panel replaces a body, use a plain column with padding:none where outer insets already exist, measured small gaps and stretch alignment. Add themed edges only where actual normal/disabled contrast fails. For genuinely overflowing translations use one vertical scroll owner, not nested panels. Preserve per-root button IDs and existing inline compact icons. | The current geometry already gives clear separation in the light fixture. Adding a panel's default padding and inner content wrapper to every root could push Settings below the rim or footer. Its default clip is not an overflow remedy. Proposal 2: stack · accept | n6–n13 | Group each rectangular row in a stretching row stack; use equal grow and zero basis for peers, distributing available height across rows. Keep inline symbols and aligned names, including the compact Peripherals caption. Center each icon-caption unit vertically, not the text alone. Retain fixed exits. | Preserves scan alignment and gives the last two bar choices usable equal targets without a phantom third cell. Checks/uncertainties: Check each push in order: workspace-guide.yaml, status.yaml, jobs.yaml, prepare.yaml, motion.yaml, peripherals.yaml, tune.yaml and settings.yaml. Resolve these locally for CNC, laser, lathe, Marlin, plotter, printer, Prusa, GLCD and universal. | Check the differing compact Peripherals ID by resolved root and typed action. Compare its accessible full name, longest translations, focus badges and button fit across all four geometries and cutovers. | Verify touch edges and drag cancellation, keyboard and wheel, encoder, joystick and two-button traversal, Back to the original caller and restored focus after a detour. Stop remains a separate route; none of the eight links issues a machine request. | Only one host/theme and idle context are pictured. Native target sizes, translated overflow, caller-specific alias behavior and the effective focus order are not demonstrated.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/extensions.yaml: 3.49-inch bar, landscape cnc/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/extensions.yaml: 3.49-inch bar, landscape laser/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/extensions.yaml: 3.49-inch bar, landscape lathe/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/extensions.yaml: 3.49-inch bar, landscape marlin/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/extensions.yaml: 3.49-inch bar, landscape plotter/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/extensions.yaml: 3.49-inch bar, landscape printer/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/extensions.yaml: 3.49-inch bar, landscape prusa/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/extensions.yaml: 3.49-inch bar, landscape smoothie-glcd/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/extensions.yaml: 3.49-inch bar, landscape universal/extensions.yaml 8 22.0 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/extensions.yaml: 2.41-inch cnc/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/extensions.yaml: 2.41-inch laser/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/extensions.yaml: 2.41-inch lathe/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/extensions.yaml: 2.41-inch marlin/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/extensions.yaml: 2.41-inch plotter/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/extensions.yaml: 2.41-inch printer/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/extensions.yaml: 2.41-inch prusa/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/extensions.yaml: 2.41-inch smoothie-glcd/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/extensions.yaml: 2.41-inch universal/extensions.yaml 10 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/extensions.yaml: 1.85-inch round cnc/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/extensions.yaml: 1.85-inch round laser/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/extensions.yaml: 1.85-inch round lathe/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/extensions.yaml: 1.85-inch round marlin/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/extensions.yaml: 1.85-inch round plotter/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/extensions.yaml: 1.85-inch round printer/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/extensions.yaml: 1.85-inch round prusa/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/extensions.yaml: 1.85-inch round smoothie-glcd/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/extensions.yaml: 1.85-inch round universal/extensions.yaml 10 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/extensions.yaml: 3.49-inch bar, portrait cnc/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/extensions.yaml: 3.49-inch bar, portrait laser/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/extensions.yaml: 3.49-inch bar, portrait lathe/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/extensions.yaml: 3.49-inch bar, portrait marlin/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/extensions.yaml: 3.49-inch bar, portrait plotter/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/extensions.yaml: 3.49-inch bar, portrait printer/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/extensions.yaml: 3.49-inch bar, portrait prusa/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/extensions.yaml: 3.49-inch bar, portrait smoothie-glcd/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/extensions.yaml: 3.49-inch bar, portrait universal/extensions.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s12
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s12). Historic evidence; reconcile actual current revision before acting.

More controls: Identical · 0 pixels changed (0.00%) The eight destinations remain in two columns with the same icons.

### Historical comparison or proposal — panel-random-check.html #s12
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s12). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/extensions.yaml: More controls: Identical · 0 pixels changed (0.00%) The eight destinations remain in two columns with the same icons.

### Historical comparison or proposal — astra-screen-design.html #extensions-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#extensions-0-4). Historic evidence; reconcile actual current revision before acting.

Give long destinations room to breathe: Tune · 81 × 142 → 166 × 69 px The More controls menu should let users identify a destination immediately while keeping Back and Stop accessible. On the narrow portrait bar, turn each pair into two full-width rows, using the available height to recover truncated labels. On square displays, reduce the oversized gutters and use smaller inline typography for Installed peripherals. On the shortest landscape display, give that destination a little more width. Preserve the readable round list, normal panel grid and existing action rails. On Universal Large, place the progress value beside its percentage label and let destination buttons expand on tall displays. The narrow portrait title lacks a symbol, which requires a structural edit outside this patch. Unpictured compact round and shallow rectangular variants remain unverified. Check rail movement with companion destination frames, and review Universal Large eligibility against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #extensions-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#extensions-0-5). Historic evidence; reconcile actual current revision before acting.

Give long destinations room to breathe: Installed peripherals · 125 × 24 → 135 × 24 px The More controls menu should let users identify a destination immediately while keeping Back and Stop accessible. On the narrow portrait bar, turn each pair into two full-width rows, using the available height to recover truncated labels. On square displays, reduce the oversized gutters and use smaller inline typography for Installed peripherals. On the shortest landscape display, give that destination a little more width. Preserve the readable round list, normal panel grid and existing action rails. On Universal Large, place the progress value beside its percentage label and let destination buttons expand on tall displays. The narrow portrait title lacks a symbol, which requires a structural edit outside this patch. Unpictured compact round and shallow rectangular variants remain unverified. Check rail movement with companion destination frames, and review Universal Large eligibility against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum.

### Historical comparison or proposal — astra-screen-design.html #extensions-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#extensions-0-0). Historic evidence; reconcile actual current revision before acting.

Give long destinations room to breathe: Layout changes · gap, icon stack, text role The More controls menu should let users identify a destination immediately while keeping Back and Stop accessible. On the narrow portrait bar, turn each pair into two full-width rows, using the available height to recover truncated labels. On square displays, reduce the oversized gutters and use smaller inline typography for Installed peripherals. On the shortest landscape display, give that destination a little more width. Preserve the readable round list, normal panel grid and existing action rails. On Universal Large, place the progress value beside its percentage label and let destination buttons expand on tall displays. The narrow portrait title lacks a symbol, which requires a structural edit outside this patch. Unpictured compact round and shallow rectangular variants remain unverified. Check rail movement with companion destination frames, and review Universal Large eligibility against the requested threshold above 800 × 600, distinct from the current 600 × 400 generator minimum.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/cnc/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/extensions.yaml: # CNC Extensions Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized to target dimensions from the harness JPEG, with round and landscape in scaled previews. Exact scene hashes and reproduction are in the [CNC browser capture matrix](browser-capture-matrix.md). The round title reads “Extended…” and the scroll marker overlaps All preparation. Compact has the same overlap at Motion / offsets. The landscape list fits above the footer. See [shared findings](../shared-causes.md) for the round header and scroll marker. Other themes, scrolled, focused and native states remain open where applicable.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/laser/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/extensions.yaml: # Laser extensions ## Browser initial 256×144 Four links fit and Motion / offsets begins at the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `b038c1da75cad3091615cecdc75d730ba6e7365c70979ab95a4495ae8e4d5fa2`. Historical 720p browser replay JPEG SHA-256 `666eec64f932c0f2a466bffa14bff4adac2d998b3f00e998d699b026c0f0ce2a` for laser. The initial viewport is byte-identical to the frame documented in the [marlin extensions review](../marlin/extensions.md). Interaction is tracked separately. Historical round Laser browser replay JPEG SHA-256 `0e56c1a345943673e780b7b54ea7c90e7cfae00aeb2acfcb36287ee0f368cf8b`. The heading ellipsizes. Task library, Status and Jobs fit; the next choice starts at the scroll edge.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/lathe/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/lathe/extensions.yaml: # Lathe extensions ## Browser initial 256×144 Four links fit and Motion / offsets begins at the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `8dd718398c4bd1ef91e58196b0bbf3b4cfab3fb30dc9cad9ccc74a044fd6aab7`. Historical round Lathe browser replay JPEG SHA-256 `1d09436cd29db34818827061d914f7a3fb47b69479edfa35bfc983077fa008bf`. The title ellipsizes. Three destinations fit above the footer. Historical desktop Lathe browser replay JPEG SHA-256 `a7b37e049380bf873ca4b4c27f3f17621d78fda872bf0943eb450dc3122ea0d7`. Eight destinations and the fixed Stop action fit.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/marlin/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/extensions.yaml: # Extended Smoothie controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `cf6d049c614d0fc5ca52ae155be87f9a3e245738551e07f6f24df2f77d6bedae`). The first three navigation rows are distinct and fit. The historical title truncates after Extended and the next destination continues below the marker. Recheck the [shared round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. The destination now uses the same More controls title as its navigation link. The matched browser replay serves complete regenerated YAML in the candidate. The complete caption fits at all three sizes. The Marlin round baseline cut off the word controls even with a two-line header. Universal Small used two lines; the new title uses one and reveals Settings in the first round frame. | Browser viewport | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | 256×144 | `a6ba63cf70d93604ecf5a45abed02d6fa8b59adb6e57d20f333d6a252c0ba1f2` | `b181602f74ce3206f8b104325123f347931915181657a4292154887c424ba952` | | 360×360 round | `b6ec9b0e37acfda18ca3b710bdc0e35b7373d83a61d8c4c70c01fa0eeaa5c3cc` | `236b54e0804a219b8b50b13af63c56091d573dc7bf7c11b2115b081397aa3ddc` | | 1280×720 | `eacf2e84ea5b13769576b8f292261e0828cd7a96f86cb353febc24da04c90f0d` | `034da22b12a01b54e4939021e27b57ed20f623a6d64b4371dd1838f7ea1661c4` | ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/extensions.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `666eec64f932c0f2a466bffa14bff4adac2d998b3f00e998d699b026c0f0ce2a`. ### Historical compact initial viewport Browser replay JPEG SHA-256 `7bebcc6dde19eb9a360d83a1590d16ce424cdb714fbe2e094ff609aa3e92f48f` for marlin. Task library through All preparation fit. Motion / offsets meets the scroll edge, and Back and Stop remain visible. The current shared destination is More controls. No control was activated.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/plotter/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/extensions.yaml: # Plotter extensions ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/extensions.md). SHA-256 `8dd718398c4bd1ef91e58196b0bbf3b4cfab3fb30dc9cad9ccc74a044fd6aab7`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `87c3e739e9eaadcb5a27282af77c90ae91b3be19aa496a6fed97475ac696d086`). The first three navigation rows are distinct and fit. The historical title truncates after Extended and the next destination continues below the marker. Recheck the [shared round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/extensions.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `666eec64f932c0f2a466bffa14bff4adac2d998b3f00e998d699b026c0f0ce2a`.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/printer/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/extensions.yaml: # Extensions Source is `examples/interface-sets/printer/extensions.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `91b9f1f2b1716513c3ec525702d82e68719eb6b4e2f915a9b5d4eff78d535caa`). The historical Extended Smoothie… title is truncated. The shared More controls repair is recorded in [Shared causes](../shared-causes.md). Task library, Status and Jobs fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Printer browser replay JPEG SHA-256 `ef61a59429ddd396fec8e0b7c5e81fc37ece31a480beabafd1bb720a24d02624`. Four links fit. Motion / offsets starts at the scroll edge. Historical desktop Printer browser replay JPEG SHA-256 `8e0bcc0096da9af530d47b911222ba60d1c42817a1634ce17a2a95d8d63f852c`. Historical body and footer both display Stop. See the shared More controls footer repair.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/prusa/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/extensions.yaml: # Prusa extensions ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../laser/extensions.md). SHA-256 `b038c1da75cad3091615cecdc75d730ba6e7365c70979ab95a4495ae8e4d5fa2`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `87c3e739e9eaadcb5a27282af77c90ae91b3be19aa496a6fed97475ac696d086`). The first three navigation rows are distinct and fit. The historical title truncates after Extended and the next destination continues below the marker. Recheck the [shared round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The retained JPEG is byte-identical to the [inspected desktop frame](../smoothie-glcd/extensions.md#historical-desktop-browser-followup). No control was activated. JPEG SHA-256 `666eec64f932c0f2a466bffa14bff4adac2d998b3f00e998d699b026c0f0ce2a`.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/smoothie-glcd/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/extensions.yaml: # Extended Smoothie controls Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b87c83b1acba284d81b3d4e0daadbb9c401c664bbc1c387a393b82ca55385c46`). The first three navigation rows are distinct and fit. The historical title truncates after Extended and the next destination continues below the marker. Recheck the [shared round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical desktop browser followup 1280×720 engine viewport, scaled overview, synthetic fixture. The eight destinations fit, but a full-width Stop row repeats the fixed footer Stop. Both authored actions route to the same Stop request screen. See the [shared duplicate finding](../shared-causes.md#duplicate-stop-on-more-controls). No control was activated. JPEG SHA-256 `666eec64f932c0f2a466bffa14bff4adac2d998b3f00e998d699b026c0f0ce2a`. ## Matched fixed Stop replay Use the same browser qualification bundle for both runs (build receipt `16505e96514e4a00891b05b030a7357c`). Select Smoothieware GLCD and open More controls. For the candidate, serve the regenerated `extensions.yaml` in place of the bundled asset. The controller remains disconnected. The render model reports two baseline Stop buttons and one candidate Stop button at each preset. Keyboard activation of the fixed footer reached Stop request and showed Send stop now in all six runs. Send stop now was left untouched. The inspected desktop pair shows the redundant body Stop removed. Compact and round first frames retain Back, Stop and the scroll cue. | Engine viewport | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | 256×144 | `62e0205f4c0bb958a6cc5e77c8045a9bc6fa734bf67d3a0af5f69531e88648f9` | `b4a2d448d7785ab6652f1b3f0672a94b3ec6b2b8d23e0db2b6cf3567b67d3453` | | 360×360 round | `94195424078b28892582d9ba9107204884348db737c13be22b08b7b667be4938` | `93a39508b5c8640c9e15b890c87ae4836a95b8476d5b277771424892d9af9db6` | | 1280×720 | `e914b1eba981404f1c28371163dd89ee915f5d42ad0e0905256958005b60c126` | `b0aee988091bbfd1b1a4bac70543df7d98321fa0c9e0bcc009cb8e8f39e80fd0` | ### Scrolled menu comparison A browser wheel event over the list reaches its lower boundary in both small presets. The final Settings row occupies the former body Stop position and is fully visible. The fixed Back and Stop bounds and clip rectangles match the baseline exactly. Keyboard activation again opens Stop request. Send stop now remains untouched. | Engine viewport | Before PNG SHA-256 | After PNG SHA-256 | | --- | --- | --- | | 256×144 | `5461743c3db0c4e74dfcce2f09b3e653b952b548ace68a4db4603beb3c526c5f` | `d4cf87fd05bb5148d378993809a08676e1afdec14903872232a777abe8af268c` | | 360×360 round | `8c1b6179de59e78a8a08b97b292b2ec0437fb3778749a41071ab202bf6c13d69` | `15d9461925d20cb2493fd9ed2cc04a1a78e9f2e5ed94168b5fc88b6378cc2563` | ### Historical compact initial viewport Browser replay JPEG SHA-256 `95f011940769f3a5eaf0549787dbbb3ed735ec3890c752a2b3d6270d053da394` for smoothie-glcd. Task library through All preparation fit. Motion / offsets meets the scroll edge, and Back and Stop remain visible. The current shared destination is More controls. No control was activated.

### Existing Markdown review (recorded at earlier revision) — extensions.md
Source: [extensions.md](../../../docs/research/screen-reviews/universal/extensions.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/extensions.yaml: # Extended Smoothie controls Historical compact browser first frame at 256×144 (JPEG `b08ec6c7da85f3ec4fb3151fb0647bbcc17ada57fdbb2da7bc562b6ac02bc83b`). Task library, Status, Jobs and All preparation fit. The old scroll marker crosses the clipped Motion / offsets link; see the [shared scroll-indicator repair](../host/shared-scroll-indicator.md). Historical round browser first frame at 360×360 (JPEG `b313939a765c3a1819915f6fa20a573d737f63efffb1e338f6ea83251cf29b5d`). The heading ends at “Extended Smoothie…”. Task library, Status and Jobs are legible, with more links below the indicator. Back and Stop remain separately visible. Interaction was not invoked in this capture. Historical desktop Universal browser replay JPEG SHA-256 `8e0bcc0096da9af530d47b911222ba60d1c42817a1634ce17a2a95d8d63f852c`. Legacy Extended controls shows Stop both in body and footer; compare the single-Stop repair.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R14 R14-S11 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 97e5db9bca3113a49d677a77023861eb20ebc5175d15711ade9e3ab554a79018. R14-S11-F3: More controls fits all eight destinations and footer.. See docs/research/shift-notes.html#ref-R14-S11, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R14 R14-S18 actual operator navigation
Read-only synthetic cnc, long-bar-portrait; staged YAML SHA-256 97e5db9bca3113a49d677a77023861eb20ebc5175d15711ade9e3ab554a79018. R14-S18-F3: More controls shows all eight destination rows.. See docs/research/shift-notes.html#ref-R14-S18, exact trace and actual capture. No production change or physical qualification.
