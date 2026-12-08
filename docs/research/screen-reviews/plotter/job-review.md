# Review job

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `35bacf24ec71fc2ff0633ba3e1591c234d4a57fe3a4f931d4da8e780951cb32e`). The empty and unknown states fit. The Drawing readiness card shows the media alignment, feed and clamp clearance check at the lower scroll edge. Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `e316381da408482c726a238da24e913052c9eeeec63aba0bffca131c442193c8` for plotter. The empty file status and all three Drawing readiness checks fit. Start selected job is visibly filled despite the empty selection. Its styling warrants comparison against the current [disabled accent qualification](../shared-causes.md). No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `d4b6055c53528d088f1a1aff9583d95fbeab544ac02ba5859bcfd2ae74049a3b` for plotter. The empty file card fits, but the reported state is rendered as “unknow” in the historical compact frame. The readiness explanation continues below the scroll edge. Back and Stop are visible. No control was activated.

### Current source with a missing reported state

The headless interface redesign harness served the checkout's Plotter Review job YAML in place of the bundled route asset. At 256×144 with no connected fixture the render model includes “Reported job state”, but the visible caption ends at “Reported job”. The dash for the missing observation is visible. Unlike the historical initial frame, the current frame shows the complete Drawing readiness explanation above the scroll cue. PNG SHA-256 `6986af6056ea8a9dd05eb207abdf23093b3127d09b371ccb34bb69f993754d24`. No control was activated.

### Rebuilt compact reported-state text

The rebuilt headless browser with the connected loopback fixture paints “Reported job state” and “unknown” on one line each. The DOM text matches the frame text for both nodes, and the PNG visibly retains both endings. Their assigned widths increased from 78.140625 and 39.390625 px to 78.15625 and 39.40625 px. Before PNG SHA-256 `8376f773aee0f2a94a6346b6c83387f5efe42c97b6d19541aeb30745e3ed6de2`. Rebuilt PNG SHA-256 `b5c89e185958b04b5849fdb6eeb53175135b2b64c54026b3a691ce6cfb26a3d8`. The rebuilt bundle includes other workspace changes, and the vertical geometry differs. The evidence qualifies the two caption endings, with a source-controlled comparison and other consumer replays still open. No control was activated.

### Isolated browser measurement comparison

Both runs served the same qualification bundle and the same checkout Plotter YAML with the connected loopback fixture. The baseline replaced the single rounded-width expression in the served JavaScript with the original intrinsic width expression. At 256×144 the baseline DOM breaks both strings onto hidden second lines. The repaired DOM retains each string on one line. At 360×360 round and 1280×720 both strings fit in both runs. The desktop screenshots are byte-identical.

| Size | Baseline PNG SHA-256 | Repaired PNG SHA-256 |
| --- | --- | --- |
| 256×144 | `7eacf2d42e7694795d216a8472742623f736c53a5ca0d57bf5f23a1bc630314d` | `79a98cccbbe5c036d6eeaa15fafbeffa2c1911cc3f47dd98088d29011c1732fc` |
| 360×360 round | `68021773ef89627b27d7c3497d307853865f5d952bac8d3b304c306c051440cf` | `e385b71aefb8af9afaff6da480973fab29343eebe05b9cb51b2709a64e22f5d4` |
| 1280×720 | `22c4f7a34e0c3ff8fea7d3041592b202dadbd00905e12ccee42c4e9def7ab292` | `22c4f7a34e0c3ff8fea7d3041592b202dadbd00905e12ccee42c4e9def7ab292` |

No control was activated. Unrelated consumers and the native desktop shell still need separate verification.
