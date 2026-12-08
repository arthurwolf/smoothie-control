# CNC — Setpoint spindle

Browser qualification of `examples/interface-sets/cnc/setpoint-spindle.yaml` with the synthetic loopback controller and 360×360 round preset. The retained scene is a 540×541 JPEG from build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `693219e7effbe3ded114d077570bc8f63c81e16f5fcb09f564097e113ac1dc2e`.

The header truncates to “Spindle…” and the unit is absent beside the editable “0”. That makes this initial frame harder to distinguish from the normalized spindle route. Off has visibly reduced emphasis in the fixture. Confirm enabled and disabled semantics before changing the action treatment.

Initial frame only. Alternate geometry, empty and focused states, native fonts, scrolling and physical input remain pending.

## Additional browser sizes

Both rectangular presets show the full Spindle RPM title and keep the disabled-looking Off action distinct. In the wide mock fixture, configured units read normalized while observed/requested units read rpm; verify real mapping semantics independently. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `53750787bc1af556e7cd9f9690ab41d0fae4b32904b08cd58800917570687518`
- 720p original scene JPEG SHA-256 `4715e2d53f8696a118a243f899b6341a5ea4ace70f09ea045e14391972b429fa`

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-2.md) was also inspected at logical panel size. The title truncates the RPM unit. Both presets fit and Off is subdued. JPEG SHA-256 `7f2ffdeb1beaa3f1260ecc83463c58c8fc72910b6e62c5b5903263bf04d3b265`.

## Current alias verification

**Disposition: keep the alias.** Its literal argument selects `spindle` on the [shared output editor](output-setpoint.md). Current alias SHA-256 `535bb2ad617a80aeac8af8b0f14c32659ef025d39d84e62b73a2450d5ce302f7`. The shared engine loaded the current alias and destination and returned to the exact synthetic caller frame and focus after panel Back at 256×144, 360×360 round, 800×480, 172×640 and 640×172. All five journeys emitted no machine or plugin requests. See the destination review for editor states and remaining host and input checks.
