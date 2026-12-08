# Setpoint spindle normalized

Source is `examples/interface-sets/laser/setpoint-spindle-normalized.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `7d7a5d24f79214ada819ef4d87627fcb4ca14af940292b1345412bd21c2c8732`). The draft, both fractional steps and Apply and Off fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 720p browser replay JPEG SHA-256 `e771576a3e029d2d2ae75e76bd9ea0811a60347930641a4f8f1d874fc4c4a2ec` for laser. The initial viewport is byte-identical to the frame documented in the [marlin setpoint-spindle-normalized review](../marlin/setpoint-spindle-normalized.md). Interaction is tracked separately.

Historical compact Laser browser replay JPEG SHA-256 `de4f70267926e1e78ff8803cca50067a8259654dfa1655ecb63b7f4ccc3f28a3`. Both decimal presets, the zero draft and the two output actions fit.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `spindle-normalized` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `001f80ee973c5ef8298001e0099373eaf006275683c953b4581a9a3683b7a71f`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
