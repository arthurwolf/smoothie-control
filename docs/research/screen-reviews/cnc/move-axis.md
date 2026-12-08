# CNC Move Axis

Reviewed the initial browser previews with the default theme and synthetic controller fixture at 256×144, 360×360 round and 1280×720. Compact frames were resized from the harness JPEG to target dimensions. Round and landscape were inspected as scaled previews. Reproduction and hashes are in the [browser capture matrix](browser-capture-matrix.md).

The synthetic fixture resolves this route to A fine, matching the axis-specific alias. The configured-units captions wrap on compact and lose their last line on round. Landscape shows both move labels and observations.

See the [shared findings](../shared-causes.md). Alternate themes, focused, scrolled, disabled and native states remain open where applicable.

See the [shared A-axis caption repair](axis-move-caption-fit.md) for the current browser evidence and open native checks.

## Current A coarse browser frames

With source SHA-256 `1cb61000fe064adbc4dc21338302aae4d1285ba844d4e633bf6129b5d30f34f6` and a synthetic degree-configured A axis, the 256 × 144 and 360 × 360 frames showed the position in degrees, the Jog A destination and the explanation that rotary movement uses degree steps. The visible captions and Back/Stop controls fit in both inspected frames. PNG hashes were `9d596e0ef88d9c00af5fc1eb314a3e009162647ff126d90613bce158a4619972` and `2abd8586accc85f81b833e31459da9f0e44024934bf1c473366f684d95414008`; the browser reported no console or network errors. These frames do not verify actual controller support, input activation or physical panel readability.
