# Shared Edit favorites

Historical initial browser replay of `shared/gestures-v1/favorite-settings.yaml` through the CNC mount. The [capture matrix](../cnc/browser-capture-matrix-2.md) records the initial default-theme scenes at 256×144, 360×360 round and 1280×720.

The unavailable-state copy wraps on compact and round. Round shows a cut-off Favorite label at the lower scroll boundary and landscape shows the editor controls. Verify the enabled editor, ordering, empty label validation and Back.

Additional themes, native rendering and physical input remain open.

### Historical supplementary compact mount

256×144 engine viewport at browser preview scale. Edit favorites and Favorite preferences fit, but the next label is barely visible at the scroll boundary. Back is visible. Exact JPEG SHA-256 `d35e70673f59a96e323d53fd043f55178d314d9773aff1bfff4d6c08c2b26a35` for these mounts: plotter, smoothie-glcd. No control was activated.

### Historical Marlin round mount

360×360 engine viewport. The preferences-unavailable message wraps completely and Back remains visible. Exact JPEG SHA-256 `116f4a9fd6db5d6b78ce4e2952589bbc5047d953fa62f803d41efb4fe250550a` for marlin. No control was activated.

### Historical Plotter round mount

360×360 browser viewport. The unavailable preferences text wraps completely above Back. Exact JPEG SHA-256 `c4f437d39a8e79c437fb008bccb90de7314d6febcb670c7ebcba4f87f21bc928` for plotter. No control was activated.

### Historical Prusa round initial viewport follow-up

360×360 browser viewport. The preferences-unavailable message fits above Back. Exact JPEG SHA-256 `af7e635b15a276f8f147915b59b759412e287e559d14d16c2344138179935f9b` for prusa. No control was activated.

### Historical Smoothieware GLCD round follow-up

360×360 browser viewport. The unavailable-preferences message wraps without clipping, and Back remains visible. Exact JPEG SHA-256 `df71272a4f0c33d78bc90f28f8a57378bfe45f5345fd153b6f217ebc51100e7d` for smoothie-glcd. No control was activated.

### Historical Universal Small round initial viewport

Browser replay JPEG SHA-256 `5367ce5d87d9132687cbd2e09bd7bd6f087373f0c5d615279a4983ba0db73225` for universal-small. The unavailable-preferences message and Back fit. No control was activated.

### Historical Universal Large round initial viewport

Browser replay JPEG SHA-256 `6113e3121028730148ce20dbbff95a7b969dd6f8995cec23e5bcce92e62d2fb4` for universal-large. The unavailable-preferences message and Back fit. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `7a9d00c325fb83a0a323ad8f510da32a944ab69b296dbcc0244adab67059bf19` for marlin. The fallback sentence loses its last word below the initial scroll edge. Back remains visible. Verify the current unavailable state. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `3fc4191f9f0cb5524e137d1713f3b8afb7b2d4bf4d0b3f5bb5bcaf2f897a0c9f` for prusa. The fallback sentence loses its last word below the initial scroll edge. Back remains visible. Verify the current unavailable state. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `4cc403edf57b9f5e7b1603ce5eecdb139140c3d74addcfc62ed1d79030be84bf` for universal-large. The fallback sentence loses its last word below the initial scroll edge. Back remains visible. Verify the current unavailable state. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `f402a257e48ff28e81c15d0510928b4df9139458a6f5a75861ef3c904a4c525e` for universal-small. The fallback sentence loses its last word below the initial scroll edge. Back remains visible. Verify the current unavailable state. No control was activated.

### Current-source comparison

The Universal Large browser qualification harness loaded the canonical shared route without a favorites host status. At 256×144 the original fallback allocated 44.80 px over two lines, of which 29.59 px were visible above fixed Back. Substituting only “Favorites unavailable” produced one 22.41 px line fully inside its clip at 256×144, 360×360 round and 1280×720. Back's geometry remained identical at each size. The canonical YAML now uses the compared text. Host-provided status text still takes precedence. This replay covered the unavailable state. Populated editing remains open. Native painter evidence follows.

| Browser size | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| Compact | `072e97a6824d2fe72f35179f7364d787c75406d8fca0f9e35e10079b60e62b95` | `07b5cd92cee2257a52ee2c64df747d98ba719b0462dc9f9dc310a3baa4c27a77` |
| Round | `86dc598937d0306733a51b73832bff30f1c58a8624910efef8ca71049679db1a` | `6829399487029d29abd2c0f699cca418282cbf8ffe588395af8b0cc745770561` |
| Desktop | `0845406db5396876a40b8279cb7c0330118ffedf8476774d4de218882f96c252` | `19f7f37ffa9582b41987670284572f6107c80a2ec97f1f715160daf197214ace` |

### Native painter and host status

Replayed shared engine frames through the Linux native painter with deterministic font measurement. At 256×144 the native fixture already paints the baseline on two visible lines. The final fallback uses one line, with Back still present. Across 256×144, 360×360 round and 800×480 the engine also rendered the synthetic host-provided status “Saved favorites ready” in place of the fallback. The painter returned all nine fixture images. Full native navigation and editing are separate checks.

