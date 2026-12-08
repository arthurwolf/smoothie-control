# Setpoint hotend

Source is `examples/interface-sets/laser/setpoint-hotend.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `f0b55a25c40c4b9a10429f209ace4a79f662930fb2e8adefe3a8b555de8e7566`). The draft, both five-degree steps and Apply and Off fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 144p browser replay JPEG SHA-256 `d160a3a814a2d09bef61dccdc893a3c531ac31511592280344615127cd5d7b88` for laser. The initial viewport is byte-identical to the frame documented in the [marlin output-setpoint review](../marlin/output-setpoint.md). Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `762366ae75efd42cc8b1973b6dafeb1cbadf933176707dd4d614cf70952a7253` for laser. The initial viewport is byte-identical to the frame documented in the [marlin output-setpoint review](../marlin/output-setpoint.md). Interaction is tracked separately.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `hotend` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `9ac0e02c48b000d2e6348592bf2a0e78a697dffc27747bb777f161b63d4851ec`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
