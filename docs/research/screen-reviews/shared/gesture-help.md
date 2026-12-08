# Shared Special presses

Historical initial browser replay of `shared/gestures-v1/gesture-help.yaml` through the CNC mount. The [capture matrix](../cnc/browser-capture-matrix-2.md) records the initial default-theme scenes at 256×144, 360×360 round and 1280×720.

The compact first frame has the title and an indicator but no visible instructions or way back. Round and landscape show the press illustration, instruction and Back. The shared native/WebAssembly check covers compact Back reachability; capture the current compact browser state and a selected gesture.

Additional themes, native rendering and physical input remain open.

Browser replay confirms visible, working Back at 256×144, 360×360 round and 1280×720. Selecting a configured gesture and scrolling to the full illustration remain separate checks. See [utility footer evidence](../host/utility-footers.md).

The round illustration used left-aligned body text inside narrow drawing rectangles. The preview description also lost its last line in a fixed 40 px text box. The shared source now centers caption-size drawing labels in wider boxes and lets the description take its measured height inside the scroll body. The textual list keeps the full name Previous. Linux-native direct entry rendered at 256×144, 172×640 and 800×480 with Material Dark. The native portrait image showed both default illustration labels fully contained (PNG `05cf86fe09cb1b402fbd89a8902b2caf62cbe1cb4814392561ab0fb834d53503`). The portal browser round view showed the full Contextual actions description before scrolling (PNG `5e8c2a60c7c475310284af9137f3f5493e968a45f525408352363006975f6b8a`). The latest authored source matched the remote return, and all five Special presses packs passed header and length checks within the 280-pack run (receipt `c0fd64bef83f419eb156a39693926c4d`).

In the browser, open Printer demo → Setup → Open special-press help at the 256×144, 360×360 round and 1280×720 display presets. Wheel down over the middle of the scene. The compact and round layouts reveal the whole diagram while Back stays visible and returns to Home. The wide layout shows the entire diagram on entry. Both default labels fit inside the boxes in all three captures. These are browser results with the same bundle serving the revised shared YAML. The compact scrolled PNG is `5f84e748137916c5374aad21bdd2fe4e1b43858769172d0001d458689c98aa29` and the round scrolled PNG is `6f83907f3d55946778ffec69582af395e51844cd50cb9435de68f25c7b62aece`. Touch scrolling and physical-button scrolling remain open.

Native 172×640 direct entry also rendered both illustration labels within their boxes in all four bundled themes: Light, Material Dark, Blueprint Dark and Cyberpunk Dark. This direct-entry fixture uses the default illustration and an empty configured-press list.

Selecting the Enter / Select double-click row in the 360×360 browser preview changed the caption to Switch to previous screen and showed two dots. The screen stayed on Special presses until Back was pressed. With the list focused, the canvas next-focus hint crosses the BACK label (PNG `788c75e4ed8c93c6e108d59e7ee5ea631dd55a7f30abb8cc6174c424acc055da`). The shared input router treats canvases as focus targets, including this inert illustration. Preserve a physical-key path to the bottom of the scroll area while diagnosing the collision, and compare another canvas consumer before changing the shared engine.

The rebuilt browser display at 360×360 selected Enter / Select double click with the keyboard and scrolled the illustration into view. The “BACK” label is clear of the old key cap. Explicit keyboard focus still reveals the canvas and draws the outline. Back returns to Home, and the adjacent Favorites and Context routes still open and close. The old pointer-selected and new keyboard-selected frames show the same diagram state with different list scroll positions. The old and new diagram PNGs are `788c75e4ed8c93c6e108d59e7ee5ea631dd55a7f30abb8cc6174c424acc055da` and `4ed8ba58cb647342e1d3a6afc43d3a906aaf0e0c8a4a6f800b9c571ec282817a`. The new focused PNG is `c21fc682e719a220264f847d55f12b2df00147ff4ae5d3d9e752e53de84826e9`.

The round browser replay also verified list repaint behavior after a real pointer click on the second gesture. The same visible option keys remained in both builds. The old paint detached the elements, and the rebuilt paint kept the same option elements attached. The new selection state reached `aria-selected=true` and displayed the correct Back illustration in both builds. Before PNG `32e643f7b0424cf0ebe23d767743a8b48bec04a44020ffa6f52afa94ce2486d8`. After PNG `d0877d873fc652adbe5fc83a842af83e49d22155e985461dca5d29b80685747a`. Timing-dependent scroll can differ between captures.

