# Focus setup — screen design history

**Source:** [laser-focus.yaml](laser-focus.yaml) · ID `universal-large-laser-focus` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `503578df07cfbbf5a07479683a8b22f18729721413bddc2cf9bd81c91451b3d6` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Set up laser focus by jogging Z and zeroing it.

- Root kind: `container`.
- Component/node kinds in current source: `navigate` (41), `button` (36), `container` (24), `text` (18), `menu_link` (8), `divider` (4), `back` (3), `icon` (3), `progress` (2), `time_remaining` (2).
- Current visible labels from authored roots (sample, not a render): `Focus setup`, `State`, `File`, `Progress (%)`, `Job progress`, `Time left`, `Job`, `Coordinates`, `Motion`, `Settings`, `Autofocus and framing unavailable`, `Jog focus Z`, `Set G54 Z origin…`, `Set G55 Z origin…`, `Set G56 Z origin…`, `Set G57 Z origin…`.
- Addressable binding references (sample): `(machine.job.percent.validity ?? "unknown") == "known" ? text(machine.job.percent.value ?? "No reading") : "No reading"`, `machine.job.percent.value ?? 0`.
- Current variant roots: 2 selector records, including: `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 4}`; `{"max_width": 699, "min_width": 320, "priority": 5}`.

Authored navigation examples:
- Universal workspace > [Tasks] Laser preparation > [Focus] Focus setup
- Universal workspace > [Job] Job > [Review before start] Review job > [Focus / origin] Laser setup > [Focus / Z] Focus setup

Outgoing authored navigation targets (sample): `job.yaml`, `axis-info.yaml`, `motion.yaml`, `settings.yaml`, `shared/machine-v1/motion/jog-axis.yaml`, `zero-confirm.yaml`, `zero-work-origin.yaml`, `zero-g59-1.yaml`, `zero-g59-2.yaml`, `zero-g59-3.yaml`, `stop.yaml`.

Direct incoming source references (2, not a reachability claim): [laser-preflight.md](laser-preflight.md), [laser-setup.md](laser-setup.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1505/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+12/−4).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+12/−4).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2838/−506).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+574/−3451).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+120/−67).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+5/−4).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+927/−87).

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

Catalogue case 319. At 800×480 and 360 the primary available route is Jog focus Z, preceded by Autofocus and framing unavailable, with substantial unused space and no explanation for the absent origin link. At 640×172 the jog row is cut at the viewport boundary; 256×144 presents workspace facts. Nine mutually exclusive origin links depend on a valid active offset, while the jog route independently depends on mapped Z. This screen has meaningful context even when only one link survives. It must not become an inline laser or motion control. Proposal 1: key_value · accept | n24–n32 | Show Active work system with the exact existing known-integer 1–9 conversion, G54 through G59.3, or explicit Stale/Not reported/Invalid. Place it beside the matching Set … Z origin… link, and explain Origin unavailable when no valid system is reported. Preserve each original route and arguments. | Makes the zeroing scope reviewable instead of allowing an unexplained missing control. Proposal 2: label · revise | n22 / n23 | Keep the literal Jog focus Z navigation under its original mapped-axis test. Show a short foreground Z axis unavailable message only when it fails. Place a compact manual-focus limitation after the actionable block; retain explicit lack of autofocus/framing without guidance prose. Use wrapping primitive text where the label's expansion cannot preserve a complete centered message. | The mapped-axis existence test does not establish a fresh position or authorization to jog, and a label has no direct wrapping or centering property. Proposal 3: stack · accept | Jog focus Z | Group the manual jog, active-frame status and single conditional origin route in a centered column when it fits; on a roomy short bar pair the two named actions with visible gap. Keep the shared jog-axis push and axis=z. Do not bypass the screen while it owns frame context and limitations. | Uses current blank space without making a lone navigation path look like a direct motion command. Proposal 4: scroll_area · accept | Focus setup | Use a single labeled overflow viewport for task content in retained constrained variants; reserve shell exits and keep workspace telemetry secondary. Do not squeeze the Universal Large sidebar for unsupported shapes. | Restores the first useful action and complete physical focus reveal. Proposal 5: key_value · additional | n23 Jog focus Z | Where space allows, pair a passive Reported Z value with the jog destination using the verified matching axis_slots.Z.axis mapping and known, nonnull, unit-bearing observation. Distinguish stale from missing and omit the pair for a genuinely absent axis. | Provides baseline position evidence before the operator enters the separate guarded jog editor, rather than using the blank space for a speculative control. Checks/uncertainties: Test all nine offsets, invalid 0/10, fractional, unknown and stale. G54 uses zero-confirm.yaml; G55–G59 use zero-work-origin.yaml with the matching system; G59.1–3 use dedicated routes. Every origin action preserves scope=z. | Check remapped/absent Z separately from work offset, including valid offset with no Z. Verify shared/machine-v1/motion/jog-axis.yaml receives axis=z and there is no jog, zero or laser command on navigation. | Check both entry routes, review cancellation, touch and non-touch scroll/focus, resized layouts and safe exit placement. | No valid active-system view or authoritative Z-position frame is shown. Historical hold_button test-fire proposals are unsupported here; the supplied workflow has no laser-output command.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-large/laser-focus.yaml 4 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-large/laser-focus.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-large/laser-focus.yaml 2 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-large/laser-focus.yaml 8 0.0 x 12.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-large/laser-focus.yaml 4 49.5 x 6.5

