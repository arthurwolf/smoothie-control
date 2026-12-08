# Shared Controller setup

Historical initial browser replay of `shared/device-v1/responsive/controller-profile.yaml` through the CNC mount in the default theme. The [capture matrix](../cnc/browser-capture-matrix-2.md) records the original scene hashes at 256×144, 360×360 round and 1280×720.

Compact exposes just the first selector above Save and Back. The old lower marker touches its label. Round truncates the title and cuts into both input placeholders. Landscape presents the full form. Verify selector, focus reveal, field editing and validation separately.

Additional themes, native captures and physical input remain open.

## Raspberry Pi native navigation reproduction

The disconnected Pi host fixture in the [settings software review](../host/pi-settings-software.md) links its fourth launcher row to the byte-identical authored Controller setup route. Tap (120,224). At 1024×600 with Cyberpunk Dark, the row receives focus and the renderer reads the referenced content, but the launcher remains visible. A wheel event leaves the same pixels (PNG SHA-256 `1a003a0b01ef9a9bedb4154b84f203e64d56f5818626e93f4072a413197b3439`). Escape reports “No previous screen.” A second native binary at 800×480 reproduces the stayed-on-launcher result, with two reads and zero failed reads. Starting directly with `frame_dump --run` against the same authored route produces no initial frame and exits 5.

The native attempts establish an unresolved open failure before any profile controls render. The frame dump's read counters only establish that the file was found. The runtime can report rejected content through a Diagnostic effect, which this frame dump does not print. Capture that diagnostic with a current native build and reproduce from the shipped Connection screen before attributing the failure to the route or the fixture. No Save or Connect action was invoked.

The native debugger intercepted the failure in `Transaction::fail_candidate` during `ContentLoaded`: `invalid_content`, “Unknown primitive kind.” The form uses four stock `select` components from `contracts/components/input/select.yaml`. The native Linux runtime configuration in `native/host-linux/src/frame_dump.cpp` leaves the component registry unset. The decoder admits library components only through that registry, and this host silently ignores the resulting diagnostic. Firmware explicitly supplies the generated registry and the browser passes its own registry to the WebAssembly runtime. The Linux host configuration is the first repair boundary to verify, since rewriting this form would leave unrelated library components exposed to the same failure.

The Linux host now supplies the generated registry at runtime construction. The remote native build and the post-change screenshots are pending. Once the form opens, test the four choices individually. The authored bindings currently read saved values only, while visibility and Save read `screen.draft_profile_*` first. The select contract treats bound values as controlled and writes changes to its configured `bind` key. The four uses omit that key, so the current source warrants a replay of selection, conditional field visibility and draft persistence. Keep Save and Connect out of the visual replay until an isolated persistence fixture is used.

## Controller selector drafts

The 1024×600 WebAssembly engine replay of the authored form confirmed that selecting V2 and Network failed to reveal the installation-ID field. The endstop and job-pause selectors also kept displaying their old choices. Binding those choices directly to the draft keys would seed the keys with component defaults and overwrite the displayed saved values, which a separate saved-profile replay caught.

The shared form now uses the select component's change event to copy each picked value into the corresponding draft key. Each field displays the draft when present and the saved value otherwise. The matched engine replay picked all four options, showed the V2 installation-ID field, hid the serial baud field, and emitted the expected Save payload. The isolated engine had no host adapter, so the Save effect was inspected without persisting or connecting anything. A second replay preloaded a saved profile and all four displayed values matched that profile before editing. Native pixels, shipped Connection navigation, compiled packs, and host persistence remain open.

## Shipped Connection route replay

The three shipped consumers are the CNC, Laser and Printer `connection.yaml` screens. Each has a Pi-gated Controller setup link in its base and two adaptive trees. At 1024×600 the isolated WebAssembly replay loaded each authored Connection screen with `target_pi=true`, focused and activated `controller-profile-link`, checked the request for `shared/device-v1/responsive/controller-profile.yaml`, and rendered the form with its generation selector. Activating the form's Back button returned to the respective Connection screen in all three cases. This verifies real authored navigation and engine behavior with synthetic host capabilities. Native host paint and the two other adaptive branches remain separate checks.

