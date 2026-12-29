# toolbar — screen design history

**Source:** [toolbar.yaml](toolbar.yaml) · ID `toolbar` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `223bf75bbf480b5f346571b706a72b1f851dc7d6ba8112959a65ec58de71b6e8` (observed source).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Developer test screen for how a toolbar wraps.

- Root kind: `container`.
- Component/node kinds in current source: `button` (5), `container` (1).
- Current visible labels from authored roots (sample, not a render): `Open`, `Save`, `Undo`, `Redo`, `More`.
- Addressable binding references (sample): none extracted; inspect source.
- Current variant roots: No explicit variants found in this root; layout may adapt through engine or shared content.

Authored navigation examples:
- No route: standalone developer test screen, not part of any interface.

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+72/−0).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+7/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Design around the operator’s next decision:** Keep the primary task visible; distinguish actual, draft, pending and unknown values. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../CLAUDE.md).

## Historical proposals and review evidence


### Component proposals (historical; catalogue verdict is not proof of implementation) — component-adoption-review.html
Source: [component-adoption-review.html](../../docs/component-adoption-review.html). Historic evidence; reconcile actual current revision before acting.

Catalogue case 44. The original five-button wrap specimen works visually at all supplied sizes. Open, Save, Undo, Redo and More form a single start-aligned row at 800×480 and 640×172. At 256×144 and within the 360 round safe rectangle they form two pairs plus a final left-aligned More. All labels and surfaces are visible. This is a controlled flex-wrap example, not a production command toolbar; the unequal unused area and orphan final cell are expected observations. Checks/uncertainties: Keep the existing primitive row container, button bases, gap and order. Check the 5, 2+2+1 and intermediate wrapping cases near their measured width thresholds on native and WebAssembly renderers independently. | Exercise screen.show_extra true, false and absent. Save alone should disappear, with no focusable vacancy; subsequent cells must reflow in source order. Resize back and check retained focus where the runtime supports focus on actionless controls. | Check complete captions, normal versus focused surfaces, nearest native fonts, mirrored reading order and actual chord containment on the circle. | Verify touch and supported physical input on every visible item remains inert: no navigation, settings changes, plugin execution or machine requests. | Do not replace the specimen with the library toolbar: its internal tool slot scrolls along the selected axis rather than wrapping. Button_group changes item state and cannot preserve the live per-item visibility, while panel or stack expansion may change the flex baseline. No new scrolling region is justified by these four captures. | The parent layout and exact width thresholds are not included, and only the Save-visible fixture is rendered. No action behavior or physical focus traversal is proven by the images.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
