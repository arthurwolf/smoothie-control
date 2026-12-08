# Shared guide headings

The first body card repeated the screen title on Build surface, Motion-system inspection and Maintenance record in the Prusa desktop browser corpus. The shared guide author in `examples/interface-sets/design_system.py` now puts just the existing lead text in that card. The outer title, steps, links and footer still come from their existing sources.

Compared isolated generations before and after from the same authoring inputs. The change reaches 51 routes in each of 11 families, for 561 YAML files. A three-way reconciliation preserved existing worktree formatting and edits where files differed from the baseline generator output.

## Affected route names

`alarm-review`, `artwork-review`, `build-surface`, `care-motion`, `care-record`, `care-surface`, `care-tool`, `chuck-review`, `clearance-review`, `connection-review`, `coordinate-reference`, `cutting-review`, `datum-review`, `drawing-finish`, `drawing-preflight`, `drawing-review`, `enclosure-review`, `fan-review`, `first-layer`, `homing-review`, `insert-review`, `job-cancel-guide`, `job-path-review`, `job-pause-guide`, `job-ready`, `job-recovery`, `job-resume-guide`, `laser-finish`, `laser-focus-review`, `laser-material-review`, `laser-preflight`, `machining-finish`, `material-path`, `media-alignment`, `milling-preflight`, `motion-step-guide`, `network-review`, `offset-review`, `pen-inspection`, `print-finish`, `print-preflight`, `probe-review`, `sd-review`, `spindle-review`, `thermal-review`, `tool-inspection`, `turning-datum`, `turning-finish`, `turning-preflight`, `workholding-review`, `z-offset-review`.

Matched render, navigation and pack evidence remains open.

## Native Linux comparison

The same renderer opened the before and after sources directly with `frame_dump --run`. All captures reported zero failed reads and missing assets. At 1024×600, Maintenance record in Material Dark retains its lead, inspection directions, controls link, Back, and Stop. At 256×144, the lead and inspection heading both fit and the next line begins above the scroll boundary. The compact view still needs scrolling for the full inspection text. At 360×360 rectangular, Motion-system inspection in Blueprint Dark now also fits the controls link above the footer.

| Screen and geometry | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| Prusa Maintenance record, 1024×600 | `04525c5b49e8be6a56ad7ed6c0c1ee48af1a9840426d49452d1e907a1ab3a940` | `ddac5c1dd95834797175f87a0d9194abf3a8e2efff03dae224caba9b59353e57` |
| Prusa Maintenance record, 256×144 | `e0d634a05548d7677d14482b8218e8345aa0454a3572db807848f623d69a1dcb` | `950bd64d963d1c1e9a0959ee8ec545f0611d71d62f45b9f035adde9a70a6b60d` |
| CNC Motion-system inspection, 360×360 rectangular | `6206782d5f85070b33199e27c1d366e1edf9aa6cef10d21812814034f1a0d372` | `22295b21034f19c168724d7f6a0b08bd0957bf50d0f967f6c52e94a241b59da0` |

On the repaired 1024×600 Prusa screen, tap (500,200) to open About (PNG SHA-256 `0d61b471016c2c751cb668766b0167cb330a613dc1919890a8fa87382afb1064`). Escape returns to Maintenance record with focus restored to Open relevant controls (PNG SHA-256 `c7d359074f57efba1ff869d3fc85ea9219fef48adb15a06a8c6137c87ad3e5fd`). The Stop action was not invoked.

## All affected sources

Parsed every affected current YAML file and compared it with the regenerated candidate, including cases whose formatting was preserved during reconciliation. All 561 match the generated semantics. Across their default and conditional roots, removing the duplicated title node from each applicable baseline and accounting for implicit node ID renumbering yields exact tree equality. This verifies 1,734 removed title nodes, with the lead copy, inspection steps, accessibility labels, conditions and event actions preserved.

The historical desktop browser baseline also shows the repeated title in three Plotter consumers. Drawing review retains the scale, origin, units and media instructions. Media alignment retains the drift warning and inspection steps. Pen inspection retains hardware checks. The per-screen notes record the baseline hashes. [Drawing review](../plotter/drawing-review.md), [Media alignment](../plotter/media-alignment.md), [Pen inspection](../plotter/pen-inspection.md).

## Pack qualification

The remote pack qualification receipt `1d1a5fe25d6b41d091a00afef28c061f` returned 10,150 successful compiles and zero failures. The result rows include all 561 affected guides at each of five targets, for 2,805 distinct guide and target pairs. The remote job verified the produced sizes against its result records.

## Matched browser replay

