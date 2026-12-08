# Navigation lab carousel position dots

## Native baseline

Open `examples/component-lab/navdata.yaml` directly in the Linux renderer at 1024×760 with Material Dark. The native PNG SHA-256 is `eda4f473bbe32c80283105a8900a77436965080aaad527a6b57eb7d591065fb6`. The four marks below the Carousel are visibly stretched across the screen. The middle pixel row measures 71, 92, 71 and 71 pixels wide. Tapping the next arrow advances the current mark from the second to the third as expected. The separate Page indicator component is lower in the same screen.

## Shared cause and verification

The Carousel component in `contracts/components/navigation/carousel.yaml` places its circular marks in a fixed 100×10 view box with stretch fit and a canvas occupying the full layout width. The engine uses independent horizontal and vertical scale factors for stretch fit. Removing the explicit view box and stretch from this canvas will let the existing expressions center the group in layout pixels, with a 16-pixel pitch and 7- and 9-pixel diameters. This follows the separate Page indicator component's canvas convention.

The authored lab is the sole Carousel use found under `examples/` and `demos/`. The component registry also publishes two sample consumers. Verify both hosts, both ends of the supported two-to-six-slide range, active mark changes, and compact canvas fit. Six slides at the existing pitch need at least 89 layout pixels to display all marks at full diameter.

## Repair

Removed the fixed view box and stretch fit from the shared dots canvas. The canvas now evaluates `w` and `h` in layout pixels. The standard generator updated the browser and native registry outputs and the Carousel manual. `bun run components:check` confirmed all 161 outputs are current. Regeneration also normalized formatting in the screen schema. Its parsed contents are identical to the previous schema. Matched native and browser renders and size-boundary interaction checks remain open.

The browser's WebAssembly engine passed 15 geometry and interaction cases using the current registry. Each of 172×640 portrait, 256×144 compact landscape, 360×360 round, 800×480 landscape, and 1024×760 desktop was checked at two, four, and six slides. In each case the frame contained exactly that many centered circle primitives, all within the canvas. Inactive and active radii were 3.5 and 4.5 layout pixels at 16-pixel intervals. Activating Next on the final slide wrapped to the first, selected its larger dot, and displayed its slide content. These assertions verify generated draw geometry and state transitions. Browser and native pixel captures are separate checks.

The component tooling suite ran 124 tests. 119 passed and five hit the default five-second per-test timeout. The retained output identifies the registry hash change, generated screen schema validation and native bundle limit tests among the timeouts. The suite remains open. The separate registry consistency check and 15 focused engine replays passed.

## Matched Linux renders

The combined renderer build (receipt `614dd852ea03412e9ed14a277d2d5bf2`) confirms all four marks are circular and centered at 1024×760. Matching the before replay, tap the right Carousel button and the larger dot advances to “Load the filament.” The after initial and advanced PNG SHA-256 hashes are `4c0ea3098725cc91280b56fb564614949d913ed0050f4c2ebcb247374050914b` and `c46c987e7e4a08b7b1cd09c3a7b15cf9ac0fb3a12789024b15c6e345eeee77cf`.

At 172×640 portrait, wheel ten detents down at (85,540) to reveal the entire Carousel. Four circular marks are visible and centered, including its larger active dot. PNG SHA-256 `dd05d2923235613569e4ffa30f31b382447aefe2fa1e51c1ae90b0efd61215b6`. This capture also exposes a separate open issue. The active slide's “Heat the nozzle” label shows only “Heat the” at this width. Investigate the slide content's available width and wrap behavior. Browser pixel verification remains open.

The clipped captions were authored as single-line Label components. Carousel supports arbitrary slide content and already provides a scrollable stage. The Navigation lab and the two registry samples now author these captions as wrapping text. A first replay with automatic height alone still clipped the second line. The final captions reserve enough height for up to four lines while keeping their background transparent. There is no change to the defaults for Label or to Carousel's actions.

At 172×640 with the same wheel and tap sequence, “Heat the nozzle” and then “Load the filament” both display in full on two lines, and the active dot advances. PNG SHA-256 hashes are `c18f71575d930f12d70ddad88fca89dcb51130fa30dbe0d7e7a44049f9280eb7` and `6df2388d44b29e422517cdc6fcc5092403978c00bf77eae768fff8f307250bfa`. All frames have zero failed reads or missing assets.

The final component regeneration and `bun run components:check` both exited zero after updating the wrapping sample captions. The scoped whitespace check passed.

The current browser qualification bundle (receipt `c5c5fb18aa344e68bcd85477892558b6`) imported the authored Navigation lab through Package setup with a local manifest. At the 1280×720 preset, the engine reported four circles and the 4.5-pixel active radius moved from the second mark to the third after clicking Next slide. The visible stage changed from “Heat the nozzle” to “Load the filament.” The advanced frame shows four circular marks centered below the stage. Initial PNG SHA-256 `312bcff05b7bf6922fe215de3797e71afdb68b9eef005780baeb69ef88eca6f2`, advanced `dd5152bb873a68235f5ef8aef7c75cd5389ad7d92d9ac3b91f71035f3c0f1298`. The browser had no uncaught errors.
