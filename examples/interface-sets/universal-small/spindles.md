# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `universal-small-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `99496be02cd44145d8fe085b2a70fc53ca44be1a21e9684164c8613f07c8893e` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (30), `button` (18), `navigate` (12), `back` (6), `empty_state` (6), `icon` (6), `text` (6).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `spindle.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [peripherals.md](peripherals.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+1024/−0).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+31/−31).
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

Catalogue case 447. Every supplied render shows the existing centered No spindles available state, correctly framed by Spindles and the fixed navigation. It is not a blank rendering defect. The 800×480 and 360 presentations have generous central space; the 256×144 and 640×172 versions also fit the short reason. No real repeated row is visible. The primary task when populated is selecting the correct physical spindle, not choosing a percentage or controlling an output. The repeat is capped at 16 and uses live labels and a device index. listbox's 16 options are decode-time items; data_table has only 12 static rows and configurable_entry_list would invoke gesture descriptors, so none safely replaces this repeat. Proposal 1: empty_state · revise | device_list_status | Retain the existing centered size variants and exclusive loading/error/ready-empty/unknown wording. Reconcile valid visible records with the exact profile gate and report mapping inconsistency only when established. Add a small warning error state with a Machine configuration action to discovery.yaml only after confirming that this local route and permission are appropriate; otherwise retain the existing reason and exits. | The existing empty_state is already adequate for the illustrated branch. A profile flag inconsistent with a nonempty device list is not necessarily evidence of no installed devices; a new configuration link is not part of the supplied action set. Proposal 2: scroll_area · revise | spindle_open | Retain spindle_open's repeat and device:$index push under the profile guard in one continuous labeled vertical viewport. Use confirmed device IDs or unambiguous slot labels to distinguish names, with full-text wrapping where needed. Verify identity against the live slot before navigation and at the destination; never silently substitute the default. Restore the same valid item by stable identity. Audit a singleton bypass at the original caller only if the selected device argument and history are equivalent; do not redirect on asynchronous removal. | The supplied repeat exposes a label and $index, not a proven stable identity contract. Restoring by position or bypassing after a count change could point to a different spindle. The 16-entry limit also needs explicit handling. Checks/uncertainties: Compare 0, 1, 2, 16 and excessive records, duplicate or empty labels, nonempty list with spindle false, loading/error, and reordered or removed focused entries. | Test micro and round final-row reveal with touch, wheel, keyboard, encoder, joystick and buttons, plus bar and wide resizing. Back must restore source context and no output request occurs on selection. | Confirm the destination retains the intended device, and invalidated selection cannot issue set_output after recovery. | A populated fixture and actual device record schema are missing. The upstream plural link condition, over-limit inventory handling, existing scroll owner and available recovery route need confirmation.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/spindles.yaml 2 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/spindles.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/spindles.yaml 2 53.6 x 3.8

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/spindles.yaml roobot · 600 px 14.31 14.54 +0.237

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/spindles.yaml · roobot · 600 × 450 14.45 13.57 +6.1%

### Historical comparison or proposal — performance-loop.html
Source: [performance-loop.html](../../../docs/performance-loop.html). Historic evidence; reconcile actual current revision before acting.

universal-small/spindles.yaml · roobot · 600 13.33 11.76 +11.8% 38

### Historical comparison or proposal — astra-screen-design.html #spindles-9-5
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#spindles-9-5). Historic evidence; reconcile actual current revision before acting.

Give spindle selection the stronger touch target: Main spindle · 523 × 28 → 523 × 75 px The immediate decision is which configured spindle to open. Enlarge the shallow device rows on round, narrow, miniature and Universal Small displays while keeping Back and Stop accessible. On the horizontal bar, give the spindle row the same height as one rail action, retaining room for two devices. Keep the existing standard and wide lists top-aligned for predictable scrolling. Center the short machine state in both Universal Large layouts. The unpictured short variants retain space for multiple rows. Verify round-edge clearance, physical key hints, long device names, populated and empty device lists, and rail continuity with companion frames. Review single-device navigation for a safe direct link with one-step Back to the meaningful parent. Check Universal Large eligibility against the requested above-800 × 600 threshold separately from the current 600 × 400 generator minimum. Unpictured sizes and conditional states remain unverified.

### Historical comparison or proposal — astra-screen-design.html #spindles-9-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#spindles-9-0). Historic evidence; reconcile actual current revision before acting.

Give spindle selection the stronger touch target: Main spindle · 354 × 28 → 348 × 48 px The immediate decision is which configured spindle to open. Enlarge the shallow device rows on round, narrow, miniature and Universal Small displays while keeping Back and Stop accessible. On the horizontal bar, give the spindle row the same height as one rail action, retaining room for two devices. Keep the existing standard and wide lists top-aligned for predictable scrolling. Center the short machine state in both Universal Large layouts. The unpictured short variants retain space for multiple rows. Verify round-edge clearance, physical key hints, long device names, populated and empty device lists, and rail continuity with companion frames. Review single-device navigation for a safe direct link with one-step Back to the meaningful parent. Check Universal Large eligibility against the requested above-800 × 600 threshold separately from the current 600 × 400 generator minimum. Unpictured sizes and conditional states remain unverified.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
