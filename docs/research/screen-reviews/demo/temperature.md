# Printer demo — Temperature

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/temperature.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `0ae56443fe819d589620bf4d355023fc9d490bae589b09d72fbf4c20adafc56e`.

Both editable values touch the upper-left border. The final line of Disable simulated heaters is clipped inside its button. The same compact button treatment serves other long action labels.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

The first numeric input fits with its value against the border. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `9b36cbdc3b58b51479840e78326b3a0bed0e4258bc340a30ba30edbbd4750143`.

The [small-panel text repair](small-panel-text-fit.md) records the current native captures and outstanding checks.

The [Tune return replay](tune.md#running-print-and-home-return-paths) verifies this screen’s part in the running-print adjustment workflow across 20 display profiles in the bundled engine.

[Committed adjustment replay](tune.md#committed-adjustment-values) verified that the entered values survive returning to the simulated job and reopening this screen on all 20 profiles.

## Current browser frames

With source SHA-256 `7d16ff0b97ca2e76a4ad0339049eea349a4cb08b0869948ef45801e596802c8c`, a synthetic idle-controller capture showed the nozzle editor, demo advisory and persistent Back/Home controls without clipped text at 256 × 144; the remainder is below the scroll boundary. At 360 × 360 the nozzle and bed editors and the simulated-heaters-off action were visible and legible. The PNG hashes were `f66068294234f8e5294fb778cbf6fdd1048742827803f7aed808140634ec6f11` and `72a46c34d25a73e6aec63efb2cb22326a0ba77217ccf53262ecb249dc845da14` respectively. The browser reported no console or network errors. This checks initial painted output only; scrolling, current persistence and physical inputs need separate evidence.

The newer small-round variant was also inspected at 240 × 240: both temperature editors, the demo/no-command notice and Back/Home fit, with further content below the scroll boundary. Its PNG SHA-256 is `6cebfb55aa3f7da82341a8e61d253bfb1f427788fb84424bfefc504968f8c04b`. The source digest matched the captures above; input and scrolling remain separate checks.
