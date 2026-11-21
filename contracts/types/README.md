# Contract types: one definition, generated per language

`contracts/types/` is the only place where the types shared by the C++ engine and the TypeScript packages are written. `generate.ts` produces every language copy from it. Do not edit the generated files; edit the YAML here and regenerate.

```sh
bun run contracts:types          # write the generated files
bun run contracts:types:check    # exit 1 when a generated file is stale (also run by native/core/qualification/run.sh and contracts/types/generate.test.ts)
```

## What is generated

| Definition | Generated files |
|---|---|
| `config.yaml` + `<module>.yaml` | `contracts/native/include/smoothie_control/contracts.hpp`, `.../gestures.hpp`, `packages/contracts/src/<module>.ts` (except `component_registry.ts`, which `contracts/components/build.ts` generates, and the hand-written `index.ts`) |
| `plugin_abi.yaml` | `sdk/c/include/smoothie_control_abi.h`, `sdk/assemblyscript/assembly/abi.ts`, `sdk/rust/src/abi.rs`, `packages/plugins/src/abi/abi.ts`, `contracts/native/include/smoothie_control/plugin_abi.hpp` |

`config.yaml` lists the modules in order, names the C++ header each module goes to, and holds each header's prelude (includes, namespace) and epilogue.

## Module files

Each `<module>.yaml` has `module`, optional `ts_header` (non-generated imports, kept verbatim) and `types`. The generator emits C++ in dependency order (declaration before use) and adds the TypeScript `import type` lines itself. A type entry takes one of four forms:

1. **Field list** (`fields:`): one list drives both languages. Field grammar is `[cpp:|ts:]name[?]:TYPE[=DEFAULT][@cpp(RAW)][@ts(RAW)] [// doc]`.
   - Types: `f64 u32 i32 u64 size u8 bool string json bytes path`, references to other types, `T[]`, `map<T>`, and `enum Name(a|b|c)`. An enum declares a nested C++ `enum class` and a TypeScript string union.
   - `?` makes the field optional in TypeScript. In C++ it becomes `std::optional`, except for lists and maps (empty means absent), fields with a default, and fields with a `@cpp` override.
   - `@cpp(...)` and `@ts(...)` replace the rendered type in one language, for deliberate representation differences such as `std::shared_ptr<const ThemeTokens>`.
   - `cpp:` or `ts:` marks a field that exists in one language only.
   - Field order is the C++ declaration order, which positional (aggregate) initialisation relies on.
   - `cpp_members` holds C++ operators and helpers appended inside the struct.
2. **Enum** (`enum: [...]`): a top-level C++ `enum class` and a TypeScript string union. The C++ order is kept, because ordinals are traced.
3. **Co-located pair** (`cpp:` and `ts:` verbatim blocks in one entry): for types whose two representations differ by design.
   - Examples: tagged unions in TypeScript versus flat structs or `std::variant` in C++ (`Action`, `MachineIntent`, `CoreEvent`, `CoreEffect`, the plugin and machine events and effects), and language machinery (`JsonValue`, `Result`, the service interfaces).
   - Both spellings sit side by side and must be changed together.
4. **One language only** (`only: cpp` or `only: ts` with a verbatim block): engine-internal records and helpers with no TypeScript counterpart (for example `NodeWidget`, `OutOfLine`, guest payload structs), or TypeScript-only helpers (`DEFAULT_LIMITS`, `success`, authoring types).

Counts at introduction (2026-11-20): 56 field lists, 4 enums, 37 co-located pairs, 114 C++-only and 34 TypeScript-only entries.

## Equivalence at introduction

The definitions were converted from the hand-written headers and modules. The conversion was checked three ways:
- every C++ struct declares the same fields, types, initialisers and order;
- all 126 exported TypeScript types are mutually assignable with identical key sets;
- the Emscripten engine build is byte-for-byte equal in size to the build from the hand-written headers.
