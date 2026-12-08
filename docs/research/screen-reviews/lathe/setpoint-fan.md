# Setpoint fan

Source is `examples/interface-sets/lathe/setpoint-fan.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `efac7430e67fe55f89138f716c22b90363c4157f1086ea085da1ee0d822167d4`). The draft, both 16-unit steps and Apply and Off fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 144p browser replay JPEG SHA-256 `4f50b409c797ee4555d14528f1371805b1c1a4599fa338f00d19407bc64e72d8` for lathe. The initial viewport is byte-identical to the frame documented in the [smoothie-glcd setpoint-fan review](../smoothie-glcd/setpoint-fan.md). Interaction is tracked separately.

Historical desktop Lathe browser replay JPEG SHA-256 `7debec22ef5776548451d6be8faa0a66e710c384364fdfe53e0e475daa8548e2`. The draft, presets, output actions and matching PWM mapping fit.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `fan` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `410220bd52349b7b664c69283e72f0b0a9879c66eb6a27a3da6b7cf86f82f9ab`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
