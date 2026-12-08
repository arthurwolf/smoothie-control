# CNC — Connection

The browser qualification capture for `examples/interface-sets/cnc/connection.yaml` uses the loopback controller fixture and the 360×360 round panel preset. The retained scene is a 540×541 JPEG at the harness capture scale. Build receipt `020f89be09d54c0d97697edf9e28c7b7`. Scene JPEG SHA-256: `239b4dce1e07cfdb83cc8af3492b8a6dd11848e7a91c6758b912e3f83fcbf0b8`.

The title, connection state and explanatory text fit. The exposed pause between the Refresh status button and the Back/Stop footer is narrow. The scroll pill is centered underneath Refresh status and does not cover its text in this frame.

This is the initial browser frame only. Native panel pixels, alternate geometry, themes, preview capability states, scrolling and physical input remain pending.

## Additional browser sizes

Compact renders the full header and Refresh status. The scroll pill overlaps Read machine configuration. Wide shows both actions and host connection guidance. The wider capture uses a reduced review image from the original 1280×720 scene. The compact preset is 256×144. Both come from the completed CNC capture run with receipt `c2008bfec5e64592a46a9ebba4575826`.

- 144p original scene JPEG SHA-256 `822379be946502245d80b703187d62c097c8f91ebe9e69eedc3f5f2b9beb060e`
- 720p original scene JPEG SHA-256 `0b7dfe0aab7a567454fb4291291e01e7f1222c9c4d938dbfd4b1120b87f85346`

## Native rectangular and long-bar initial states

Rendered the current authored route from the native frame-dump runner with Blueprint Dark. Asset reads succeeded. These initial states use simulated or unbound data. See the [geometry inventory](../inventory/geometry-boundaries.md) for the renderer and capture settings.

| Viewport | Observation | PNG SHA-256 |
| --- | --- | --- |
| 600×450 | Disconnected transport, disabled Refresh status, and configuration link are visible. The dark disabled treatment remains distinguishable from the link. | `ea42644669cdca04e2477112d571280f672fbd94ef2b215bb38a8a4897755e3b` |
| 800×480 | Disconnected transport, disabled Refresh status, and configuration link are visible. The dark disabled treatment remains distinguishable from the link. | `3ff536192c6fd66f71736149b9dcd7c38056f55e1e88dae6f4a8164eb98b1caf` |
| 640×172 | Only the transport card is above the scroll indicator. | `34c8e35c9b5d13904040620709532f3f60679ab755250177ac4ae166bc7fcf54` |
| 172×640 | The title fits. The configuration link wraps on two lines and the disconnected controls fit. | `840119da5448df5970f669cefcb4248d83269ee23ed9d5bc22df0a6eb172ce13` |

The historical 360×360 round frame from the [completed CNC capture matrix](browser-capture-matrix-1.md) was also inspected at logical panel size. The connected state, host guidance and Refresh status fit. The scroll cue sits in the narrow gap above the footer. JPEG SHA-256 `ad1d12961835b2e325942fdc594b318997cc1ffc86bb5b7ee85141e2d6b18f1b`.

The [current Connection workflow review](../inventory/machine-health-workflow.md#connection-and-connection-review) records state visibility, the compact action placement and recovery navigation.
