# CNC — Setpoint spindle normalized

Browser qualification of `examples/interface-sets/cnc/setpoint-spindle-normalized.yaml` with the synthetic loopback controller and 360×360 round preset. The retained scene is a 540×541 JPEG from build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `d58a84510dfcbc7aae92e205ccc362471aaf4287af90666f10bf070168cb0a11`.

The header preserves the 0–1 range and both fractional increments fit. The editable field is visually flat like the other setpoints. The scrolled and active-edit states need comparison before changing field defaults.

Initial frame only. Alternate geometry, empty and focused states, native fonts, scrolling and physical input remain pending.

## Additional browser sizes

Compact shows the full normalized range and the two fractional steps. Wide shows the mapping and output details before the fixed footer. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `62bb120bb3236797a0cdbd723cacd7b8060e84f3413d81bb5111f96dc38d989d`
- 720p original scene JPEG SHA-256 `c1bb3124bd14cf7daaf2d552779039d4321f1af054087d2a67702d934f5408d4`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-2.md) was also inspected at logical panel size. The range, decimal presets, Apply and Off fit. The zero draft has only the key hint to signal editability. JPEG SHA-256 `f27b6fd980012b10ebe560d6594324e48f3888343636121abe2717721e72ce90`.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `spindle-normalized` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `bfda4659acda15e8e0cbf926ec7253ebbb56515bde884bc338591c10413723ac`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
