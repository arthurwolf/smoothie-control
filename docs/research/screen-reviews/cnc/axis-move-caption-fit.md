# Shared A-axis move captions

Both A-axis move captions clipped the words “configured units” on the round CNC preview. The shared author in `examples/interface-sets/design_system.py` now puts the signed amount on the button and exposes “Configured machine units” in its accessible description. The existing visible configured-unit advisory above the buttons and the unit on the position reading remain. The signed fine and coarse amounts, enable conditions, motion intent and feed expressions are identical.

The generator produced 11 canonical `*/move-axis.yaml` consumers. Each family has fine and coarse A aliases that enter that shared screen. Parsed comparison against the prior sources showed exactly 68 affected button definitions. Only literal caption, text binding and accessible description changed, including in the Universal large workspace variant. All 11 canonical screens decoded successfully using the current WebAssembly engine.

## Browser replay

Use the isolated qualification browser build from the [scroll indicator replay](../host/shared-scroll-indicator.md#browser-before-and-after). Select CNC and Universal with the synthetic loopback telemetry service, exposing X/Y/Z/A observations. Visit the fine and coarse A aliases at 256×144, 360×360 round and 1280×720. For the candidate, the same build serves the current canonical Move axis YAML in place of that family’s bundled Move axis asset. Leave the other assets and the browser code identical and do not activate a movement button.

All 12 candidate cases returned two enabled buttons with the signed amount as the accessible name and the configured-unit description. The candidate emitted no motion messages in the loopback transcript. Visually inspected CNC round pairs show full single-line captions in both modes, with the units advisory above them. The initial baseline browser session closed after eight captures. A focused retry collected the four remaining baseline frames, giving 12 matched pairs. Native and physical verification remain open.

| Family | Preset | Mode | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- | --- | --- |
| cnc | 144p | fine | `a859fd236a3523c7b57260c1fa665993df3e0094b72a414ee25067470126106e` | `c98a62eede4fb349a97cc07250ddc41f7b280c01aa72d981d3d64464f027763d` |
| cnc | 144p | coarse | `3adec4d4d710063a3d38e381aee14c7493b23713ce1fb03a5599dbae84bf032f` | `7838b803ff192c2d2c7b0f3857e02d7e51942756dfdec49b50730d0c9c1fa70e` |
| cnc | esp-round | fine | `30885d410e402815aab3586903b8ab1b529d57d2048fc8abffc9f4d616b28366` | `a173621404692837ae3853d706fde6db3c140f5359806ff7f24e54243788b86d` |
| cnc | esp-round | coarse | `d8231feb5eff69cc16c5561cc42193c43caba73775e7759525fb8919ff8c287b` | `5d0247e1ea6ec0f9e46927d2d5279f4be8edba6c21876fc0d319d46a3011bdf5` |
| cnc | 720p | fine | `67cd2e5860a85e2945acc9b859d2b9e3fe0c5b6679db63d3319db013e84f4e94` | `98e8c5ab3e9cfe288c84fdb1cfbde31bf9100ef11e4cf2e817caa320abb1866a` |
| cnc | 720p | coarse | `6a4447b8d60861022f7a3587521f5d6454c036ba9985369d0da294a91b97470b` | `fcff506bf7173cee4fdb2b92ea360ef9a4a2da314ee9e777e9e86d95ae5750e5` |
| universal | 144p | fine | `080be68e2f7b52f17382e490d5d3c1b57d35fb5651fcade106d4a13de70e1d29` | `446d4662ee99701acd9d6d251d72dc51194a4206a96d20ce313a496b9171f4d8` |
| universal | 144p | coarse | `9b862edf5c9ba308e252ec2832361bd615910539444a09998ada6c47ffe24239` | `39c440a06c4aac18ca559fe8b43ef73ea9c741578b624229f58ae3e7dbfafdae` |
| universal | esp-round | fine | `75a81bea7ee2a9a12ff3647b9ec9c58711ebe3da976549823a93035233bc7cb1` | `53da289e03e08e913213ff6e66efc4d3d44d3db8df3f45f252e6dd4cef33287f` |
| universal | esp-round | coarse | `27ee8970117705dec83e600bf1011c70123d44d578f9cffe75fc47846ca7bde4` | `70bfea99e1596dc8409211c5df48efc2e39e990bb127d38f45329dc09e28b75c` |
| universal | 720p | fine | `67cd2e5860a85e2945acc9b859d2b9e3fe0c5b6679db63d3319db013e84f4e94` | `98e8c5ab3e9cfe288c84fdb1cfbde31bf9100ef11e4cf2e817caa320abb1866a` |
| universal | 720p | coarse | `6a4447b8d60861022f7a3587521f5d6454c036ba9985369d0da294a91b97470b` | `fcff506bf7173cee4fdb2b92ea360ef9a4a2da314ee9e777e9e86d95ae5750e5` |

## Screen packs

The standard screen compiler compiled all 11 canonical Move axis definitions and their 22 A-axis aliases, 165 packs across five target modes (adaptive, rect-172x640, rect-600x450, rect-800x480, round-360). It reported zero failures. Every output matched the documented byte count and dispatcher digest (receipt `fd4b8bf97ad04a588425418a82b29293`).

Direct visual inspection of the four retained compact fine-movement PNGs confirms the same defect and repair on CNC and Universal. In both 256×144 engine viewports, the baseline wraps “units” onto a clipped second line. The repaired “A − 0.01” and “A + 0.01” captions fit on one line, while the configured-unit guidance and position readout remain visible. The fixed Back and Stop footer and lower scroll cue retain their position. The PNG digests match the compact fine-movement rows above.
