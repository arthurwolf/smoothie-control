# Focus setup — screen design history

**Source:** [laser-focus.yaml](laser-focus.yaml) · ID `laser-laser-focus` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `e0967eb222a38469046608c4d7d52b050dd787b87e90fe3026833713b54b4c6b` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set up laser focus by jogging Z and zeroing it.

- Root kind: `container`.
- Component/node kinds in current source: `button` (84), `navigate` (77), `container` (28), `text` (14), `back` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Focus setup`, `Autofocus and framing unavailable`, `Jog focus Z`, `Set G54 Z origin…`, `Set G55 Z origin…`, `Set G56 Z origin…`, `Set G57 Z origin…`, `Set G58 Z origin…`, `Set G59 Z origin…`, `Set G59.1 Z origin…`, `Set G59.2 Z origin…`, `Set G59.3 Z origin…`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Laser workflow > [Prepare] Laser preparation > [Focus] Focus setup
- Laser workflow > [Files] Files > [Review] Review job > [Focus / origin] Laser setup > [Focus / Z] Focus setup

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/common/zero-confirm.yaml`, `shared/machine-v1/motion/zero-work-origin.yaml`, `zero-g59-1.yaml`, `zero-g59-2.yaml`, `zero-g59-3.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (2, not a reachability claim): [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+576/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+1131/−111).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+53/−294).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+50/−43).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+11/−10).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2308/−377).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - Source pointers named by the page: `examples/interface-sets/generate.py:1389–1396` (Exact from first available axis), `cnc/motion.yaml:2800–2815`, `shared-screens/machine-v1/common/motion.yaml:2673–2693`; `generate.py:1153` + `laser/laser-focus.yaml:97–115` (Z origin argument); `design_system.py:947–960` (Pause limited to cnc/printer/laser). Line numbers may have moved.
- 2026-12-17 · User request, Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: - Source pointers: `generate.py:1389–1396` (Exact from first available axis), `cnc/motion.yaml:2800–2815`, `shared-screens/machine-v1/common/motion.yaml:2673–2693`; `generate.py:1153` + `laser/laser-focus.yaml:97–115` (Z origin argument); `design_system.py:947–960` (Pause limited to cnc/printer/laser). Lines may have moved.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 125. Every capture shows Autofocus and framing unavailable followed by one Jog focus Z link. At 800×480 and 360 round this leaves most of the body unused. The 256×144 and 640×172 variants also have room for a short contextual reading. The absence of the origin action is unexplained; its predicates depend on known active work_offset, not directly on Z availability. The task is navigation into guarded jogging and scoped origin confirmation, not test firing or an immediate Z move. Proposal 1: key_value · accept | n6 / n8–n16 | Place an inline Active system observation before the origin link, using a known integral 1–9 mapping to G54–G59.3, explicit No reading or Stale. Keep the unavailable automation note secondary, not as the sole setup context. | Shows why a particular Z-origin destination appears or is absent without adding another selector. Proposal 2: alert · revise | n8–n16 | Where the Z-origin route cannot be used, give one explanatory condition: Z not configured only for a verified missing mapping, otherwise Z position unavailable or Active work system required as supported. Use a small nonclosable alert for an actual blocker, not a second unknown label. Retain the scoped review's own final guards. | A large warning for every unknown frame would duplicate the Active system pair and can misclassify an unreported frame as missing hardware. A valid frame can currently expose an origin link even when Z is absent. Proposal 3: empty_state · accept | n7–n16 | If final profile and route checks leave no usable Z task, center a small Z axis unavailable or appropriate configuration reason under Focus setup. Preserve exits and avoid duplicate alerts. Do not bypass the page when its only other content explains limitations. | A truly unavailable setup no longer looks like a broken menu. Proposal 4: menu_link · revise | n7 / n8–n16 | Trial normal links on roomy roots, but retain measured icon-caption buttons for narrow and rotated layouts. Preserve jog-axis axis=z; G54 zero-confirm, G55–G59 zero-work-origin with the exact system, and local zero-g59-1/2/3 routes, each with scope=z. Do not add direct movement. | menu_link is designed for one-line sidebar links; its 48px height and fixed marker reduce usable width and can truncate the distinguishing extended G-name on micro or round. Proposal 5: stack · accept | Focus setup / Jog focus Z | Group the measured observation, route choices and limitation note with a visible gap. Center the compact group in remaining height on 800 and round, stretch peer links equally, and use compact inline icons on 144p/bar. If content overflows, start at the top and retain continuous access. | Uses the large blank region for readable setup context rather than one giant strip. Proposal 6: key_value · additional | Jog focus Z context | If verified in this host, add a passive Z position observation using the mapped axis_slots.Z reading with known non-null value, reported unit, timestamp and stale fallback. Keep it grouped with the jog link and separate from the work-frame name. | Uses spare space for the actual adjustment context without replacing the guarded jog editor. Checks/uncertainties: Test all nine active indices, stale/unknown and malformed values, no mapped Z, remaps and frame change during the jog or review detour. | Compare all four sizes, focus reveal, key gutters, long captions and Back to both preparation and review callers. Verify the launcher emits navigation only. | Check the downstream scoped-Z guard rejects a mismatched active frame. No automatic action on a lone link. | No mapped Z telemetry or confirmed frame is rendered. Historical hold_button proposals here and on laser setup are inappropriate: the task has no supported firing path and hold_start acts immediately on touch.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape laser/laser-focus.yaml 2 69.3 x 6.4

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch laser/laser-focus.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round laser/laser-focus.yaml 4 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait laser/laser-focus.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-design-study.html #s9
Source: [panel-design-study.html](../../../docs/panel-design-study.html#s9). Historic evidence; reconcile actual current revision before acting.

Focus setup: A focus target replaces the generic flame. The unavailable functions are named so the message no longer appears to disable the two visible routes.

### Existing Markdown review (recorded at earlier revision) — laser-focus.md
Source: [laser-focus.md](../../../docs/research/screen-reviews/laser/laser-focus.md). Historic evidence; reconcile actual current revision before acting.

# Laser focus Source is `examples/interface-sets/laser/laser-focus.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `eec11bbb2efb22558ac245da5db2e74a7bff3736448376cf660e73a1fdd45d18`). Both links and the disabled automatic focus control fit. The explanation continues below. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical 144p browser replay JPEG SHA-256 `a77f266a3f2d1526871314a810be15a17b7fc4ebed29e2ccac814c354ee53cea` for laser. The initial viewport is byte-identical to the frame documented in the [universal-large laser-focus review](../universal-large/laser-focus.md). Interaction is tracked separately. Historical desktop Laser browser replay JPEG SHA-256 `00b3be7bd7e644f51aa85258185cc4c8c8e5cf40b9d095b836c53241e6df676f`. Two navigation choices, a subdued automatic action and its availability explanation fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.

