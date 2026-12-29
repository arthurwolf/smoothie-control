# Positioning — screen design history

**Source:** [motion-step-menu.yaml](motion-step-menu.yaml) · ID `universal-motion-step-menu` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `68a184635deebcc5adf480a7146dd9d2d0cf2b5e3fcedc28f73aa41001d01ca3` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Choose which axis to move in fine or travel steps (mode chosen by parameter).

- Root kind: `container`.
- Component/node kinds in current source: `button` (64), `container` (64), `navigate` (56), `text` (24), `back` (8), `icon` (8).
- Current visible labels from authored roots (sample, not a render): `Positioning`, `0.01 mm per step`, `No axes reported`, `Back`, `Stop`, `parameters.mode == "fine" ? "Fine" : "Coarse"`, `parameters.mode == "fine" ? "Fine motion" : "Coarse motion"`.
- Addressable binding references (sample): `(parameters.mode == "fine") ? ("Fine motion") : ("Coarse motion")`, `(parameters.mode == "fine") ? ("0.01 mm per step") : ("1 mm per step")`, `parameters.mode == "fine" ? "Fine" : "Coarse"`, `parameters.mode == "fine" ? "Fine motion" : "Coarse motion"`.
- Current variant roots: 7 selector records, including: `{"shape": "rect", "min_width": 400, "min_height": 180, "max_height": 240, "priority": 8}`; `{"shape": "rect", "min_width": 700, "min_height": 400, "priority": 9}`; `{"max_width": 319, "priority": 10}`; `{"max_height": 159, "priority": 20}`; `{"max_width": 319, "priority": 40, "shape": "round", "min_height": 160, "max_height": 319}`; `{"shape": "round", "min_width": 320, "min_height": 320, "priority": 40}`; `{"shape": "rect", "min_width": 640, "max_width": 640, "min_height": 172, "max_height": 172, "priority": 41}`.

Authored navigation examples:
- Machine dashboard > [Move] Manual movement > [Fine · 0.01 mm] Positioning

Outgoing authored navigation targets (sample): `shared/machine-v1/motion/move-axis.yaml`, `shared/machine-v1/common/stop.yaml`.

Direct incoming source references (1, not a reachability claim): [motion.md](motion.md).

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-11-26 · `e0ef0c82` · Share parameterized screens across interface sets and demos (+990/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+2949/−408).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+106/−259).
- 2026-12-13 · `d8f8195c` · Example interface sets and shared screens: size-named sets, device-aware screens, translations (+771/−73).
- 2026-12-14 · `cf950468` · Example interface sets and shared screens: adaptive layout refinements (+252/−607).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+77/−28).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+50/−26).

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

Catalogue case 488. The fine example shows X, Y, Z and A with the same diagonal symbol in a balanced 2×2 grid on all four sizes. The visible 0.01 mm per step cue is useful for linear motion but may misdescribe A or another rotary axis. This is a destination selector, not a step-size editor. Both historical button_group uses must be distinguished: fixed step choice can suit a picker elsewhere, but these links have live presence predicates and distinct typed arguments. stepper_input would invent editable increments; axis_jog_steps would introduce immediate motion. Proposal 1: label · revise | n6 | Retain centered wrapping primitive step text and its prominent role. Verify move-axis semantics separately for fine/coarse and each mapped axis. Qualify the interval as linear when mixed, preserve exact linear increments, and show rotary step/unit only from a verified contract. If an invalid mode can enter, reject it rather than displaying coarse while forwarding an unrecognized parameter. | A label's growing text child does not support a centered text_align property. No fine/coarse rotary step contract is shown, and the current ternary treats any non-fine string as coarse. Proposal 2: panel · accept | n8–n13 | Use a plain wrapping grid with equal growing peers and measured minima, two columns for the shown four on compact/round roots; try three columns for six on 800 and the bar. Account for variant-specific IDs. Retain all visibility predicates, including Y/A lathe exclusions, and each lowercase axis plus parameters.mode push. Fit axis lettering together and de-emphasize repeated diagonal symbols. | Keeps axis recognition fast as mappings change; preserves the clarity of the four-tile layout over a joined picker. Proposal 3: empty_state · accept | n14 | Replace the no-axis body with a centered small empty_state titled No axes reported under the existing final-filter predicate. Retain mode heading and fixed exits; distinguish no eligible axes from no reported axes when the profile filtering evidence permits. | Avoids blank grid holes without suggesting a fabricated default axis. Proposal 4: scroll_area · accept | Fine motion / Coarse motion | Use one vertical fill viewport for overflowing grid rows, leaving mode, increment and navigation fixed; avoid nesting a scrolling panel inside it. | Supports six usable targets and translations on the smallest geometry without pagination. Checks/uncertainties: Compare both modes with zero, one, two, four and six axes, incomplete mappings, remapped identities and pure-lathe/hybrid filtering. Verify Y and A exclusions in this particular menu while preserving B/C rules. | For each visible choice confirm its lowercase x/y/z/a/b/c and original parameters.mode reach shared move-axis.yaml. Neither a press nor a focus change on this screen may send a jog. | Inspect the 256 and 360 four-cell baseline before changing it. Measure six-choice alternatives on 800 and bar, including fitted text, focus gutters, longest unit labels and physical touch separation. | Test offscreen C with touch/keyboard/encoder/joystick/buttons, resize and return. Assess singleton bypass only at stable entry if mode/increment context and one Back are preserved; never auto-activate after filtering changes. | Only fine mode and a four-axis fixture are shown. The A-axis movement contract, mode validation and relevant six-axis target dimensions are unverified.

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape universal/motion-step-menu.yaml 5 69.3 x 4.0

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch universal/motion-step-menu.yaml 7 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round universal/motion-step-menu.yaml 7 33.1 x 4.8

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait universal/motion-step-menu.yaml 2 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — motion-step-menu.md
Source: [motion-step-menu.md](../../../docs/research/screen-reviews/universal/motion-step-menu.md). Historic evidence; reconcile actual current revision before acting.

# Motion step menu Source is `examples/interface-sets/universal/motion-step-menu.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `ec6425228de6958c2803cf1f0af0355d609a6d56dcd37a73fdc10b02a44fe024`). The fine positioning card and X/Y actions fit. The lower axis row needs scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open. Historical compact Universal browser replay JPEG SHA-256 `1d29c3d1cc7301ca76f5475083fcd8d0d9cbb60408bd0ca33966b5ede34f7f85`. The instruction and X and Y links fit above the scroll cue. Historical desktop Universal browser replay JPEG SHA-256 `4be94869882f9319f54946e1da25f90e18a6c39d5786f743e394c236fe9cfead`. Two-by-two axis destinations fit above fixed footer.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