Compilation of the byte-matched repaired Controller setup source passed adaptive and all four supported board targets (round 360×360, rectangular 800×480 and 600×450, and portrait long-bar 172×640). The screen pack build receipt is `7786d5b24a794efba03741871891e0f7`. All five expected pack files were returned. This checks decoding and pack generation for each target. It does not establish fitted pixels or runtime interaction on those targets.

The same authored navigation replay passed in all three families at 256×144, 360×360 exact-chord round and 172×640 portrait. In each of the nine runs, Back had its full 40 px height and returned to Connection. This covers the narrow and short adaptive trees as well as the base tree. Pi capability is synthetic in these non-Pi geometries.

The replay also quantified a remaining form fit defect. The generation selector's 44 px touch field is clipped to 28 px at 360×360 and 172×640 because the authored 48 px row must also hold the label and gap. Removing the four fixed selector heights in an isolated candidate lets the shared component use its intrinsic height and restores the full field in both geometries. At 256×144 the outer scroll viewport still shows only 16 px of the initial field. Verify reveal and picker interaction in that viewport before applying the layout change.

The canonical form now leaves all four selector heights to the shared component. A matched focus-and-select replay through the three shipped Connection screens passed at all three geometries. At 360×360 round and 172×640 portrait the first field went from 28 px clipped to the full 44 px. At 256×144 focusing gives 36 px of the touch field (28 px before), and opening the picker shows its full 44 px V2 row. In each case the selected value changed and Back returned to Connection. The short viewport still clips part of the focused field, so it remains a layout gap. The previous five packs qualify the draft repair. The sizing change requires its own pack and rendered-pixel checks.

A second matched engine replay isolated the remaining short-viewport clipping to the fixed 28 px title row. The section title now uses its measured height. With the same measurement fixture it occupies 16 px, and focusing the generation selector exposes the full 44 px trigger at 256×144. All nine family/geometry combinations now expose both the complete trigger after focus and the complete 44 px V2 option. Selecting V2 changes the displayed value and Back still returns to Connection. The initial 256×144 frame continues to cue more content, as expected for a scrollable form. Actual host typography and pixels still need review.

The native baseline now reproduces the same failure through the shipped CNC Connection screen. Stage the actual package, theme, Connection source and icons in disposable SD media, set its package entry to `connection.yaml`, and mount the canonical shared Controller setup file. Run the original Pi-emulated frame dump at 1024×600 and tap (512,229). Connection remains visible and the Controller setup link gains focus, with two source reads, zero failed reads and zero missing assets. The initial and tapped frame SHA-256 values are `454c660531abff865a953780b546dbe7ccb55274f1bcb3fff1e135a15471c409` and `fcfd24e5d2062d55e2686626306c71cea644c2931f57d5434d41c443e7ee162a`. The Laser and Printer packages are staged for the same verification. The native build with registry wiring is still pending.

The same 1024×600 native baseline stayed on Connection for the Laser and Printer packages. Their shipped themes were loaded. The two screenshots show the focus outline around Controller setup, and both report two reads with zero failed reads or missing assets.

| Consumer | Initial PNG SHA-256 | After tapping Controller setup PNG SHA-256 |
| --- | --- | --- |
| Laser | `2fa7a629bdcbba635b8601054be5473211222a26e584974f0a47e9fa259d4854` | `bc2b0c886fb21ca02172a400cbf5b1125f7d9f7d9d4eda26c1920db93435362d` |
| Printer | `187a8fc0d83bab7c99b3e8d28993f4085af521aa2cd1fa56be921f82a44f339d` | `f30a9c348cb31164618abbb997ac6fb677f5050ff90429e8ccc6e378f67d8661` |

The final source, including measured selector and title heights, matched the returned source byte for byte. The final screen pack receipt `ebc7aa7bf67a440dbd4ad16a2c2ddc02` produced five packs with zero failures.

The final authored source also passed nine pointer replays. In each of the three families at 256×144, 360×360 round and 172×640 portrait, pointer down/up at the center of the first selector's visible clip opened the picker directly from the initial form, a second tap applied V2, and tapping the fixed Back button restored Connection. The compact initial scroll clip therefore still allows direct touch at the visible field. The earlier focus replay establishes full field reveal. These checks use the WebAssembly engine's hit testing and deterministic measurement fixture.