### 2026-12-25 · R13 R13-S5 actual operator navigation
Read-only synthetic laser, esp-round; staged YAML SHA-256 e0967eb222a38469046608c4d7d52b050dd787b87e90fe3026833713b54b4c6b. R13-S5-F5: Focus setup shows autofocus and framing unavailable; Jog focus Z was not clicked.. See docs/research/shift-notes.html#ref-R13-S5, exact trace and actual capture. No production change or physical qualification.

### 2026-12-25 R17 astra-124-5: isolated comparison
Use a smaller gap and center the measured status/action group; keep existing route actions, conditions and scroll. No control enabling. 3/3 matching static pairs. Jog focus Z and the unavailable note move to center together; good balance with existing footer. Only one action is visible under this fixture, so other conditional routes are not tested. Intentional unchanged short bar layout; same Jog route and rail. Centered short group makes the empty body more balanced, but the visible action and note remain left-aligned. Need active-frame fixture to test two actions and overflow. No production change or workflow approval. Baseline `e0967eb222a38469046608c4d7d52b050dd787b87e90fe3026833713b54b4c6b`; draft `5512b203703079a1ca3e7a58e1bc03968ac9355eacc1770ed30640a770b33570`. [Exact side-by-side evidence](../../../docs/research/astra-visual-pilot-2026-12-24.html#r17-astra-124-5).

### 2026-12-25 · R21 R21-S10 actual operator navigation
Synthetic read-only browser preview laser, panel-portrait; staged YAML SHA-256 e0967eb222a38469046608c4d7d52b050dd787b87e90fe3026833713b54b4c6b. R21-S10-F3: Focus setup warns autofocus and framing unavailable.; R21-S10-F4: Confirmed warning; no movement control used.. See docs/research/shift-notes.html#ref-R21-S10, exact trace and actual capture. No production change or physical qualification.
