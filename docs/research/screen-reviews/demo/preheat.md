# Printer demo — Preheat

Reviewed the initial 172×640 rectangular frame of `demos/3d-printer/preheat.yaml` with the historical Linux headless renderer and regenerated demo content. The [shared scroll repair](compact-scroll-instruction.md) records the exact capture route and renderer provenance. Scene PNG SHA-256: `b44af1bb140c8b4a1f83dcc3fbce550bcadda7a96e7c8ba8cb86292543b8999e`.

Two unlabelled zeroes appear before the preset actions. The current frame gives no way to associate each value with a heater. Check the bindings and their labels at larger layouts.

This is a native software preview of the geometry. Browser, current native build, alternate sizes, live states and physical input remain pending.

## Initial 256×144 native software frame

Both unlabelled zeroes fit, but no preset action is visible initially. The common demo advisory line is vertically clipped in this historical native renderer. Back and Home remain visually available. Scene PNG SHA-256: `4c8797609d229261f0c68a0f4355cf95361790e13300c23f8f41168c55ad58e7`.

## Labelled targets and contextual return

The compact browser initially showed unlabeled zeroes, with presets below the first scroll boundary. The authoring source now combines both targets in a labelled °C readout, uses the compact caption size on short displays, and places the simulation explanation below the preset actions. Existing action IDs stay stable. Prepare now opens Preheat as a detour, matching the existing Filament entry. Direct entry retains the fallback to Prepare.

Current browser capture produced 12 frames across 256×144, 360×360 round, 640×172 and 172×640. The 256×144 pilot shows the full readout and first preset with Back and Home visible. The current shared engine replay passed 60 simulated journeys across 20 profiles and three entries. PLA, PETG and Cool down showed the expected paired targets. Custom targets returned to the same Preheat instance and focus, and Back from nested Preheat restored the original menu and selection. Direct entry returned to Prepare. The replay observed no machine or plugin requests.

The ni-build receipt `ee501da7b1c74156b8e4ad919a50095d` returned ten packs for the two changed routes across five targets. Both input digests and all ten returned pack digests matched. Physical panel interaction remains unverified.

## Current compact and round frames

Current source SHA-256 `6615ea117150bd6274acc51d6762bac9a5b9c07a38821b0ce6437cabbe3c974a`. Chromium initial frames show the simulated nozzle and bed targets, preset actions, and Back/Home. At 256 × 144 the first preset is visible and the rest continue in the list; 240 and 360 pixel round frames show both presets and Cool down. These initial captures do not verify setting a target, return focus, or physical input.

| Geometry | PNG SHA-256 |
| --- | --- |
| 256 × 144 | `29e46d3ca241261aa68de6656adebc605e36b2f4e1de42e707f09c533059ab29` |
| 240 × 240 round | `068482695ce1d6233710f237cc6ff5696beab0f0670cfccc5f8b04f8e165ab00` |
| 360 × 360 round | `6177cce1170674c0cd40e7547d027bf1525d316aff7a31ab4b9cfecb0183c529` |
