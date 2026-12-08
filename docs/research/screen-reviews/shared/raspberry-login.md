# Shared device screen — Raspberry Pi Login

The initial browser qualification entered `shared/device-v1/responsive/raspberry-login.yaml` directly from the CNC interface graph using the synthetic fixture. Registered browser nodes and controls were both zero at all three sizes. The root in `examples/shared-screens/device-v1/responsive/raspberry-login.yaml` requires `capabilities.target_pi`. The standard generated Settings menu applies the same guard before offering the destination. Browser graph navigation currently exposes the route and produces an empty scene.

The browser is unsupported for the actual Raspberry Pi Login function. Review whether the graph should omit unavailable destinations or present an explicit reason without navigating. Pi runtime, physical view, active data, errors and focus remain pending.

| Browser preset | Capture SHA-256 |
| --- | --- |
| esp-round | `9f91c93eb39fb587ba7f55307d9b9d38606688cd1a521b9e25dbcfae3d03a52d` |
| 144p | `8978607ee08a68402b266a0ade0ca2b44ace56d2f1e42193183678c3336004c8` |
| 720p | `37292eff0aeed2f7dc11e125ca30c0cbe139abb2a50c0b59272dbf1967640339` |

Build receipt `c2008bfec5e64592a46a9ebba4575826`.

## Repair and verification

The shared route now selects an explanatory Unavailable variant with Back when the Raspberry Pi capability is false or absent. The Pi capability selects the settings root. The existing WebAssembly decoder and variant selector passed nine cases for this route across compact, round and landscape viewports. Rebuilt browser captures and actual Pi rendering remain open.

At 256×144, the historical Linux software renderer reproduced the original one-color frame with zero visible nodes (SHA-256 `ab9c2451b877894f9f71168402841849a5acc20afd203516e2e02783473216a6`). With the same renderer and Material Dark theme, the repaired frame shows all three elements (SHA-256 `5ee3f4b9f105bd5c51e9aa498ae1b00d67af8b5da3f280f6b3dedd8fba6782d9`). Run `frame_dump --run examples/shared-screens device-v1/responsive/raspberry-login.yaml OUT 256 144 --theme themes/material-dark.yaml`. A disposable launcher opened the shared route with a tap at (125,20) and Back at (128,104) restored the launcher text with focus returned to the opening button.

The rebuilt browser opened this page from the actual printer demo screen graph at 256×144. The fallback explanation and sole Back control rendered (PNG SHA-256 `2c5e5c4f28bf31bc7db591a8a642801e5e77db56ba0a89d117538178d1a0ec91`). Back remained on the fallback after a direct graph jump from the initial screen, which uses replace at navigation depth one. Round and landscape browser captures and actual Raspberry Pi runtime remain open.

## Browser graph Back verification

In the rebuilt production preview, open the printer demo, choose one of the 256×144, 360×360 round or 1280×720 presets, then open Screen graph and select this shared route. The fallback rendered one button and the explanation. Back returned to the original demo screen at all three sizes. The round frame fits the title, explanation and Back inside the chord. Captures match across the two fallback routes at each size.

- 256×144 PNG SHA-256 `18723ce6d1c865a7e022abc8f4c8db9afc0d0627f551f7a08255aad353ce5ed9`
- 360×360 round preview PNG SHA-256 `9e9b1e30ef779004f39b5993e586e33114ed7609c81a840cd1a98a2045865aea`
- 1280×720 preview PNG SHA-256 `86de1f7ee848c8bdc02c9c3a4b6e5b3bee24a2f850d9e7d1692b83f55ef0e99f`

Raspberry Pi runtime remains open.

[Native Pi settings captures](../host/pi-settings-software.md) add the 800×480 and 1024×600 simulated Pi software states.

## Native empty-password field

At 800×480 and 1024×600 the disconnected Pi host showed seven asterisks in the empty field. This was the native mask of the engine's “Unknown” display text for a missing widget value. The field already has the intended “New password” placeholder. A scan of authored text inputs in the demo, bundled families and shared library found this was the only input lacking both an explicit initial value and a value binding.

The authored Raspberry Pi login screen now initializes the field to an empty string. Its bytes match the source rendered in the isolated Pi host fixture, which shows “New password” on both sizes. In each matched replay, the keyboard initially opens empty with identical pixels before and after. Typing a synthetic draft masks it. Escape cancels and reopening exactly reproduces the empty editor. No password was submitted. See the [Pi host fixture](../host/pi-settings-software.md). Tap (440,155) at 800×480 or (440,130) at 1024×600 after opening Login.

| Viewport | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| 800×480 | `90696ccd48344196243d00072170de5b48af45d79e77134d9b5c095121422ada` | `1df1297ad6ed21643bca1beabf6494c9edb73867e4982b47533f7596b71abb57` |
| 1024×600 | `ca8f7d5f53d846e2cdbd5b0abb7b6fd566f1cc6c844f3bd3a984f96896872136` | `c8dcc7adc4d3c13423468a420dcb036971318db88c19d608c1a04cebdaf61388` |

