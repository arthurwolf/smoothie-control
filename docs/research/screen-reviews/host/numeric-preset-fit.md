# Shared numeric preset labels

The historical 256×144 [CNC Feed presets](../cnc/presets-feed.md) and [Flow presets](../cnc/presets-flow.md) split values across lines. Round captures break the percent glyph onto another line. [Preferences](../cnc/preferences.md) reproduces a similar issue with default jog step values and their mm suffix.

The shared generator now uses its numeric preset row for override presets, Preferences and the previously repaired Jog axis rows. The visible buttons show the numeric value. The group instruction carries the unit, and each accessible button label keeps the value and unit. Minimum button widths are 44 px for the percentage presets and 54 px for default jog steps. Compact rows can wrap entire buttons.

Regeneration updated both canonical screens in all 11 interface families. A parsed comparison found 646 updated preset buttons. The only additional changes are the nearby unit instructions. The 11 Jog axis definitions remain structurally identical. State values, focus IDs, navigation, conditions and machine requests are identical, including the separate Review and apply route.

## Browser verification

Replay the browser qualification harness with the synthetic CNC and Universal profiles and select Preferences and Feed presets. Set the display size to 144p, ESP round, and 720p. For the shared label comparison, use the same browser bundle from receipt `c9ba73d59b204e04811b52e8f43fbb1d` and substitute only the current generated Preferences and Override presets assets in the local server. The current YAML includes the separately verified standard title change. Later snapshots can retain the requested value selected at the previous size.

The 12 enabled comparisons showed one-line candidate labels on visible preset buttons. Each candidate visit used focus reveal and clicked 125% or 0.01 mm, then found the new session value in the requested or selected readout. The fixture observed no motion or override commands. Flow returned the capability-gated fallback at all six visits in each phase when the fixture advertised no extruder. A second replay enabled the synthetic extruder. CNC and Universal Flow each passed one-line label and local requested-value checks at all three sizes. The first combined run timed out after switching to Universal. An isolated Universal run selected a different value from the last one used and passed with zero motion or override commands in the synthetic trace.

| Exact browser comparison | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| CNC Feed, 256×144 | `b4a7f403328b1e321dddfcc0f783e222939d31d2401628b834558530743828a6` | `497e306c3462df2eb0399a545f9086eb0ed9ebf16fbeea2ff56a02e23a48b18a` |
| CNC Flow, 360×360 round | `d6182864f8c94c5763dac0e0885828d13bacd66fb28a6acb7e38ac0174b950df` | `d4bfdc8dd3f879c7aaf68c3e113167bfb966e3206507c876c8b52198662af9c5` |
| Universal Flow, 360×360 round | `d6182864f8c94c5763dac0e0885828d13bacd66fb28a6acb7e38ac0174b950df` | `bf6dd329c5420e52cc94d5ec7fe4e3eb785cef4b95c2ff591e29a2f109ef3683` |
| Universal Preferences, 256×144 | `fe0e0bba6aee51e3219e04dc31b61b0608b6f735e9be352f7c97f05489366b81` | `fa0eb321a31e06adb0eb77e38d89a025c51029254dccd29f7fbe438511eff0f9` |

## Native Preferences verification

Use the corrected Linux native renderer from receipt `ccb218aaaf574f3fa7e63dab9783417a`. Supply the family icons and restore just the old button captions, minimum widths and unit instruction in a disposable Preferences baseline. Run `frame_dump --run FAMILY preferences.yaml OUT 256 144 --theme themes/blueprint-dark.yaml --wheel 120,90,-2` for CNC and use Material Dark for Universal. Also run 172×640 without the wheel. The fixture stays disconnected.

Both long-bar captures show the numeric values and adjacent millimetre instruction after the change. The larger buttons wrap two per row. The long-bar heading still truncates, pending a separate title fit check. At 256×144, both initial frames need scrolling to reach the presets. The wheel replay exposed all four candidate buttons in both families and the footer remained reachable. The upper scroll marker encroaches on the visible row edge in this fixture and needs a current geometry check.

| Scrolled native comparison | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| CNC Preferences, 256×144 | `4a3c23e3ea6e29c8b8c9b2e6fed3316633affb2a94874bd8baf8a4aca47787cc` | `821192e8e42f3245d97dbe08f421d6362816d9ed62972eb4428dd8ba3f7fa7a4` |
| CNC Flow, 360×360 round | `d6182864f8c94c5763dac0e0885828d13bacd66fb28a6acb7e38ac0174b950df` | `d4bfdc8dd3f879c7aaf68c3e113167bfb966e3206507c876c8b52198662af9c5` |
| Universal Flow, 360×360 round | `d6182864f8c94c5763dac0e0885828d13bacd66fb28a6acb7e38ac0174b950df` | `bf6dd329c5420e52cc94d5ec7fe4e3eb785cef4b95c2ff591e29a2f109ef3683` |
| Universal Preferences, 256×144 | `95eeb7b6f3847944d915e8f81771026ceb512e6c8fbd3ec5bc8270f65626ec88` | `265a2adab3e02f976db1cb0ee0869e71c7c39d16e603fc478e4faa61f4369f98` |

## Pack verification

The remote compiler returned 275 packs with zero failures. The run covered 11 families, both canonical routes and three override aliases, and five modes: adaptive, round 360, rectangular 172×640, 600×450 and 800×480. Local readback confirmed each returned file's header and size against its compiler result. The remote build receipt is `d16d8ecd11f64f29aed62188073ab2b3`. The first invocation exited before compilation because its output directory was missing.

Additional themes and physical interaction remain open.
