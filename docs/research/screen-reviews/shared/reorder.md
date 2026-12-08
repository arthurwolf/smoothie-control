# Shared Reorder entries

The current narrow-panel repair uses Up and Down with the accessible names Move up and Move down. All four action targets are 44 pixels high. Save and Cancel stay in the fixed footer, with both labels fitting on the 172×640 long bar. Chromium captured the canonical empty route at all 20 named display presets, with no clipping or shortening of initially visible action captions.

The shared engine replayed 40 populated journeys across the same twenty presets using the current source, SHA-256 `883faca64a86af9c21db5dee70ddab729bc305209f23a543de627bfef58cc629`. Each journey picked the second entry and moved it first. Cancel returned to the origin and restored focus without writing an edit. Reopening showed the original order. Save returned with the same focus and emitted exactly one edit with the new order. No machine or plugin request was issued.

The production browser fixture passed 50 checks in desktop, 390 px mobile, round and compact views in Light and Material. It used real panel pointer selection where the row fit and simulated two-button navigation in the compact layout. Save changed the authoritative YAML order, preserved the adjacent comment and survived reload. Reopening and cancelling preserved the exact saved bytes. The captured round and compact states show all four action labels. At 256×144, focusing the Up button scrolls the entries above the body viewport, so the reordered rows are temporarily out of view. Board packs, immediate position feedback at that height and native rendering of this revision remain open.

A separate replay clicked the rendered Up, Save and Cancel controls directly. Desktop and mobile both completed in Light and Material. Chromium closed during the first round attempt. A fresh round instance passed both themes and all 12 assertions, including the saved and cancelled source readbacks. The compact view passed all 14 assertions in both themes with simulated row selection followed by direct pointer clicks on the rendered buttons.

The compact feedback repair places the selected position above the fixed footer. The shared engine updates the index when the operator selects or moves an entry. The previous binary reproduced the missing status. With the new engine, 40 populated journeys passed across all twenty presets, including visible position text and its status role after selection and movement. All twenty empty first frames also passed with the readout hidden. The regenerated engine and capture bundle match the current C++ source in ni-build receipt `00a5a9ad50dc44bc81f42935c10d7528`, with 38 tests passed.

The separate production browser build and five current screen packs passed in receipt `7ef44e5b1dbc44dabc82efad7c63299f`, including all 19 gesture tests and five compiler tests. Chromium then passed 16 compact checks in Light and Material. At 256×144, selecting the second of three entries changed the live status to Position 2 of 3. Clicking Up returned it to Position 1 of 3 in the fully visible footer. Save persisted the new order across reload and Cancel preserved the saved bytes. The Material capture SHA-256 is `e6f7aee342bb5d55210a5818a466c99313394b297b6059560434f6102dc8ac97`. Full native parity and physical rendering remain open.

Historical initial browser replay of `shared/gestures-v1/reorder.yaml` through the CNC mount. The [capture matrix](../cnc/browser-capture-matrix-2.md) records the initial default-theme scenes at 256×144, 360×360 round and 1280×720.

Compact initially shows the title and two lines of instructions. Round cuts the instruction and splits Save order and Cancel at the bottom. Landscape shows all four actions. Verify selection, cancellation and submit with a seeded list.

Additional themes, native rendering and physical input remain open.

Save order and Cancel now sit outside the scrolling body. Pack checks passed across five targets. Editing a populated list, saving and restoring remain open. See [utility footer evidence](../host/utility-footers.md).

### Historical supplementary round mount

360×360 engine viewport. The historical instructions lose their ending. Save order and Cancel wrap in the lower chord, with clipped or crowded text. The fixed footer has passed pack checks. The populated-list interaction remains open. Exact JPEG SHA-256 `4c48fad2ef3f18d6f9f1423bf0540376a631e79e7e9fdb029c82e8c3e0410551` for these mounts: marlin, plotter, prusa, smoothie-glcd, universal-small. No control was activated.

### Historical supplementary desktop utility state

1280×720 engine viewport, scaled browser overview. The initial empty fixture shows the full instructions and all four actions. Populated ordering and persistence remain separate checks. Exact JPEG SHA-256 `a9089fd816720d2a78d264d9241aa5b451fb802a332b1da336c210617779a329` for these mounts: marlin, plotter, prusa, smoothie-glcd. No control was activated.

### Historical Universal Large round initial viewport

Browser replay JPEG SHA-256 `f7c5244ad803d24327d51f046784ba55e28669ffe6cb15d09148758385e897b6` for universal-large. The historical guidance cuts off mid-sentence. Move up and Move down fit. Save order clips its ending and Cancel breaks into two lines at the lower chord. Check the current empty and populated layouts. No control was activated.

### Current-source browser reproduction

Served the checkout's canonical gesture YAML through the Universal Large browser qualification harness. The initial fixture has no entries. At 256×144 the help ends after “From shows its” and the scroll cue overlaps the end of the help region. At 360×360 round the second sentence is completely clipped, both Move labels are partly below the viewport, and Save order wraps. At 1280×720 both sentences and all four labels fit. The round footer gives each action an 80.59×42 rectangle.

