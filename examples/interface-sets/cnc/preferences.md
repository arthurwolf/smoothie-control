# Interface preferences — screen design history

**Source:** [preferences.yaml](preferences.yaml) · ID `cnc-preferences` · reconstructed 2026-12-24.
**Baseline:** Git `054b487b391b`; source SHA256 `8e6aaf99cd869b763e95801c39c5f7d0f3e8e07f876d9be1485bd2dd8419d96d` (working-tree version; may differ from Git).
This record distinguishes observed implementation, historical proposals and requirements. Historical review verdicts are not proof that the proposal was applied or hardware-tested.

## Purpose and current design

Interface preferences such as the jog step and a feedback tone test.

- Route alias: `examples/shared-screens/machine-v1/preferences.yaml` · [preferences.md](../../shared-screens/machine-v1/preferences.md).
- Argument overrides: `{}`. The fallback root is not the operator screen layout.
- Keep family-specific changes on the caller unless the change is deliberately shared. Review the target’s evidence before editing.

Authored navigation examples:
- CNC operating modes > [Jog] Manual movement > [Exact preset] Interface preferences
- CNC operating modes > [Settings] Settings and information > [Interface preferences] Interface preferences

## Dated implementation history

Git touched this exact path at these revisions (oldest first). Diff counts identify the scope of the edit; commit titles may cover other screens as well.
- 2026-10-18 · `2937e11c` · Fix layout, rendering and parity issues in the TypeScript and C++ cores (+882/−0).
- 2026-11-20 · `7966228f` · Interface sets, shared screens and examples refresh (+9/−3).
- 2026-12-09 · `58922997` · Screens: shared machine screens, parameterized pages and design pass (+0/−888).
- 2026-12-10 · `0aad6cf1` · Example interfaces: drop redundant content and share identical screens (+18/−0).
- 2026-12-15 · `43abadb7` · Example interface sets, shared screens, demos: adaptive layout and button sizing updates (+1/−0).
- 2026-12-20 · `65ad886e` · Revise operator screens, file selection and printer demo workflows across display sizes (+1/−0).

## Session-sourced decisions and observations

No exact path-matched surfaced session statement was recovered for this file in this pass; do not turn a generic project instruction into an invented historical decision.

## Relevant design requirements (current policy, not proof of application)

- **Authoring from a real operator task:** Follow alias arguments and preserve stack/Back; the actual layout is in the resolved body. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Keep machine state and command outcomes visible:** Preserve reported readiness, target identity, delivery, confirmation and existing host guards; do not treat a request or fixture result as machine success. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Recover controller connections at the system level:** Keep system recovery distinct from task screens and preserve valid state on return. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- **Fit the task to the panel:** Compare exact same route, parameters, fixture and controls at all applicable sizes; test boundary geometry and actual interactions. See [screen-design-rules.md](../../../docs/screen-design-rules.md).
- Screen content policy, direct YAML editing, multi-size before/after review and per-screen maintenance: [CLAUDE.md](../../../CLAUDE.md).
- Shared screen path and navigation contract: [shared-screen-libraries.md](../../../docs/shared-screen-libraries.md).

## Historical proposals and review evidence


### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, landscape cnc/preferences.yaml 1 69.3 x 5.9

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

2.41-inch cnc/preferences.yaml 6 23.6 x 3.3

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

1.85-inch round cnc/preferences.yaml 7 9.3 x 3.7

### Historical comparison or proposal — component-set-gaps-report.html
Source: [component-set-gaps-report.html](../../../docs/component-set-gaps-report.html). Historic evidence; reconcile actual current revision before acting.

3.49-inch bar, portrait cnc/preferences.yaml 6 10.7 x 3.7

### Existing Markdown review (recorded at earlier revision) — preferences.md
Source: [preferences.md](../../../docs/research/screen-reviews/cnc/preferences.md). Historic evidence; reconcile actual current revision before acting.