### Historical supplementary compact mount

256×144 engine viewport at browser preview scale. The historical first viewport displays Special presses and a scroll cue. The explanatory content needs a scrolled or gesture-triggered case. Exact JPEG SHA-256 `8ce4bb7abdc38eb2787a1c9628bc91d36d2d7ebaaa489212d76956759bd41b74` for these mounts: marlin, smoothie-glcd. No control was activated.

### Historical round utility follow-up

360×360 engine viewport, retained browser preview. The initial instructions, Enter-to-Menu diagram and Back fit. Playback remains a separate check. Exact JPEG SHA-256 `96ed18e1f762598643ef66a7deb79235095055bcc128b230e9cbee695a2820cf` for marlin, universal-small. No control was activated.

### Historical Plotter round mount

360×360 browser viewport. The instruction and first Enter-to-Menu diagram fit above Back. Exact JPEG SHA-256 `200a8dd59ba17789068736acbb81f1b165eba2d9b50824f248257798c633aaf5` for plotter. No control was activated.

### Historical Prusa round initial viewport follow-up

360×360 browser viewport. The instructions, Enter-to-Menu diagram and Back fit. Exact JPEG SHA-256 `fbedd8ff412c3251f57bb410581d406cbff2e96df2de7708bd0a3e5bff9916a0` for prusa. No control was activated.

### Historical Smoothieware GLCD round follow-up

360×360 browser viewport. The instruction, Enter-to-Menu diagram and Back fit. Exact JPEG SHA-256 `755bca27529be9c4ab0a6712a2a565b05f3bdee09dc87d81bfed40569b571acb` for smoothie-glcd. No control was activated.

### Historical Universal Large round initial viewport

Browser replay JPEG SHA-256 `3cdb8804fef188e2b771a1ad8ee6a06ba8b74c9a6525e415b9a816bb13801f2a` for universal-large. The prompt and both key labels fit. The historical diagram shows a connector between the keys. Back fits. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `9b43dacf4f6b2a2432b673c0a78dc9735a0ca9942fcc0cca0a866a7e04f37a3c` for plotter. Only the title and scroll cue fit initially. The prompt, diagram and Back start below the historical viewport. See the current diagram and footer evidence in this route note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `1a121b853fac16c8f9f3c6ac70f555eae1ad0b8979b3344625096bf73d874cb3` for prusa. Only the title and scroll cue fit initially. The prompt, diagram and Back start below the historical viewport. See the current diagram and footer evidence in this route note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `6d25cf469fc9291a491252fdba04cbea9c56828e0f97064e8ad1ac0f9974c5e6` for universal-large. Only the title and scroll cue fit initially. The prompt, diagram and Back start below the historical viewport. See the current diagram and footer evidence in this route note. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `763596c35dfbed93638de1ee286e0235dcbc61281d93f1d1fda4ef2a1463581b` for universal-small. Only the title and scroll cue fit initially. The prompt, diagram and Back start below the historical viewport. See the current diagram and footer evidence in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `21010bf3c3434b816670769fa0a77157d854b1c4fe1b5389fbca6602eeb528f6` for marlin. The prompt, two key labels and Back fit. The connector and key hint are visible in this historical diagram. See the updated diagram and hint evidence in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `db50f6c20fb71aee1560f744e415f179a9a6651cbd656e5108fe321ef30a44e9` for plotter. The prompt, two key labels and Back fit. The connector and key hint are visible in this historical diagram. See the updated diagram and hint evidence in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `d27e0821490d2d0bfcde7610185f6dcdbec1dbd5c8ccce6ad5d0b43839a172c8` for prusa. The prompt, two key labels and Back fit. The connector and key hint are visible in this historical diagram. See the updated diagram and hint evidence in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `64829cc0416d75c75fabf5531491467f35150e9b6b7e0f3bf6cd58a834f98564` for smoothie-glcd. The prompt, two key labels and Back fit. The connector and key hint are visible in this historical diagram. See the updated diagram and hint evidence in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `0b3769a1d1dbc74196084f0ab4d7859e7c81fd885e69db261c06910f764ed1e0` for universal-large. The prompt, two key labels and Back fit. The connector and key hint are visible in this historical diagram. See the updated diagram and hint evidence in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `06ab855cfbaef2bb8a28ff346e384c7de1376e2f772b2c064723b8cffdc03330` for universal-small. The prompt, two key labels and Back fit. The connector and key hint are visible in this historical diagram. See the updated diagram and hint evidence in this route note. No control was activated.

