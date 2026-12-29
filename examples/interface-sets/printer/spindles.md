# Spindles — screen design history

**Source:** [spindles.yaml](spindles.yaml) · ID `printer-spindles` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `9a4637734205c21f819554bbad7284bf0ecd1e0ebd67ef0a86dc70250ca19968` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

One entry per spindle when the machine has several.

- Root kind: `container`.
- Component/node kinds in current source: `container` (35), `button` (21), `navigate` (14), `back` (7), `empty_state` (7), `icon` (7), `text` (7).
- Current visible labels from authored roots (sample, not a render): `Spindles`, `Spindle`, `Back`, `Stop`.
- Addressable binding references (sample): `$item.label`.
- Current variant roots: 6 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"priority": 10, "shape": "round", "min_width": 320}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 21}`.

Authored navigation examples:
- Printer dashboard > [Hotend] Heater presets > [Available tools] More controls > [Installed peripherals] Installed peripherals > [Spindles] Spindles

Outgoing authored navigation targets (sample): `shared/machine-v1/common/spindle-alt.yaml`, `shared/machine-v1/common/stop.yaml`.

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

Catalogue case 250. The printer's Spindles chooser is reached through Installed peripherals, not a spindle control surface. The supplied 800×480 and 360 round views center No spindles available with a clear task heading. The same holds for 256×144 and the 640×172 space between the title and exit rails. Empty state is already appropriate and correctly combines array length with profile eligibility. No spindle speed, unit, readiness or populated row is visible. Proposal 1: stack · accept | spindle_open | Use a stretched column with equal measured row heights and visible gaps, centering a short list only when it fits. Keep each full device name and distinct navigation affordance; allow wrapping instead of losing distinguishing suffixes. For a verified single safe navigation-only route, consider bypass at entry with device index preserved and no extra history item. | Makes a populated choice easy to identify, and avoids a redundant singleton detour without ever auto-starting hardware. Proposal 2: scroll_area · revise | spindle_open | Reuse or author one labeled vertical fill viewport for the max:16 repeat, with nonshrinking full-name buttons and a non-obscuring runtime cue. Preserve device:$index and validate the current index-to-device relationship at activation and destination entry. Require runtime identity restoration or explicit reselection after remapping rather than assuming scroll offset is enough. | scroll_area supports a bounded scrolling container but has no item-identity restoration API. The current push passes a list index, which can become unsafe after reordering. Checks/uncertainties: Use simulated zero, one, several and 16-device configurations, profile false with records, loading/error/unavailable, long shared prefixes and duplicate display labels. Check authentic device identity before considering secondary identifying text. | On the circle check both edge rows against chords; on the bar maintain the rotated title and Back/Home/Stop rail; on micro reveal an entire focused button. Check light/dark and translated labels. | Exercise swipe, wheel, keyboard, rotary, joystick and two-button traversal to the last spindle. Verify a single push to shared/machine-v1/common/spindle-alt.yaml, no machine request, and return to the same item after resizing. | For a singleton, inspect the actual Installed peripherals caller, route arguments, guards, direct entry and potential cycles before bypassing. Never bypass a confirmation or activate a spindle when configuration changes. | Populated device records, stable IDs, destination-side target resolution and caller bypass eligibility remain unverified. listbox/select use decode-time choices and menu_link has literal text; none is a proven substitute for these live repeated links.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch printer/spindles.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round printer/spindles.yaml 2 10.0 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait printer/spindles.yaml 2 10.7 x 3.7

### Historical comparison or proposal — panel-random-check.html #s26
Source: [panel-random-check.html](../../../docs/panel-random-check.html#s26). Historic evidence; reconcile actual current revision before acting.

Spindles: Detail · 372 pixels changed (0.16%) A rotation symbol replaces tools. The single spindle button still leaves most of the panel empty.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
