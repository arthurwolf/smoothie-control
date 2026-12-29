# Browser sessions and review fidelity

## Design before editing, 2026-12-23

The browser composition function handles package lookup and late asset disposal (lines 402–443), edit capture and publication (128–211), preference races (498) and shutdown (501–524). Give each operation a single owner. An interface lookup owns the start and expiry timers and must dispose late sources. An editor session owns its captured controller, discards replaced captures and closes on retirement. Theme reads must be cancelled on interface replacement and shutdown. A construction stack releases in reverse order even when a cleanup fails. Keep the existing ordered shutdown of the service pump so terminal events still arrive. [AbortController](https://developer.mozilla.org/en-US/docs/Web/API/AbortController) provides cancellation, but ownership must still be checked after each asynchronous result.

The review tool reaches through the browser package into seven internal modules and imports display presets from the web app. Put presets and a preview surface factory behind public package exports. Keep simulated machine requests outside the renderer. Export the machine profile parser through the machine package. Use a single theme catalogue for storage and labels, with a complete typed asset map checked against the catalogue.

The review machine currently reports unhandled requests as observed (lines 78 and 195). Use [TypeScript exhaustive narrowing](https://www.typescriptlang.org/docs/handbook/2/narrowing.html#exhaustiveness-checking) with explicit unsupported responses and a defensive runtime fallback. Map G54 through G59.3 to indices 1 through 9 for console and typed selection alike, consistent with the [coordinate reference](https://linuxcnc.org/docs/stable/html/gcode/coordinates.html) and native serializer. Keep heater targets separate from readings. Advance readings at deterministic intervals only during heating or cooling, evaluate switches on measured crossings and retain unknown or stale sensor state. Cancel sampling on disposal.

Image admission lists five types but the bounded reader supports three. Publish the exact extension map for PNG, JPEG and GIF, preserve general file recognition, reject unsupported raster images before reading, and verify bundled extension coverage. Preserve separate SVG handling.

Check both applications with strict types, isolated simulation traces, package lifecycle regressions and raster tests. No device access or regeneration of screens.

## Interface graph lifetime

The old graph reader compares the package before and after a read, but the export and navigation paths only compare the interface name. A save under the same name changes the content generation. Encapsulate graph, pending read and queued navigation together. Check the generation at publication, export and dispatch, including replacement during a queued navigation. Keep identical reads shared.

## Implemented boundaries and checks

The application factory now delegates editor lifetime, package lookups, graph ownership, startup rollback and preference cancellation to modules in `packages/browser-platform/src/composition`. The preview factory owns renderer, measurement, image cache and input handlers. Both apps use the same display catalogue. Desktop theme labels and stored theme validation come from `theme_catalogue.ts`. Unavailable WebP and AVIF are recognized for file metadata but rejected at image admission.

Review machines report unsupported probe searches and file moves/deletes. Unlock clears the simulated alarm. The heater model advances at 20 °C per simulated second, with samples scheduled every 250 ms while changing and a 20 °C ambient floor. These are illustrative values for observing screens. A stale sensor never becomes known just because a target changed.

| Simulated elapsed time | Target | Reading | Fan threshold at 40 °C |
|---|---:|---:|---|
| 0 s | 60 °C | 20 °C | Unchanged |
| 0.5 s | 60 °C | 30 °C | Off |
| 1 s | 60 °C | 40 °C | On |
| 2 s | 60 °C | 60 °C | On |

The browser test for a failed download previously used ten identical URLs to check a batch of eight. After URL deduplication that is one request. The batch limit test now uses ten different URLs, and a separate test requests nineteen aliases of one URL. It changes each returned byte array and checks that every other alias still reads the original bytes.

The initial remote job `ac9e7c10b52145d7884a093c9364beb0` passed review type checking, its production build and 195 tests. The snapshot omitted a network header, desktop source and a generated plugin table. That attempt failed the combined gate.

The second isolated snapshot `2226a6f9c35c4a0c9ab4f46763f6819f` passed 227 tests across twelve files and built both applications. Strict type checking detected the machine protocol’s probe_sample field missing from the concurrently regenerated contract. The contract now includes that optional field. The next verification also covers a synthetic GIF and JPEG through the byte-budgeted cache. A GIF must carry an 87a or 89a header before its dimensions are trusted.

## Verification

The corrected remote build through ni-build, receipt `d92cbb2695824a629e2206b3803501b7`, passed the review client and project Vue type checks, both production builds, and 228 tests across twelve files with 1,808 assertions. Tests included the simulated machine, application lifecycle, asset budgets, theme selection, package activation, shared dependencies and URL deduplication, Wi-Fi layouts, graph reads and screen editing. Bundling still emits size advisories above 500 kB. These checks cover source and isolated builds. No application was deployed or tested on physical hardware.

## Capture and review use the same surface

The standalone comparison tool still constructs three browser internals directly. Move it onto the public preview factory as well. Export the candidate preview function through that entry point, use the factory's measurement type, and keep the comparison tool's explicit refusal of external actions. Capture the saved diagnostics and position-warning pages with labelled simulated readings. These images check browser appearance only.

Final receipt `042ce6e02b33403eb2dccb916c76c647` passed both production builds, both type checks, 240 tests with 1,858 assertions and 41 preview prerequisites. The research index refused empty input and an existing output. The same receipt verifies 27 tooling tests, 1,121 distinct YAML files with no broken literal links and 37 registered component kinds in use out of 114. The preview bundle rendered both indicators at 800 × 480 and 320 × 240 with synthetic input. The compact card status initially crossed the scroll boundary. Replaying a 60 pixel scroll revealed both full text rectangles.

The offline gallery check exercises rapid close and reopen. A deferred close callback can empty the next image. Replace the image on open only and wait for actual dialog visibility in the check.
