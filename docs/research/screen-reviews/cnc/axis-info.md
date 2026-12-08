# CNC — Axis info

The browser qualification capture for `examples/interface-sets/cnc/axis-info.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `fa9d3d6f66d595016c2c88ad9e7e5d18faaf4227b7060d8b27e1d76fdc34222d`.

The header renders as “Axis…” with no visible full title in the starting viewport. The downward indicator touches the A label. X, Y and Z are separated by large gaps with little visible indication that they are choices. Check the focused and pressed states before deciding whether the minimal button treatment is intentional.

This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending.

## Additional browser sizes

Compact keeps the full title but the first metric is only partly visible. Wide keeps the full title and more metrics, but the four axis controls are still unusually sparse. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `c2b242262a08b59a9b506a42b16c879b6557a4e989ca290703580ea2d4165249`
- 720p original scene JPEG SHA-256 `65345227142b3415a29133d58e688a60b8dae522c4b8b61ef41a75d3bd1fc43e`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The heading ellipsizes and the scroll marker touches A. JPEG SHA-256 `506f1dbce11c522f0b9dcf555f21f730446c2ef7c02840bad0e87aaf31f4f21f`.

The [current axis observations review](../inventory/machine-health-workflow.md#axis-observations) records freshness, units, controller status and navigation checks.
