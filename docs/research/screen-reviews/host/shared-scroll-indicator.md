# Shared scroll indicator

The animated scroll marker covers visible rows in the printer demo and on unrelated CNC routes, including [Live Inputs](../cnc/live-inputs.md) and [Machining Finish](../cnc/machining-finish.md). The printer demo [Prepare replay](../demo/prepare.md#shared-scroll-indicator-interaction-baseline) establishes the initial overlap, the overlap after scrolling and the existing focus order. [Existing browser captures](../cnc/browser-capture-matrix.md) provide comparison frames for compact, round and landscape CNC views.

## Source trace

- `native/core/src/layout.cpp` derives hidden sides from the padded inner viewport, content extent and clamped offset. It clips scrolling flow children to that viewport. Absolutely positioned children use their parent's bounds and stay fixed.
- `native/core/src/decorations.cpp` centers a 28 px pill on the full clipped edge of the owner. The 10 px pill moves within a 14 px strip toward the edge. The strip is independent of the inner viewport and can overlap a child's painted area even when the owner has padding.
- Live layout and retained scene drawing both call the same decoration builder. Hosts paint the emitted canvas. A browser style change would leave the other hosts affected.
- The indicators also represent list items outside a window. Windowed lists and scroll containers can report the same side. Preserve the union of the two sources where both apply.

## Candidate and acceptance checks

Use a compact edge marker in space reserved by shared engine layout. Base overflow detection on the original viewport so the marker cannot create its own overflow. Reserve both ends of each overflowing axis for as long as it overflows so layout and focus do not shift as the opposite marker comes into view. Keep the scroll metrics, final offset, child clip and marker positions tied to the same scroll viewport. Resolve which visible edges can contain the marker after ancestor clipping and round placement. Windowed lists need explicit coverage because they can have hidden entries without geometric overflow.

- At 256×144 in printer Prepare, replay the existing four Down presses. Initial content, both edge markers after scrolling, and the fixed Back and Home controls must remain distinguishable. Focus must follow the recorded order and its target must reveal fully when it fits.
- Compare unrelated CNC Live Inputs and Machining Finish at 256×144 and true round 360×360. Check focus, partial rows, and the final scroll position. Use a non-overflowing landscape capture as a control for geometry changes.
- Exercise horizontal-only, two-axis, nested and windowed cases. Verify full travel, clipped parents, unchanged pointer hit testing, and remaining geometry on very small scrollports. For fixed siblings, verify their bounds and interaction at both ends.
- Run the existing controls-indicator and focus-reveal tests with the native/Wasm parity suite, then inspect native and browser before/after frames. Update section 5 of the controls-and-indicators contract with the resulting geometry.

## Automated baseline

Run `bun test packages/core/src/test/086-controls-indicators.test.ts` against the existing generated engine. The added regression checks that no visible row clip intersects a marker clip at the start, middle and end of vertical scroll travel. The baseline produced 30 passes and one expected failure. The bottom marker intersects row `y` in the initial frame.

For windowed lists, include the rendered items in the visual acceptance check. Native emits rows within the list primitive in `firmware/components/sc_platform/display/render.cpp`. The browser builds options within the list element in `packages/browser-platform/src/render/scene_renderer.ts`. The child-row clip assertion for scroll containers does not cover either host's list painting.

The engine source now reserves 6 px at both ends of affected axes and clips scrolling children to the reduced window. Marker geometry and animation assertions have been updated for the smaller pill. This candidate has passed the scoped diff check. The WebAssembly build initially failed before compiling because the worker lacked Emscripten (receipt `b95790a5375849acbceed305193d0246`). Restoring the repository’s pinned Emscripten 7.0.0 in task scratch allowed the build to pass (receipt `aa0be89d34c844eb983a24d57cf22392`). The returned module and source hash match the receipt and live source. The controls and focus-reveal suites passed all 40 tests against the rebuilt module. These tests cover vertical marker overlap, horizontal placement, windowed list selection, and focus wrap back to the first fully visible row. Native and browser before/after scene comparisons and native/Wasm parity are pending.

## Native Prepare replay after the change

The Linux headless renderer rebuilt successfully (receipt `7bdd61191b6a43b88197bff7e0a53150`). Its executable matched the receipt. Repeat the [Prepare baseline](../demo/prepare.md#shared-scroll-indicator-interaction-baseline) with the rebuilt renderer and an existing empty output directory. All five frames had zero failed reads and missing assets. In the inspected initial frame the partially visible Temperature row stops above the bottom marker. In the inspected Move axes frame the full focused row is clear between the two markers and the Back and Home footer remains visible.

| State | Rebuilt PNG SHA-256 |
| --- | --- |
| Initial | `4ba8530c7fd0f1dd81a9fe606577efaf834fc000f13a9cf7e2df2218ec9fd967` |
| Temperature focused | `a9341261c754385d54ecd995575ab8f91b0b881619509048c9d7a2155b41496d` |
| Move axes focused | `b2ab58e22859ce6a6f732a1ce8c7e6dbe92ccbf747682416a0d0b81863a0e4af` |
| Home axes focused | `c4f912652d1bf086758c4136688c476e5f36fab7034f35fde4fa06853bbb7e65` |

Unrelated route replay, round browser scenes, full parity, and physical panel acceptance remain open.

## Unrelated CNC routes in the native renderer

Use the old and rebuilt Linux native renderers with `frame_dump --run examples/interface-sets/cnc ROUTE.yaml OUT WIDTH HEIGHT --theme themes/blueprint-dark.yaml`. At 256×144 add `--wheel 120,90,-2 --wheel 120,90,-10`. The controller stayed disconnected. Twelve runs returned 20 readable frames with no failed reads or missing assets.

At 256×144 the markers sit outside the visible content. Live Inputs still shows unknown Probe and Door and ends with Refresh observations above the fixed footer. Machining Finish still reaches Open relevant controls. The initial 600×450 and 1280×720 frame pairs match byte for byte for both routes. The native body-card headings at 600×450 remain vertically clipped in both versions.

| Route | Size and state | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- | --- |
| live-inputs | 256×144 initial | `6d3453c817add11e5f5e56f0241ffdaab372bd996f172c2bbba864812488018f` | `295bafb13d3f67be75c5b46158aa7c986788409a4e9afc5bcac5675aa5d156f9` |
| live-inputs | 256×144 scrolled | `c68bf83c352bcc0ad9aa8724256ab727b423e684fbb2f7a96f40ff1d011e58b4` | `8e548924250d374e3936e912888535deb1b4ff2fca51d0de9d429190e1a7a384` |
| live-inputs | 256×144 end | `ebe40025265b7262c0cdf344066a8a71a910cc583194d01f79e537efa4e0aaad` | `d636bc307b840314ed4f36e919f8284bcb6a43d9e08991325c54fe216630f69b` |
| live-inputs | 600×450 initial | `2744f096f67a60728552cc9df28049a9afba5abad26c0767dbcd976dd6467efe` | `2744f096f67a60728552cc9df28049a9afba5abad26c0767dbcd976dd6467efe` |
| live-inputs | 1280×720 initial | `b9dc87338d2b1c45ebe269c8d37a88f21b28be72316d0cddaf295b2ba3a6345a` | `b9dc87338d2b1c45ebe269c8d37a88f21b28be72316d0cddaf295b2ba3a6345a` |
| machining-finish | 256×144 initial | `9bd6503e4285de280efeeeed1332aaf2e2d70f5c4dd65bbb2b004d77f84ce1e9` | `9c456110363c7a61d72abc3fa927893bd929b787294b447c83845d4967f709f0` |
| machining-finish | 256×144 scrolled | `a5664edb46012c955d896d8be699e84a758086ded5085d7b2482ab5f9a1ee292` | `fc54558535d17ec361c2deeee8dd2ed9ce368b07818e8425601d3209118aac9c` |
| machining-finish | 256×144 end | `283350130ec51b2130e6de6b97556d9c726c33d47e930e3a34c9269a7f2abdd9` | `2efe9d8253a052b62091211c905dd3905053f86ffd6f27914beb3925d5ba7b47` |
| machining-finish | 600×450 initial | `a295317c2d27342234878db6f545d87fbe6a5ac10103c9213a3b7c6c3298a8d2` | `a295317c2d27342234878db6f545d87fbe6a5ac10103c9213a3b7c6c3298a8d2` |
| machining-finish | 1280×720 initial | `5cc76ba7737daffe07a615633a8eab4741154ffa83f60f2fc5c79b24a013fa07` | `5cc76ba7737daffe07a615633a8eab4741154ffa83f60f2fc5c79b24a013fa07` |

## Browser before and after

Use the isolated browser qualification harness and bundled CNC family with no live controller. The baseline is the graph-history build (`ca6feac0158f44b5be017e264010293d`). The browser rebuilt from the candidate with zero build and browser exit codes (`c9ba73d59b204e04811b52e8f43fbb1d`). Navigate to each route using the harness bridge, select 144p, ESP round, or 720p, and capture the scene at rest. On both small sizes, wheel down 80 px and then 1200 px from the scene center to capture subsequent states. After fonts and two animation frames, compare the rendered text, button, value and icon clips against each marker clip. The replay records 14 matched frame pairs. All 12 baseline small frames show intersections. All 14 candidate frames show zero intersections, with matching marker counts. The inspected round Machining Finish frame leaves part of Open relevant controls below the fold, so its label needs scrolling sooner. Its title truncation is unchanged.

| Route | Preset | State | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- | --- | --- |
| live-inputs | 144p | initial | `ae75aa9d386039fb997d136383f9da94734911ed0a9963b58c1c322ae9ac2546` | `f61861460b02661f808720ac99aaab4c879fc81d4465dbb9a3562989e7088949` |
| live-inputs | 144p | scrolled | `4a06d7cff9917d56689888b98ce36d77af9bd206ee0c54c0539b87a45175e038` | `de14bc015da33bfb955ddb536c666e17bb0340cd20996c5d2e1d8e4f0387b272` |
| live-inputs | 144p | end | `ea5c3f95307d7099b9c9f0eb2cc499c02926bcc30adee1749c32f24a1cb86a69` | `530ef75edc1a49bf785c246cf042d006f442b7ba8104b3afdaf3e1a2b3112d79` |
| machining-finish | 144p | initial | `c558745e2ab9d2617a1ce9989792cbf1307ee8d6c63731f13fde738e15aa683c` | `551a27af753569cdcd41bb888b2c79e9af7484a17987f7edc286773da6557707` |
| machining-finish | 144p | scrolled | `b9fd5bfc6241f37e0ddedc77b4e0f6e985508aeb4a8bddf838949d370f4877ab` | `0806e7a3bf3f055986ae658d9b86b7563cdc26e14760304025ea66e914e4eb3b` |
| machining-finish | 144p | end | `b1e0477d55a4fb1765ba70598c17694f8a6671ccf9ba7df0bd4c16af0deb277c` | `d40c17066bd12c738abab9fd2d5eac39cf2e11fb1705256df851fe92078bbaf7` |
| live-inputs | esp-round | initial | `5b6d603efa51e48a0df090e3ab80b5f6c5fbbd30429cfb4bf190a0119664b9bd` | `e1a86e2f59d7053a6eb7563e091e30265602978f57841558e9128eefcb8e5764` |
| live-inputs | esp-round | scrolled | `932b01ce8d44d20174f2c7fbba9359a654abfd86efea44f217cb46d4260a5800` | `7eabbf2391e0a8f772112c644a7d75691e65c6227935d73baa45f6cdff1088bd` |
| live-inputs | esp-round | end | `e48e723b9cab9ba66fff176846089c75a9f07814422d27aaba73cc11f890bcb7` | `8eb60cf35928f20811a00c465b2be69f274efbb7525b51da63b6ebef7863b6d7` |
| machining-finish | esp-round | initial | `3f3393cd0c419b939d384f0065e51b80eb7cdb710baec79dc03bd9606a8154f2` | `2a296b404c32222836e76c10d337d86018d348833d1476956e25ac0e7588a9a8` |
| machining-finish | esp-round | scrolled | `b80fa364e15085bc023db21b52406fe037d041998bceeb902a401a33987b4bbc` | `87331bbf712d02c445cdd78a4b38c0335a9142513146ab2ee14913b892614d5b` |
| machining-finish | esp-round | end | `43242ec102c52a82e170ef980a9c39b1c66839bd00f975c2bac76198b420cfdd` | `c0cddf2adea08e1c03cebc2b4182e3d7adf7ffd6e940bf62704fd915248e1741` |
| live-inputs | 720p | initial | `e3d78d4ae521b4f4fd2371367ccc5c540641f43f015fafd8b4f2c810986e0345` | `e3d78d4ae521b4f4fd2371367ccc5c540641f43f015fafd8b4f2c810986e0345` |
| machining-finish | 720p | initial | `be328446ea44dc0fd0c6944686ca41940cb7c9a85c2853635ebd7dded7eda1ea` | `be328446ea44dc0fd0c6944686ca41940cb7c9a85c2853635ebd7dded7eda1ea` |

## Native capture typography follow-up

The 600×450 body-card headings reproduced in two CNC routes have auto height in their authored definitions. The headless Linux `--run` path set the runtime theme without registering it with the renderer until the first frame reached presentation. The renderer therefore measured the first layout with fallback typography, then painted the frame with the real theme. The installed-interface startup path already registers typography before the first theme event. The direct capture path now uses the same registration before runtime creation. A rebuilt before/after replay is required to determine which native heading findings came from the capture path. The separate browser round header uses a one-line authored title at the narrow top chord.

The restored first-frame theme registration passed the current Linux build (receipt `ccb218aaaf574f3fa7e63dab9783417a`). Comparing the two native binaries with the same current YAML and Blueprint Dark at 600×450 confirmed the body headings now have their full glyph height. All four frames had zero failed reads and missing assets.

| Route | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| Live Inputs | `fa46de71168d37c7d6165fb5b719aeaafe179048e3b812b1e94e4cb914c79ec5` | `f4b9f24bc4087ba0931bef69b8791c053f479edb4ff7767d2405ad21f7233543` |
| Machining Finish | `4bfc69beb2a72483895e11a327001bbda7bc9b536b256929aa91c2d46e4252bb` | `e6a197d8128bc821ccae77a930834bda190b7a20e4aa042352c971a1d1001c77` |

## Full qualification follow-up

The first native/WebAssembly qualification run reported 1,581 passing WebAssembly tests and two failures, 19 mismatched native component snapshots, one native focus geometry assertion, and a generated contract check with missing snapshot inputs (receipt `7d310ee4d8224a378641a5b2386232ec`). The fixture failures reflected the old marker position and window size. Regenerated the 19 fixtures from their existing inputs and verified that events and expected non-frame effects match. The native focus assertions now use the observed new coordinates and still require full visibility for the focused entries. The resized wrapped-scroll test expects the new viewport offsets and still verifies the offset resets when the viewport fits the content.

Gesture Help had a real size regression. Its visible list collapsed to 96 px after two 6 px gutters. Increased the authored height by 4 px so it keeps a 100 px list. The unchanged round layout test confirms the list, caption, diagram and Close do not overlap. The focused wrap and Gesture Help suites passed all 19 tests. The retry includes the generated plugin and SDK contract paths missing from the first snapshot. Its full result remains pending.

The second full qualification run passed every native suite and all 1,583 browser-engine tests, including the cross-language trace. The generated-contract check failed because the dispatcher input list omitted the C SDK header. The qualification receipt is `d52bd0323ecf404d9c90082e52918e16`. A new full run includes the C, Rust and AssemblyScript SDK inputs.

The full qualification with all SDK inputs passed. The dispatcher returned exit 0 and a verified native conformance artifact (receipt `5e256bd7e8ec4fd89a31a97142b37324`). Its logs confirm native conformance, allocation checks, generated contracts, all 1,583 browser-engine tests, and the cross-language trace. This qualifies the scroll gutter snapshot. The later [explicit focus fix](focus-after-wheel.md) has a separate rebuild and replay.