The final pointer replay also passed at 800×480 and 1024×600 Pi software geometries, 600×450 rectangular, and on either side of both authored Connection breakpoints (319/320 px width at height 240, and 159/160 px height at width 256). Together the three-family coverage is 30 pointer runs across ten geometries. Each opened the form from Connection, tapped the visible selector, applied V2 and returned via Back. This establishes engine hit testing with Pi capability enabled in each configuration. The native driver, display stack and physical inputs need their own evidence.

## Repaired native Connection replay

The Linux native build receipt `7646f6016f4f48d6bf07059e14419820` returned the emulated frame dump with the generated component registry wired in. At 1024×600, using the same staged CNC, Laser and Printer packages and their shipped themes, tapping the same link now opens Controller setup in all three. The 33-node form renders all four selector faces, and Back at (765,571) returns to the corresponding 16-node Connection screen with restored focus. Each Back frame is byte-identical to the matching Connection baseline with its link focused. All runs report zero failed reads or missing assets.

| Package | Repaired form PNG SHA-256 |
| --- | --- |
| CNC | `e4d08e83ae4553b0a25618c82e878f328410d87d154cfabdb3b592ff5d9438ea` |
| Laser | `0ca3b6ac1ac5c595e5cbd7802598a311700821e5402398c770343f132ff8e3d7` |
| Printer | `102b59cedd9f3c9c99e3b09b2122f8fffccd4ac6ce7e81fa3b865bd1c836e9f5` |

Two further findings are visible in all three themes. The selector caret paints as a missing glyph. The initial unsaved form displays Serial but omits its baud and USB serial fields. Those are open findings. The replay used disconnected, disposable state and invoked neither Save nor Connect.

## Unsaved Serial defaults

An isolated before/after engine replay confirmed that comparing a missing saved transport to HTTP did not resolve to Serial in the conditional field expressions, even though the picker displayed its Serial fallback. The shared form now explicitly defaults the saved transport to Serial before comparison in choice display, visibility and Save. The unsaved replay now includes both serial fields. Switching to V2 Network still hides them, reveals Installation ID and emits the same Save payload.

The matched native CNC Connection replay at 1024×600 now shows “Serial baud rate (default 115200)” and “Expected USB serial (optional)” beneath the endpoint. The repaired PNG SHA-256 is `52c19ca1c819d541289ca453633ba27af1187acce57c3769cd3a160d94c1375a`. The previous frame on this page provides the before comparison. The shared selector caret remains a separate finding, and this transport change still needs final pack qualification and native verification on the other two consumers.

## Native selector arrows

The selector's caret is the Unicode down triangle U+25BE. The paired right triangle U+25B8 is used for collapsed controls. The original compiled fallback character map ended at U+2212, and the SD font generator also omitted both arrows. The same markers occur in Select, Multiselect, Dropdown button, Combobox, Autocomplete, Section, Accordion and Tree. The approved DejaVu Sans source already used for native symbol glyphs has both outlines. The generated compiled fallback and SD font source now include the pair. Previously generated SD faces fall back to the compiled symbol face, so existing cards can gain the arrows from the renderer update. Generator output includes both mappings. Native build and before/after pixel checks on Controller setup and unrelated components are pending.

Matched native Laser and Printer renders at 1024×600 also show the restored baud and USB identifier fields, and both report zero failed reads or missing assets. Laser PNG SHA-256 `ce18483320cbad587655f6a0b8d80754f703bdf5502c642cb7a3cf293235de65`. Printer PNG SHA-256 `09da6558e082f6749dd7c37dd00dacf15c78e9116427e21ed4551799b6265b50`. The focused packs for this source and the native rebuild for the arrow fix have been dispatched.

### Native draft interaction at 1024×600

In the disconnected CNC Pi replay, tap Controller setup (512,229), the generation selector (500,78), its V2 option (510,333), the connection selector (500,148), and its Network option (510,333). The form shows V2 and Network, removes both Serial-only fields, and displays the Installation ID placeholder. Back (765,571) returns to the existing Connection baseline with restored focus. No settings were saved.

