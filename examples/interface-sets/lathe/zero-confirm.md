# Set G54 origin — screen design history

**Source:** [zero-confirm.yaml](zero-confirm.yaml) · ID `lathe-zero-confirm` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `24ab1ad35431f2cc61c1dadc9056977ec354e1926ba4b76e55517d1f4eef5774` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Confirmation before zeroing G54 axes at the current position.

- Root kind: `container`.
- Component/node kinds in current source: `button` (40), `container` (33), `text` (32), `machine_request` (24), `set_work_offset` (24), `back` (8), `navigate` (8), `icon` (7).
- Current visible labels from authored roots (sample, not a render): `Set G54 origin`, `Active system: Unavailable`, `Sets the chosen G54 axes to zero here.`, `Zero G54 X and Y`, `Zero G54 Z`, `Zero G54 X and Z`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"min_height": 160, "max_height": 240, "priority": 25}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 42}`.

Authored navigation examples:
- Lathe operating modes > [Prepare] Turning preparation > [Select work system] Select work system > [Set G54 origin…] Set G54 origin

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+639/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+36/−12).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2296/−147).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+41/−124).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+51/−33).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+12/−9).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+425/−191).

## Session-sourced decisions and observations

These are source-matched excerpts of ordinary surfaced design statements, not private reasoning or proof of adoption. Read the named local session item for context.
- 2026-12-15 · Agent report (not independent verification), Codex 01a27836-ce75-71b0-9071-6a22e739ab47: examples/interface-sets/lathe/zero-confirm.yaml
- 2026-12-17 · Agent report (not independent verification), Codex 01a28283-55ee-7ae0-bc79-f3e2ed6800f3: command: cd /home/arthur/dev/smoothieware/smoothie-control; sed -n 20,60p examples/interface-sets/final_structure.py; sed -n 170,200p examples/interface-sets/final_structure.py; sed -n 686,704p examples/interface-sets/final_pages.py; grep -n "zero-" examples/interface-sets/shared_tasks.py; ls examples/interface-sets/lathe | grep zero; head -c 300 examples/interface-sets/lathe/zero-confirm.yaml; grep -n "finish_structure\|final_structure" examples/interface-sets/generate.py

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 174. This is an explicit G54 zeroing decision, not frame selection. At 800×480 the third X and Z button is partially below the scroll boundary despite abundant width; on 360 it is barely visible. At 256×144 all three controls fit but are very short. At 640×172 all three also fit with unusually small text. The example includes XY, which requires a qualifying non-lathe role and mapped X/Y; it must not be inferred for a pure lathe. Scope all offers alternative payloads, not a command to zero every axis. The separate Z-only route has a stricter active-frame condition. Proposal 1: key_value · accept | n7 | Use Active system with a foreground bound value and readable label, inline on the wide panels and compact micro, stacked only if needed on round. Retain integer 1–9 validation and G54–G59.3 conversion, identify stale versus unavailable, and keep the fixed G54 consequence immediately adjacent. | Makes a different current frame apparent without suggesting that the active system is being selected or automatically changed. Proposal 2: alert · accept | n5 | Use a small nonclosable warning for the current blocking reason, derived from timestamp, Alarm, job exclusions, work_offset capability, Idle, mapping and scope. Explain Activate G54 first when Z-only is blocked by the active frame; distinguish unsupported capability from a reported host denial. Keep the alarm visible even with a previous request result. | Explains why a button cannot be used rather than only displaying the last session result. Proposal 3: label · revise | n5 request feedback | Use the existing centered wrapping primitive for persistent delivery text on small roots, or a measured body label on wide roots. Map pending, acknowledged, not_sent and uncertain distinctly. Use Request accepted rather than implying completion. Attribute to G54 and the exact axis set only when the request and controller identity match; otherwise identify generic work-coordinate delivery. Keep current blockers and alarms independent. | The label component does not expose word wrapping or a centered text child. Acceptance is not verified coordinate change, and the session field alone cannot identify which earlier coordinate operation produced the outcome. Proposal 4: stack · accept | n9–n11 | On 800 place the visible zero commands in an equal-grow stretched row with clear gaps and sufficient label minima; on 640 trial the same with measured common page fitting rather than tiny centered text. Retain separate bordered disabled surfaces and single-column targets if labels cannot fit. Keep XY profile restrictions, Z-only logic, XZ mapping and exact index 1 intents unchanged. | Recovers the third action on wide displays while preserving explicit axis-specific confirmation rather than generic Zero all. Proposal 5: scroll_area · accept | Zero G54 X and Z | Use one vertical viewport for overflowing choices below the concise target context, allowing full-row reveal and a visible overflow cue, with exits outside. On micro favor usable minimum heights over forcing all three tightly together. | Ensures the lathe-relevant XZ choice remains discoverable on the round panel. Proposal 6: empty_state · accept | n9–n11 command region | Replace only the command region with a small No eligible axes for G54 state if final profile/scope/mapping visibility yields zero choices. Retain active system, current reason and Back; never bypass a remaining confirmation. | Explains a genuinely empty command set independently of temporarily disabled actions. Checks/uncertainties: Cross scope all/z with active indices 1–9, invalid/fractional, stale and absent frame reports. For scope z require known index 1 and mapped Z; do not impose that condition on all. | Verify only XY under its existing profile gate, Z, and XZ under non-z scope; preserve exact mapped identifiers and index 1 zero_axes arrays. Validate identifiers cannot split into unintended extra axes. Zero visible choices is distinct from all choices temporarily disabled. | Exercise positive timestamp, Idle, Alarm, all seven excluded job states, capability missing/false, authority refusal, pending suppression and uncertain delivery. No automatic retry after session/epoch replacement. | At each size verify full confirmation wording, separate disabled outlines and hit gaps, touch scrolling without activation, physical reveal of XZ and fixed Back/Home/Stop. Never bypass a single remaining confirmation. | The actual active profile and enabled state are not rendered. This dedicated route has no Positions push in the supplied nodes; do not assume the parameterized G54 screen's extra navigation exists here.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/zero-confirm.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/zero-confirm.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/zero-confirm.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/zero-confirm.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — zero-confirm.md
Source: [zero-confirm.md](../../../docs/research/screen-reviews/lathe/zero-confirm.md). Historic evidence; reconcile actual current revision before acting.

# Zero confirm Source is `examples/interface-sets/lathe/zero-confirm.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `333138e958e327ef244ad8b2d80f5ec7f2f7ab937e2275f504ff0d99419d7a70`). The historical title truncates. The full scope warning and both Lathe targets fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Lathe browser replay JPEG SHA-256 `487d632713a972231fdbade673670876034a8a7c5c638a3e90f73924456e811a`. The coordinate-change warning and both actions fit. Historical desktop Lathe browser replay JPEG SHA-256 `622dc2a61241a40a6082c4099f3c6a2b707811d5d1c5f60a29bf40044861b612`. The coordinate-change warning and both actions fit. See the [current request workflow replay](../inventory/motion-workflow.md#work-coordinate-selection-and-zeroing) for source-matched captures and simulated interaction results. ## Current compact and round browser capture disposition Both retained Chromium images matched the connected-idle catalogue at 256×144 and 360×360 round. Keep the inspected initial views. The full coordinate-change warning appears before the subdued axis actions, and Back and Stop stay visible. The round view uses the scroll boundary to signal additional choices. This disposition covers the initial visual state.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
