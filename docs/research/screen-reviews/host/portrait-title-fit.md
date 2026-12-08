# Compact-width title fit

At 172×640 the existing generated header takes the compact-width profile and forces the title to one line. About, Running adjustments and Interface preferences all ellipsize despite ample vertical room. Connection fits because its title is shorter. The height-driven micro profile begins at 159 px and has a different constraint.

The native pilot gave the compact header a 20 px minimum, measured the title at its allocated width and allowed two lines. CNC About, Tune and Preferences then displayed their full titles at 172×640. Back and Stop remain in the pinned footer, and the first controls remain visible. The 319×160 pilot kept those titles on one line. Captures use the native frame-dump renderer and Blueprint Dark. The three after images below are prospective layout replays with scratch YAML. Final generated asset, pack and cross-family checks are pending.

| Route | Before PNG SHA-256 | Pilot PNG SHA-256 |
| --- | --- | --- |
| [CNC About](../cnc/about.md) | `cfd905c5e7773f60cd27b8b32efd9d600e88b829259fe69c6f2c4b114902b4ec` | `2e6a3cea98e678a6b98693f8f43e2cc9707ae34f9bdf332ee8165186bef7f887` |
| [CNC Tune](../cnc/tune.md) | `ef97ac7b8fe4d6d3cc47032e365d546bffeac70f2f975b80e555a16b8a56016b` | `aa82fb7e68ea8de4a8f145a60806f7dcda8e17b37a4c01ead7200457b8a8e21a` |
| [CNC Preferences](../cnc/preferences.md) | `04ddcabb7315fb73297aa6e49442d28107535dd4f8f5e77c0538dcd5d8f7655b` | `c1b392ada9651b3d2bbed09dd08cc190c27103c5d6a4b12cba868a0fe9a4f3ac` |

## Regenerated output

The canonical generator now uses a measured title with up to two lines for its compact-width layouts. Only the height-limited micro profile keeps a fixed one-line header. All 2,278 qualifying headers across 1,449 files were reconciled against regenerated source. The existing YAML outside the header fields was preserved. Native renders from the actual working-tree source matched all three 172×640 pilot PNGs exactly. The 256×144 Preferences and 640×172 Tune controls also matched their previous renders. The 319×160 About title fit on one line. All 10,150 unique screen packs compiled with zero failures, 2,030 per target including adaptive, round, 800×480, 172×640 and 600×450. The worker checked each pack's recorded file size (build receipt `c00ee08ec3b546649effe1f03cbc87f9`).

## Manual console

The standard two-line title still ellipsized “Manual command console” at 360×360 in Printer, Universal and CNC. The displayed title now matches the existing “Manual console” menu label across all 11 authored families. Three browser families at each of compact, round and desktop verified the title candidate. All nine pairs kept the same footer geometry. The round samples previously displayed “Manual / command…” and now paint “Manual console” in full. Only the title change was substituted in that comparison.

On the 172×640 native CNC scene, “Send committed command” also broke and clipped inside its compact button. The changed “Send command” label fits. The commit instruction and the send enable expression and action are preserved. No console command was committed or sent.

| Family | Round title before PNG SHA-256 | Round title pilot PNG SHA-256 |
| --- | --- | --- |
| printer | `178d2f8f2e6e84b447026efdb7c8a083865d22f1cd5e6e190bb485aa0882d550` | `961484f81092523faefa37e9a60af6f19ad7856a40ef6c42d3f284a2228a0e7b` |
| universal | `449bc8dd02a36bc1e77b9113d1dc4540ee53d237d66775c9d45682a8d433dca7` | `9a305ad7da4980bd7bef75aae808d6c43de4b4ac59d2f235d55c8632c5ecc5f4` |
| cnc | `6ab447d745070a5fadbd21b8a9c23c4e6ecb5f2668a1e4896f5674e579d15636` | `0acd3a5c4b4c75be3f42e6a6d41842074081b20230ca3014d37ef4797cf2099f` |

Native CNC before PNG SHA-256 `5ce6593e8dd3ce8724249953ce3538dea69a83a3f9020156bd0278a72e4bb42b` and source repair PNG SHA-256 `7604f33be51f633acfe7b499a85746a2ef1fee937f309da0dec6d800c6baf4b8`.
