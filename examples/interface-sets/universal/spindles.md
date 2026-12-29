# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `universal-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `5af07f227339736e3314f3047587a4f00e5d5f5098c5a1c14945414a7ca673cd` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `shared/machine-v1/common/spindle-alt.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1189/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+19/−19).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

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

Catalogue case 505. All four supplied Spindles views already make the empty state clear. The 800×480 and 360 round versions center No spindles available with comfortable space; 256×144 retains the short title and three exits, and 640×172 uses a rotated title and right-side exits. Keep this appearance as a control. The actual task is selecting a mapped spindle, not setting its speed. The repeat supports up to 16 records with a profile gate and passes an index, not a stable device ID. Neither a static listbox nor a menu_link with a literal text prop can replace the dynamically named navigation rows faithfully. Proposal 1: scroll_area · revise | spindle_open / device_list_status | Use one vertical fill scroll_area labeled Spindles for visible repeated buttons, fade:false where the trailing cue would cover text. Preserve repeat.max:16, profile visibility, $item.label and the original spindle-alt.yaml push with device:$index. Keep device_list_status as a separately centered sibling. At the actual caller bypass only a confirmed unique, eligible, identity-checked navigation target; preserve its original array index and one Back to Installed peripherals. Require host-side identity reconciliation on list changes rather than guessing a new index. | The populated viewport is sound, but the upstream bypass and index safety cannot be approved from an isolated screen. A ready profile and array length alone do not prove a unique valid target, and $index can change during reorder. Checks/uncertainties: Compare profile loading, error, unknown, ready with zero, one, several and 16 mappings, plus false profile with residual devices. Determine whether cached rows remain usable during a configuration change. | Use long and duplicate labels, including distinctions at the end of names. Verify full readable text, usable touch rows and focus reveal on 256×144 and both round chords. | Navigate to the last spindle via swipe, wheel, keyboard, joystick, encoder and buttons; verify the received device index and restore logical selection after Back and resize. | Exercise replacement, reorder, vanished selected device and changed controller session/epoch. No spindle command may be generated by choosing a destination. | No populated device list, inbound branching logic or downstream index-to-identity validation is supplied. The simulated empty result does not prove a machine lacks spindles.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/spindles.yaml 2 10.7 x 3.7

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/spindles.yaml light · 600 px 18.09 18.74 +0.648

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/spindles.yaml · light · 600 × 450 15.74 15.38 +2.3%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal/spindles.yaml · light · 600 14.98 13.37 +10.8% 44

### Historical comparison or proposal — astra-screen-design.html #spindles-0-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#spindles-0-5). Historic evidence; reconcile actual current revision before acting.

Give spindle selection the stronger touch target: Main spindle · 254 × 18 → 254 × 30 px The immediate decision is which configured spindle to open. Enlarge the shallow device rows on round, narrow, miniature and Universal Small displays while keeping Back and Stop accessible. On the horizontal bar, give the spindle row the same height as one rail action, retaining room for two devices. Keep the existing standard and wide lists top-aligned for predictable scrolling. Center the short machine state in both Universal Large layouts. The unpictured short variants retain space for multiple rows. Verify round-edge clearance, physical key hints, long device names, populated and empty device lists, and rail continuity with companion frames. Review single-device navigation for a safe direct link with one-step Back to the meaningful parent. Check Universal Large eligibility against the requested above-800 × 600 threshold separately from the current 600 × 400 generator minimum. Unpictured sizes and conditional states remain unverified.

### Historical comparison or proposal — astra-screen-design.html #spindles-0-3
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#spindles-0-3). Historic evidence; reconcile actual current revision before acting.

Give spindle selection the stronger touch target: Main spindle · 226 × 28 → 226 × 44 px The immediate decision is which configured spindle to open. Enlarge the shallow device rows on round, narrow, miniature and Universal Small displays while keeping Back and Stop accessible. On the horizontal bar, give the spindle row the same height as one rail action, retaining room for two devices. Keep the existing standard and wide lists top-aligned for predictable scrolling. Center the short machine state in both Universal Large layouts. The unpictured short variants retain space for multiple rows. Verify round-edge clearance, physical key hints, long device names, populated and empty device lists, and rail continuity with companion frames. Review single-device navigation for a safe direct link with one-step Back to the meaningful parent. Check Universal Large eligibility against the requested above-800 × 600 threshold separately from the current 600 × 400 generator minimum. Unpictured sizes and conditional states remain unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
