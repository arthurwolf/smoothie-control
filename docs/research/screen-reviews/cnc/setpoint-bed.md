# CNC — Setpoint bed

Browser qualification of `examples/interface-sets/cnc/setpoint-bed.yaml` with the synthetic loopback controller and 360×360 round preset. The retained scene is a 540×541 JPEG from build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `c724cd2b9bf4429a7a964e5787c5950a3cfa391ad7a80ee3b12759037ae999b1`.

The header preserves °C and the decrement, increment, Apply, Off, Back and Stop labels fit. The editable value reads as bare “0” against the card, making it hard to distinguish from a read-only metric unless the control hint is visible. The next card appears as a clipped sliver below the scroll indicator.

Initial frame only. Alternate geometry, empty and focused states, native fonts, scrolling and physical input remain pending.

## Additional browser sizes

Compact keeps the setpoint, steps and two actions visible. Wide expands the numeric and action content almost edge to edge and shows explicit observed and requested units. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `3150f05098c9fbb60ce68a6c746b8e817904ba0a77b75191bc0cb7d4dcecf7bf`
- 720p original scene JPEG SHA-256 `aabd3968609c1724f89427b715b71ade21ecf232f2ae5bc293c88533c68f50c5`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-2.md) was also inspected at logical panel size. The bed unit, both presets, Apply and Off fit. The zero draft has only the key hint to signal editability. JPEG SHA-256 `834c2fd30d69dd1c112b23f2cb5e427ce46fb70cc0902c5545f5130a4672d848`.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `bed` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `952d7d90117f3625d95c3da4001ac7c695f71f1b178e53aeea5e51d86bb95bab`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
