# Setpoint spindle

Source is `examples/interface-sets/lathe/setpoint-spindle.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `84781a3d639addced57795ff4ed7e7d1a93ca43d21d464f73f818b983f09b37f`). The draft, both 100-RPM steps and Apply fit. Off is disabled. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 144p browser replay JPEG SHA-256 `19ff40d67530bfa5e2c90e33d39fbce1271ff1b74704ee1ccda96ac364efc325` for lathe. The initial viewport is byte-identical to the frame documented in the [smoothie-glcd setpoint-spindle review](../smoothie-glcd/setpoint-spindle.md). Interaction is tracked separately.

Historical desktop Lathe browser replay JPEG SHA-256 `3844efb262d2dbab4f00035137ea1b69e925122ccc1a2768b79c167e330ee867`. The RPM editor shows normalized configured units and subdued Off. See shared output unit matching.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `spindle` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `bd634dfece57faac863577fdd13cd1a9db95743f6e191d1e4f654aff11e693bc`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