Historical compact Laser browser replay JPEG SHA-256 `11162a575fae7c86858c748969933ec8ef28d60ed3d66813a36fe47a8217735b`. Only the Special presses heading is visible above the scroll cue in this historical first view.

Historical round Laser browser replay JPEG SHA-256 `c28acd7d9af40e1eb8576ca067365d59134516b765396cc2cb2c8826542d7cca`. The instruction and first illustrated gesture fit above Back.

Historical desktop Laser browser replay JPEG SHA-256 `d44d2b585b44bbf500a2d63431e21ab90e89e6b85d3a4ddd9565d25ba8222aaa`. The illustrated gesture and Back are visible. The key hint is far to the right in the wide layout.

Historical compact Lathe browser replay JPEG SHA-256 `76f597dbda22970171e8a1094942a127fe542cf508b698292a5369b8648544fd`. The historical first view shows only the heading and scroll cue.

Historical round Lathe browser replay JPEG SHA-256 `6da75f390a0b587f78efa6c41a25af94d5f0d43d88baf6bf2a7474d6f42a8071`. The illustration, guidance and Back are visible.

Historical desktop Lathe browser replay JPEG SHA-256 `c371f61c4f735fc9ae94a95edb724c471acbccd959e050f1eecd1f705b601fcb`. The gesture illustration and Back fit. Key hints sit far to the right.

Historical compact Printer browser replay JPEG SHA-256 `e6e255ab86b96b0bafb39643e2a52fa25a5dbf14ab2c069c49c3e0f832514b7f`. Only the title and scroll cue are visible initially.

Historical round Printer browser replay JPEG SHA-256 `e2bfe7806bfab548ec1dadc4816b48d7b47ff15c7e855bf6097b6557a43b9589`. The opening guidance, diagram and Back fit.

Historical desktop Printer browser replay JPEG SHA-256 `329ed2a346eda1c49e54bfd5c59d4c977a173b1e7abd9a15a32040b9b8fab36f`. The instruction, diagram and Back fit. Hints sit far to the right.

Historical compact Universal browser replay JPEG SHA-256 `8479a21b5013fc9b90b4cdab4de0a6b3617fd9377367be955e6e3b2e9d7d40c4`. Special presses heading fits, with its content below the fold.

Historical round Universal browser replay JPEG SHA-256 `d613c0b0707d0f58def019dd5d33c831fad7d89c8040dacdbf17f687fa41fce9`. Press illustration and Back fit; historical letter case differs between key captions.

Historical desktop Universal browser replay JPEG SHA-256 `65a0a728b1db40ee1dc501bdc780279cb32ae1ac1b09bad70ef563024fe2676a`. Instruction, key illustration and Back fit; historical key caption case differs.

## Press indicator contrast

The shared contrast replay examined 30,588 connected-idle frames across 2,549 authored route and argument combinations, three constrained presets and all four bundled themes. Six candidates shared one cause. At peak opacity the accent fill was behind the key caption. Chromium pixel sampling with the animation opacity fixed at its authored peak confirmed ratios of 2.82:1 in Material Dark, 2.77:1 in Cyberpunk Dark and 2.57:1 in Blueprint Dark on both round and narrow portrait displays.

The accent now pulses in a strip below the key caption. Chromium sampled the trough, reduced-motion and peak opacity on both displays in four themes. All 24 samples passed 4.5:1 with a minimum 12.28:1. The updated source also passed 12 engine replay frames across three constrained presets and four themes. The pixel test isolates each authored opacity phase.

Twenty-four shared-engine journeys opened Gesture Help, advanced the real animation clock, selected History Back with an encoder input and returned to the calling route with Back. The pulse changed with motion enabled and stayed fixed in reduced-motion mode. Selecting the illustrative entry repainted its description and emitted no machine or navigation request. The journey covered three constrained displays and four themes. Other selected gestures and physical rendering of the revised diagram remain open.

The remote retry for Machine status and Special presses passed all 25 focused gesture tests (158 assertions). All ten returned packs matched their artifact hashes and embedded source digests across both routes and five targets. The monitor checked for artifacts before retrieval completed and reported a false failure despite the successful dispatcher exit. Retained receipt `292f7f4c83e3485095c6bcfd2d72c7bf` and direct pack verification establish the result.
