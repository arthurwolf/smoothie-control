# Installed peripherals — screen design history

**Source:** [peripherals.yaml](peripherals.yaml) · ID `universal-small-peripherals` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `2db076297f67462e82356bef04ac354678cb52dd9305685e6233d4a31156e9fa` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Lists the installed peripherals with a link to the controls of each.

- Root kind: `container`.
- Component/node kinds in current source: `button` (72), `navigate` (66), `container` (48), `back` (6), `text` (6), `icon` (5).
- Current visible labels from authored roots (sample, not a render): `Installed peripherals`, `Precision output controls`, `Hotend`, `Heated bed`, `Cooling fan`, `Spindle`, `Spindles`, `Probe`, `Laser controls`, `Pen / media`, `Turning setup`, `Back`, `Stop`, `Peripherals`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: 5 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Machine dashboard > [Tasks] Choose operation > [Available tools] More controls > [Installed peripherals] Installed peripherals

Outgoing authored navigation targets (sample): `output-editors.yaml`, `heater-presets.yaml`, `fan.yaml`, `spindle.yaml`, `spindles.yaml`, `probe.yaml`, `laser-setup.yaml`, `pen.yaml`, `turning.yaml`, `stop.yaml`.

Direct incoming source references (1, not a reachability claim): [extensions.md](extensions.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+930/−0).
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+18/−6).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2881/−611).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+69/−675).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+331/−126).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+77/−60).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+6/−1).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Lists scroll continuously:** Maintain one continuous scroll/focus path and ensure Back/Apply remain available. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 434. The 800×480 menu has an uneven first row and a solitary full-width Spindle between paired groups. The 360 view shows seven full entries through Laser controls before a continuation cue; 256×144 also cuts the lower group at a boundary. The 640×172 view fits nine entries in inconsistent three/two/three/one rows. This is an installed-device launcher, not a live output dashboard. The paired heater icons appear identical although their arguments differ. The singular spindle requires profile spindle and no more than one device; the plural link currently depends only on count. That asymmetry warrants inspection rather than unifying their gates by assumption. Proposal 1: panel · revise | n6–n15 and spindles_link | Use visible-only measured bases or explicit row stacks on wide roots, preserving the long output-control entry and row-major action order. Trial three equal bar columns and two landscape columns; retain full-width rows where long labels fail. Choose admitted distinct hotend/bed symbols consistent with their editor destinations. Retain the original singular and plural tests pending an explicit mismatch audit. Consider bypass only if the resolved destination is a safe meaningful navigation without lost explanation or state. | The first link is unconditional, while all other items have independent predicates and the two spindle forms are alternatives. A wrapping panel cannot prescribe column count by name, and a sole unconditional link may lead to an empty editor chooser. Proposal 2: scroll_area · accept | Installed peripherals | Give the overflowing device content one labeled vertical viewport, with a visible trailing cue and fixed exits. Replace equivalent existing scrolling, do not nest. Preserve focused device identity, not row number, through filtering and resize. | Makes Pen/media and Turning accessible without compressing the first seven round rows. Proposal 3: badge · revise | spindles_link | If a count improves selection, prefer a bound plural button caption such as Spindles (3), retaining the full button hit area and route. Alternatively use a small neutral badge with bindings.value in a measured adjacent stack and give the link the count in its accessible wording. Show only verified supported counts and flag excess inventory separately; do not imply activity or readiness. | A badge is a fixed-height, nonshrinking sibling, not a button slot. The 16-device destination cap makes an unqualified count misleading above the supported range; an accessible dynamic count is not guaranteed by a static a11y label. Checks/uncertainties: Test zero, one, two, sixteen and excessive spindle records, profile false with populated list, repeated heaters and fans, and removal/reordering while focused. Verify both heater arguments and transitions between spindle.yaml and spindles.yaml. | Check every gated push, including output-editors, probe, laser-setup, pen and turning, without a machine request. Confirm a device chosen downstream remains the same after Back. | Measure full labels, 360 chord, 256 leading-link width and filtered 640 rows. Exercise touch, wheel, keyboard, encoder, joystick and buttons through the final item and resize. | The simulated menu uses a single spindle; the plural and no-peripheral states are unseen. The repeat cap, effective callers and authoritative consistency of contradictory profile/device data require review.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal-small/peripherals.yaml 8 69.3 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal-small/peripherals.yaml 10 24.0 x 2.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal-small/peripherals.yaml 7 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal-small/peripherals.yaml 2 10.7 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

5-inch universal-small/peripherals.yaml 2 53.6 x 3.8

### Existing Markdown review (recorded at earlier revision) — peripherals.md
Source: [peripherals.md](../../../docs/research/screen-reviews/universal-small/peripherals.md). Historic evidence; reconcile actual current revision before acting.

# Installed peripherals Historical round browser first frame at 360×360 with the synthetic profile (JPEG `8a74713f9f2dd1bf689024be0b278e60cc6718f430cb95b5b95742c90c396dd1`). The heading truncates. The smaller layout fits the precision controls and seven simulated peripheral links before the lower marker. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. ### Historical desktop initial viewport Browser replay JPEG SHA-256 `e9884149011cdea9f88ac114a2f84e23932ebf5f0cf88822c6b42869870ab0ac` for universal-small. Nine peripheral links fit in the full-width body. No control was activated. ### Historical compact initial viewport Browser replay JPEG SHA-256 `aa09f66c350e4051d63addafb54ea3e1f358d08a27e2cbf3253e48759c8f5623` for universal-small. Four links fit. Spindle starts at the lower scroll edge while Back and Stop remain visible. No control was activated.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
