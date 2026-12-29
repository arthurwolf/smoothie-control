# Work coordinates — screen design history

**Source:** [coordinate-system.yaml](coordinate-system.yaml) · ID `machine-v1-motion-coordinate-system` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Select one work coordinate system (G54 to G59, passed in as a parameter) and review zeroing its origin.

- Root kind: `container`.
- Component/node kinds in current source: `button` (98), `text` (68), `container` (64), `navigate` (49), `machine_request` (42), `set_work_offset` (42), `back` (7), `icon` (7), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Work coordinates`, `Active system: Unavailable`, `Select G54`, `Select G55`, `Select G56`, `Select G57`, `Select G58`, `Select G59`, `Set G54 origin…`, `Set G55 origin…`, `Set G56 origin…`, `Set G57 origin…`, `Set G58 origin…`, `Set G59 origin…`, `X position`, `Y position`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- CNC: CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [G54] Work coordinates
- Plotter: Plot workflow > [Prepare] Drawing preparation > [Drawing origin] Inspect work systems > [G54] Work coordinates
- CNC: CNC operating modes > [Jog] Manual movement > [Work system] Select work system > [Set G55 origin…] Zero work origin > [Positions] Work coordinates

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/zero-work-origin.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [coordinate-systems.md](coordinate-systems.md), [work-offset.md](work-offset.md).

Shared body for 8 explicit aliases: [cnc/coordinate-system.yaml](../../../interface-sets/cnc/coordinate-system.md), [laser/coordinate-system.yaml](../../../interface-sets/laser/coordinate-system.md), [marlin/coordinate-system.yaml](../../../interface-sets/marlin/coordinate-system.md), [plotter/coordinate-system.yaml](../../../interface-sets/plotter/coordinate-system.md), [printer/coordinate-system.yaml](../../../interface-sets/printer/coordinate-system.md), [prusa/coordinate-system.yaml](../../../interface-sets/prusa/coordinate-system.md), [smoothie-glcd/coordinate-system.yaml](../../../interface-sets/smoothie-glcd/coordinate-system.md), [universal/coordinate-system.yaml](../../../interface-sets/universal/coordinate-system.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+3489/−0).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+233/−192).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+63/−21).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+589/−495).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/shared-screens/machine-v1/motion/coordinate-system.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: ===== b7/examples/interface-sets/cnc/coordinate-system.yaml -> shared/machine-v1/motion/coordinate-system.yaml [{'shape': 'rect', 'min_width': 400, 'min_height': 180, 'max_height': 240}, {'max_width': 319}, {'max_height': 159}, {'max_width': 319, 'shape': 'round', 'min_height': 160, 'max_height': 319}, {'shape': 'round', 'min_width': 320, 'min_height': 320}, {'shape': 'rect', 'min_width': 640, 'max_width': 640, 'min_height': 172, 'max_height': 172}]

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 56. The shared G54 example shows Wait for status and Active system: No reading in small left-aligned text above large actions at 800×480, with an unused band beneath the centered readings. On 360 the two-plus-one readings fill the safe middle; 256×144 is tightly packed; 640×172 has room horizontally but little vertical reserve. Six conditional Select buttons and six origin links resolve to one pair, not a six-option picker. The title currently defaults an unrecognized argument to G59. n5 can mask a current alarm with old delivery text. Proposal 1: tag · accept | n8 | Use a null-safe validated relation between parameters.system and reported work_offset. Show a compact read-only active/different/unknown indication where it adds information, together with the actual reported frame. Validate the parameter explicitly against G54–G59; on invalid or absent input show Work coordinates · invalid system, no frame action or origin link, never default the title to G59. | Prevents a misleading target identity and distinguishes inspection from selection. Proposal 2: alert · revise | n5 | Separate the current prerequisite expression from delivery. Use nonclosable small error/warning alerts for alarm, verified unsupported selection and failed/uncertain delivery where they fit; retain concise normal status text otherwise. Preserve all six original enabled_when and visible_when expressions and recheck their target-specific conditions on activation. Never label a previous result as this frame without correlation. | The supplied delivery key is session-wide, and its outcomes do not establish permission or current active frame. Replacing every ordinary status with a 36 px alert would crowd the micro root. Proposal 3: stack · accept | n7 | Group the active frame and n5 immediately below the requested system, using body foreground on the wide root. Give the visible action branch and observation group measured gaps; use spare height for readings rather than the blank band. Preserve centered X/Y/Z and the round two-plus-one structure, and retain the original fixed exit positions. | Improves comparison while preserving mutually exclusive parameter branches and the navigation/command distinction. Proposal 4: label · revise | n26 | Retain centered value primitives or center measured child groups. Compare the validated reported index-derived name with the validated parameter before exposing work_axes. Give active stale and missing observations distinct text, and use one frame-mismatch message otherwise. Preserve mapped zero, precision, units and accessible frame/axis names. | The existing centered text already handles missing data in the shown roots. label has no text_align prop and cannot guarantee the same fit or multiline behavior. Checks/uncertainties: Exercise G54–G59 for CNC, laser, Marlin, plotter, printer, Prusa, GLCD and universal, including the shared entry. For valid names expect exactly the corresponding index 1–6; reported indices 7–9 must remain readable but never selectable here. | Supply invalid/absent parameters, stale status, active and transitioning jobs, pending and changed session/epoch. Check no dispatch from navigation or changing readiness. | Verify each zero-work-origin.yaml push retains system, including return from Positions, with caller focus and scroll restored. Check compact overflow, 360 chords and physical navigation. | Only CNC/G54 is pictured. Other host themes, invalid argument admission, request correlation and the full status lifecycle are not shown.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-system.yaml: 3.49-inch bar, landscape cnc/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-system.yaml: 3.49-inch bar, landscape laser/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-system.yaml: 3.49-inch bar, landscape marlin/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-system.yaml: 3.49-inch bar, landscape plotter/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-system.yaml: 3.49-inch bar, landscape printer/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-system.yaml: 3.49-inch bar, landscape prusa/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-system.yaml: 3.49-inch bar, landscape smoothie-glcd/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-system.yaml: 3.49-inch bar, landscape universal/coordinate-system.yaml 2 69.3 x 4.5

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-system.yaml: 2.41-inch cnc/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-system.yaml: 2.41-inch laser/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-system.yaml: 2.41-inch marlin/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-system.yaml: 2.41-inch plotter/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-system.yaml: 2.41-inch printer/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-system.yaml: 2.41-inch prusa/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-system.yaml: 2.41-inch smoothie-glcd/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-system.yaml: 2.41-inch universal/coordinate-system.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-system.yaml: 1.85-inch round cnc/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-system.yaml: 1.85-inch round laser/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-system.yaml: 1.85-inch round marlin/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-system.yaml: 1.85-inch round plotter/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-system.yaml: 1.85-inch round printer/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-system.yaml: 1.85-inch round prusa/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-system.yaml: 1.85-inch round smoothie-glcd/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-system.yaml: 1.85-inch round universal/coordinate-system.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-system.yaml: 3.49-inch bar, portrait cnc/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-system.yaml: 3.49-inch bar, portrait laser/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-system.yaml: 3.49-inch bar, portrait marlin/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-system.yaml: 3.49-inch bar, portrait plotter/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-system.yaml: 3.49-inch bar, portrait printer/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-system.yaml: 3.49-inch bar, portrait prusa/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-system.yaml: 3.49-inch bar, portrait smoothie-glcd/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-system.yaml: 3.49-inch bar, portrait universal/coordinate-system.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-system.yaml: 5-inch cnc/coordinate-system.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-system.yaml: 5-inch laser/coordinate-system.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-system.yaml: 5-inch marlin/coordinate-system.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-system.yaml: 5-inch plotter/coordinate-system.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-system.yaml: 5-inch printer/coordinate-system.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-system.yaml: 5-inch prusa/coordinate-system.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-system.yaml: 5-inch smoothie-glcd/coordinate-system.yaml 2 52.9 x 5.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-system.yaml: 5-inch universal/coordinate-system.yaml 2 52.9 x 5.4

### Historical comparison or proposal — astra-screen-design.html #coordinate-system-0-2
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#coordinate-system-0-2). Historic evidence; reconcile actual current revision before acting.

Three-axis sightline: Layout changes · basis, direction, gap, grow, justify, min height, padding, text align, text role, wrap Make the active work position easier to compare before reviewing a zero request. Give all three axes one equal-width row on the 144p and large layouts, reclaim clipped readings on the landscape bar, and use the tall narrow panel for three full-width readings with larger values. Center the axis labels and readings together, including the round layouts where the last axis currently sits against the left edge. Reduce oversized action growth on Universal Small while retaining useful touch targets. Preserve disabled selection, review confirmation, scrolling, Back and Stop. The unpictured short rectangular and compact round variants use the same alignment treatment but need rendering checks. Verify long signed decimals, inactive systems, unavailable readings and the largest displays. The large panel also shows conflicting job states and a separated progress percentage, which require binding and wording review. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to assess navigation rail movement.

### Historical comparison or proposal — astra-screen-design.html #coordinate-system-0-3
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#coordinate-system-0-3). Historic evidence; reconcile actual current revision before acting.

Three-axis sightline: Now fully in view — 10 mm, 20 mm, Z work, 30 mm Make the active work position easier to compare before reviewing a zero request. Give all three axes one equal-width row on the 144p and large layouts, reclaim clipped readings on the landscape bar, and use the tall narrow panel for three full-width readings with larger values. Center the axis labels and readings together, including the round layouts where the last axis currently sits against the left edge. Reduce oversized action growth on Universal Small while retaining useful touch targets. Preserve disabled selection, review confirmation, scrolling, Back and Stop. The unpictured short rectangular and compact round variants use the same alignment treatment but need rendering checks. Verify long signed decimals, inactive systems, unavailable readings and the largest displays. The large panel also shows conflicting job states and a separated progress percentage, which require binding and wording review. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to assess navigation rail movement.

### Historical comparison or proposal — astra-screen-design.html #coordinate-system-0-6
Source: [astra-screen-design.html](../../../../docs/research/astra-screen-design.html#coordinate-system-0-6). Historic evidence; reconcile actual current revision before acting.

Three-axis sightline: Now fully in view — X work, 10 mm, Y work, 20 mm Make the active work position easier to compare before reviewing a zero request. Give all three axes one equal-width row on the 144p and large layouts, reclaim clipped readings on the landscape bar, and use the tall narrow panel for three full-width readings with larger values. Center the axis labels and readings together, including the round layouts where the last axis currently sits against the left edge. Reduce oversized action growth on Universal Small while retaining useful touch targets. Preserve disabled selection, review confirmation, scrolling, Back and Stop. The unpictured short rectangular and compact round variants use the same alignment treatment but need rendering checks. Verify long signed decimals, inactive systems, unavailable readings and the largest displays. The large panel also shows conflicting job states and a separated progress percentage, which require binding and wording review. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and obtain companion frames to assess navigation rail movement.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../../docs/research/screen-reviews/cnc/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/cnc/coordinate-system.yaml: # CNC Coordinate System Reviewed the default-theme initial browser renders at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact images were resized from the harness JPEG to target dimensions, and the two larger geometries were checked in scaled previews. Exact hashes and reproduction are in the [capture matrix](browser-capture-matrix.md). The default G54 variant is visible. Compact overflow marker touches Reported active system, while round preserves the zero review action and landscape shows the observation rows. See the [shared cause ledger](../shared-causes.md) for the scroll marker and round title. Alternate themes, focus, scrolling and native behavior remain open where applicable. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../../docs/research/screen-reviews/laser/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/laser/coordinate-system.yaml: # Laser coordinate system ## Browser initial 256×144 The default G54 heading and zero-review link fit. The reported system card continues below the scroll boundary. [Isolated capture context](../inventory/laser-lathe-browser.md). JPEG SHA-256 `d3fd494fd65d6476056c8b9574b6af6a7803c3cb0f37abf8ea59acaef1a14a7b`. Historical 720p browser replay JPEG SHA-256 `2dc383cd24e8f97af061a2d59326d118eba605c4019bbcbbe54a6a4a0593349e` for laser. The initial viewport is byte-identical to the frame documented in the [marlin coordinate-system review](../marlin/coordinate-system.md). Interaction is tracked separately. Historical esp-round browser replay JPEG SHA-256 `3fb9e1633acc3746bb77709c42cc653811edb72ac5ba5519e855320e4784280a` for laser. The initial viewport is byte-identical to the frame documented in the [marlin coordinate-g54 review](../marlin/coordinate-g54.md). Interaction is tracked separately. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../../docs/research/screen-reviews/marlin/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/marlin/coordinate-system.yaml: # Coordinate system default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `c1b727c75b6215a8d3f353e02e198fbe4f35991561f54c41e4100f48dfc2bc3c`). The generic route resolves to G54 in the heading, disabled action and review destination. The explanatory text wraps cleanly and the initial image matches the G54 layout. Back and Stop are separately visible. No request was sent. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/coordinate-system.md#browser-initial-1280720-desktop). SHA-256 `2dc383cd24e8f97af061a2d59326d118eba605c4019bbcbbe54a6a4a0593349e`. Alternate states and interaction require separate evidence. ## Historical compact operations review 4 256×144 engine viewport, 384×216 retained image, synthetic fixture. The alias resolves to G54. Its subdued selection, zeroing guidance and review link fit. The reported active system value is below the scroll edge. No control was activated. JPEG SHA-256 `ffc8c30d8f243c5024e72088531cbc35074bc5710e7f8a982d634063750ac590`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../../docs/research/screen-reviews/plotter/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/plotter/coordinate-system.yaml: # Coordinate system The initial browser capture has the same JPEG bytes as the linked review at each listed size. The fixture is synthetic. The equivalence applies to the visible frame, with independent input, variant and physical evidence still open. | Preview | JPEG SHA-256 | Matching review | | --- | --- | --- | | 360×360 round | `3fb9e1633acc3746bb77709c42cc653811edb72ac5ba5519e855320e4784280a` | [Reviewed frame](../marlin/coordinate-g54.md) | ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/coordinate-system.md#browser-initial-1280720-desktop). SHA-256 `2dc383cd24e8f97af061a2d59326d118eba605c4019bbcbbe54a6a4a0593349e`. Alternate states and interaction require separate evidence. ### Historical compact initial viewport Browser replay JPEG SHA-256 `92c37670befa07bcb0982618467e426ff936b705ee0dd4cdaa1c176676e5a39c` for plotter. The G54 selection guidance, zeroing warning and review link fit. The reported active system begins at the scroll edge. No control was activated. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../../docs/research/screen-reviews/printer/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/printer/coordinate-system.yaml: # Coordinate system Source is `examples/interface-sets/printer/coordinate-system.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `d597b4435582e590bed71b69959052db19c514053e24a6c65367370e0733772b`). The G54 title, disabled Select G54 control, caution and zero-request link are readable. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 720p browser replay JPEG SHA-256 `9bcf47df6afdcd2bea084184aea1f054a52711c5f259f045b4816b4c24add8d0` for printer. The initial viewport is byte-identical to the frame documented in the [printer coordinate-g54 review](coordinate-g54.md). Interaction is tracked separately. Historical compact Printer browser replay JPEG SHA-256 `258d9b306e2e06f55d7e11664b437bfb07c7c4fad9e835e04c3ca03fd3b2a1dd`. The coordinate warning, subdued selection and review link fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../../docs/research/screen-reviews/prusa/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/prusa/coordinate-system.yaml: # Coordinate system default Historical round browser first frame at 360×360 with the synthetic profile (JPEG `85ef2b5db834ac0d721ebb30c8e66f5dec605e48d06c9802b02f7fb1dc77cb51`). The generic route resolves to G54 in the heading, disabled action and review destination. The explanatory text wraps cleanly and the initial image matches the G54 layout. Back and Stop are separately visible. No request was sent. Current runtime, other geometries and interaction remain open. ## Exact browser initial image match at 1280×720 The retained desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/coordinate-system.md#browser-initial-1280720-desktop). SHA-256 `2dc383cd24e8f97af061a2d59326d118eba605c4019bbcbbe54a6a4a0593349e`. Alternate states and interaction require separate evidence. ## Historical initial 256×144 compact image match The retained JPEG is byte-identical to the [reviewed initial frame](../universal-large/coordinate-system.md). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `fae1055edb21157c1a272aae95b5c00f657bfccab40e8927fbd7c513264e2ec5`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../../docs/research/screen-reviews/smoothie-glcd/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/smoothie-glcd/coordinate-system.yaml: # Smoothie Glcd coordinate system ## Exact browser initial image match at 256×144 This initial frame matches the JPEG bytes of an [inspected frame](../lathe/coordinate-g54.md). SHA-256 `7ab80ad2d4552e675080c66e18a44541f499e3c506da4e126e73009367491dd4`. Alternate states and interactions need separate evidence. Historical round browser first frame at 360×360 with the synthetic profile (JPEG `7df95aa64c859fc7cafe84af59a20765775058aaa544269241d8c0e9b03764d9`). The generic route resolves to G54 in the heading, disabled action and review destination. The explanatory text wraps cleanly and the initial image matches the G54 layout. Back and Stop are separately visible. No request was sent. Current runtime, other geometries and interaction remain open. ## Browser initial 1280×720 desktop The disabled G54 selection, datum warning, review link, and three work readings fit above the footer. No machine action was invoked. [Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `2dc383cd24e8f97af061a2d59326d118eba605c4019bbcbbe54a6a4a0593349e`. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

