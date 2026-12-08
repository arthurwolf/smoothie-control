# CNC — Setpoint hotend

Browser qualification of `examples/interface-sets/cnc/setpoint-hotend.yaml` with the synthetic loopback controller and 360×360 round preset. The retained scene is a 540×541 JPEG from build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `537f9b517757c996fbff337630dd39077db3d78c3a8c1113febad51b1b029268`.

The header preserves °C and both 5-degree step labels fit. The current value is legible, with the same visually flat field as the bed and fan setpoints. The footer stands apart from the scrollable content.

Initial frame only. Alternate geometry, empty and focused states, native fonts, scrolling and physical input remain pending.

## Additional browser sizes

Compact keeps both steps and Apply/Off visible. Wide shows all initial sections. The field still looks like plain text in both captures. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `028becbf1d12cdd271f4f212ec926ad7acf7e12388e5387ddf87c62a2d84452a`
- 720p original scene JPEG SHA-256 `e31825e21e9c44e1ec9d990afd8b191bd70f654689f46e80ad4fd5f15b7ef328`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-2.md) was also inspected at logical panel size. The unit, both presets, Apply and Off fit. The zero draft has only the key hint to signal editability. JPEG SHA-256 `5a5c2f00da82afa4d6c6d1c364f7a80fc2d3b0016496a13733c0b2089b36af3b`.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `hotend` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `fc68b67a5662240ae4f068fcb07969267bf03677d05789f7fa34f34bf70a07f2`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
