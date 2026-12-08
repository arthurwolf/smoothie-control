# Setpoint spindle

Source is `examples/interface-sets/laser/setpoint-spindle.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `e482d27958df086d6a4a04a8dc51e605cd013a289dec5c3a1fca38af397cb0e8`). The draft, both 100-RPM controls and Apply fit. Off is disabled. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 720p browser replay JPEG SHA-256 `1293f5b4f40b463a177b39cc70458a25c43c2fd95fe74440788c6beca5c62509` for laser. The initial viewport is byte-identical to the frame documented in the [marlin setpoint-spindle review](../marlin/setpoint-spindle.md). Interaction is tracked separately.

Historical compact Laser browser replay JPEG SHA-256 `2d14d0ef7ca8d6cfbb5f453f56ffba5d248476cb03b5b9cd53bbaab82396dc3f`. The zero draft, both RPM presets and Apply fit. Off is subdued.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `spindle` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `79f3c8389a9aae430eb1c05cb26a668e1b8055ba3645dfc5ca3b365b4c1f219b`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