The canonical route compiled for adaptive, 360×360 round, 800×480, 172×640 and 600×450 in the full bundle pack check (build receipt `c00ee08ec3b546649effe1f03cbc87f9`).

### Historical supplementary desktop mount

1280×720 engine viewport, scaled browser overview. The browser fallback shows Unavailable, Requires Raspberry Pi and Back. The same pixels also cover Raspberry Pi Login for these mounts. Exact JPEG SHA-256 `293635ecf740f9746dc971879383871ccb43140fd3a40d0cd847d6acb8f62873` for these mounts: marlin, plotter, prusa, smoothie-glcd. No control was activated.

### Historical supplementary desktop mount

1280×720 engine viewport, scaled browser overview. The browser fallback shows Unavailable, Requires Raspberry Pi and Back. The same pixels also cover Raspberry Pi Login for these mounts. Exact JPEG SHA-256 `67fc40a9dc3827a4a3536f03ebd79158e4168d547090ac3f1a2153dff6ff783d` for these mounts: universal-large, universal-small. No control was activated.

### Historical supplementary round mount

360×360 engine viewport. The unavailable state is pixel-identical to Ethernet, with the Raspberry Pi requirement and Back visible. Exact JPEG SHA-256 `57d57edd1d0df3f3975abf7545896f84be41d96416af3293b1c1c9d8dff08824` for these mounts: marlin, plotter, prusa, smoothie-glcd, universal-small. No control was activated.

### Historical supplementary compact mount

256×144 engine viewport at browser preview scale. The unsupported browser state gives the Raspberry Pi requirement and a legible Back action. Exact JPEG SHA-256 `b7c49783be523012df9bd083f27b2ee0dde328011f11962fcfb7c4ff5910bd57` for these mounts: marlin, plotter, prusa, smoothie-glcd, universal-small. No control was activated.

### Historical supplementary compact mount

256×144 engine viewport at browser preview scale. The unsupported browser state gives the Raspberry Pi requirement and a legible Back action. Exact JPEG SHA-256 `50ec3fd819dc60f9746dd22c724acf96231515f660a4e5a9ddbc3eaeefd05786` for these mounts: universal-large. No control was activated.

### Historical round utility follow-up

360×360 engine viewport, retained browser preview. The Raspberry Pi requirement and Back fit. Exact JPEG SHA-256 `8c476402e0a0ed957ab80a3292dead368ceb161518cb328781b897bfd413ff92` for universal-large. No control was activated.

Historical 144p browser replay JPEG SHA-256 `b7c49783be523012df9bd083f27b2ee0dde328011f11962fcfb7c4ff5910bd57` for laser. The initial viewport is byte-identical to the frame documented in the [marlin ethernet review](ethernet.md). Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `293635ecf740f9746dc971879383871ccb43140fd3a40d0cd847d6acb8f62873` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical esp-round browser replay JPEG SHA-256 `57d57edd1d0df3f3975abf7545896f84be41d96416af3293b1c1c9d8dff08824` for laser. The initial viewport is byte-identical to the frame documented in the [marlin ethernet review](ethernet.md). Interaction is tracked separately.

Historical 144p browser replay JPEG SHA-256 `b7c49783be523012df9bd083f27b2ee0dde328011f11962fcfb7c4ff5910bd57` for lathe. The initial viewport is byte-identical to the frame documented in the [marlin ethernet review](ethernet.md). Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `67fc40a9dc3827a4a3536f03ebd79158e4168d547090ac3f1a2153dff6ff783d` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical esp-round browser replay JPEG SHA-256 `8c476402e0a0ed957ab80a3292dead368ceb161518cb328781b897bfd413ff92` for lathe. The initial viewport is byte-identical to the frame documented in the [universal-large ethernet review](ethernet.md). Interaction is tracked separately.

Historical compact Printer browser replay JPEG SHA-256 `63eb703dc1ebd3172d0da07d9b6b5e60ee97d9b396184fe0adabf3803ee4fd82`. The support explanation and Back fit.

Historical round Printer browser replay JPEG SHA-256 `ba6246aafa077db16f7632863d9933615e402dbf86f5cbcc13df3c62e3773050`. The Raspberry Pi requirement and Back fit.

Historical desktop Printer browser replay JPEG SHA-256 `25d5f6091161c3e2d9d44eb5eeccedbe558f9d733b92c888ba653bccf642e60f`. The Raspberry Pi requirement and Back fit.

Historical compact Universal browser replay JPEG SHA-256 `63eb703dc1ebd3172d0da07d9b6b5e60ee97d9b396184fe0adabf3803ee4fd82`. The Raspberry Pi requirement and Back fit.

Historical round Universal browser replay JPEG SHA-256 `ba6246aafa077db16f7632863d9933615e402dbf86f5cbcc13df3c62e3773050`. Pi-only Unavailable notice and Back fit inside the circle.

Historical desktop Universal browser replay JPEG SHA-256 `25d5f6091161c3e2d9d44eb5eeccedbe558f9d733b92c888ba653bccf642e60f`. Pi-only notice and Back fit.
