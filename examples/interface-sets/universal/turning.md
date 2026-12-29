# Turning setup — screen design history

**Source:** [turning.yaml](turning.yaml) · ID `universal-turning` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `0b36836e8b09de44a1f26b25bbd0a64aeee2339529bff52cf5738bfe4eee0a97` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Menu of lathe setup tasks (jog, spindle, tool, offsets, cycles).

- Root kind: `container`.
- Component/node kinds in current source: `button` (49), `navigate` (42), `container` (39), `back` (7), `text` (7), `icon` (6).
- Current visible labels from authored roots (sample, not a render): `Turning setup`, `X · Radial`, `Z · Longitudinal`, `Workpiece origin`, `Tool selection`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Turning preparation > [Turning setup] Turning setup
- Machine dashboard > [Files] Files > [Review] Review job > [Turning setup] Turning setup
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Turning setup] Turning setup

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/jog-axis.yaml`, `shared/machine-v1/motion/work-offset.yaml`, `shared/machine-v1/motion/tools.yaml`, `shared/machine-v1/common/spindle-alt.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (3, not a reachability claim): [job-review.md](job-review.md), [peripherals.md](peripherals.md), [turning-preflight.md](turning-preflight.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+1227/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2853/−431).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+527/−2181).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+48/−48).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+21/−5).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+2/−2).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 510. The 800×480 Turning setup grid gives X · Radial and Z · Longitudinal equal prominence, followed by origin/tool and a centered full-width Spindle. The 360 circle fits five inline links; 256×144 also fits all five, though Spindle is left aligned. At 640×172 Workpiece origin is very close to its cell edges and Z · Longitudinal has little reserve. This is a navigation menu, not a jog surface: axis_jog_steps, z_control and joystick would change scope and send motion. The repeated move glyph is less specific than the labels, but a replacement must exist in admitted assets. Proposal 1: stack · revise | n6 / n7 / n8 / n9 / n10 | Retain the 800 grid and round list, center the compact final link where useful and measure a two-plus-three bar against the existing three-plus-two layout. Use equal visible peers with minimum widths and collapse empty rows. Preserve literal x and z until their downstream resolution is verified. For multiple eligible spindles use spindles.yaml only after confirming the current target would otherwise be ambiguous and the chooser preserves index and history; preserve the single-device path and profile guard. | Current axis visibility uses configured IDs, whereas downstream navigation sends literal x/z; these are not interchangeable without tracing the destination. The Spindle push has no device argument and chooser routing is not proven. Rebuilding successful grids is unnecessary. Proposal 2: scroll_area · accept | Turning setup | Keep the short ready menu fully visible, but provide one labeled vertical overflow viewport with fixed exits when translation or physical-size constraints exceed available height. Preserve the current single-column circle and allow complete named buttons rather than internal scrollbars. | Avoids clipping Workpiece origin or Z · Longitudinal on the constrained roots without reducing the touch targets. Checks/uncertainties: Enter from Turning preparation, job Review and Installed peripherals. Confirm Back restores the originating selection and any review draft, not a generic turning menu. | Check neither axis, X only, Z only, both, nonstandard identifiers, absent axis map versus partial map, and hybrid profiles. No invented Y, diameter conversion or motion requests. | Check zero, one and multiple spindles, identity after reorder/removal and controller-session changes. Verify guards and any chooser bypass at the originating action. | Measure bar label/icon clearance, circle chords, translations and physical key hints. Where overflow is needed, traverse to Spindle by touch, wheel, keyboard, joystick, encoder and two-button controls. | Actual axis resolution, multiple-spindle default selection, available axis-specific icons and any cycles destination are not supplied. The description alone is not evidence of a cycles feature.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/turning.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/turning.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/turning.yaml 2 10.7 x 3.7

### Historical comparison or proposal — astra-screen-design.html #turning-0-0
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#turning-0-0). Historic evidence; reconcile actual current revision before acting.

Five turning choices in one glance: Now fully in view — Spindle Turning setup is a destination picker. Keep both axes easy to compare and Spindle visible above Back and Stop. Tighter spacing fits all five choices on the 360 px square and the 800 × 480 split panel. Taller portrait lists can use the space currently stranded above the footer. Center the paired axes and full-width actions on generous grids, preserving left-aligned scanning on narrow lists. Put progress beside its percentage value and center the state in the large interface. Keep the round layout, shortest display and landscape rails intact. The narrow portrait title lacks a symbol, which needs a structural edit. Unpictured roots and sizes remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and compare companion destinations for rail consistency.

### Historical comparison or proposal — astra-screen-design.html #turning-0-4
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#turning-0-4). Historic evidence; reconcile actual current revision before acting.

Five turning choices in one glance: Z · Longitudinal · 166 × 60 → 166 × 110 px Turning setup is a destination picker. Keep both axes easy to compare and Spindle visible above Back and Stop. Tighter spacing fits all five choices on the 360 px square and the 800 × 480 split panel. Taller portrait lists can use the space currently stranded above the footer. Center the paired axes and full-width actions on generous grids, preserving left-aligned scanning on narrow lists. Put progress beside its percentage value and center the state in the large interface. Keep the round layout, shortest display and landscape rails intact. The narrow portrait title lacks a symbol, which needs a structural edit. Unpictured roots and sizes remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and compare companion destinations for rail consistency.

### Historical comparison or proposal — astra-screen-design.html #turning-0-2
Source: [astra-screen-design.html](../../../docs/research/astra-screen-design.html#turning-0-2). Historic evidence; reconcile actual current revision before acting.

Five turning choices in one glance: Layout changes · text align Turning setup is a destination picker. Keep both axes easy to compare and Spindle visible above Back and Stop. Tighter spacing fits all five choices on the 360 px square and the 800 × 480 split panel. Taller portrait lists can use the space currently stranded above the footer. Center the paired axes and full-width actions on generous grids, preserving left-aligned scanning on narrow lists. Put progress beside its percentage value and center the state in the large interface. Keep the round layout, shortest display and landscape rails intact. The narrow portrait title lacks a symbol, which needs a structural edit. Unpictured roots and sizes remain visually unverified. Check Universal Large eligibility above 800 × 600 separately from the current 600 × 400 generator minimum, and compare companion destinations for rail consistency.

### Existing Markdown review (recorded at earlier revision) — turning.md
Source: [turning.md](../../../docs/research/screen-reviews/universal/turning.md). Historic evidence; reconcile actual current revision before acting.

# Turning Source is `examples/interface-sets/universal/turning.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `156ea44230b2511098e6f4ff16a8a6bfc74ce0163d903ee3de39320697c8135d`). The X and Z captions and Workpiece origin fit. The next link starts at the scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `5113beff6a7631969a0a1d24007432847e935a0275a58080eb445cae9e3c23e1`. Four setup links fit; Spindle begins at the scroll edge. Historical desktop Universal browser replay JPEG SHA-256 `b72abc20f8e16105b747b3cd1347c1676f301a7cc65a26362801c97e76f6bb45`. Six turning setup links fit.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
