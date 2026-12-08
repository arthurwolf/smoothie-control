# CNC Jog Y

Reviewed the default-theme initial browser frames at 256×144, 360×360 round and 1280×720 with the synthetic controller fixture. Compact frames are resized to target dimensions from the harness JPEG. Round and landscape were reviewed in scaled previews. Reproduction and exact scene hashes are in the [browser capture matrix](browser-capture-matrix.md).

Jog Y shows its position and bounded-motion advisory. At compact size the step values wrap and the smallest targets clip some unit text. Round shows three wrapped presets above the next row and the scroll marker. Landscape shows the full control set. No motion was requested.

See [shared findings](../shared-causes.md) for round headings and scroll indicator placement. Alternate themes, focus, scrolled and native states remain open where applicable.

The shared author now puts the unit in the preset group instructions and leaves only the number on each visible preset. The original unit remains in every accessible preset label. The 24-case synthetic runtime fixture loaded the real aliases, supplied all four axis observations and verified four enabled preset nodes on compact, round and landscape for CNC and Universal. A separate 24-case WebAssembly run used the same axes, families and sizes. In each case, keyboard focus and Activate selected the 0.01 preset. The bound step readout updated to 0.01 and the selection emitted only a render effect. The motion controls were never activated. Enabled pixel fit remains open.
