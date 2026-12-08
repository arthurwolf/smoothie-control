# Screen context

Historical initial browser replay of `shared/gestures-v1/screen-context.yaml` through the synthetic CNC profile. The [capture matrix](../cnc/browser-capture-matrix-2.md) identifies the original default-theme scenes at 256×144, 360×360 round and 1280×720.

The direct graph replay shows only Close. Its context provider is empty in this route visit. Capture invocation from an eligible screen to review the actual context actions.

Other themes, native rendering and physical input remain open.

Matched round browser replay verified the shared list repaint repair. Focusing Close triggered a repaint while both context-menu option keys stayed in the same order. The old renderer replaced both option elements and the rebuilt renderer retained both. Close returned to Home on both builds. Before and after context-menu captures were byte-identical (`c764c585f5ed8498f296f4110f5becc270be3ab84dd0c287f5ea989238854c85`). See [shared causes](../shared-causes.md).

The native Electron shell repeated the context-menu test in a 1600×1000 virtual X11 desktop with isolated state. Both builds kept the same option keys after keyboard focus changed. Only the repaired build kept both option elements attached. The two captured windows were byte-identical (PNG `6cacf71583f4787f9783a8c2fe95a0ceb977524e1abc85cf7e0baa791c950c2f`). Close dismissed the menu in both runs.

### Historical supplementary compact mount

256×144 engine viewport at browser preview scale. The direct-entry fixture has an empty context surface with a visible Close action. Exact JPEG SHA-256 `bfccb99e2eaafe150dfbf73cc1b3b8cb53662f6c17c8a3e36c8d30f63de3cf9a` for these mounts: marlin, plotter, prusa, smoothie-glcd, universal-small. No control was activated.

### Historical supplementary desktop utility state

1280×720 engine viewport, scaled browser overview. The direct-entry overlay has no contextual items. Close is visible at the lower edge. Exact JPEG SHA-256 `d2db76f2cc85e95a09d60b9b51c08110e142d9b7d7ec38596fc61dd86f1ec32a` for these mounts: marlin, plotter, prusa, smoothie-glcd. No control was activated.

### Historical round utility follow-up

360×360 engine viewport, retained browser preview. The empty direct-entry overlay shows Close at the lower edge. Exact JPEG SHA-256 `2b5bf0cacea3e2ca51409002e335fa4af894626a506308e801df9f779229a9b1` for marlin, prusa, smoothie-glcd, universal-small. No control was activated.

### Historical Plotter round initial view

360×360 browser viewport, scaled overview. The empty direct-entry overlay shows Close. Exact JPEG SHA-256 `5f5d28bbf8c697a70194f3b8d88a0a5431777a5d05dee0be7b488e441f7fc96b` for plotter. No control was activated.

### Historical Universal Large round initial viewport

Browser replay JPEG SHA-256 `4e7ba552604b190de3898ba075f43411253597fac25a6120b9614ea549f45ff1` for universal-large. The fixture shows a blank content area and Close. A populated-context replay is required to assess the normal menu. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `d74022dadb94798df8938827c7b79f6f1db467f52f694e87a8eb96e1c053018f` for universal-large. The unpopulated context fixture shows Close. Populated menu contents require separate evidence. No control was activated.

### Historical desktop initial viewport

Browser replay JPEG SHA-256 `d74022dadb94798df8938827c7b79f6f1db467f52f694e87a8eb96e1c053018f` for universal-small. The unpopulated context fixture shows Close. Populated menu contents require separate evidence. No control was activated.

### Historical compact initial viewport

Browser replay JPEG SHA-256 `7a759449fa073d380853ede7f66f7c7319463d0d4c440a991304ffc96ae41abd` for universal-large. The empty screen context overlay shows its Close action. No control was activated.

Historical 144p browser replay JPEG SHA-256 `bfccb99e2eaafe150dfbf73cc1b3b8cb53662f6c17c8a3e36c8d30f63de3cf9a` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `d2db76f2cc85e95a09d60b9b51c08110e142d9b7d7ec38596fc61dd86f1ec32a` for laser. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical 144p browser replay JPEG SHA-256 `bfccb99e2eaafe150dfbf73cc1b3b8cb53662f6c17c8a3e36c8d30f63de3cf9a` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical 720p browser replay JPEG SHA-256 `d74022dadb94798df8938827c7b79f6f1db467f52f694e87a8eb96e1c053018f` for lathe. The initial viewport is byte-identical to the frame documented in an observation in this note. Interaction is tracked separately.

Historical round Laser browser replay JPEG SHA-256 `c20c65254be0c0db482b8b7415cbac3704de6d4c28f9a95f4702ce560ede5d97`. The empty context overlay shows Close.

Historical round Lathe browser replay JPEG SHA-256 `e3409a165a4464d78d37ec0641bdb14cc856ae5b7a866c4d7386a2e094f7ce78`. The empty overlay shows Close.

Historical compact Printer browser replay JPEG SHA-256 `97242aae3947643db358f8e38447f432ae8828b013d455cab27db5cd38950081`. The empty context overlay shows Close.

Historical round Printer browser replay JPEG SHA-256 `351f9bb9210cce4aca3bc921d13a9e494e30fc622adc2a78a18e78ba4f14b93d`. The empty overlay shows Close.

Historical desktop Printer browser replay JPEG SHA-256 `47679879d7778259fa40feeb204e0113d3e722499ed36ab7b15e14e3d05f4dc2`. The empty overlay shows Close.

Historical compact Universal browser replay JPEG SHA-256 `97242aae3947643db358f8e38447f432ae8828b013d455cab27db5cd38950081`. Empty contextual menu shows Close with open space above.

Historical round Universal browser replay JPEG SHA-256 `351f9bb9210cce4aca3bc921d13a9e494e30fc622adc2a78a18e78ba4f14b93d`. Empty contextual menu shows unobstructed Close.

Historical desktop Universal browser replay JPEG SHA-256 `47679879d7778259fa40feeb204e0113d3e722499ed36ab7b15e14e3d05f4dc2`. Empty contextual menu leaves Close at the bottom.

## Small round populated menu

The round layout from 160 through 240 px keeps Home, Machine status and the fixed Close action readable. The 160 px Safe square layout uses scrolling for the optional menu entries. The Chromium review visually inspected nine populated renderings at 160, 200 and 240 px with Chord, Safe square and Fractal depth 1. Its synthetic optional rows represent the AI and saved-shortcut actions. The text-range containment assertion rejected visible text in several frames, so paint disposition comes from direct inspection of the images. The shared engine replay opened the actual context menu, selected Machine status and restored caller focus, scroll and an edited number across 72 simulated cases. Four named-geometry browser comparisons for the two utilities confirmed matching pixels with the previous layouts.

The remote screen compiler returned all ten packs for the two installed utilities across the adaptive target and four board targets. Each package digest and embedded source digest matched the checkout. The utilities have no pack dependencies or authored links. Remote receipt `6ec3637b0caf4cd4bf8505f878062f99` records compilation and dispatcher cleanup.

The Linux keyboard replay at 160 px moved from Home to Machine status, opened it with Enter and returned to the Printer Home screen with Escape. All three content reads resolved without missing assets.
