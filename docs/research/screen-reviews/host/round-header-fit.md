# Round title fit pilot

On the rebuilt qualification browser, the standard CNC header has a fixed 34 px height and a one-line section title. At true round 360×360, the top chord and the leading icon leave 137.1875 px for that title. The browser painted ellipses in four of five tested headings. The same headings fit at 256×144 and 1280×720.

The pilot used the [scroll indicator qualification build](shared-scroll-indicator.md#browser-before-and-after), with the disconnected CNC package and default theme. It served disposable copies of five canonical YAML files while retaining the original browser code. Change only the standard 34 px title row to automatic height with a 34 px minimum, and the title to automatic height and two lines. Compact and micro definitions are unchanged. Section typography let three more headings fit, but Observed machine state still truncated. A second trial used the existing 16 px button typography and fit all five round headings. It kept Back and Stop bounds identical across all 15 frame pairs. The two-line titles use about 40 px. This moves the content below them down by 6 px and leaves less of Open relevant controls visible on initial round Machining Finish. The typography change also affects the standard landscape header in this candidate.

| Route | Round before | Round pilot | Before PNG SHA-256 | Pilot PNG SHA-256 |
| --- | --- | --- | --- | --- |
| machining-finish | Machining... | Machining / finished | `2a296b404c32222836e76c10d337d86018d348833d1476956e25ac0e7588a9a8` | `504f469c5e879854992ef2fb0f9a673c51d6aa8efaaef1894519b30a2a678d78` |
| network-review | Network... | Network review | `8bfd7ca0882e1c18da07d9a0a7ee8f17b2a30a023045bd3c4b258f25e9792c4a` | `3cdaf75a171448bb86a5e049c2aa9e942ce80174ba4b9a21505786af687e3ebc` |
| observation-center | Observed... | Observed / machine state | `a61fc400cbbdb77d39925f1d643cba156f989842cbcd8f2f296e94149a5b651a` | `43cd76c19a4e4d93a81fae74a407ae3cfe35c8f63f187c227202235eafc92ef4` |
| mill-reference | Mill... | Mill Reference | `0e66ee911d3b89078fbbc6e913424c741e98511b8db06f226354af68fad3ed54` | `148bd65a3346be1e55cce80b8d054d9769e4090bd2de43c584f7c1e6edf6b1ed` |
| live-inputs | Live inputs | Live inputs | `ae7b55ea773c294e211fec892746f1750a2bca2d27f4a83bff0a7a1cc1403db4` | `d0ef434bfa40ebbee85bcc1bb67e32e081f96d2af9d8a22d9d4337524797fd77` |

Pilot only. The shared author still needs a production change. Before regeneration, compare longer and parameterized titles, compact-family variants, other themes and size boundaries. Avoid copying full screen trees for every geometry without measuring asset size and embedded decode costs.

## Shared generator repair

The standard title row now uses the two-line measured layout from the pilot. Regeneration updated 2,025 header definitions across 1,318 YAML files. A parsed comparison limited each change to header height, title height, text role and maximum lines. It preserved existing non-header content in three connection files that already differed from a clean generator run. Compact and micro definitions, alias files, action bindings and conditions were verified structurally. The decoder accepted 1,320 changed YAML files, including the other repairs in the same working tree.

Repeating the five-route, three-size browser replay directly against the regenerated CNC YAML produced complete titles and identical footer bounds in all 15 comparisons. The 256×144 title text and title bounds also matched their baselines. The standard desktop title uses the new 16 px role. Representative 360×360 hashes from the regenerated files are recorded below.

| Route | Production round PNG SHA-256 |
| --- | --- |
| Machining Finish | `19f6cee6e91af0e4e41012a2b19eb663564ac9a546f3f8bbbc31a20796e225df` |
| Network Review | `cac46f0c7b486c0382c026fa2ebb570d68cdc886249829ddb005ddc53c58f0c5` |
| Observation Center | `43cd76c19a4e4d93a81fae74a407ae3cfe35c8f63f187c227202235eafc92ef4` |
| Mill Reference | `d43450ba649d00e1dc88c461964576c7a22172d84b693014a026a8d4e5af00b0` |
| Live Inputs | `6986b9b83527a6862d354f74063c02407b8bc5dee25627cc3abb7c16ef49375b` |

The screen compiler reported 10,150 packs across five target modes with zero failures. The worker checked every output file size against its compiler result (build receipt `8514a4e169014110ac0c1f615abe4a14`). Further visual checks for long and parameterized headings, themes, neighboring widths and physical panels remain open.

## Current narrow-round title follow-up

Chromium replayed ten current interface routes at 160 px round, 360 px round and 172×640 portrait. Every source digest matched the checkout. At 160 px nine headings were shortened by the renderer. The narrow round chord and the icon together reduced the measured title widths to roughly 41–46 px in the affected examples. The portrait captures showed all ten headings. At 360 px Mill Reference shortened, and the text range on Network review and Live inputs extended beyond its reported clip. Those three need a paint comparison before deciding whether their fixes can share the 160 px treatment.

A disposable 160 px render removed only the decorative header icon for the ten cases. Five headings then fit, compared with one in the original frames. The remaining five still shortened or broke inside a word. Observation center, for example, went from 41.61 px to 66.70 px of title width, yet still painted “Observed machin…”. Removing the icon alone is insufficient. Verify distinct compact headings with the full-size title retained, then check body and footer space before changing the shared author.

Combining shorter candidate headings with the icon removal produced eight complete headings in the first ten disposable frames. Two still split within a word. A retry painted the two shorter candidates in full, with no reported clip. The coordinate guide covers both machine reference and work datum, so the “Work origins” candidate is too narrow despite fitting. Validate wording that represents both concepts before promoting it. The next implementation step is to apply the treatment at the shared author for the affected narrow-round roots, then compare the footer, initial body and route behavior against the original. The disposable candidates made no production source change.

The shared interface author now adds 117 narrow-round variants across 99 documents, covering the nine affected routes in eleven bundled families. Each variant copies the existing compact body, footer, node identities and availability condition. The heading drops its decorative icon. The coordinate guide uses “Axes & datum”. The recovery heading uses “Not available” because the initial generated pilot split “Unavailable” across two lines. Live inputs retains its original layout because its heading fit in the 160 px pilot.

Parsed regeneration verified that the two visibility states still use their original body and footer. Only round displays from 160 through 240 px select the new variants. The compact and 360 px round catalogue rows retain their existing images because neither viewport can select them, and all 99 changed source digests have been refreshed. All 495 packs matched the source, header and payload digests across five targets (build receipt `81bad57b0dd24abea3db3d3de75a5c67`). The narrow-round Chromium sweep checks each generated route and footer separately.

Chromium verified all 198 generated cases at 160 and 240 px in Exact chord across the eleven bundled interfaces. All 114 available headings and 84 “Not available” headings painted in full. Back and Stop were fully visible in every frame. Each result matched its generated source digest and the current WebAssembly engine. The catalogue resolver found zero stale source digests across 2,569 named compact and round cases. Other round layout modes and the separate 360 px paint findings remain open.

## Standard round paint follow-up

Inspection of the three exact 360 px Chromium images distinguished title text overflow from painted glyph loss. Network review and Live inputs show both words in full. Mill Reference actually ends at “Mill Refere…”. Removing only its header icon did not remove the text-range finding. Applying the existing compact title role in the disposable CNC candidate painted the complete heading with the icon and footer in place. The shared author now uses that role for Mill Reference on noncompact layouts. Parsed regeneration across eleven families matched the prior sources apart from title-role changes in ten documents. The already-compact family produced identical source.

The alternate-round geometry pilot checked four small-round routes across Safe square, Corner floats ×1, and Fractal floats ×2 through ×4, at 160 px. All 20 headings and their Back and Stop controls were fully visible. Current source digests matched each case. The broader alternate-layout sweep reuses those 20 cases and checks the remaining 970 combinations at 160 and 240 px.

The Mill Reference qualification returned 55 verified packs across all five targets (build receipt `4e90c6ee3a374deaa29c5b977d5e2826`). The 22 compact and standard-round catalogue images matched their current source and artifact digests. Inspection of the unscaled 360 px title crops showed four complete Mill Reference headings and seven complete Unavailable headings. Ten standard-round image hashes changed. The compact images and the already-compact family retained their hashes. The catalogue resolver again matched all 2,569 cases across 2,091 source documents.

The wider alternate-mode run exposed a distinct 240 px Corner floats ×1 failure in the Universal interface. Machining finished, Network review and Observation center shortened while Back and Stop remained visible. The same routes passed the smaller 160 px tests. The engine starts the header 10% of the radius below the outer edge, plus the authored top padding. Corner floats ×1 rounds the available half-chord down in steps of one quarter of the radius. At 240 px the 3 px padding leaves the header just below the next width step. A slightly larger top inset is under test to move the header into the wider step without spending unnecessary vertical space.

A disposable Chromium replay increased only the top padding from 3 to 5 px in the affected compact round variants. All six Universal cases painted complete headings and both footer controls across the three affected routes at 160 and 240 px in Corner floats ×1. The source remains unchanged while the broader baseline replay reads it. Qualification of the inset must cover the other round modes and verify that the final body and footer remain usable.

The pilot also checked the same three routes at both diameters in Exact chord, Safe square, Corner floats ×1 and Fractal floats ×2 through ×4. All 36 cases passed the heading and footer checks. This supports applying the inset to the affected authored variants and replaying them from generated source.

The completed baseline checked 970 combinations after reusing the 20 pilot cases. Its 88 findings were all at 240 px in Corner floats ×1. The shared author now sets 5 px top padding on the 117 affected narrow-round roots and retains 3 px on the other edges. Parsed comparison before writing verified the expected padding change across all 99 changed documents, along with source size limits. A new Chromium replay covers all six modes at both diameters against the regenerated source. The five-target pack qualification is also running.

Unscaled inspection of the Network review frames revealed that the earlier footer checks tested the control rectangles only. At 160 and 240 px in Corner floats ×1 the browser wrapped Back and Stop inside their buttons, clipping glyphs even though the buttons fit. The earlier checks therefore establish footer placement only. The footer qualification now checks the single painted text line against the clip rectangle as well. A separate intermediate-diameter replay passed all 15 heading checks in Corner floats ×1. The refreshed catalogue audit matched every updated title source and identified eight stale Home records outside this change.

The footer candidate used 5 px bottom padding to widen the 240 px footer chord and explicit centered single-line captions to use the available width at 160 px. Chromium verified all 36 heading and footer combinations for the three affected Universal routes at the two diameters and across all six round modes. Unscaled inspection confirmed that both buttons paint their complete labels at both sizes in the affected mode.

The staged author generated all 99 changed documents. Their 117 narrow-round variants share one footer definition after removing node identifiers. Parsed comparison preserved the original actions, accessible labels and body. The first pack submission failed the transport snapshot hash check before compilation. A retry built the immutable staged sources on the remote dispatcher and verified all 495 pack source, header and payload digests across five targets (build receipt `12dcf9f93a07404a986688587eddc79e`). The full paint replay uses the same staged source bytes.

The capability-off replay passed 216 Chromium cases across the eighteen gated variants, both diameters and all six round modes. Each case matched its staged source and current shared engine. All displayed “Not available” and painted Back and Stop as fully visible single lines. This is separate from the replay with capabilities available.

A fresh Linux-native renderer built through the remote dispatcher (build receipt `cb35b904a0f7485d8a5a4c05a5f7fb27`) confirmed the staged headings and footer labels in six disconnected Exact chord frames. The 160 and 240 px frames for Network review, Observation center and the unavailable Machining finished route each loaded with zero failed reads or missing assets. Unscaled inspection showed the complete title and both button labels in every frame. This pilot covers headless native output. Physical panel paint and alternate native round modes remain open.

The same native renderer opened all 99 affected documents at 160 and 240 px in Exact chord, with zero failed reads or missing assets across 198 frames. Every source and image digest matched. The footer crops contained nine distinct pixel patterns. Unscaled inspection showed complete Back and Stop labels in every pattern, covering the four bundled themes at both sizes. This matrix used disconnected controller state.

The title-only checkout passed all 1,188 Chromium heading and control-rectangle checks before promotion. Its source-identical follow-up changed the bottom inset to 5 px and explicitly centered Back and Stop as single-line labels. Promotion regenerated all 99 screens from the shared author and byte-compared every document with the staged sources used for the pack and native checks.

The final Chromium sweep passed all 1,188 heading and footer checks across the 99 sources, both diameters and all six modes with capabilities available. Every source matched the promoted checkout and the check verified actual button text, a single painted line and its containment within the button clip. The four bundled theme files and all eleven package themes have identical metrics for the two affected text roles.

## Software Stop touch journey

A 160 px disconnected Linux-native touch replay opened Software Stop with the footer control on Network review. Tapping Back on the destination restored Network review without rereading it. The Software Stop heading itself clipped on that journey. The shared author now applies the narrow-round root treatment to Software Stop across all eleven interface families. The generated roots are identical across families and retain the original status, advisory, alarm link, Back and Stop actions, and accessible names. No Stop command was sent in the replay.

The Universal pilot passed 12 Chromium heading and footer checks across both sizes and all six modes. The disconnected Linux-native pilot verifies the full heading, Back and disabled Stop in Exact chord at both diameters. At 160 px the physical emergency stop advisory is in the scrolling body. The browser follow-up covers the four bundled themes with a connected fixture reporting Stop capability, a connected fixture without it, and a disconnected fixture.

The shared Software Stop root passed all 144 Chromium cases across the four themes, two sizes, six modes and three fixture states. All 48 capability-present cases enabled Stop, and all 96 capability-absent and disconnected cases disabled it. All 55 five-target packs matched the source and artifact digests (build receipt `220d7c60555449459bc38fedc7e464fe`). The native Exact chord touch follow-up passed 22 Network review → Software Stop → Back journeys across the eleven interfaces and both diameters. Each restored the caller without rereading it, with changes confined to the footer and scroll indicator. No Stop command was sent.

Four simulated wheel steps on the 160 px native frame exposed the full emergency stop advisory and Inspect alarms link. The initial viewport showed only the connection status. A disposable candidate puts the shorter instruction “Danger? Use physical E-stop.” first, retains verification instructions further down and shortens the connection readback to leave more room. The candidate must preserve the initial warning in all round modes and keep command availability and outcomes intact.

The promoted Software Stop root displays the physical emergency stop guidance first. The eleven root definitions match exactly. All 144 current-source Chromium cases across four themes, two sizes, six modes and three fixture states showed the full guidance, heading, Back and Stop. Stop was enabled in 48 capability-present cases and disabled in the other 96. Unscaled inspection confirmed the guidance in all eight disconnected native theme and size combinations. The final source also passed 22 native touch-and-return journeys, and all 55 rebuilt packs matched the checkout (build receipt `65922a00ee4548499ad1a8385feaae99`).

## Work offsets

The 30-frame alternate-mode CNC pilot found six caption issues. Back and Stop each wrapped inside their buttons at 160 px in Corner floats ×1 in all three coordinate fixtures. The coordinate readback fit in every frame. Work offsets now shares the existing Machine SD treatment for centered unwrapped footer captions. Parsed regeneration changed only those caption fields in the eleven Work offsets roots and left all eleven Machine SD documents byte-identical. The corrected pilot passed all 30 cases. All 55 five-target Work offsets packs matched the checkout (build receipt `692000c8daac4ed6a064225ee352dff7`). The updated source digest records retain the named compact and standard-round images because neither viewport can select the changed root.

The final Work offsets browser replay passed all 396 cases across eleven interface families, two diameters, six round modes and three coordinate states. It checked the current source, footer label paint and coordinate readback. A separate 600-case Chromium selector replay verified each of the 150 declarations outside named presets at the inclusive 160 and 240 px boundaries and immediately outside them at 159 and 241 px.

## Machine SD

The later Fractal-depth replay passed 264 Chromium cases. Combined with the Exact chord, Safe square and Corner floats ×1 replay, all 528 distinct cases match the current Jobs sources and shared engine across eleven families, two diameters, six modes and four simulated states. The checks exercised rotary focus and selected-path visibility.

## Named-preset Work offsets initial frames

Keep the connected-idle initial views reviewed for Laser and Universal Small at 256×144 and 360×360 round. All four PNGs and both authored sources matched the current catalogue. The heading names the coordinate system, and the unknown reading remains visible above the unavailable selectors. Back and Stop remain fixed. Laser’s 360 px view shows a cut-off second row at the scroll boundary, while Universal Small fits both rows and Set G54 origin at both reviewed sizes. This disposition covers the inspected initial pixels.
