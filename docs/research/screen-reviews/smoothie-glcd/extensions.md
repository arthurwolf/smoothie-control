# Extended Smoothie controls

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `b87c83b1acba284d81b3d4e0daadbb9c401c664bbc1c387a393b82ca55385c46`). The first three navigation rows are distinct and fit. The historical title truncates after Extended and the next destination continues below the marker. Recheck the [shared round title repair](../host/round-header-fit.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

## Historical desktop browser followup

1280×720 engine viewport, scaled overview, synthetic fixture. The eight destinations fit, but a full-width Stop row repeats the fixed footer Stop. Both authored actions route to the same Stop request screen. See the [shared duplicate finding](../shared-causes.md#duplicate-stop-on-more-controls). No control was activated. JPEG SHA-256 `666eec64f932c0f2a466bffa14bff4adac2d998b3f00e998d699b026c0f0ce2a`.

## Matched fixed Stop replay

Use the same browser qualification bundle for both runs (build receipt `16505e96514e4a00891b05b030a7357c`). Select Smoothieware GLCD and open More controls. For the candidate, serve the regenerated `extensions.yaml` in place of the bundled asset. The controller remains disconnected. The render model reports two baseline Stop buttons and one candidate Stop button at each preset. Keyboard activation of the fixed footer reached Stop request and showed Send stop now in all six runs. Send stop now was left untouched.

The inspected desktop pair shows the redundant body Stop removed. Compact and round first frames retain Back, Stop and the scroll cue.

| Engine viewport | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| 256×144 | `62e0205f4c0bb958a6cc5e77c8045a9bc6fa734bf67d3a0af5f69531e88648f9` | `b4a2d448d7785ab6652f1b3f0672a94b3ec6b2b8d23e0db2b6cf3567b67d3453` |
| 360×360 round | `94195424078b28892582d9ba9107204884348db737c13be22b08b7b667be4938` | `93a39508b5c8640c9e15b890c87ae4836a95b8476d5b277771424892d9af9db6` |
| 1280×720 | `e914b1eba981404f1c28371163dd89ee915f5d42ad0e0905256958005b60c126` | `b0aee988091bbfd1b1a4bac70543df7d98321fa0c9e0bcc009cb8e8f39e80fd0` |

### Scrolled menu comparison

A browser wheel event over the list reaches its lower boundary in both small presets. The final Settings row occupies the former body Stop position and is fully visible. The fixed Back and Stop bounds and clip rectangles match the baseline exactly. Keyboard activation again opens Stop request. Send stop now remains untouched.

| Engine viewport | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| 256×144 | `5461743c3db0c4e74dfcce2f09b3e653b952b548ace68a4db4603beb3c526c5f` | `d4cf87fd05bb5148d378993809a08676e1afdec14903872232a777abe8af268c` |
| 360×360 round | `8c1b6179de59e78a8a08b97b292b2ec0437fb3778749a41071ab202bf6c13d69` | `15d9461925d20cb2493fd9ed2cc04a1a78e9f2e5ed94168b5fc88b6378cc2563` |

### Historical compact initial viewport

Browser replay JPEG SHA-256 `95f011940769f3a5eaf0549787dbbb3ed735ec3890c752a2b3d6270d053da394` for smoothie-glcd. Task library through All preparation fit. Motion / offsets meets the scroll edge, and Back and Stop remain visible. The current shared destination is More controls. No control was activated.
