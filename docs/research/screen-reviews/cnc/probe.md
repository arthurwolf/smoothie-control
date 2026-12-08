# CNC — Probe

Browser qualification of `examples/interface-sets/cnc/probe.yaml` with the synthetic loopback controller and 360×360 round preset. The retained scene is a 540×541 JPEG from build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `b85bdbad4db06aa1df9fdddfc208e8236e8e1b5df6401058af175999aaf909d5`.

The header truncates to “Probe an…”. Probe input uses the missing-data dash, Z position and Refresh probe state are readable, and the footer actions remain distinct. The next card is barely visible behind the indicator.

Initial frame only. Alternate geometry, empty and focused states, native fonts, scrolling and physical input remain pending.

## Additional browser sizes

The full Probe and reference title fits at both rectangular presets. At the compact preset, the scroll pill overlays the Refresh probe state label; the wider preset exposes the disabled Run probing cycle action and its explanation. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `c60ac71312086544bd85d9a6727642b8dd5c7a1403700b9fa8fd5b1dcdaf64b4`
- 720p original scene JPEG SHA-256 `cd03c426c9dc6aad413960052a99fea6bcf363c61b82ff4f470d4ca4999b1c08`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-2.md) was also inspected at logical panel size. The heading ellipsizes. The missing probe input, Z value and refresh action fit above the scroll marker. JPEG SHA-256 `f6a30747a240fa53203e6489c56ccb5c4a11cd7397fcca5895cf038f6653794f`.