# CNC Preferences Reviewed the historical initial browser previews in the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [capture matrix](browser-capture-matrix.md). Compact jog defaults wrap the mm suffix inside several small buttons. Round truncates the title and the historical marker meets the presets. The landscape view retains the current jog step and tone action. This is a separate consumer from the repaired axis jog preset group. See the [shared findings](../shared-causes.md). Current renders, alternate themes, editors, and physical behavior remain open where applicable. The [shared numeric preset repair](../host/numeric-preset-fit.md) records the current implementation and verification evidence. ## Native rectangular and long-bar initial states Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings. | Viewport | Observation | PNG SHA-256 | | --- | --- | --- | | 600×450 | All four jog presets, selected value and feedback button fit. | `32962cafb3dce770fc2b1ba30331ed37924cfb8682341752354d8f00e96745c2` | | 800×480 | All four jog presets, selected value and feedback button fit. | `e4371933da47660f076d293f024174b3efb4fadb62a9327dd40ad88dab1bc911` | | 640×172 | The introductory copy fills the initial viewport. Presets are below the scroll indicator. | `07f51e6f4daf534674b4345a06d57433ed003a2b1126aff0cd1e48f1a65bfc32` | | 172×640 | The heading ellipsizes. Presets use two rows and the selected step and feedback button fit. | `04ddcabb7315fb73297aa6e49442d28107535dd4f8f5e77c0538dcd5d8f7655b` | A keyboard replay at 640×172 revealed the complete focused control. At 360×160 the bottom of the outline still clips. See the [short landscape boundary replay](../inventory/geometry-boundaries.md#focus-at-the-short-landscape-boundary) for the neighboring sizes. ## Current compact and round access to jog preferences Improve the layout. The current native Linux renderer, with Blueprint Dark and the catalogue-matched source (`0dce38ed92561a72e785e558f0b9d84e178ab6ae95acdb8ab9bf3e0861513eff`), places two paragraphs ahead of the four jog choices. At 256×144 and round 360×360, the first view clips the entire row of numeric labels at the scroll edge. Back and Stop remain visible in both. On the round layout, Arrow Down and Arrow Right reveal the four one-line choices, confirming that the numeric-label repair still works when the row is visible. The selected jog step readback remains below that view. Bring the current jog setting and its four choices ahead of host-configuration guidance. Keep the unit, session scope, accessible names and existing tone action. Verify the shared authoring change in its eleven consumers, including the selected value after changing the preset, continuous scrolling to the tone action and Back from the normal entry route. The shared generator now puts the default jog step and four choices first, followed by the selected step in millimetres. Session scope, host settings guidance and tone are in the same scrolling body. The eleven regenerated routes retain their metadata, variant counts and exact action sequences. The native CNC pilot showed all four choices and the selected 0.1 mm value in the initial view at 256×144 and round 360×360. The current CNC source digest is `49ea4058a389e3edd98edfb7f82be0a214a0ab1041c391f5f46cc757741837e2`. Initial native frame digests are `2e4f76ac8823fce922c9838fef6766b890e88c1eedae3937c0c384420686d356` and `4463be78dfa059ab662027bc3281246a8997df9dc3e153af678921b4759f9c9d` respectively. Cross-family interaction replay, pack qualification and browser catalogue refresh remain open. The shared-engine encoder replay passed 360 checks across five viewports. It exercised Settings in all eleven interfaces and the additional Marlin Configuration entry. Each journey selected all four presets and checked the exact value readback, scrolled to the tone action and checked the single 600 Hz, 70 ms sound request, then confirmed that Back restored the caller and entry-link focus. No machine request was emitted. The native Blueprint Dark matrix produced 55 initial frames and nine unique images. The 256×144, 172×640, 360×360 round and 800×480 initial views show the four choices and current value. At 640×172, ten interfaces share a render that still clips the lower part of the preset row behind Back and Stop. Universal Small already shows the complete choices and current value at that size. The layout disposition remains improve for the short rectangle. Verify the compact short-rectangle variant in every consumer before refreshing the browser catalogue. The shared generator now selects compact controls on rectangular viewports 160–240 px high. The eleven new variants leave the prior roots intact. All eleven 640×172 Blueprint Dark native renders show the complete preset row and selected value and produce the same image digest, `d72315a780cd0f9ec7f181f8d583af516edffff59a9a9e7823e1a5442caa2c5e`. The 360 encoder checks passed again on the final sources. The five-target pack build passed. The verifier matched all 55 returned packs to the current authored sourc

Related proposals on resolved shared body: [preferences.md](../../shared-screens/machine-v1/preferences.md). Caller-specific proposals remain here; do not apply globally without checking other callers.

## Verification and pending decisions

- No new runtime/visual or hardware verification was performed by this reconstruction. Existing dated results above are only valid for their exact fixture, source and geometry.
- Before editing: reproduce applicable outstanding findings on current source, decide which proposals are accepted/rejected/superseded, retain the decision and link matched before/after at multiple sizes. Preserve actions, bindings, guards, focus and Back behavior.
- Record the next change with date, rationale, affected variants/callers, source revision, evidence and disposition here; leave superseded decisions in the history.
