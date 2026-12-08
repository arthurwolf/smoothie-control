# Printer demo — Load alias

Reviewed the initial 172×640 rectangular frame by opening `demos/3d-printer/load.yaml` with the historical Linux headless renderer. `operation=load` selects `filament-guide.yaml`. The capture required two source reads with zero read or asset errors. [Capture provenance](compact-scroll-instruction.md). Scene PNG SHA-256: `f6ec7b76f34d19a21f48eb464f0e89f46b75709ec1d81c0a428f00dc0c1ef6a6`.

The heading and instruction sequence match load. The primary action wraps to two readable lines. Return to filament runs close to the button edge.

Current native build, alternate viewports, input interaction and physical panel evidence remain pending.

Direct entry through the load alias passed keyboard replay on all 20 profiles with the bundled engine. Completion updates filament and session status and announces the result. Return opens Filament. The [filament guide review](filament-guide.md#direct-entry-with-no-job) records the missing-status regression and remaining host checks.
