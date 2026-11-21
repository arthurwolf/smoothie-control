# The screen engine

Smoothie Control has one engine for content decoding, layout, theming, bindings, input and screen behaviour: the C++ core in `native/core`.

| Host | How it runs the engine |
| --- | --- |
| ESP32-S3 firmware | Compiled natively into the `sc_core` component. |
| Browser, desktop app, editor | The same source compiled to WebAssembly (`native/wasm`) and loaded by the `@smoothie-control/core` TypeScript wrapper. |

The engine computes every rectangle; hosts only paint the result. The browser never positions screen content with CSS flexbox or grid. Each host supplies text and image measurement for its own fonts through the measurement port.

## Wrapper

`@smoothie-control/core` keeps its public API (`create_runtime`, `decode_screen`, `decode_theme`, `select_root`, gesture helpers and the rest). Each call is forwarded to the Wasm module as one JSON request. `packages/core/src/engine/engine_module.ts` instantiates the module with a top-level `await` when the package is imported, so the module is ready before the first layout and every wrapper function stays synchronous. The module carries no component library; the wrapper registers the generated library from `@smoothie-control/contracts` on first use.

Round viewports use exact circle chords unless `round_layout` selects `safe_square` or `fractal`.

## Rebuilding the Wasm module

Compilation runs on the build server through `ni-build`, never on a workstation:

Set `OUT` to an empty folder outside the repository, then:

```sh
ni-build arm --root "$PWD" --include contracts/native --include native/core --include native/wasm --out "$OUT" -- bash native/wasm/build.sh
cp "$OUT/engine-output/engine.mjs" "$OUT/engine-output/engine.source-sha256" packages/core/generated/
```

The build uses Emscripten with `-Oz`, link-time optimisation, `emmalloc`, `-ffp-contract=off` and no C++ exceptions. It also writes `engine-output/size.json` with the module size and the largest functions.

`native/wasm/build.sh` is the only build description for the Wasm module; there is no CMake target. The build server has Emscripten but no CMake, and the script does what a CMake target would not: compile in parallel, link twice (single-file ES module, plus a plain `.wasm` with function names for size reporting), write `size.json` and the source hash. It uses the same numeric flags as `native/core/CMakeLists.txt` (`-ffp-contract=off`, the engine's 1/64 snapping is in source).

### Size

Measured 2026-11-20 (Emscripten 7.0.0): the WebAssembly is **749,196 bytes** (332,009 gzip; the single-file ES module is 837,914 bytes), above the 600 KB goal. Code is 676,915 bytes in 2,164 functions, data 64,717 bytes. Attribution of the code by function name:

| Part | Bytes | Share |
| --- | ---: | ---: |
| libc++ container and string instances (`std::map`, `std::vector`, `std::string` of engine types) | 114,581 | 16.9% |
| Content decoding (screens, themes, actions, YAML, SVG, paths) | 97,430 | 14.4% |
| Other engine code | 90,129 | 13.3% |
| Wasm boundary handler table (`native/wasm/src/*_handlers.cpp`; handler bodies live in the `std::function` thunks) | 82,503 | 12.2% |
| Runtime dispatch and transactions | 58,257 | 8.6% |
| Layout and scene builder | 58,174 | 8.6% |
| Binding parser and evaluator | 50,893 | 7.5% |
| `std::variant` visitation | 43,260 | 6.4% |
| Component expansion | 41,543 | 6.1% |
| libc and Emscripten runtime | 24,566 | 3.6% |
| Gestures and input | 8,419 | 1.2% |
| Other libc++ | 7,160 | 1.1% |

Behaviour-neutral build settings were measured and none helps: bulk memory gives the same size, `-sEVAL_CTORS=2` adds 1,199 bytes, `-fno-inline-functions` adds 3,997 bytes, and `-Os` adds 556,559 bytes. Every part above carries engine behaviour the browser uses; reaching 600 KB would mean replacing the standard containers and variants across the engine (also used by the firmware), not removing a dead part.

The `binding`, `number` and `sha256` fixture operations are not exported by the shipped module, because exporting them would only grow the download. `packages/core` test 010 skips them; the same C++ cases run natively in `native/core/qualification/run.sh` and as WebAssembly in `native/wasm/conformance.sh`.

## Contract types

The structs and unions that cross the Wasm boundary, and the plugin ABI constants, are generated from `contracts/types/*.yaml` for C++, TypeScript and the plugin SDKs (`bun run contracts:types`; see `contracts/types/README.md`).

## Tests

- `native/core/qualification/run.sh` (through `ni-build`) builds the native engine, runs the C++ conformance and fixture suites, then the TypeScript tests whose parity cases compare native output with the Wasm build.
- `bun test packages/core/src/test` runs the behaviour tests against the Wasm engine.
