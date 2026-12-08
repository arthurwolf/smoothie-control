# Smoothie Glcd drawing preflight

## Exact browser initial image match at 256×144

This initial frame matches the JPEG bytes of an [inspected frame](../laser/babystep.md). SHA-256 `c51238e7074b5898f69e6d78f7e429556d59aba57226e530ed10951291c1988f`. Alternate states and interactions need separate evidence.

## Exact browser initial image match at 1280×720

The retained unavailable-state desktop JPEG is byte-identical to the [visually inspected initial frame](../smoothie-glcd/media-load.md#browser-initial-1280720-desktop). SHA-256 `4885fd1dc4f61aebe1a0b7ce193b762e0851294dc7615b13fff611a25b0bb647`. This evidence covers the historical unavailable branch. The route’s available branch and activation of controls require separate checks.

## Historical initial 360×360 round image match

The retained JPEG is byte-identical to the [reviewed initial frame](../smoothie-glcd/media-load.md#historical-round-media-loading-frame). This records the visible output in the historical synthetic fixture. Route-specific alternate states and input checks require separate evidence. JPEG SHA-256 `a478290b58f061e1405fa71ff084801efc2cdd7cff6325cdee5b1d9135445f9c`.
