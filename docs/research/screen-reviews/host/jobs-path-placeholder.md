# Machine SD path placeholder

The historical round Universal Small capture clips the controller path example. The current shared key-hint gutter prevents glyph overlap, but the placeholder still needs 246.18 px in a focused text field with 190.31 px available. The input is empty and the scene is disconnected. Reproduce in the rebuilt browser qualification bundle (receipt `2dd4f6ccf2e6418a8076fa91a7764583`). Choose Universal Small → Machine SD jobs, the Cross controls, and focus `job_path`. Measure the actual placeholder font and subtract the field's computed padding and borders from its width.

The shared interface generator now uses “e.g. /sd/job.gcode” for the Machine SD job path placeholder. Isolated baseline and repair generation differ only at 34 placeholder fields on 11 Jobs routes. The accessible prompt retains the field name and example. Draft normalization, manual and highlighted path selection, and all connection gates retain their authored definitions.

| Browser viewport | Original width | Short example width | Available | Before PNG SHA-256 | Pilot PNG SHA-256 |
| --- | ---: | ---: | ---: | --- | --- |
| 360×360 round | 246.18 | 97.26 | 190.31 | `4a0e1a719288afb82bde80884efa4b0c10ce5255987d64f78036fe7b3e18547f` | `09cafbfab6baf15e4d1140c0250d25da60c3f9d89334a42567669ab0d6226996` |
| 256×144 compact | 190.54 | 75.94 | 224 | `2ee343cd703d72378ba3d7e088708722dacc249d91fdf5580375e40ec23ea555` | `b0522c3e65ab877fca22724b9edefc587638927a73697ebedd89e8e352e82ff7` |
| 1280×720 desktop | 246.18 | 97.26 | 1238 | `bd90a424a5873e0cdbc04f9e144c9506114a4af89b40a338f05045c8c3b214f3` | `62da335023a3e48eac5d57c33e2de0b63826b78fb051da86bba0ee96a600c8a0` |

The isolated browser pilot exchanged only the placeholder in the packaged YAML. The focused empty field showed the complete example, without a controller connection or machine request. All 55 screen packs across five target modes compiled with zero failures. Each returned pack header and byte length matched the compiler result, and the source copies match the current Jobs files byte for byte (receipt `1e8e67d17d894bb39dc3f37f617c9700`). The independent CNC route was verified in the native renderer below.

## Independent consumer

The Linux-native renderer from receipt `895a19a02b19490a906de889d35807e8` replayed the disconnected CNC Jobs route using the previous and regenerated source. At 172×640, the unselected field shows the whole example where the original ellipsized. At 320×240, one Down press reveals the focused field and the complete example. In both comparisons the changed pixels are confined to the placeholder text inside the field.

| Native viewport | Before PNG SHA-256 | After PNG SHA-256 |
| --- | --- | --- |
| 172×640 | `45b249aa21c4ab93921a4f1480d5002b177093db20dce510e13cf0f9ab78af9e` | `00db3ff1e73f71662b2d986253b895bff95782b120b155c55ebce2c4321630e6` |
| 320×240 | `ab92f494a36d0c4005439e589ab5151868d4ec6b4f0c415a466c651a292e498c` | `0d6c84881be055f320030b849b27b096e5bac45388a61c8b374b00c19dbc18c4` |

A separate replay served the complete regenerated Universal Small Jobs YAML. The same measured fit passed at all three browser sizes. Typing `draft.gcode` and pressing Enter in the desktop fixture kept the displayed draft and sent zero controller messages. The underlying normalization expression was verified by the parsed source comparison. The paired native visual check used only keyboard focus.
