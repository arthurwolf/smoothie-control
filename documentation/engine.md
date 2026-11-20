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

## Tests

- `native/core/qualification/run.sh` (through `ni-build`) builds the native engine, runs the C++ conformance and fixture suites, then the TypeScript tests whose parity cases compare native output with the Wasm build.
- `bun test packages/core/src/test` runs the behaviour tests against the Wasm engine.