| State | PNG SHA-256 |
| --- | --- |
| Generation picker open | `e67b2f3501b2a0c59771ba493ea214756f7ce7ff5bd04f8776a6a47c36e92fca` |
| Connection picker open | `e2e313de806eef14ac6ba68ac9767a3b8e3933a0a9cb679780e9be33cb57735c` |
| V2 Network draft | `3a26607d7eb4f0748a0f0de1b4edab97749c80f9975f6f57d769c0c8197ba5d0` |
| Connection restored | `fcfd24e5d2062d55e2686626306c71cea644c2931f57d5434d41c443e7ee162a` |

The Serial default pack build receipt `90b4a1ac87874021bd91ecaffe737417` produced all five packs with zero failures. The returned source matched the current shared Controller setup file byte for byte.

An unrelated native baseline reproduces the same missing glyphs in the component lab's Navigation screen. Open `examples/component-lab/navdata.yaml` at 800×480 with Material Dark, then tap the Motion accordion at (406,178). The collapsed row and expanded row both show missing-glyph boxes, and the expanded state reveals “Speed 120 mm/s.” The before hashes are `10ca26818cfe589fbb76a9c280e89a5b16446fb6f58e0ae834da431ac7c8550b` (collapsed) and `11b6533b60c1e5216a376e449cada4a3b0b240f9c75867e7f1b898f20ff445aa` (expanded). Both reported zero failed reads and missing assets. Generated-array comparison against the previous revision confirms that existing character offsets, metrics and bitmap bytes were preserved at all nine font sizes. Both arrow glyphs are appended.

SD font generation passed for all nine sizes in the remote font qualification receipt `be98ca7af4e149908bc4ab8ae4d9fe1f`. Independent parsing of each returned binary verified both arrow code points are in range and map to distinct glyph IDs, 165 and 166. This proves the card files carry the symbols. Runtime selection from old card files and the compiled fallback still need rendered evidence.

The existing SDK font tests now assert that both arrow glyphs have ink in every compiled recovery face. The SD compatibility case compares the generated arrows against the reference decoder and checks that the admitted face has both glyphs on its fallback face. Loading an actual legacy binary is a separate check. The SDK assertions are pending execution. The Linux renderer path uses compiled faces and cannot establish card-loaded fallback on its own.

The native CNC replay at 800×480 opens the repaired Serial form at (400,229). Its initial frame shows both Serial-specific fields and a down scroll cue. Wheel down twelve detents at (400,340) makes the entire endstop and job-pause selectors and the save instruction readable. Save and Back stay fixed in both frames. Initial PNG SHA-256 `838ef1740989f1f70c73c5fcd96063d31e7a370a0180b4dae1084b083ef31619`. Scrolled PNG SHA-256 `a04664cb53c45a31acb3c9e5f6bb3f3cea6d78737d5f8a797f78a5fccd4bee34`. The frames use the pre-arrow renderer and also serve as a baseline for the new glyphs.

Repeating the native V2 Network draft interaction and reopening Controller setup immediately after Back restores the unsaved V1 Serial defaults. The reopened PNG is byte-identical to the initial form (`52c19ca1c819d541289ca453633ba27af1187acce57c3769cd3a160d94c1375a`). The V2 Network draft frame differs as expected. The test started with an empty state directory and did not invoke Save or Connect, so the result verifies cancellation of a screen-local draft.

The CNC native replay also selected both less common controls at 1024×600. Tap (500,417) for Homing and endstop reports and (500,487) for Job pause, choosing the second row at (510,333) in each picker. Both enabled choices remain visible together in the draft. Final PNG SHA-256 `784bbe8161d13a779dc3650a755af7a3cd2a19d13df6bbdb08752ff7de0b8de3`. No setting was saved.

At 800×480 native, the lower Job pause selector remains operable after scrolling. In the CNC fixture, wheel down twelve detents at (400,340), tap the selector (400,374) and choose the enabled option (400,273). Its full caption is readable in the scrolled form (PNG SHA-256 `ba8b76df4e3f60d7a293495df1304746a34610bc82a3b9ae8b2b97b88779f2f8`). Wheel up restores the initial viewport pixels and tapping Back (594,454) returns to Connection. No settings were written.