### Existing Markdown review (recorded at earlier revision) — coordinate-system.md
Source: [coordinate-system.md](../../../../docs/research/screen-reviews/universal/coordinate-system.md). Historic evidence; reconcile actual current revision before acting.

Caller examples/interface-sets/universal/coordinate-system.yaml: # Coordinate system Historical compact browser first frame at 256×144 (JPEG `68e27ca8fb059a254a40a6e6d9caff04a38887d997c18977f62dfd8c42bae7c8`). The G54 label, zeroing consequence and review action are readable. Select G54 is disabled in the fixture. No coordinate action was invoked. Historical 720p browser replay JPEG SHA-256 `9bcf47df6afdcd2bea084184aea1f054a52711c5f259f045b4816b4c24add8d0` for universal. The initial viewport is byte-identical to the frame documented in the [printer coordinate-g54 review](../printer/coordinate-g54.md). Interaction is tracked separately. Historical round Universal browser replay JPEG SHA-256 `68853430a0304d51a91482b29bbc54d24f5e04cd4e91dd6c9f8b66f05b5f981f`. Bound G54 matches the direct route. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results.

Caller-specific proposals may be recorded in the linked alias records above; evaluate impacted routes before changing this shared body.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R19 R19-S1 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684. R19-S1-F5: G54 detail: positions 10/20/30, select disabled.; R19-S1-F6: Same G54 verified.; R19-S1-F8: Incorrectly reopened G54.; R19-S1-F9: Blocked G54 detail, expected G55.. See docs/research/shift-notes.html#ref-R19-S1, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S3 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684. R19-S3-F4: G54 detail: active No reading, X/Y No reading, selection disabled.; R19-S3-F5: Same correct unknown readback; required tag absent.. See docs/research/shift-notes.html#ref-R19-S3, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S4 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684. R19-S4-F5: Incorrect G55 detail, inactive, positions No reading.; R19-S4-F6: Blocked G55 detail, expected G56.. See docs/research/shift-notes.html#ref-R19-S4, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S7 actual operator navigation
Synthetic read-only browser preview cnc, panel-landscape; staged YAML SHA-256 0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684. R19-S7-F5: G54 detail with 10/20/30 mm.; R19-S7-F6: Confirmed G54 selected for inspection only.; R19-S7-F8: G55 detail; G54 remains active; No reading.; R19-S7-F9: Confirmed G55 inactive and selection disabled.. See docs/research/shift-notes.html#ref-R19-S7, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S9 actual operator navigation
Synthetic read-only browser preview plotter, esp-square; staged YAML SHA-256 0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684. R19-S9-F4: G54 detail with all No reading.; R19-S9-F5: Unknown modal and disabled selection verified.. See docs/research/shift-notes.html#ref-R19-S9, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 · R19 R19-S10 actual operator navigation
Synthetic read-only browser preview laser, wide; staged YAML SHA-256 0047b8eb7ae39abe7ba9f4789647fd8a64152a7f1fbb97f4a4fe7345984f6684. R19-S10-F5: G56 detail, not active, No reading.; R19-S10-F6: Verified G59.2 remains active.. See docs/research/shift-notes.html#ref-R19-S10, exact trace and actual capture. No production change or physical qualification.
