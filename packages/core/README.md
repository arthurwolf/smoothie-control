# Portable TypeScript content runtime

Portable package `@smoothie-control/core`, exported through `src/index.ts`. It depends only on the sibling canonical contracts package and standard JavaScript data/UTF-8 APIs. No installed parser, Wasm engine, DOM, persistence or physical machine transport is required by core.

The public factory is `create_runtime(config)`. Public readers are `read_restricted_yaml`, `decode_package_metadata`, `decode_interface_metadata`, `decode_screen`, `decode_screen_value`, `decode_theme`, `normalize_content_path` and `parse_binding`; `resolve_theme` layers tokens without changing actions. Every factory/reader returns a canonical Result; the resolver returns tokens and diagnostics. Runtime exposes serial dispatch/get_snapshot/dispose. The package-activation coordinator and manifest decoder were removed (compiled-screens plan); `package.yaml` is plain metadata.

The host owns interface file storage, measurement ports, ordered effect routing, transport authorization, plugin execution, sound, modal presentation, clocks and cancellation. Dispatch is synchronous, cannot reenter, and never performs I/O. Route effects after dispatch returns and enqueue completions with original service/key identity. Drain shutdown effects before dispose. Borrowed measurement functions must not dispatch recursively.

Normative semantics and limits are in `contracts/spec/`; JSON schemas and both language contracts share version 0.1. The restricted YAML reader is intentionally implemented here rather than accepting an unrestricted parser. Source modules are separated into content validation, immutable state/bindings, pure layout, normalized input, scene/theme construction, navigation/lifetime.

Host qualification passes 140 Bun tests, strict production/test TypeScript checking, and a compiled-native eleven-event parity comparison. See `native/core/qualification/README.md` for the isolated remote runner and `docs/implementation/01-shared-content-runtime.md` for receipts and limits. No product screen/menu package or fake telemetry is included. Browser/device integration, physical memory fit and durable storage guarantees remain separate qualification.
