# Output Reference

Historical round browser first frame at 360×360 with the synthetic profile (JPEG `50044433abf5c4228c6f91c5d480d69ce17c1918d63637f8ac182985eadb5511`). Three complete destinations are visible. The fourth begins at the bottom of the scroller and the historical header says Output…. Recheck both the [round title and indicator repairs](../shared-causes.md). Back and Stop remain visible. No action was invoked. Current runtime, other geometries and interaction remain open.

In a rebuilt 360×360 logical browser preview with no connected profile, the complete two-line heading and the Back and Stop footer rendered, but the body was empty. The entry is reachable from Workspace guide with all four destinations hidden. Wheel scrolling left it pixel-identical. Baseline PNG `a9119b3ba852e1b49fd4681db8d8a49dd8de294d08287fa3503ed97522a4386d`. The shared author now supplies an empty-state message based on the same availability rules as the destination links. The matched browser checks below passed. Final pack verification is tracked in the shared ledger.


Matched browser replays used the same renderer and the regenerated YAML for the candidate. The empty notice fits completely at all three sizes. With the synthetic output profile connected, the notice disappears, and all three populated before/after frames are pixel-identical. Fan-only, bed-only, and a profile with all mappings off also passed at the three sizes. Only the corresponding review destination appeared in each single-mapping case.

| Empty browser preview | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| 256×144 | `afcb7ba95787bd6d081b6bbf0cd482e72b0f32633571b596c3153a254e9e6747` | `d2d6640c7b033c68d15724ff1122c66166619d6b8f9cb043684152907dc5b7d3` |
| 360×360 round | `a9119b3ba852e1b49fd4681db8d8a49dd8de294d08287fa3503ed97522a4386d` | `dbdad396ab07f8c46c8088149d044d72c17ddfcd94af71d64c85418adc849697` |
| 1280×720 | `60fb66a2d077947602b6cc71a85752d0389a1df70e4de07d0cc356837b211d69` | `d2681509f7541baf13cffd7c2f1a2a717902e0d4b068f7a65ff5a1f00769aaed` |

A separate Linux-native Material Dark replay used the same before and after sources at the portrait long-bar, small rectangle and Raspberry Pi sized viewport. The whole empty-state notice fits at each size. It wraps to two lines at 172×640. Pixel changes are confined to the notice. This is headless native geometry evidence.

| Native viewport | Changed pixel bounds | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- | --- |
| 172×640 | `(4, 28, 121, 59)` | `472d8ef6334d8dd34f8052c5bd49fef25b555b87f8520cbfc88d487d5853bb8e` | `94f2fa05f0abf1801a85539ed80f1f80e723dc9f4a1fa0d3d16b3cac21813541` |
| 320×240 | `(9, 52, 247, 65)` | `67b901b7e9ccd891910e05a380036f375feb6f9f29c22bbeebed39e4b011dd93` | `1e49d06be72a28e13041f4e274b2eaeee212c6f0896ed4940f5df8122b598070` |
| 800×480 | `(9, 52, 247, 65)` | `9ea683d6f0e7f44a9449bf05a25a096d90be929c2af49bc99fdd4fa1473f11b0` | `c8859fce710d6678ee6ffc015face5f6bc12514f221738a9612a5679da8a332e` |

## Historical compact browser overview

256×144 engine viewport, 384×216 retained preview, synthetic fixture. The retained JPEG is byte-identical to the [inspected compact frame](../smoothie-glcd/output-reference.md#historical-compact-browser-overview). No control was activated. JPEG SHA-256 `b69a58acf9e1aba5158d638321a1813e12dd89086247043290f261207adc10ca`.

## Historical desktop diagnostics overview

1280×720 engine viewport, scaled preview, synthetic fixture. Byte-identical to the [inspected initial frame](../smoothie-glcd/output-reference.md#historical-desktop-diagnostics-overview). No control was activated. JPEG SHA-256 `43f3ab3b3fb1f0cef07be1da1fac0f6ce5e3480ab059fe9e8c447cc635202aca`.
