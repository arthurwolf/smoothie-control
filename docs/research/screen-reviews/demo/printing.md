# Printer demo — Printing

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/printing.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `46dbd346d33bd598790cc92754d8b0de99558b68b2e6a945932253fd59f85582`.

The initial zero-progress display is legible. The Finish demo print text sits close to the right edge; Pause, Tune and Stop have comfortable room.

In a later 360 × 360 Chromium frame, the progress simulation buttons precede Pause and push it partly below the initial viewport. A focused runtime regression reproduced the clipped Pause control; an action-order correction is being generated and must be requalified.

The regenerated screen now puts Pause, Tune and Stop before the simulated progress shortcuts while retaining the original control identifiers. A 360 × 360 Chromium frame shows Pause and Tune fully; Stop still starts below the initial viewport. PNG SHA-256: `45bdd4226ee4b260a097c21c085e8a4f03a2d78380011577dd7ab86da960ea6c`; screen source SHA-256: `84480e57827b06aaf4316f62f2161c7625463dbfb0acfd93a5bd4c8cec6fe060`. The focused Pause visibility and navigation check passed within a run that had two unrelated motion-test selector failures, and the complete demo package validation passed two tests and 19,230 assertions (receipt `8e1f07f0ee0249ce82428f19644763f5`). The combined runtime retry, Stop access and physical input remain open.

After correcting the motion-test selector to target the editor, the combined synthetic runtime retry passed 50 tests and 865 assertions (receipt `e506424d42a9460b9f1274feac177bca`). It verifies that Pause is fully visible on the 360-pixel round view and opens the simulated paused screen without a machine request. Stop access and physical input remain open.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The job name and progress bar fit. The initial action requires scrolling. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `a95cba8135a312fa6477204f290295b96b4a143a973a4c74dd1a36c6eacb8a06`.

The [Tune return replay](tune.md#running-print-and-home-return-paths) verifies this screen’s part in the running-print adjustment workflow across 20 display profiles in the bundled engine.
