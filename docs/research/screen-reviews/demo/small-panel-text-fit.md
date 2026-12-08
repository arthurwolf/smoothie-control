# Printer demo small-panel text fit

The canonical demo author now gives the shared tiny advisory and home footer enough line height, uses a shorter advisory on compact tall panels, and fits the temperature action next to its icon. Display settings keeps the timeout unit in the field label and explains zero below the row. The temperature action retains its accessible label and its two authored local session actions.

Run `PYTHONDONTWRITEBYTECODE=1 python3 demos/3d-printer/source/author.py` and render `frame_dump --run demos/3d-printer ROUTE.yaml OUT WIDTH HEIGHT --theme themes/material-dark.yaml`. Use the native renderer returned by build receipt `af6a7c7ba242492d860bc6c174609f25`. Five routes rendered at 172×640, 256×144 and 600×450 with zero failed reads and zero missing assets. The visual inspection confirmed the advisory, footer, Timeout and heater button fit in the reported problem geometries.

| Verified frame | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| Display settings, 172×640 | `542ddb03faf0f659fa4818780bf35208dad5e5af5a49251acc888fd88b43ca33` | `bdd64ffae62359de3a72a22e9921dff41f879f99e1ff33becf124d0642a8cf8f` |
| Temperature, 172×640 | `82b6e1ac575c347dad74c18b8ed110b8e145f29fd8efd737670b84bded375530` | `42536b517e825c3c594fa027c54a01a8a604159bd25b774fa792047f5d62ddf9` |
| Printer status, 256×144 | Historical tiny footer and advisory were clipped | `333b3ed6a203ded1f64a5a9581f5f106648e0428f1f8a0b5961b8fad2eb2f680` |
| Prepare, 256×144 | Historical tiny advisory was clipped | `224cf784df161f945178f803dea87c100b09004b16aeba6fd450a3f09ac7a08e` |

In the local simulation, tapping the temperature button at (86,242) focused the full control. The capture does not prove an update to the separate displayed temperature target. The scroll marker still crosses Temperature on Prepare and has its own [shared finding](../shared-causes.md). Browser and physical checks remain open.

## Shared advisory verification across all demo routes

The current Linux headless renderer produced all 72 initial frames with zero failed reads and zero missing assets. At each geometry, all 36 RGB crops match the advisory pixels checked on the reference screen. This verifies that the shared header fit carries through the route definitions at these two native software sizes. Other screen regions and physical target behavior require separate checks.

- 256×144, crop `(3,23,251,38)` SHA-256 `550b09a0fec9d0d897d5aca2fa96a70eaeb031a0f41be170ab350bc4f56ff72b`
- 172×640, crop `(5,31,167,48)` SHA-256 `7ec3f78676b08afcd5c5fb762efee5482fe9b9820970039da7e617b6cc39c1c8`

