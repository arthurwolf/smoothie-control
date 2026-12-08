# Shared Machine controls

Historical initial browser replay of `shared/gestures-v1/machine-controls.yaml` through the CNC mount. The [capture matrix](../cnc/browser-capture-matrix-2.md) records the initial default-theme scenes at 256×144, 360×360 round and 1280×720.

The unconfigured state is readable in compact and landscape. Round clips the last line of the explanation, and compact initially hides Back. Verify the configured list and focus reveal.

Additional themes, native rendering and physical input remain open.

The footer and continuously scrolling body passed pack checks across five targets. Configured controls and their focus and scroll behavior still need a simulated runtime check. See [utility footer evidence](../host/utility-footers.md).

### Historical supplementary desktop utility state

1280×720 engine viewport, scaled browser overview. The direct-entry state shows that no machine destinations are configured, with Back visible. Exact JPEG SHA-256 `236e0d3636600ec55fb2b4b0385b5b48cfb38051f23cd4588308a3cd9f858a5c` for these mounts: marlin, plotter, prusa, smoothie-glcd. No control was activated.

### Historical compact utility mount

256×144 engine viewport, retained browser preview. The unavailable-destinations message fits on three lines. Back starts below the scroll boundary. Exact JPEG SHA-256 `ac596e07e22e0accb990242a51cceec2d335a0e88a8e2ddc12cef87db6aa97d6` for marlin, smoothie-glcd. No control was activated.

### Historical round utility follow-up

360×360 engine viewport, retained browser preview. The empty-state explanation loses its third line. Back remains visible. Exact JPEG SHA-256 `b2634fcef286bbb64ec12aac99c5349db0d29b2354b8f0faf972248c4f09e58e` for marlin, prusa, smoothie-glcd, universal-small. No control was activated.

### Current empty-state render model

Resolved the canonical shared YAML in the current WebAssembly engine with deterministic word-wrap measurements. At 256×144 the empty-state text receives 48 px but only 36 px lie inside the body clip. Back is fully visible. The 360×360 model gives the message all 64 px it requests, so the historical round clipping did not reproduce with this measurement port. The 800×480 model fits in one line.

An in-memory candidate, “No machine controls configured.”, fits wholly in the first viewport at all three sizes. At 256×144 it needs 32 px and receives the full 32 px. Back has the same 44 px geometry in both versions. Browser text metrics and populated-state interaction remain separate checks.

### Browser font measurement and final copy

The headless browser replay served the canonical shared route through Smoothieware GLCD. At 256×144 the old message measured 67.20 px high and was clipped to 29.59 px. The first short candidate still wrapped to 44.80 px and clipped. The final source says “No controls set.” It renders in one complete 22.41 px line at 256×144, 360×360 round and 1280×720, with the full 44 px Back bounds in both phases. The compact PNG SHA-256 values are `eafc95e75de99d32cd61b2cd71780754045443d7fcd409ae93f12ed5427d9ccd` and `86d974c3a07a0af234fe83a05b37b3b6291de81271301cae6067aa63f55e3898`. The visible list and actions were untouched by this copy change. Populated-state interaction remains open.

The screen compiler passed all five target modes using the current canonical YAML (build receipt `30495fd8377a429f906ba5878eb91e5c`). The returned source matched the checkout byte for byte, and every compiled pack matched its reported header and length.

### Populated list model and benign selection

A fixture loads the current shared YAML with eight inert list entries and a matching session count. At 256×144, 360×360 round and 800×480, the empty message is hidden, all eight entries are delivered to the list model, and Back keeps its complete 44 px clip. The compact outer body exposes 36 px of the list initially. Dispatching a list selection for the last fixture entry through the ordinary input path requests only the Special presses help screen. It emits no machine request. This verifies binding and selection routing. Host scrolling, physical focus traversal and the source of configured session values still need end-to-end evidence.

### Reachable state through the shipped gesture

An offline replay started on an inert home and dispatched the ordinary Machine controls gesture without injecting list entries. The shared route opened in the empty state at 256×144, 360×360 round and 800×480, with zero machine requests. The gesture handler in `native/core/src/runtime.cpp` writes session entries for Context, Favorites and Special presses. The Machine controls branch selects and opens its route directly. A repository-wide search found the machine controls entry and count keys only in the two bindings in the shared screen, with no shipped producer. The eight-entry replay therefore qualifies the configurable list when supplied by authored session data. End-to-end coverage of a shipped populated configuration requires a producer for those keys.