### Historical comparison or proposal — panel-changes.html #sample-21
Source: [panel-changes.html](../../../docs/panel-changes.html#sample-21). Historic evidence; reconcile actual current revision before acting.

Focus setup: Job progress stays visible in the workspace while this page is open.

### Historical comparison or proposal — astra-screen-design.html #laser-focus-3-1
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#laser-focus-3-1). Historic evidence; reconcile actual current revision before acting.

Center the manual focus workflow: Now fully in view — Coordinates, Coordinates, Motion, Motion · Fixed workspace rail Center the icon and label together on the two expansive focus controls, with the unavailable-functions notice centered beneath them. This gives jogging and setting the work origin equal visual weight while keeping their distinct actions and order. The narrow portrait benefits especially from centered labels and a balanced two-line notice. Keep controls inline on short displays and preserve the existing action rails, scrolling, Back and Stop. Give the smallest landscape header slightly more breathing room. On Universal Large, center the state reading and place the progress value alongside its caption to reduce sidebar height. The supplied layout exposes no live Z reading, so observation and refresh need a capability review. The narrow portrait lacks a title symbol, which cannot be added through presentation fields. Verify unpictured roots, conditional controls, rail consistency across destinations and Universal Large eligibility above 800 × 600 versus the current 600 × 400 generator minimum.

### Historical comparison or proposal — shift-repairs.html
Source: [shift-repairs.html](../../../docs/shift-repairs.html). Historic evidence; reconcile actual current revision before acting.

Universal large · Focus setup: Job progress stays visible in the workspace while this page is open.

### Existing Markdown review (recorded at earlier revision) — laser-focus.md
Source: [laser-focus.md](../../../docs/research/screen-reviews/universal-large/laser-focus.md). Historic evidence; reconcile actual current revision before acting.

# Laser focus Source is `examples/interface-sets/universal-large/laser-focus.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `741fe53d301895d8a46cd0cdeb91b90aa6296bcdb4817f03dd5ea1e856c745aa`). Both links and disabled automatic focus fit. The explanation requires scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ## Historical compact controls batch 4 256×144 engine viewport, 384×216 retained image, synthetic fixture. Both navigation options and the disabled automatic action fit above the complete autofocus and non-firing boundary advisory. No control was activated. JPEG SHA-256 `a77f266a3f2d1526871314a810be15a17b7fc4ebed29e2ccac814c354ee53cea`. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `4430d250ce0a8ae53afa0adf7f5ccfb101dc04fd2dc16423664cf1357ad329ba` for universal-large. Both focus links and the unavailable automatic-focus row fit next to the sidebar. The explanation underneath is visible in full. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
