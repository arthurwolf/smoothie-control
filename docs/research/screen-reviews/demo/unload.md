# Printer demo — Unload alias

Reviewed the initial 172×640 rectangular frame by opening `demos/3d-printer/unload.yaml` with the historical Linux headless renderer. `operation=unload` selects `filament-guide.yaml`. The capture required two source reads with zero read or asset errors. [Capture provenance](compact-scroll-instruction.md). Scene PNG SHA-256: `ce240ad5a1af33d26f4d2f272fa89836a0a3e93daf47d89e8eefc9b7bdd92b14`.

The heading and instruction sequence match unload. The primary action wraps to two readable lines. Return to filament runs close to the button edge.

Current native build, alternate viewports, input interaction and physical panel evidence remain pending.

Direct entry through the unload alias passed keyboard replay on all 20 profiles with the bundled engine. Completion updates filament and session status and announces the result. Return opens Filament. The [filament guide review](filament-guide.md#direct-entry-with-no-job) records the missing-status regression and remaining host checks.
