# Prusa home

Historical initial browser qualification at a 360×360 round scene with the family theme. The fixture supplied a synthetic machine state. Inspect the panel inside the harness screenshot from the CNC capture build, receipt `c2008bfec5e64592a46a9ebba4575826`. Original PNG SHA-256 `9b4f686f3ff055f947b89948d721bfa9f026ebc753a1c4ae1c1ddf7891833ccf`.

The main entry, temperature, control, settings, information, tune and extended controls are legible, with setup and stop separate at the bottom. Check the compact eight-action arrangement and keyboard traversal independently.

This covers the round initial image. Other geometries, meaningful dynamic states, alternate themes and physical input remain open.

## Historical compact browser review

Headless qualification preview at 256×144 engine geometry, Material Dark, with a simulated connected controller. All eight menu actions and both footer actions fit with readable captions. No machine action was used. Capture SHA-256 `beea9b1cf9f7b07e8aa06360d03b5bdcb71313422b99f821d3e56a7a8b018d4c`.

## Historical round browser review

Headless qualification preview at 360×360 engine geometry, Material Dark and synthetic connected controller. All eight primary buttons are visible. Extended controls shows only “Extended” below its icon, despite the full compact caption. Recheck the icon and text allocation on the current layout. No machine action was used. Capture SHA-256 `1930dc964154751ab0619b4fed846f3dcda947e057598d2a359b2ddc4620e2e3`.

The rebuilt browser also clips “controls” in Material, Light, Blueprint and Cyberpunk at 360×360. In each, the icon takes a line above the label and the button is too short for both text lines. Nearby Control, Tune and Info keep their icons inline. The browser painter inserts the icon as an inline span, while the native painter explicitly measures the icon and label together. Reproduce on another authored icon/caption pair before choosing shared browser painting or a shorter canonical label. The rebuilt Material frame SHA-256 is `a2e9c841e8c29b23490997de6dd3f07a4161b78ff22860e16110833041f4db7b`.

A shared-painter pilot that put the caption in an inline block did not reduce overflow on this button. In the same disconnected round scene, changing only the caption to “More controls” removed the 27 px overflow and kept both words. The canonical menu author now generates the shorter caption and accessible name for all three shipped users of this label. All nine generated variants retain their existing destination, actions and layout. All 15 updated packs compiled (build receipt `33a3a9bb83784b488d7ddcbfbfb82b3f`).

The canonical-source browser replay focused the button in Prusa Home, Marlin Configuration and Smoothieware GLCD Main menu with a disconnected controller. At 256×144, 360×360 round and 1280×720, all nine before/after pairs retained the same button bounds and the revised caption fit. The focus outline remains visible on the Prusa round frame. To reproduce, choose each package and viewport, navigate to the named screen, and focus the link by its accessible name.

| Round consumer | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| Prusa Home | `e3a7bad33a1d2e4e15a343c96096c237a1e57256cd8d472dab474e6cf911e1a5` | `5bb9fab532dbd5b72e8b23224b9f1a30d1d68431c95c2c2527669a5504dbbe14` |
| Marlin Configuration | `d146c5bdfe80145327fc0c03a3990e1648588e31dfbcada898d7787de5f29cf9` | `541d4ab9c43982ef983dd2b17a4a3b245c52b56ab0668bb54557f76350f2f4f9` |
| Smoothieware GLCD Main menu | `5a212aa32883cf6c85406c0168a5c229c1aff0eb6f8cae34b9e19c25ee506cca` | `ba0793546216da789439e03633e1cf85c7257080db71d78bf4fd0dbf4593c326` |

## Historical desktop overview

Headless qualification preview at 1280×720 engine geometry, Material Dark and synthetic connected controller. Primary actions and the fixed footer are visible. The Extended controls button shows its full label at this width. Inspected a reduced overview for layout. Fine text and interactions remain open. Capture SHA-256 `6981a31da53b0382ecd55874996c761099424a7708b2b13dc10126a0f2e8bb9f`.

## Rebuilt compact themes

Compared 256×144 initial browser renders for Light, Cyberpunk and Blueprint with a synthetic connected controller. All eight primary links and both footer actions remain readable. These frames precede the More controls caption change. Interaction and long-content states remain open.

- Light JPEG SHA-256 `883f5aac25f9bba9eb829507fb2c855690b9339c4eaeed1b899ee373ea49b03b`
- Cyberpunk JPEG SHA-256 `96a920c68c8413d0d4c1fc6beceb9fc6a5e018870360384b17f9fdc25c6da0f2`
- Blueprint JPEG SHA-256 `d66b06874e988ec9f519258da5dd937ecffee8c7cdeb20ead0efebff01a7ecdf`