The authored help has a two-line cap at every size. The unpopulated configurable list keeps its 144 px height ahead of the Move controls. Check the shared route with meaningful seeded editing state before changing action visibility or reachability.

| Browser PNG | SHA-256 |
| --- | --- |
| Compact | `9250c9e642e5f4bc5bef82f37b684afc164eea17d491aa67641228741b3eb6d7` |
| Round | `b5dac4cb2426db6b8de61f425da399d05d377b3aac0766ff9915786fce1db1de` |
| Desktop | `27ec97c8044971b360266d1ab114c577b906adb8f7f839aaa0d2944966400d3d` |

### Matched shared-source repair

Removed the two-line cap from the help, tightened the instructions while retaining the meaning of “From”, and shortened Save order to Save in the canonical gesture YAML. A parsed comparison with the reproduced baseline confirms that the node tree, bindings and gesture operations match.

The same Universal Large headless browser harness rendered the repaired source. At 360×360 round all four help lines fit and Save and Cancel each paint on one line. At 256×144 the last help line starts below the scroll edge. A wheel interaction exposes its full lower edge while both footer rectangles and clips stay identical. Desktop allocates one line for the entire help. Move actions still sit in the scrolling body. The empty fixture still shows a scroll cue. Populated interaction and pack evidence follows. Native rendering remains pending.

| Browser PNG | SHA-256 |
| --- | --- |
| Compact initial | `f245edd58a57402b70ef5896abe64e16473d16a7ae017d1a84569ba5234798be` |
| Compact scrolled | `0e8eb4c3263cbdd3f0068a0319ac207b6e6cd32d58b96710734e53583ffdf4e8` |
| Round | `bbdaa7da95ace3f1a1bdb6b75ef92dfc701c5314cf058416a4818238b9aab0b8` |
| Desktop | `0af36d4a4db08b2ef2574f0e450cb5c0f59d3b7b05e65b0b5da7aec57dfd63a9` |

### Populated WebAssembly interaction and target packs

A synthetic origin screen with two sibling buttons and an unrelated third button exercised the canonical Reorder route in the shared engine at 256×144, 360×360 round and 800×480. Each run selected the second entry, moved it above the first, and verified that “from 2” remained. Keyboard focus and activation reached Cancel and Save. Cancel returned to the originating screen without an edit, and reopening showed the original order. Save returned to the origin and emitted exactly the reordered sibling IDs for persistence. No machine request was issued. Storage write and reopen after Save, browser pointer interaction with a populated list, and native painting are separate open checks.

The demo and shared source bundle compiled 280 packs with zero failures through the remote build dispatcher (receipt `105b39d0ce4f4c1d90a6e78edf818ced`). Its staged Reorder YAML matches the checkout byte for byte. All returned pack lengths and digests match the build outputs, including Reorder for adaptive, round 360×360, and rectangular 172×640, 600×450 and 800×480.

### Native painter and final copy

Replayed matched WebAssembly layout frames through the Linux native painter at 172×640, 256×144, 360×360 round and 800×480. The deterministic text measurements differ from browser font measurements. The native fixture painter did not show the list rows, so the captures qualify help and footer text, with populated row behavior covered by the separate engine replay.

The first native comparison exposed missing curly-quote glyphs around From. The canonical copy now uses plain text. All four final PNGs show the full help and the two footer labels without missing-character boxes. Move down wraps legibly in the portrait view. The populated engine replay passed again for both source versions at all four sizes.

| Native painter PNG size | Baseline SHA-256 | Final SHA-256 |
| --- | --- | --- |
| 172×640 | `c0d9b5c8b4913a7da0b8592f62f025d5c6a3396589f8afce66ea036da24e2ce4` | `5fdc649feec5a6087ece7155ff17b04d29b447c7e60f3f0be1020f3a1b3b203b` |
| 256×144 | `4218d881c52a015009385b1afefc2cddd325fff543df8904a0da66065e219fef` | `f9b5e4d77563a7d8e1b295ea005fcb3a0a0f45ed1923961464027dbd34d43463` |
| 360×360 round | `185647c0ad16163fbda6f4538fd40f3408c0df4d635021496ff2e067f7d92c19` | `2dd9e1ae70a84cf928eef3f05fb2cbb6c304d107c2170f82ad973553b5cde1dc` |
| 800×480 | `842777743b41555cc84c7661029e81438c8947e94616718ad6e83143c27078d4` | `a569197d6020486ce03719f063a90bf128d5c1d5e6d3de06a61871bca64e13e7` |

A direct Linux run of the isolated utility route produced no frame. The fixture comparison bypasses route startup and does not establish full native navigation or input.

The final plain-text copy passed the same 280-pack run (receipt `338aa30e02774a29b8474b925a5abf46`). The returned sources and pack payloads match the staged bytes and artifact digests.

The final browser initial frames were captured at the same three sizes. The help and footer geometry matches the earlier repaired copy at each size. The browser closed before the repeated final-copy wheel check completed. The wheel result above applies to the earlier wording.

