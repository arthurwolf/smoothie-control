# Tabler monochrome panel icons

Pinned upstream: `@tabler/icons` 3.49.0, https://github.com/tabler/tabler-icons/tree/v3.49.0. MIT license is retained in `LICENSE`; `catalog.json` records exact original SVG checksums and provenance. The curated set contains 261 symbols for machine pages, navigation, motion, temperatures, tools, files and job controls (`sun` for display brightness and `satellite` for live data were added for the Settings screens).

`svg/` preserves original authoring sources. `png/` contains 64 × 64 transparent raster masks for current package loaders. Run `python3 assets/icons/tabler/rasterize.py` with CairoSVG installed to regenerate masks. This tool is for authoring; the runtime never executes SVG or Python.

Use existing `kind: icon` with `asset: icons/<name>.png`, explicit geometry and `style.foreground`; use `button.asset` for a leading symbol beside a visible label. Include the PNG and attribution in the package manifest. The browser uses alpha masking for theme tint. Native rendering must provide the matching tint/button-asset integration; qualify physical rendering separately.
