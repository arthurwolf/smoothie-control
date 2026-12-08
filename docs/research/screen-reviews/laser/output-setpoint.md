# Output setpoint

Source is `examples/interface-sets/laser/output-setpoint.yaml`. Historical initial browser capture configured for the 360×360 round panel (JPEG 540×540, SHA256 `a596f70ba309fcce78eead69267d343c397ae101bef0e8792c856f80d369122e`). The Hotend draft, step buttons and Apply and Off fit. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

Historical 144p browser replay JPEG SHA-256 `291dc35c13f4ae7d7366ef18495644dcd7fb840d478c5547e630030c2a46b26f` for laser. The initial viewport is byte-identical to the frame documented in the [prusa setpoint-hotend review](../prusa/setpoint-hotend.md). Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `762366ae75efd42cc8b1973b6dafeb1cbadf933176707dd4d614cf70952a7253` for laser. The initial viewport is byte-identical to the frame documented in the [marlin output-setpoint review](../marlin/output-setpoint.md). Interaction is tracked separately.

## Research-led output delivery update

**Disposition: improved, partially verified.** Source SHA-256 `8bf8c5dcf299824a26a5101619e50cf0f9039ae1d4de441e38dcbdcbec88a80d`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off.

All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme.

See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open.

The editor now labels the input “Draft” beside the value. Updated source SHA-256 `7921b325c7e95aadb0dac41ad7c3473d552fa74dfad398ad3575dbbbaa91a842`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback.

The short-height layout now includes the 640×172 panel. Final source SHA-256 `6ee04732161accf5503dc12e77e9451c13baf209bdf215a9db35b0741197e07f`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.