The repaired Linux renderer (remote build receipt `c4df1e523d3b45888ac5a861cbfdd29b`) renders all four Controller setup carets at 1024×600 in Blueprint Dark. The same build renders the right arrows for Motion, Heating, and disabled Network at 800×480 in the Material Dark Navigation lab. Tapping Motion at (406,178) still reveals “Speed 120 mm/s” and changes its glyph to a down arrow. Heating retains its right arrow. All three repaired captures report zero failed reads and zero missing assets.

| Repaired frame | PNG SHA-256 |
| --- | --- |
| CNC Controller setup, 1024×600 | `887e0fffeb850e6e3bd6e238306d2d7229c61946e0cee851b2049141efd3ed2e` |
| Navigation lab, collapsed | `626e3d5d4cc9a2e120e4c26a62b8ca16ee9a5c8051ae8e8e00b1109ce8c79af4` |
| Navigation lab, Motion expanded | `c5009c479968d5af33ac74b6cd5ad452bc9a48ea68875bdd6e17995f72ae9b10` |

The Navigation lab's separate pagination control still shows missing glyph boxes for its previous and next labels. Its component defaults use U+2039 and U+203A, distinct from the selector and accordion arrows. This remains an open finding.

At 1024×760 in Material Dark, the authored Navigation lab reproduces the same missing boxes in both Pagination and Carousel without clipping their controls. The initial frame shows page 3 of 12 and “Heat the nozzle” (PNG SHA-256 `eda4f473bbe32c80283105a8900a77436965080aaad527a6b57eb7d591065fb6`). Tap Pagination Next at (555,464) and Carousel Next at (998,570). The final frame shows page 4 of 12 and “Load the filament” with both pairs of boxes still visible (PNG SHA-256 `63446c9bc595d6c10708dee8a80c516da43cdd92f5ae11983db3ba8167732dd6`). All frames report zero failed reads and missing assets. These two components share the same U+2039 and U+203A defaults. Breadcrumbs also consumes U+203A in its chevron variant. The authored lab uses the slash variant, so chevrons need a separate fixture check.

To reproduce the third consumer, copy the authored Navigation lab and change only `separator: slash` to `separator: chevron` in the Breadcrumbs instance. With the same Linux renderer, dimensions, and theme, both separators between SD, Projects, and Benchy show missing glyph boxes. Initial PNG SHA-256 `412c20dda4e1010d5de8520311ea657031e294f85e34c09523d5777b788d45a3`. Tapping Projects at (67,400) produces PNG SHA-256 `9090aa28c58031719a6847e023725c4fe5ce9a62caf189154d028a07c2b5a44f`. Both frames have zero failed reads and missing assets. The chevron variant is a test-only fixture.

The combined native renderer and SD font build passed with receipt `614dd852ea03412e9ed14a277d2d5bf2`. Independently parsed all nine returned SD fonts. Each maps U+2039, U+203A, U+25B8 and U+25BE to four distinct in-range glyph IDs. The matched 1024×760 Material Dark Navigation lab renders the Pagination and Carousel arrows. Repeating both Next taps displays page 4 of 12 and “Load the filament” (PNG SHA-256 `c46c987e7e4a08b7b1cd09c3a7b15cf9ac0fb3a12789024b15c6e345eeee77cf`). The Breadcrumbs fixture displays both chevrons (PNG SHA-256 `b176aafb012a8020acc8c77dcb4a7e2548b65dffe23e4a3b1416426f45f17c3f`). Linux captures had zero failed reads and missing assets. The SD binary check verifies glyph presence. ESP32 runtime and legacy SD rendering remain separate.

### Historical compact utility mount

256×144 engine viewport, retained browser preview. The first selector is only partly visible above the scroll cue. Save and Back remain visible in the footer. Exact JPEG SHA-256 `f51f408f28072be7527ca1df7ac6ef42e35c336f4d5c8472300653f0ccf1f644` for marlin. No control was activated.

### Historical compact utility mount

256×144 engine viewport, retained browser preview. The first selector is only partly visible above the scroll cue. Save and Back remain visible in the footer. Exact JPEG SHA-256 `619c1dbfe7d2cc92124225e017943e2deb998ca0328fd9110fdd677faf6bc799` for plotter. No control was activated.

