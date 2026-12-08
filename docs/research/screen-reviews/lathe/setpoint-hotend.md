# Setpoint hotend

Source is `examples/interface-sets/lathe/setpoint-hotend.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×541, SHA256 `f4149e7b0d6fb9280a4280a7a8ad9177505d95c741ac0015d22f66a066471100`). The draft, both five-degree steps and Apply and Off fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 144p browser replay JPEG SHA-256 `d160a3a814a2d09bef61dccdc893a3c531ac31511592280344615127cd5d7b88` for lathe. The initial viewport is byte-identical to the frame documented in the [marlin output-setpoint review](../marlin/output-setpoint.md). Interaction is tracked separately.

Historical desktop Lathe browser replay JPEG SHA-256 `03edcd01957eab271d69ca181d00574b8e6897de60b512f524362efcdfce64be`. The draft, presets, output actions and mapping readouts fit.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `hotend` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `ddcb2e113684fb4f0ad3c3a3b46bf02f79c6e9106212497a0f6d1151978bb5a7`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
