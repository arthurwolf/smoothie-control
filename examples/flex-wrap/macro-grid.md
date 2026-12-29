# macro-grid — screen design history

**Source:** [macro-grid.yaml](macro-grid.yaml) · ID `macro-grid` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `407c024525e1714414ec4bbd647d8171666cdfdddd01361e7c0b383e3eb8ce77` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen for how a grid of macro buttons wraps.

- Root kind: `container`.
- Component/node kinds in current source: `button` (12), `container` (1).
- Current visible labels from authored roots (sample, not a render): `Warm up`, `Load`, `Unload`, `Clean`, `Inspect`, `Park`, `Probe`, `Calibrate`, `Lights`, `Fan`, `Status`, `Help`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+149/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+7/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 43. This is a wrapping regression fixture, not an operational macro launcher. At 800×480 the baseline is eight buttons then four, while 640×172 shows two rows of six. The round safe rectangle and 256×144 produce two columns with a partial later row and a continuation cue. The blank remainder of the larger layouts is part of the test, not a reason to stretch the buttons. All shown buttons are intentionally inert. Proposal 1: scroll_area · revise | item0 | First preserve the existing scrolling root if it provides complete physical and touch traversal. Only if a demonstrable reachability defect remains, use one labeled vertical fill scroll_area around the unchanged wrapping container with zero extra padding, gap none and fade:false or measured trailing clearance. Preserve the available width, bases, gaps, item identities, order and item1 visibility condition. Do not change the wide baselines. | The two constrained captures already show scroll cues. Replacing a functioning parent could alter the measured wrap width because scroll_area expands to an additional nonshrinking content container and a default 20 px fade. The fixture must retain its original layout experiment. Checks/uncertainties: Compare the expected 8+4 and 6+6 arrangements and the two-column constrained layouts with screen.show_extra true, false and unset. Ensure hidden Load contributes no gap and remaining items reflow in order. | Inspect just below, at and above wrap-width boundaries; distinguish legitimate partial rows at the viewport edge from clipped button labels at full reveal. | Reach item11 Help and return to item0 by swipe, wheel, keyboard, encoder, joystick and two-button traversal where the runtime makes inert buttons focusable. Test focused Load disappearing and resizing from wide to narrow. | Keep the circle's actual inset and hit areas. Confirm activation produces no state mutation, navigation or machine request. | Reject a toolbar substitution, grid pagination, a static menu or a button_group: none reproduces the twelve-cell flex-wrap and live visibility specimen. | The wrapping parent, existing overflow configuration, screenshot focus state and runtime treatment of actionless buttons are not supplied. No confirmed reachability defect can be inferred from partial boundary rows alone.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
