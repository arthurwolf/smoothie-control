# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `plotter-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2528fb52a191b78e42e26bf16f10de189970193a5c8e99ca5bc3d18b09c6fdff` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Plot workflow > [Job] Job > [Tune] Tune job > [Adjust feed %] Override adjustment > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `shared/machine-v1/common/spindle.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1189/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+19/−19).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−1).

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

Catalogue case 232. The plotter Spindles page shows a centered No spindles available at 800×480 and 360, and equally legible short variants at 256×144 and 640×172. Keep that baseline. The upstream plotter menu exposes the plural route by count, while actual rows require interface_profile.spindle. No populated device labels are shown. Unlike Marlin this page pushes shared/machine-v1/common/spindle.yaml, so its destination contract must be checked independently. Proposal 1: panel · revise | spindle_open | Retain max:16 repeated buttons with bound labels and the original profile gate. Prefer full-width nonshrinking rows until populated evidence supports measured equal-width wide cells. Include a verified stable device discriminator for duplicate labels and revalidate the selected identity against $index before navigation and at arrival. Only consider bypassing one safe destination with identical device argument and proven Back behavior. | The supplied repeat is dynamic and index-routed. A wrapping panel does not itself solve long-name discrimination, mixed device ordering or stable identity restoration. A single entry may still be the last safe identity decision before spindle control. Proposal 2: scroll_area · accept | Spindles / spindle_open | Use one vertical fill viewport for populated links, with safe circle insets and an overflow cue; keep empty_state centered in a separate body and exits fixed. Avoid a scrolling panel inside this viewport. | Preserves readable names and access to the final device rather than shrinking all rows. Proposal 3: alert · additional | device_list_status | For a ready profile with nonempty spindle inventory but no eligible spindle profile, use a short nonclosable configuration-mismatch message instead of overlaying No spindles available. Retain all configuration loading/error/unknown branches and genuine ready-empty state. | Explains a real discrepancy between the count-based entry and the profile-filtered destination. Checks/uncertainties: Render zero, one, two and sixteen synthetic devices, duplicate and long translated labels and retained inventory during configuration changes. | Check mapped device identity after reorder, removal and returning from shared spindle.yaml. Do not substitute the profile default when an explicit slot has gone away. | Traverse offscreen entries with touch, wheel, arrows, encoder, joystick and two-button controls; verify activation only opens the selected screen, not a spindle request. | Inspect 360 edge targets, 144p readable rows, 640 side rails and 800 single-device sizing; retain selection and scroll across resize. | The spindle.yaml destination is not included for this family. Stable-ID access, physical focus reconciliation and populated render geometry remain unverified. A static listbox or menu_link with a non-bindable label cannot directly replace the repeated button.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch plotter/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round plotter/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait plotter/spindles.yaml 2 10.7 x 3.7

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