### Historical round utility follow-up

360×360 engine viewport, retained browser preview. The historical select values and second placeholder clip. Save and Back fit above the lower chord. See the current comparisons above. Exact JPEG SHA-256 `8739bc5a19353cfde181fd537b699a90533b02af720b6f314bf3f707a6b9cec2` for marlin. No control was activated.

### Historical Plotter round mount

360×360 browser viewport. The generation and connection controls lose part of their value text in the historical layout. Save and Back fit. Exact JPEG SHA-256 `c2160d393c530f6edcfd07626571bfd2bd1ebd388e741c829183ebb3adcc522b` for plotter. No control was activated.

### Historical Prusa round initial view

360×360 browser viewport. The historical select values clip and the two footer actions fit. Exact JPEG SHA-256 `b90292553e32bb0b380291d08605497ef8f02b8c20c2efdc0c6615d8ea548aeb` for prusa. No control was activated.

### Historical Smoothieware GLCD round initial view

360×360 browser viewport. Both historical select values clip. Save and Back remain visible. Exact JPEG SHA-256 `76145b0d2f0d9fa8d45ef649ae92c6accf351869fed7b50fa4dd142f54f91d81` for smoothie-glcd. No control was activated.

### Historical Universal Small round initial viewport

Browser replay JPEG SHA-256 `4ca044d6ddb28a5c63c8e6cab57523586ccccfaf60913002966361b01b077903` for universal-small. The generation and Serial values meet the lower select edges in this historical capture. The configured axes placeholder is cut off. Save and Back fit. No control was activated.

### Historical Universal Large round initial viewport

Browser replay JPEG SHA-256 `026ea012aed9e22cde6964ea187a0c5d294de9044da1b7fee51f8006a7c56688` for universal-large. The selected generation and Serial text meet the historical select edges. The configured axes placeholder cuts off after “example”. Save and Back fit. No control was activated.

### Historical compact device viewport

Browser replay JPEG SHA-256 `b44bcf63e609689413f910025dc771ccf937e56e9df1f1cc94c9d1a091bcb9e1` for universal-large. The generation label and the top of its select are visible. The value is below the initial scroll edge. Save and Back are visible below it. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `256cc834bb74236fecdbf508d48a6adb0d96f70bfe843e93497470e016e80748` for marlin. Generation, Serial, connection and axis placeholders, the two Disabled selectors, and Save and Back are visible in the historical setup. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `256cc834bb74236fecdbf508d48a6adb0d96f70bfe843e93497470e016e80748` for prusa. Generation, Serial, connection and axis placeholders, the two Disabled selectors, and Save and Back are visible in the historical setup. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `f47b3cdb127eec650afec6764d8747eb7fae6f132b7bddc3c8b7e62059767276` for plotter. Generation, Serial, connection and axis placeholders, the two Disabled selectors, and Save and Back are visible in the historical setup. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `f47b3cdb127eec650afec6764d8747eb7fae6f132b7bddc3c8b7e62059767276` for smoothie-glcd. Generation, Serial, connection and axis placeholders, the two Disabled selectors, and Save and Back are visible in the historical setup. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `deb12ddedd0db028b9baad1c2594876895c0ba4c26f34ebcb9c8cab1397bddc9` for prusa. The title and generation label fit. The select value starts below the initial scroll edge. Save and Back remain visible. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `8e6dfed923b760e9cb28471fa7078a4a50900efed1b740df879389624f75993c` for smoothie-glcd. The title and generation label fit. The select value starts below the initial scroll edge. Save and Back remain visible. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `d1c2d35aa3fa8758b3b68b4b4a69a99c2185c11f6f95ab782f9b60ffe282a954` for universal-small. The title and generation label fit. The select value starts below the initial scroll edge. Save and Back remain visible. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `c0dfc59f560cf5c995a8bad3aea5d336e7c3a44228ad3cd3d370e7d4767795d3` for universal-large. The generation, Serial and two Disabled values, both placeholders and Save and Back are visible. Several historical select values sit close to their lower edge. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `060873d4747bc191728df54a22813b0af41e17c7f458b91b8b135a687f651f62` for universal-small. The generation, Serial and two Disabled values, both placeholders and Save and Back are visible. Several historical select values sit close to their lower edge. No control was activated.

