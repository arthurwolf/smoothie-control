# CNC — Live power

The browser qualification capture for `examples/interface-sets/cnc/live-power.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `1b81d4de98a313c6c6580071082ac6d9b149fc202f8164642b30925dd099bd4e`.

The heading renders as “Power…” and the first card repeats “Power”. Missing voltage reads “— V”, which is harder to distinguish from a measured value than the plain dash used by State. The scroll indicator overlays the partially visible Current card. Compare other missing-value measures before changing formatting.

This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending.

## Additional browser sizes

Compact shows the full title and the top of the two metrics. Wide confirms both “— V” and “— A” missing-value forms. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `07c7e06ddf0b53b46f152a5bbe419736dba37df9b24c7dcd19fc0b57d0ac96f9`
- 720p original scene JPEG SHA-256 `98fe04dbae1211b6b2e20e74fa48fed28a83edd1af6fece40114ab99b52d11ec`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The historical heading ellipsizes and repeats on the first card. Missing voltage displays a dash with a unit and the current card begins at the scroll marker. JPEG SHA-256 `9cf51e54a48e84ae986b39a6f8d34f05072b7f8b354bd34c7a5575a42c83c8ca`.

The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.
