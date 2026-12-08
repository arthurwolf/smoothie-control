# CNC Preferences

Reviewed the historical initial browser previews in the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [capture matrix](browser-capture-matrix.md).

Compact jog defaults wrap the mm suffix inside several small buttons. Round truncates the title and the historical marker meets the presets. The landscape view retains the current jog step and tone action. This is a separate consumer from the repaired axis jog preset group.

See the [shared findings](../shared-causes.md). Current renders, alternate themes, editors, and physical behavior remain open where applicable.

The [shared numeric preset repair](../host/numeric-preset-fit.md) records the current implementation and verification evidence.

## Native rectangular and long-bar initial states

Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings.

| Viewport | Observation | PNG SHA-256 |
| --- | --- | --- |
| 600×450 | All four jog presets, selected value and feedback button fit. | `32962cafb3dce770fc2b1ba30331ed37924cfb8682341752354d8f00e96745c2` |
| 800×480 | All four jog presets, selected value and feedback button fit. | `e4371933da47660f076d293f024174b3efb4fadb62a9327dd40ad88dab1bc911` |
| 640×172 | The introductory copy fills the initial viewport. Presets are below the scroll indicator. | `07f51e6f4daf534674b4345a06d57433ed003a2b1126aff0cd1e48f1a65bfc32` |
| 172×640 | The heading ellipsizes. Presets use two rows and the selected step and feedback button fit. | `04ddcabb7315fb73297aa6e49442d28107535dd4f8f5e77c0538dcd5d8f7655b` |

A keyboard replay at 640×172 revealed the complete focused control. At 360×160 the bottom of the outline still clips. See the [short landscape boundary replay](../inventory/geometry-boundaries.md#focus-at-the-short-landscape-boundary) for the neighboring sizes.

## Current compact and round access to jog preferences

Improve the layout. The current native Linux renderer, with Blueprint Dark and the catalogue-matched source (`0dce38ed92561a72e785e558f0b9d84e178ab6ae95acdb8ab9bf3e0861513eff`), places two paragraphs ahead of the four jog choices. At 256×144 and round 360×360, the first view clips the entire row of numeric labels at the scroll edge. Back and Stop remain visible in both. On the round layout, Arrow Down and Arrow Right reveal the four one-line choices, confirming that the numeric-label repair still works when the row is visible. The selected jog step readback remains below that view.

Bring the current jog setting and its four choices ahead of host-configuration guidance. Keep the unit, session scope, accessible names and existing tone action. Verify the shared authoring change in its eleven consumers, including the selected value after changing the preset, continuous scrolling to the tone action and Back from the normal entry route.

The shared generator now puts the default jog step and four choices first, followed by the selected step in millimetres. Session scope, host settings guidance and tone are in the same scrolling body. The eleven regenerated routes retain their metadata, variant counts and exact action sequences. The native CNC pilot showed all four choices and the selected 0.1 mm value in the initial view at 256×144 and round 360×360. The current CNC source digest is `49ea4058a389e3edd98edfb7f82be0a214a0ab1041c391f5f46cc757741837e2`. Initial native frame digests are `2e4f76ac8823fce922c9838fef6766b890e88c1eedae3937c0c384420686d356` and `4463be78dfa059ab662027bc3281246a8997df9dc3e153af678921b4759f9c9d` respectively. Cross-family interaction replay, pack qualification and browser catalogue refresh remain open.

The shared-engine encoder replay passed 360 checks across five viewports. It exercised Settings in all eleven interfaces and the additional Marlin Configuration entry. Each journey selected all four presets and checked the exact value readback, scrolled to the tone action and checked the single 600 Hz, 70 ms sound request, then confirmed that Back restored the caller and entry-link focus. No machine request was emitted.

The native Blueprint Dark matrix produced 55 initial frames and nine unique images. The 256×144, 172×640, 360×360 round and 800×480 initial views show the four choices and current value. At 640×172, ten interfaces share a render that still clips the lower part of the preset row behind Back and Stop. Universal Small already shows the complete choices and current value at that size. The layout disposition remains improve for the short rectangle. Verify the compact short-rectangle variant in every consumer before refreshing the browser catalogue.

The shared generator now selects compact controls on rectangular viewports 160–240 px high. The eleven new variants leave the prior roots intact. All eleven 640×172 Blueprint Dark native renders show the complete preset row and selected value and produce the same image digest, `d72315a780cd0f9ec7f181f8d583af516edffff59a9a9e7823e1a5442caa2c5e`. The 360 encoder checks passed again on the final sources.

The five-target pack build passed. The verifier matched all 55 returned packs to the current authored sources and the ni-build receipt `dec09115738d4ed685415c3b21ab9200`. The eleven browser catalogue rows now point to the 22 source-matched compact and round captures. Visual review of their nine unique images confirmed that all four preset labels, the selected value and the footer fit initially. The host guidance and tone remain reachable in the continuously scrolling body. Physical input, audio output and the remaining browser geometries are separate acceptance checks.

The shared-engine touch replay passed 360 additional checks across the same five viewports and twelve entry routes, including Marlin Configuration. Each journey sent touch-source scroll events to the body and tapped the visible controls with pointer press and release. It verified all four selected values, the single tone request and the exact caller and focused entry link after tapping Back. This exercises the engine's touch scroll and hit testing contracts. Host swipe recognition and speaker output still need separate evidence.

The replay matrix was expanded to all twenty current display presets, matching preset IDs, dimensions and shapes to the web host manifest. Encoder, two-button and touch each passed 1,440 checks across all eleven Settings entries and Marlin Configuration, for 4,320 checks total. Each check used the current generated source and shared engine. Directional input and host-specific gesture recognition remain open.

The directional-pad replay passed 1,440 checks across all twenty presets and twelve entry routes. It reached each target using directional moves, checked all four selected values and the tone effect, then verified exact caller focus after Back. A greedy direction rule oscillated on some larger layouts. Exploring the reachable directional transitions resolved those harness failures without changes to the screens or engine.

Joystick deflection and the primary button passed 1,440 checks over the same matrix. The replay returned using the focused Back control and the primary button. Together with the directional-pad result, the current replay total is 7,200 checks across five input paths. Gamepad sampling in the browser, host swipe recognition and physical audio output remain separate checks.
