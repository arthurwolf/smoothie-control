# Positioning — screen design history

**Source:** [motion-step-menu.yaml](motion-step-menu.yaml) · ID `lathe-motion-step-menu` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `52a77b534e85d293a9a4dcb8920ec7d625472e622fcc0f73a48e40879777104f` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which axis to move in fine or travel steps (mode chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `container` (64), `button` (56), `navigate` (48), `text` (24), `back` (8), `icon` (8).
- Current visible labels from authored roots (sample, not a render): `Positioning`, `0.01 mm per step`, `No axes reported`, `Back`, `Stop`, `parameters.mode == "fine" ? "Fine" : "Coarse"`, `parameters.mode == "fine" ? "Fine motion" : "Coarse motion"`.
- Addressable binding references (sample): `(parameters.mode == "fine") ? ("Fine motion") : ("Coarse motion")`, `(parameters.mode == "fine") ? ("0.01 mm per step") : ("1 mm per step")`, `parameters.mode == "fine" ? "Fine" : "Coarse"`, `parameters.mode == "fine" ? "Fine motion" : "Coarse motion"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Lathe operating modes > [Move] Manual movement > [Fine · 0.01 mm] Positioning

Outgoing authored navigation targets (sample): `move-axis.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [motion.md](motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+960/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2488/−407).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+66/−203).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+777/−79).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+236/−591).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+45/−14).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+19/−19).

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

Catalogue case 160. Fine motion is a navigation decision with a fixed 0.01 mm-per-step context, not a value editor. The 800×480 X and Z strips are very tall; the 640×172 bar also uses full-width rows despite abundant horizontal space. At 360 and 256×144 both destinations and the increment are completely visible. Preserve those working layouts. Historical button_group and stepper_input proposals are unsuitable: one writes a last choice from fixed items, the other changes a number, while these independently conditional buttons push move-axis.yaml with the original mode. No motion should occur on this menu. Proposal 1: stack · accept | n8 / n10 / n12 / n13 | Try equal grow:1, basis:0 X/Z peers on 800×480 and 640×172, with centered measured icon-caption groups and a second row for eligible B/C only. Preserve the vertical round and 144p layouts where full targets already fit. Keep the actual increment prominent. When one safe axis remains, verify the move-axis consumer and mode context before considering a history-preserving bypass; otherwise center the single action. | Reduces sparse full-width strips and keeps equivalent choices balanced without a local selection state. Proposal 2: empty_state · accept | n14 | Replace the no-axes text with a centered small empty_state bound to the same final eligible X/Z/B/C conditions, keeping the mode and increment visible. Distinguish waiting for configuration from confirmed absence only where supported; retain visible exits. | Prevents a bare empty area and avoids suggesting motion is possible on an absent axis. Proposal 3: label · additional | n6 increment and eligible B/C links | Retain the exact linear increment in a centered primitive line for linear-only configurations. Where B or C is reported in degrees, add a short bound foreground label identifying the rotary handoff, or qualify the increment as linear in the existing line. Keep each original axis/mode push unchanged and do not infer a degree increment. | The move-axis consumer routes degree axes to Jog rotary axis rather than applying the advertised millimetre increment; the current blanket caption can mislead. Checks/uncertainties: Compare both fine and coarse parameters, preserving 0.01 mm and 1 mm respectively. Exercise X/Z, missing X, only B/C in mm and degrees, no axes, partial maps, legacy null map and the explicitly suppressed Y. | Inspect the actual rendered root for each geometry. Test the proposed horizontal pair on 800/640 with measured minimum widths, second-row collapse, common icon/text sizing and stable exit positions. Confirm the 360 list and micro hits remain complete. | For a single destination check whether removing this menu would lose the chosen motion context or navigation history. Any bypass must happen at a safe navigation entry and preserve axis/mode and one Back, never invoke a jog. | Use touch, arrow, wheel, encoder, joystick and two-button input; verify that changed mappings never auto-activate the newly visible axis and that Back restores the motion menu. | Only fine X/Z is pictured. The specific reason A is not offered here despite an A route in move-axis.yaml is not supplied. A coarse, rotary-only or loading-profile layout cannot be verified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape lathe/motion-step-menu.yaml 2 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch lathe/motion-step-menu.yaml 2 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round lathe/motion-step-menu.yaml 4 10.5 x 5.2

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait lathe/motion-step-menu.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../docs/research/screen-reviews/lathe/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

# Fine motion alias Historical browser capture with a synthetic controller. These snapshots resolve the parameter to Fine motion and show 0.01 increments. Compact shows the first row; round and desktop expose the complete set of permitted axes. Other parameter values are separate rows. Lathe exposes only X and Z, consistent with the selected family. | Initial preview | JPEG SHA-256 | | --- | --- | | 256×144 | `26bd1105b56323f83f4fd2a04f4080ad4b3c25dc269ad5bf8f46f31b0f024d0a` | | 360×360 round | `6838bd458aaf041b681f3cd004968379ede38ef43e2774dca78eed2d544fe1e6` | | 1280×720 | `16cb34ae32b3ec74f91444e06fed34c5f39a0e606c700378e63c06f34707d2b5` | No control was activated. Interaction and other states remain open.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