| Final-copy browser initial PNG | SHA-256 |
| --- | --- |
| Compact | `ff4cf72d8c017e02ce0198a3c6e02f7f0d0fe1c51c31faf9c7071522af3fee26` |
| Round | `b03a289d2bdfe21a3b9d22c3a467208d444e1973082a124ca6b84bb08f3d3417` |
| Desktop | `34f28301c99f822e3c0fd33c2be19008420ba959dd3b18622e36940c45ddb0ba` |

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `ec42f852fdd44e33cc393e7d06ffdbae0b867f308736e84ad8575b6ce2e28864` for universal-large. The instructions and all four action labels fit. The historical completion actions sit high in the empty view. The shared repair is documented below. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `ec42f852fdd44e33cc393e7d06ffdbae0b867f308736e84ad8575b6ce2e28864` for universal-small. The instructions and all four action labels fit. The historical completion actions sit high in the empty view. The shared repair is documented below. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `04dba3d27fdb0e2731b918cf53caf7451b801ad3cef77055db37bddbd88ee743` for marlin. The historical empty view clips the instructions after “From shows its”. A scroll cue is visible and all actions are below the initial viewport. See the matched repair and populated-state checks in this note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `24a1fa788085f3e3452af5bfed1a3c1e579b2697ef8df62bdef3cd380205e05b` for plotter. The historical empty view clips the instructions after “From shows its”. A scroll cue is visible and all actions are below the initial viewport. See the matched repair and populated-state checks in this note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `023ce73269dece46d6d6883ccb8f69cca62b075d9a8887eee8ac8d0b2a717429` for prusa. The historical empty view clips the instructions after “From shows its”. A scroll cue is visible and all actions are below the initial viewport. See the matched repair and populated-state checks in this note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `ffd1c80a697ab3fd88d7202b943538803e34ba093154883995770ea2c65119bd` for smoothie-glcd. The historical empty view clips the instructions after “From shows its”. A scroll cue is visible and all actions are below the initial viewport. See the matched repair and populated-state checks in this note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `70f4611487b40314c05e2bbe6916f8995b7daa749fe7da22550d6f6048fb27d5` for universal-large. The historical empty view clips the instructions after “From shows its”. A scroll cue is visible and all actions are below the initial viewport. See the matched repair and populated-state checks in this note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `d783c8f8b378931ffa26be0c36a39f1944e5d0fe7665d601e2e4b86db73b7c3d` for universal-small. The historical empty view clips the instructions after “From shows its”. A scroll cue is visible and all actions are below the initial viewport. See the matched repair and populated-state checks in this note. No control was activated.

Historical 720p browser replay JPEG SHA-256 `a9089fd816720d2a78d264d9241aa5b451fb802a332b1da336c210617779a329` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical esp-round browser replay JPEG SHA-256 `4c48fad2ef3f18d6f9f1423bf0540376a631e79e7e9fdb029c82e8c3e0410551` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `ec42f852fdd44e33cc393e7d06ffdbae0b867f308736e84ad8575b6ce2e28864` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical esp-round browser replay JPEG SHA-256 `f7c5244ad803d24327d51f046784ba55e28669ffe6cb15d09148758385e897b6` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical compact Laser browser replay JPEG SHA-256 `68707d55fc03be3bfba3a173f1df3d7065f040dde01da2acf01bb903f73a6a1d`. Historical instructions end at ‘From shows its’ with only a scroll cue below. See the shared Reorder guidance repair.

Historical compact Lathe browser replay JPEG SHA-256 `3cef922d42c6595dccc6a4a8d3812874f90ea3d188e684c49bea9f89838d407f`. Historical instructions end after ‘From shows its’. See the shared Reorder guidance repair.

Historical compact Printer browser replay JPEG SHA-256 `f7d3b833afb894c03acc61bdeb21eaf03923d388d34326b5b1e83e66ca8fd55e`. Historical instructions stop mid-sentence. See the shared Reorder guidance repair.

Historical round Printer browser replay JPEG SHA-256 `c6fa97eacf8cc3f85e8bce1a24822d9edc7664ce152966946e1e29f8e85a842c`. Historical instructions clip and both lower footer captions wrap. See the shared Reorder guidance repair.

Historical desktop Printer browser replay JPEG SHA-256 `eff48d4cf2c29f5738a7b33be9f27853f216144b4dc1336b13f615059ad022b9`. The full instructions and four actions fit.

Historical compact Universal browser replay JPEG SHA-256 `d98c69cc5a0992339c1a55d0034579f18d8bf26fdef2369b7df94fee023900ae`. Reorder instructions continue below the scroll edge; compare revised guidance.

Historical round Universal browser replay JPEG SHA-256 `c6fa97eacf8cc3f85e8bce1a24822d9edc7664ce152966946e1e29f8e85a842c`. Guidance clips after the first lines; Save order and Cancel break in the footer. Compare the revised guidance and footer.

Historical desktop Universal browser replay JPEG SHA-256 `eff48d4cf2c29f5738a7b33be9f27853f216144b4dc1336b13f615059ad022b9`. Guidance and both rows of actions fit, with substantial blank space below.
