# Smoothie Glcd diagnostics

## Exact browser initial image match at 256×144

This initial frame matches the JPEG bytes of an [inspected frame](../lathe/diagnostics.md). SHA-256 `3b5c9360011a147a37492519d37570a2665973313e09df379e42b9aa33c23517`. Alternate states and interactions need separate evidence.

### Historical Smoothieware GLCD round initial view

360×360 browser viewport. The historical title truncates. Inputs, Power and Network fit, with SD status below the scroll edge. Exact JPEG SHA-256 `81537da927d6281f767babbee56758b46d2d9f541d6b1f6eda80e3d6a8695587` for smoothie-glcd. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `076545b2dc06d1326beb54d139a59e6e651bbd77a68f94d166162ba3ccc4dcdd` for smoothie-glcd. Inputs, Power and Network and the four unset observations fit. Alarms and Axis observations fit, with further destinations below the scroll cue. No control was activated.

The [current host observation review](../inventory/machine-health-workflow.md#live-inputs-power-and-network) records the first action and current, stale and unavailable readings.
