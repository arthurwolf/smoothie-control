# CNC — Setpoint fan

Browser qualification of `examples/interface-sets/cnc/setpoint-fan.yaml` with the synthetic loopback controller and 360×360 round preset. The retained scene is a 540×541 JPEG from build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `46ff80e2147706617e69e26dd2961385bda79ddbae8c3e36cc5f8960a8793226`.

The header preserves PWM and both step amounts are legible. The bare “0” has the same weak editable affordance as the temperature setpoints. Inspect the focused and draft states before changing the common field treatment.

Initial frame only. Alternate geometry, empty and focused states, native fonts, scrolling and physical input remain pending.

## Additional browser sizes

Compact keeps the value, steps and actions available. Wide exposes both requested and observed sections and retains explicit PWM labels. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `feb84096ae99c0090a549e143ac7f547496e62b963ac5cef5a0daa7526a98b10`
- 720p original scene JPEG SHA-256 `fb77810e66b67a392aae26bab5535eb28cbf4e7ad74c95fb6a924b0f4ae5c4c8`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-2.md) was also inspected at logical panel size. The PWM unit, both presets, Apply and Off fit. The zero draft has only the key hint to signal editability. JPEG SHA-256 `44213272c9255defeef857c725bf720668cd37e3d4724ff08b8c88f9cd6c6097`.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `fan` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `f8a657e56718bc453dd023025c4225865b983288fec676da183cea896e7e530f`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
