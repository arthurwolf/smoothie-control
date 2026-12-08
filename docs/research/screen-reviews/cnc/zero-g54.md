# CNC Zero G54

Historical initial browser replay of `zero-g54.yaml` with the synthetic CNC profile and default theme. The [capture matrix](browser-capture-matrix-2.md) records the original scenes at 256×144, 360×360 round and 1280×720.

The advisory and disabled G54 axis actions are readable in all three sizes. Compact stops at the reported active-system card. Round initially omits the review link. Landscape shows the link and the missing observation. Verify focus reveal and enabled appearance without sending an action.

No coordinate or machine action was activated. Other themes, native rendering and physical input remain open.

A rebuilt browser replay with a synthetic read-only Smoothieware profile showed the first disabled Zero G54 action fully visible at both 360×360 round and 256×144. Its clip matched the full 48 px and 18 px bounds respectively before and after wheel input. No zeroing request was issued. A [matched round replay](../host/focus-after-wheel.md#wheel-over-a-disabled-control) then verified that a wheel event over the disabled X / Y action reveals the full X / Z button. At 256×144 all three actions start fully visible and disabled in both builds.
