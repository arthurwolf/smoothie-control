# Switches — screen design history

**Source:** [switches.yaml](switches.yaml) · ID `smoothie-glcd-switches` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `ef1c30fc1c5910cbde01d9b024901db61a31567277cd9398f32fda0be05279c8` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One row per mapped on/off output (lights, coolant, vacuum, air assist).

- Root kind: `container`.
- Component/node kinds in current source: `container` (12), `text` (8), `button` (6), `machine_request` (4), `set_output` (4), `back` (2), `empty_state` (2), `icon` (2), `navigate` (2), `switch` (2), `tag` (2).
- Current visible labels from authored roots (sample, not a render): `Switches`, `Some outputs are not mapped`, `concat(text(machine.devices.unmapped_count), " not mapped")`, `Output control not permitted`, `Switch`, `Stale`, `Off`, `Switch on or off`, `Back`, `Stop`.
- Addressable binding references (sample): `concat(text(machine.devices.unmapped_count), " not mapped")`, `$item.label`, `($item.validity == "known" && ($item.value ?? -1) >= 0) && ($item.value ?? 0) > 0`.
- Current variant roots: 1 selector records, including: `{"priority": 10, "shape": "round", "min_width": 320}`.

Authored navigation examples:
- Watch > [Tune] Tune job > [Switches] Switches

Outgoing authored navigation targets (sample): `shared/machine-v1/common/stop.yaml`.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+494/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+10/−8).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+30/−0).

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

Catalogue case 283. All GLCD Switches views are empty. The 360 circle centers No switches available on two lines; at 800×480 the same result sits just below the title with the main field blank, while 256×144 and 640×172 use the top title and bottom exits. Populated source has a wrapping passive identity, an underspecified switch label and a separate fallback Off. Unknown telemetry cannot be depicted as a confirmed off switch. Proposal 1: card · revise | switch_name / switch_switch / switch_off | Use a repeated small-padding card containing a row stack with align:center, the existing bound wrapping switch_name, and distinct control/status regions. On 144p use two rows if required. Keep the card passive and verify actual accessible device association; do not bind title or overlay a whole-card hit. | card.title is a decode-time literal and its children form a column, not an automatic center-aligned device row. A dynamic accessible group title is not established. Proposal 2: switch · revise | switch_switch | Show the switch under known nonnegative switch-unit reports, retaining the observed Boolean and all controllable, unit, capability and connection guards. Give it a literal functional label and use the measured medium target where possible. Verify binary validation and device correlation before introducing any stronger gate. Keep the original 0/1 change action and do not optimistically mark it applied. | The observation contract for unexpected positive values and the per-device pending channel are not shown. A meaningful static label is necessary but insufficient to identify repeated controls. Proposal 3: tag · accept | switch_stale | Keep Stale and introduce mutually exclusive No reading and Unit mismatch tags. Retain switch_off as an independently guarded zero-only action for unavailable readings; ensure no unknown-state visual implies an observed Off. | Leaves a permitted way to request Off while making uncertainty explicit. Proposal 4: empty_state · accept | device_list_status | Let the status fill and center in the available body at 800×480 and 640×172, retain safe circular wrapping, and use small size at 144p. Compute emptiness from final rendered device membership; keep loading, error, unavailable and ready-empty distinct. | Matches the useful round treatment and explains an empty device area without implying all outputs are off. Proposal 5: scroll_area · revise | switch_name | Use one labeled vertical fill viewport with nonshrinking device cards and the existing runtime cue, retaining an external empty state and shell. Validate focus against the item ID after rerender or require reselection. | The scroll_area registry does not provide identity tracking or a scrollbar prop. Proposal 6: alert · accept | locked-set-output | Use a compact nonclosable warning for the reported set_output capability block. Keep the global unmapped count separate and qualify it as outputs, not necessarily switches. Surface confirmed host denial distinctly where supported. | Explains why controls cannot be used without confusing mapping with permission. Checks/uncertainties: Check zero, one, many, maximum, duplicate, remapped and removed devices. Test read-only, known 0/1, unexpected values, stale, missing, negative and incompatible units; an unknown state must never offer On. | Check fallback Off only under its original visibility and enablement, sending zero with switch units. Simulate host refusal, capability lock, uncertain delivery and recovery without replay. | Inspect actual track and hit rectangles, row vs control activation, key gutters, dark/light contrast, touch swipe cancellation, wheel, encoder, arrows, joystick and two-button focus to the last item, Back and resize. | Populated geometry, per-output result tracking, supported observation domain and accessible repeat-name association remain unseen.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape smoothie-glcd/switches.yaml 2 41.3 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch smoothie-glcd/switches.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round smoothie-glcd/switches.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait smoothie-glcd/switches.yaml 2 10.0 x 5.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch smoothie-glcd/switches.yaml 2 52.9 x 5.4

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml roobot · 600 px 32.18 32.92 +0.739

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml vector-defense · 800 px 32.31 32.90 +0.590

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml roobot-dark · 600 px 33.14 33.30 +0.164

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml · roobot-dark · 600 × 450 31.80 31.39 +1.3%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml · roobot · 600 × 450 31.96 31.20 +2.4%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml · vector-defense · 800 × 480 32.76 31.97 +2.4%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml · roobot-dark · 600 27.03 27.49 -1.7% 33

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml · vector-defense · 800 27.52 26.94 +2.1% 39

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml · roobot · 600 27.41 26.69 +2.6% 34

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

smoothie-glcd/switches.yaml · roobot-dark · 600 30.69 29.67 13/20

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
