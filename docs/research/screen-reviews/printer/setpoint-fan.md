# Setpoint fan

Source is `examples/interface-sets/printer/setpoint-fan.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `cee637955c86a423673ce8610aed880247e8155bceb192b2817007d7fce1d7ad`). Fan PWM, the draft value and both 16-unit steps fit with Apply and Off. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical compact Printer browser replay JPEG SHA-256 `649f91ee8eeaef3d5086d1cfec972240448c702a85d046408694fec21f64e4b9`. The zero draft, both presets, Apply and Off fit.

Historical desktop Printer browser replay JPEG SHA-256 `dc12102430c16e49f0c80b051a38a74903708d0021c5c39dbac9ade9b3fac935`. The draft, presets, output actions and PWM mapping fit.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `fan` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `b3de9d82e8b21a9519c0c793a3abbb36b64d08479ff5b09fc525929e57103c86`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