| Native painter size | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| 256×144 | `647857f51b96eb4e9d5d6b8dd145cb792dd786af98c8d9b3fff5a12a507368f6` | `89821212e3f658b2ac969aa609890e451d7bea1cd3bd548abc5616252a40eb96` |
| 360×360 | `948cd8e2a0de97e05b5ecd22c5c18a326366dc3802e2baa52b3dbfb6338782f9` | `975c2deede5c3a90dd2e3dc5c240467dc883cb36e36ad5ffcbf2fdb7dfaa7d38` |
| 800×480 | `c5c3a2faa9575be62590d4e6b10ecc405626808be376ed8d53a875af42e515af` | `e2b6ea676bd51db3614ce017daec12e1b0187ef68eaf96a9229ad50376ef835a` |

### Target packs

All 280 demo and shared screen packs passed the remote compiler (receipt `fa0bda1233f646a1b21202cca30d0671`). The staged Edit favorites YAML matches the checkout byte for byte. All pack lengths and digests match the returned artifacts, including this utility in adaptive, round 360×360, and rectangular 172×640, 600×450 and 800×480 modes.

### Populated shared-engine replay

At 256×144, round 360×360 and 800×480, injected an available favorites host state with two synthetic entries, About and Help. The host status replaced the fallback, and the engine returned both enabled rows in their declared order. Selecting Help issued exactly the expected `favorites.select` setting value for that entry and no machine request. This checks the populated branch and the select event at the engine boundary. Host persistence, pointer-driven editing and native focus traversal remain open.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `548a9c6357e278c225544a01c15eb048fcbe19731be971c2b82e60346450ae2c` for marlin. The unavailable message and Back fit. The disabled editor controls leave wide gaps. The current fallback comparison is recorded in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `3ab05f5cdbfdf7085150a3f203b76c3403ce27f1a036a6dc24db9a2532fdf867` for plotter. The unavailable message and Back fit. The disabled editor controls leave wide gaps. The current fallback comparison is recorded in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `31ff52384dc3fc565134bb473ab95b56b72e716177e9ebfd5d0cf41af43c34bd` for prusa. The unavailable message and Back fit. The disabled editor controls leave wide gaps. The current fallback comparison is recorded in this route note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `0fa1b2ebf567b1e23dff5d43c21eebf1b1e237b82d10f75f20965ffbc2d63eca` for smoothie-glcd. The unavailable-state text and Back fit. Historical disabled controls leave large gaps. See the matched fallback comparison in this note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `a05bf7c27c458aa2c42fea244d849503e4d3e26981eae61d949a1e862d6f9246` for universal-large. The unavailable-state text and Back fit. Historical disabled controls leave large gaps. See the matched fallback comparison in this note. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `2e5dff320096f7616f163c7f5d97fd2c70cd20562ee18bd6a4581119ea53a9a8` for universal-small. The unavailable-state text and Back fit. Historical disabled controls leave large gaps. See the matched fallback comparison in this note. No control was activated.

Historical 144p browser replay JPEG SHA-256 `7a9d00c325fb83a0a323ad8f510da32a944ab69b296dbcc0244adab67059bf19` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical compact Laser browser replay JPEG SHA-256 `09d31e1a1ce2fd99af002bb5426068861cb9bbec4bcbeb0f1c1988d44b805fcf`. Historical preferences instructions are clipped at the scroll edge. See the compact favorite-copy comparison in this note.

Historical round Laser browser replay JPEG SHA-256 `4e81806bf4989acf8001663a495f8da8a0a26db34bf54e1bb207c742f70db2f5`. The unavailable message and Back fit.

Historical desktop Laser browser replay JPEG SHA-256 `a5bacdb9f82b472e3aa965510fcaa83ff15626af2441c9ee6d23c626fba51b06`. The unavailable preferences status, fields and subdued operations fit.

Historical round Lathe browser replay JPEG SHA-256 `4f77b48fb3278863ae2c5d478dd601900edd66917e2bc6c592f0895152f58cf2`. Unavailable preferences and Back fit.

Historical desktop Lathe browser replay JPEG SHA-256 `7d193847821de80a110f2cb0c89e1e3c1be52b2af27d8e41a0c077e34feaf972`. Unavailable status, fields and subdued operations fit.

Historical compact Printer browser replay JPEG SHA-256 `25526a6e0a143eceb3732894790c2004b692d3bf8feba914eee22cee0c4daedd`. Historical unavailable copy begins to clip before the scroll cue. Back remains visible.

Historical round Printer browser replay JPEG SHA-256 `bcbddd26ab1b869f80fa002eda51dfd9b39203379c5b5c4768ae92bd002d20de`. The unavailable message and Back fit.

Historical desktop Printer browser replay JPEG SHA-256 `0895d0223c1100b86eb5e7428b7c127e8e4e3b33413162490b15b57186965a04`. The unavailable message, controls and Back fit.

Historical compact Universal browser replay JPEG SHA-256 `78e4ee47bb726aa95fd6615a3ba388d7d2038114f628ab7d4f176bec4c78a37b`. Favorite preferences is cut at the scroll edge; Back stays visible.

Historical round Universal browser replay JPEG SHA-256 `bcbddd26ab1b869f80fa002eda51dfd9b39203379c5b5c4768ae92bd002d20de`. Unavailable message wraps cleanly above Back.

Historical desktop Universal browser replay JPEG SHA-256 `66bc2ef4a7554d0fc87e77b05bf45040245bfaf53a2cc991d28a907480ecc7de`. Unavailable preference state shows subdued edit actions and Back; content is spread vertically.