| Route | 256×144 PNG SHA-256 | 172×640 PNG SHA-256 |
| --- | --- | --- |
| [about.yaml](about.md) | `b11d77977af2a6b19df686556eecb479b6ee2c5ea4052464082563ae5a2a9ef1` | `f96c05c07e686331be21c83fe113f2ec71a89a1b7ba87f483088f4247cb2fbdf` |
| [complete.yaml](complete.md) | `7c1ea873c4f635f8109602d96d41a3a75eab133443fbad1fa2d28936de00d3e2` | `cce2293bd41e48c106a1317de94e69dec455f92c4df10cd3a8c881da83d731c8` |
| [demo-move-axis.yaml](demo-move-axis.md) | `ea8ef2f2d300f3ccd4a429bb19e838b7f1de34fb145fe7ff800f3e79b6284618` | `77e935983fe70820bb87a5916392275fe5472fa2d571409dea7bc678b60cd386` |
| [display-settings.yaml](display-settings.md) | `55be236444c711114980e12a813f0f594896aca4223e416fbf86de3b414ed295` | `bdd64ffae62359de3a72a22e9921dff41f879f99e1ff33becf124d0642a8cf8f` |
| [extrusion.yaml](extrusion.md) | `11804966c1219313bec7069368cfc6d39540429c008a38c2b651813b761389ae` | `7f3877170838f66a6cfe9ae96ed87f3c08a991c2cecc0b5c129114951542dc23` |
| [fan.yaml](fan.md) | `2951a2f06cb0235a0517f19a3cb56215306beda0dc2c7c55e2a4149db328d6ed` | `6f91010b56308fc844bd6f11a149500ab09e8382c885133c6a7682fb7267daa8` |
| [filament-guide.yaml](filament-guide.md) | `5b3f20ce22576fdb4f59d58258788d3901618730c10b9d0f07c1b223b4ebcbd8` | `3053c3aa4dbbebda50f70ede58230a1d587a604f8bb1dc8c4efa1fe930ba6955` |
| [filament.yaml](filament.md) | `755cfb1a7d7397a04ba5b5d8cc90dafe3d024867b2566a8403c6b39f28adc223` | `825ca44189f2a1631afc40e894898d9d6ebe1cef33c666eb3b140c2d0e588533` |
| [file-details.yaml](file-details.md) | `e46ce58d8b00de199323b2581cf9e8b6010819ed08d93f4c5e1b4402b3394b0a` | `a90acbb34a58b3017f15b9b10bde5a2a358c86f30f953504eec85e726e421696` |
| [files.yaml](files.md) | `d8451ada537f0f87892d84165a8e35cbdf6b5bec61a5fbe9139a4b72e928ca02` | `29c26f6f85bfd36a20dca203c33032a128c13fcf9593f978aad2771838770fde` |
| [home.yaml](home.md) | `333b3ed6a203ded1f64a5a9581f5f106648e0428f1f8a0b5961b8fad2eb2f680` | `1b2fe5d15816b16b1aa40a624ef40e994856158f55ae13512415b911e3e4ac27` |
| [homing.yaml](homing.md) | `67cc18233027ed1bdb657d42a769087830284a9d7cfc180d4eda9e66725d2952` | `eae9fc45e2a0ea8d7c64427cb6178202e092ed5ec2e4e02cdc174aee00f44008` |
| [level-point.yaml](level-point.md) | `16e63c2d43f5e331788b6a5a3e134f02038307768aeadb5749cc459a17218ca7` | `b39ad95fd0c01a5f90a3f95800558e416f3b471306259768eeb33921daaba7e1` |
| [leveling.yaml](leveling.md) | `aac6c3e2ac480b4f86171acd9715c0a32ec85e2583b663e33fa6a5763ed3c4d0` | `981b2ed069d857337b409af6ed05858ab118d51d04518fc577d380cbb9497ceb` |
| [live-iss.yaml](live-iss.md) | `148592535eab7b636fdf1925a5d3efb5640294647092be2beae763c8f4a8e6c1` | `546fecc8b896031677b8570494b13eb89260b3f14d7f5368605fddbcde02bec8` |
| [load.yaml](load.md) | `5b3f20ce22576fdb4f59d58258788d3901618730c10b9d0f07c1b223b4ebcbd8` | `3053c3aa4dbbebda50f70ede58230a1d587a604f8bb1dc8c4efa1fe930ba6955` |
| [mesh.yaml](mesh.md) | `d89d5845c66934ef2cf3ca832a8c34853fac40b62243164e10894cd1fa301e86` | `fffaa4b10e2b0e32db3bb52bd65ca8480c1560e71cbe7123532722da8038a4c7` |
| [motion.yaml](motion.md) | `066f157329454fe28518a5e53b02bcad6874f55cbd25b1499cf8224d14473566` | `d407fee13e1db092e16023fbb56ad3494fb72f7254a967c90c5c17ca632c8758` |
| [move-x.yaml](move-x.md) | `ea8ef2f2d300f3ccd4a429bb19e838b7f1de34fb145fe7ff800f3e79b6284618` | `77e935983fe70820bb87a5916392275fe5472fa2d571409dea7bc678b60cd386` |
| [move-y.yaml](move-y.md) | `c676add8148f2251b8487ec879c61146341860544c66e24a4cfe08a21d92e9e3` | `d323ce36e3e74d18dbbd7818b3cfa258e24cc1f945560bc76969349cb5adb090` |
| [move-z.yaml](move-z.md) | `cbffffe92748c99afdd240e1108b6e879da8b699954a22a103e08b74d01778b3` | `6016181c0090abd8b80cfbc9db30459b23a0975c278891cce7790b67e5972db4` |
| [move.yaml](move.md) | `861a0abba9811749edeaa30e8c55e1b8975f6e589bee0201642a52c7b8fd39cc` | `3160becd4cefd5d23b6457691e44b51497965e705879cef0a008373c3401b6e1` |
| [paused.yaml](paused.md) | `5431ec3dd8e012cfe912977b5b6c29ade49f7f198136760b0fdf57a528301f09` | `bcb3f89ea5ec2c781d3551d564d226aabe492197a0038444225333ef9dc9302b` |
| [preheat.yaml](preheat.md) | `e3daa076463bbbeeb5fcb9e149e880ace2931808b653f0fd03b37fc4b39c600a` | `29bb4c9eb4979d7c4dd074f55ab675d67f21608c6dc9edac46dbca32e3b4057b` |
| [prepare.yaml](prepare.md) | `224cf784df161f945178f803dea87c100b09004b16aeba6fd450a3f09ac7a08e` | `01fa31a613f2f2739a78302df953e176643ee8b41dc799c872df27b9b57f1f84` |
| [print-confirm.yaml](print-confirm.md) | `0ee947019a6c5d3266cafaf8508095261702b2f49f0d9783b4cfcf757fcb84e8` | `65489785aa5c3f2130b8f9968aa6ecacc18bea5e8e95b2a4dbe3b2dcb83564a6` |
| [printing.yaml](printing.md) | `1155b4da0f406220e4b04aa3106151c8fc0b6aea4b0bb7914fc06672500dccd2` | `018f14a60159069df4c7da8c6b765f4f597eee71b3a91e920eda94583948c000` |
| [settings.yaml](settings.md) | `5565b12953e8f64fa9b7906869db9b4497b4740f96c6a0a5d85faaa423136bfe` | `529af13492edd91aa76abf25ace74000da6979c8808f5a52f4ce65b32d37a11f` |
| [speed-flow.yaml](speed-flow.md) | `9d6948f35a18c135bfee2d7d5b533efa4926a9b285da5052e04ad6b6e12c0e05` | `a5a6aef42e7a41e67d750b38ea2e0d01809ef1a994a1365219bb88098d93ae28` |
| [stop-confirm.yaml](stop-confirm.md) | `e55d553ff541935dfb8c1ea034f1fa4ad45f789400872a03d34dc250f9a2ab64` | `9bfa9ff326430c4ff30588fd3f63192f92ddb3f1b9a3f9fae677fb5c197f0f9d` |
| [temperature.yaml](temperature.md) | `80f8ced3f5e713d5358e78d9d65e4460480388693767a42c5e41e4d2a5002d45` | `42536b517e825c3c594fa027c54a01a8a604159bd25b774fa792047f5d62ddf9` |
| [tune.yaml](tune.md) | `43b77a050f2e1a042d206175a7143e61622dee1a01d72758991cb2e8fe4741f6` | `bd5d0a875dfa3b274260d363c7432f536356681857c442903a3f2c524ebf95f7` |
| [unload.yaml](unload.md) | `0cb67d829e602782053a6b42992190eba78705be1df3982f77436fc68fdb6100` | `0306ad22d58cbf8946be903c027c35c25296c5997b74d25d65e3d5dacf73ce81` |
| [wifi-networks.yaml](wifi-networks.md) | `9c2039cd2395b805262d02bfbeb8412753ccbc76cac2d2b08af37a766bc151c9` | `902cf1811706cdec7e9cc915eae894536d0221ffb18685906295d6e821c7a1fc` |
| [wifi.yaml](wifi.md) | `b47b0a95ab38173b341fafa9bc188752e3668d56275ace33ff32513ceeec3f84` | `85f6ff7cca3d94bbb1cdb825414bcf2bac9676cce2c8061a219c1a0858062d59` |
| [z-offset.yaml](z-offset.md) | `af2f1b2fa7622c71977ff92ad015f2df0b67a186766b8bb5527cff73e66ee7bc` | `b60e3be61b88ae2ea6b7c09d3da88f6b8bdc6d3b2b823bd1f5832bc6fca4918e` |

## Compiled packs

The current demo and shared screen sources produced 280 nonempty packs with zero compiler failures under `tools/screens-compile.ts --target adaptive --all-board-targets` (remote receipt `07abca0dbc5245468794f689d69eafff`). Each of adaptive, round 360×360, rectangular 172×640, 600×450 and 800×480 contains 36 demo routes and 20 shared routes, including the two Raspberry Pi fallback routes. The build returned each pack at the size the compiler reported.