### Historical Plotter round mount

360×360 browser viewport. The original empty-state message loses its ending. The shorter shared copy has separate current browser evidence. Exact JPEG SHA-256 `bdc2c2011f3397e45bc96feed0cfbb10dbfb87bae9e3c0c1daa227a58e4307e8` for plotter. No control was activated.

### Historical Universal Large round initial viewport

Browser replay JPEG SHA-256 `05ab9548ff778b1dad1c73d7712169ff7dad020f5cab927dccf53217c782454e` for universal-large. The historical empty-state copy cuts through the next line. Back fits. The current empty-copy comparison is recorded in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `a466332efbe1a6b54502c9a24a85717bc992afa9139f9bb13d92681f3130c657` for universal-large. The historical empty-state message and Back fit. The current shorter copy is verified in the route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `a466332efbe1a6b54502c9a24a85717bc992afa9139f9bb13d92681f3130c657` for universal-small. The historical empty-state message and Back fit. The current shorter copy is verified in the route note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `c4a34c3dbba087b0f04d30dced8cb6ba41c7eb3f5b59b9511c1441d9ccb2eb47` for plotter. The complete historical empty-state message fits. A lower scroll cue is visible and the return control is below the initial viewport. See the current empty-state comparison in this note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `8f9fb18579f640670d76c56e971e36385e52c6d246d43baa23d1a143a147ecad` for prusa. The complete historical empty-state message fits. A lower scroll cue is visible and the return control is below the initial viewport. See the current empty-state comparison in this note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `7fba2dc40d62558b545afd515af26399f67fe0fec58f7905560212439a98bbbd` for universal-large. The complete historical empty-state message fits. A lower scroll cue is visible and the return control is below the initial viewport. See the current empty-state comparison in this note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `a1b3e7bfc220db71b1eadf747d8974c3bdd621897b33d4996beae84e7b188ef3` for universal-small. The complete historical empty-state message fits. A lower scroll cue is visible and the return control is below the initial viewport. See the current empty-state comparison in this note. No control was activated.

Historical 144p browser replay JPEG SHA-256 `8f9fb18579f640670d76c56e971e36385e52c6d246d43baa23d1a143a147ecad` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `236e0d3636600ec55fb2b4b0385b5b48cfb38051f23cd4588308a3cd9f858a5c` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical esp-round browser replay JPEG SHA-256 `bdc2c2011f3397e45bc96feed0cfbb10dbfb87bae9e3c0c1daa227a58e4307e8` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical 144p browser replay JPEG SHA-256 `8f9fb18579f640670d76c56e971e36385e52c6d246d43baa23d1a143a147ecad` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `a466332efbe1a6b54502c9a24a85717bc992afa9139f9bb13d92681f3130c657` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical round Lathe browser replay JPEG SHA-256 `8c6482e2e2b99d53b0095aa00ea22197350f9e95c013797d37930bb2fa28d428`. Historical unavailable guidance clips after two lines. Back remains visible.

Historical compact Printer browser replay JPEG SHA-256 `3058a996e9f8ec113b29ff84e24a31dd08a059a027828b40c3d63d74c8578f5c`. The unavailable message fits. Back is below the opening scroll edge.

Historical round Printer browser replay JPEG SHA-256 `6cec97f30886295911876d1b93d8a205a0039339af11a9cba8ea9edf24606af5`. Historical unavailable guidance clips before the final line.

Historical desktop Printer browser replay JPEG SHA-256 `bdb57640cfd00a890d570a283a1d18829100c43a116bf62663bff1e59d7f40c1`. The unavailable guidance and Back fit.

Historical compact Universal browser replay JPEG SHA-256 `c3045db1db85ff6b6dd4925e9ccba9d1943b367761c4df78555faef81fa96775`. Missing destinations guidance wraps in three lines; footer below fold.

Historical round Universal browser replay JPEG SHA-256 `6cec97f30886295911876d1b93d8a205a0039339af11a9cba8ea9edf24606af5`. Empty destination guidance clips at the scroll edge; Back stays visible.

Historical desktop Universal browser replay JPEG SHA-256 `bdb57640cfd00a890d570a283a1d18829100c43a116bf62663bff1e59d7f40c1`. No destinations message and Back fit; substantial blank space separates them.