The existing browser qualification bundle loaded either the baseline or regenerated YAML for the two guide routes on a task-owned offline loopback server. The bundle and other assets were held constant. The browser engine reported two title nodes before and one after on each route at 256×144 compact, 360×360 round and 1280×720 desktop. Twelve PNGs were captured with no uncaught browser errors. Preview scaling changes the PNG pixel dimensions.

On the inspected round Maintenance record pair, the lead and inspection card remain readable and Open relevant controls is now visible. On the inspected compact Motion-system inspection pair, the lead and inspection text fit, but the scroll cue overlaps the controls caption at the lower boundary in this older browser bundle. Recheck that cue with the current renderer before attributing it to the guide repair.

| Route and preset | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| Prusa Maintenance record, 144p | `4616b6177b11161d0b8f6094ce12ec44e8319580ea6182eda351bf8bf229c02b` | `a459bbe76230ec9dee4bd3424d07a9e13ab06b6c5de685e6006ea5a8c8f5530c` |
| Prusa Maintenance record, esp-round | `768591f86a31f8e3304dddcea70fe11fb705572b1f266231ce6c90bdc70f4c27` | `587c03cbcc48fd5478af47c70240fe5feffaafa6666ba7c04457643a54b8167c` |
| Prusa Maintenance record, 720p | `0a54f0910dbad0fabb86e3180f8ea099c5a335fc85986717bd427ef78cd2c8ad` | `66f3f3983ba01177d3e7116fd04ed1aeb23f887804d5dc60307e02e4416adc76` |
| CNC Motion-system inspection, 144p | `42696908e0ba80f72862d9a7a7602e68259166a8048acb5a52dcdbce41d2e7a7` | `531b72192b09eb60b4710999038a96454a5b8eb8e162bf8257375aac12a365e7` |
| CNC Motion-system inspection, esp-round | `03459bee914db95b4136e44cd81cfb7dbf67af8036bb1b70782cc23d86549b26` | `634bbc3a81133add35fb52ce665aaec0d300117eb5a5ac24dd4653afe7982e06` |
| CNC Motion-system inspection, 720p | `d4bc3fef7348638ef2296b2f904b4edd7879b245f9ddbf2228fca00fcff194d9` | `1384cb35c8f61e65f2a5c89ab60fd302ae9eaba02d31296dfdbb5750790e46ae` |

Visual inspection of the full six-pair browser comparison confirmed the title removal on both screens at all three presets. In both round cases, the recovered space shows Open relevant controls above the footer. In both compact cases, the older browser's centered scroll cue overlaps part of that caption at the viewport boundary.

The current Linux renderer at 256×144 with Material Dark places the scroll cue below the first visible text region (initial PNG SHA-256 `47a7224c651ec52776316fa42c01cf441fc14be00b3517f2797ba5b3a4d0f7dc`). Wheel ten detents down at (130,95) to see all inspection text and the complete controls caption. Back and Stop remain available. The up cue stays above the visible text (scrolled PNG SHA-256 `4e6b530ea23fa6317f7e50af0ef99d69f7a3fff34009efcea05274287ca69b3d`). Both screenshots had zero failed reads or missing assets. This resolves the overlap in the tested Linux case. The current browser replay is still needed.

The current browser qualification bundle built successfully (remote receipt `c5c5fb18aa344e68bcd85477892558b6`). The returned archive matches the dispatcher digest `0a5f7d5ee1bb9c70b3c205105e2037d4ee2c04b85c9ed9be91046dd676fae263`. Both bundled guide YAML assets match their current authored files byte for byte.

The current Chromium replay passed both guides at 256×144. At the top, the visible part of the controls button ends at layout y=118, where the six-pixel bottom cue begins. After a downward wheel event over the body, the complete controls button occupies y=100–118 and the top cue occupies y=14–20. Both guides report the same geometry and neither has a cue intersecting its visible controls caption. The CNC scrolled capture visibly confirms the clear caption and fixed footer.

| Current browser guide | Initial PNG SHA-256 | Scrolled PNG SHA-256 |
| --- | --- | --- |
| Prusa Maintenance record | `db75606f0056cc88f6fa440280e004c2e3ad06c81dac33e243aff84cb0c59b00` | `a10a5727a127b012df22fead4c68aa08de443223daf8d70c27a269ed303fe5f0` |
| CNC Motion-system inspection | `d1363c31ac8e7eb1937d7fda92f836707f1419a8d9e1abca00d50ebbd440eabc` | `3fd20565a431ae52c5ab107d5ed5e38b29a202fd584853a1d65aa84f83a25fa5` |
