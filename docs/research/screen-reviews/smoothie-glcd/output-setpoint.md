# Output setpoint default

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `cfcbd14554c09884b02c418f9debe2e0ac202443cba5aa558a710be7654aea30`). The default Hotend °C title, zero input, signed five-degree steps and separate Apply and Off actions fit. Readbacks require scrolling. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

## Browser initial 1280×720 desktop

The zero editor, ±5 steps, Apply/Off, both unset readings, mapping guidance, configured output and configured units fit above the fixed footer. This earlier capture presents Apply prominently even though the guidance says requests require an explicit mapping. The retained replay script configures an explicit Hotend mapping in Celsius and advertises output capability. A prominent Apply button is consistent with that mapped fixture. The current unmapped rendering remains unverified. This was a visual assessment of the historical initial frame. No machine action was invoked.

[Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `762366ae75efd42cc8b1973b6dafeb1cbadf933176707dd4d614cf70952a7253`.

## Browser initial 256×144 compact

The zero editor, signed steps, Apply explanation and both action labels fit above the fixed footer. Readings and mapping details need scrolling. No machine action was invoked.

[Capture context](../inventory/six-families-browser.md). JPEG SHA-256 `935d7edb2bc4d04dcde7e0fa0aca7d6c46a7e19192add875b1727f9ae18f19a7`.

## Research-led output delivery update

**Disposition: improved, partially verified.** Source SHA-256 `0149b4b9c27e1bbece16a5752a9cd392cc7a688eab22759e64f1ed1fa9fb6f52`. The [screen design rules](../../../screen-design-rules.md) call for separating actual readings, draft values and delivery outcomes. The shared editor now fixes delivery feedback above its scrolling fields and guards repeated submissions while preserving access to Off.

All 30 final-source simulated journeys passed across five output mappings and six display presets. They exercised draft cancellation, disconnect and reconnect, a single Apply, Off while Apply was pending, acknowledgment and refusal, and Back to the synthetic caller's focus. Both messages fit the clip rectangles while both requests were pending and after Off was acknowledged. No machine transport was used. The package's Hotend editor also passed the real browser text-paint check for concurrent feedback at four constrained geometries with the authored theme.

See [coverage and packed-target evidence](../coverage.md#output-setpoint-feedback). Native panel painting, additional themes and physical input remain open.

The editor now labels the input “Draft” beside the value. Updated source SHA-256 `9a452cce72ed4e9ce620aa4339f4cc024e856041cc23bb652a52f7eb654243db`. The same 30 simulated journeys passed on this revision and both delivery messages remained visible during concurrent feedback.

The short-height layout now includes the 640×172 panel. Final source SHA-256 `1a0813bba581065f54bc76ac71aab4d9c0910c7d92b0181c4fb323b319bfe912`. The five output journeys at this size passed on the updated source, and the Chromium Hotend check showed Draft and both mixed-status captions fully in view.