Historical 720p browser replay JPEG SHA-256 `c0dfc59f560cf5c995a8bad3aea5d336e7c3a44228ad3cd3d370e7d4767795d3` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical compact Laser browser replay JPEG SHA-256 `2dacefe71dc5dde43cf77e07f6fe69c880ccbd98fad515fb445289bf2088107a`. Only the first field caption fits above Save and Back. See the current Controller setup repair in this note.

Historical round Laser browser replay JPEG SHA-256 `0d5520d347df0bc9abb3bd8e1f5afe2a15b278c8e9486c12824a5774cb0079ac`. Both selector values are crowded near their lower edges in the historical layout. Save and Back fit.

Historical desktop Laser browser replay JPEG SHA-256 `a3a1a353db0c826404fb028cc91f893faea0e97370f1c1d1466d3c6e6d26c643`. The historical form shows both selectors, the text fields and fixed Save and Back.

Historical compact Lathe browser replay JPEG SHA-256 `4e9c01928c8679527897f49e985e3e979e3ab471579700733bf55968463646ad`. Only the first field caption fits above Save and Back in the historical layout.

Historical round Lathe browser replay JPEG SHA-256 `90b9793f121bc457260374135a9eeaf069dce2ec96fff5ccc7d371e5ce340879`. The historical selector values crowd their lower edges. Fixed Save and Back fit.

Historical compact Printer browser replay JPEG SHA-256 `5087f5f95948db8864f2683e18fa43fec5b5c2d234dd86a4ece972769c09f832`. Only the first field caption fits above Save and Back in the historical layout.

Historical round Printer browser replay JPEG SHA-256 `34d9a740e4a79d193ffacbd82e33662649d89e1c8b2f037b557f29c56943d81b`. The historical title omits setup. Both field selections crowd their lower edges.

Historical desktop Printer browser replay JPEG SHA-256 `5353bdebfab18adc449d661831621a657356225bf1956b9ad0f23e8dc42be423`. Selectors, text inputs and fixed Save and Back fit.

Historical compact Universal browser replay JPEG SHA-256 `83ee320cc090faa2c8c6bdfb17fb3582419ad65027238bb993acd1fb1ee0955a`. Only the first Controller setup field caption fits above Save and Back.

Historical round Universal browser replay JPEG SHA-256 `dce8ffd6d05022519eb8d0376fa0b7d0fafb292cd5c7eef28a543bae64830e10`. Controller fields are legible; subsequent inputs continue below the fold above fixed Save and Back.

Historical desktop Universal browser replay JPEG SHA-256 `5353bdebfab18adc449d661831621a657356225bf1956b9ad0f23e8dc42be423`. Controller fields and fixed Save and Back fit.

## Firmware identity and unsupported hosts

CNC, Laser and Printer Connection now report “Controller firmware not verified” when the Pi host has yet to provide an identity status. Direct entry to the shared Controller setup on other hosts shows “Requires Raspberry Pi.” and Back with no controller settings. The engine replay passed 360 identity observations across the four screens, nine states, five geometries and both capability settings. Five separate fallback checks verified that Back was fully visible and restored entry focus without writing settings or sending a machine request.

Chromium opened the current fallback from a local fixture package at 256×144, 360×360 round and 800×480. All three showed the Raspberry Pi requirement without Save and returned focus to the launcher.

The remote screen compiler passed all five command-line tests and generated 20 verified replacement packs for the four screens at Adaptive, 360×360 round, 172×640, 600×450 and 800×480. Dispatcher cleanup passed (ni-build receipt `26d8f4b6749746b495ad68e18a74e3e1`).

An isolated authoring run produced the same parsed Connection documents for all three families. The checked-in versions retain their existing YAML line folding. All 20 returned pack headers match the exact checked-in YAML source digests.

CNC, Laser and Printer are the supported Raspberry Pi daily-operation interfaces listed in the [Pi operator plan](../../../plan/2026-11-24-raspberry-pi-daily-machine-operation.md). The Pi image builder checks these three packaged Connection files against the authored sources. The other catalogue Connection routes retain their host connection guidance.
