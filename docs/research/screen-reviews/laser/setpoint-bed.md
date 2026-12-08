# Setpoint bed

Source is `examples/interface-sets/laser/setpoint-bed.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `cdc138d8c3defa32b24cce22213c6e4a6aa4992e12471f29aa8876f3f5325230`). The Bed draft, both five-degree steps and Apply and Off fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 720p browser replay JPEG SHA-256 `9e6b11795d6d91ffd98ca73ce8092289c0339f9644ba155928ebe2c5bd4ea1c0` for laser. The initial viewport is byte-identical to the frame documented in the [marlin setpoint-bed review](../marlin/setpoint-bed.md). Interaction is tracked separately.

Historical compact Laser browser replay JPEG SHA-256 `cd26b3183cd54190aec610ff064b97dc4b8a8fb23ad59a8b35a85800000fe1d5`. The zero draft, both temperature presets, Apply and Off fit.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `bed` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `ee4f861e1b6a929e0b15e64d00217e1f5f7e16ee0a560a9b8eada067d626ef8b`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
