# Smoothie Control machine and plugin contracts

## Before implementation

The machine request definition in contracts/types/machine.yaml embeds separate handwritten declarations. It now includes file move and deletion, added since the audit. A field added to one language can be invisible to the other. The native representation is a single aggregate consumed by existing serializers. Preserve its member order, enum values, optional target and explicit empty-axis presence bit. Derive the browser's discriminated union and native fields from one ordered operation catalogue with a typed field dictionary. Reject duplicate or unknown field names at generation time. The [TypeScript handbook](https://www.typescriptlang.org/docs/handbook/2/narrowing.html) explains why discriminants support exhaustive handlers. [Protocol Buffers field evolution](https://protobuf.dev/programming-guides/proto3/) informs the choice to keep identifiers stable without adding another runtime.

## Protocol profiles

Both hosts maintain the same operation metadata with slightly different evidence wording and ordering. Use one catalogue of operations with explicit generation additions and overrides, command budgets and pinned controller source references. Generate the existing profile modules through the existing contract check. Keep command transport, reply assembly and machine policy independently tested by the existing parity suite. Do not infer motion or completion from acknowledgement.

## Plugin grants

The hosts maintain independent capability mappings. Give each intent an explicit permission family in the catalogue. Generate the vocabulary and both lookup tables together, reject unknowns, preserve lifecycle completion and intersect all four grants on each host. Check the vocabulary against the plugin ABI and exercise representative accepted and refused cases. No board operation is needed.

## Acceptance

Regenerate into an isolated tree, compare the emitted API and run contract freshness, machine parity and plugin checks. Screen YAML and its retired authoring scripts are outside this generator.

## Implemented boundaries

The new machine_catalog.json holds 25 ordered requests. A field token ending in a question mark means the request can omit it. The field dictionary determines native storage and TypeScript types. The override target alone narrows target to feed, speed or flow because file moves also use target for a path. The probe coordinator's private sample flag stays native and never enters the public request union.

Both profiles use 28 common operation descriptions. The second generation adds five operations, including file changes previously advertised in both profiles despite the serializer accepting them only on the second generation. The second generation overrides the stop description. Replies still require independent observation and the existing serializer checks remain authoritative.

Both plugin policies consume generated tables. For example, a probe request requires the movement grant and an offset change requires the output grant. New operations cannot implicitly inherit observation privileges. Unknown intents are refused. This changes classification only and does not add plugin routes.

Run the existing contract check after editing the catalogue. It compares all eight machine profile and plugin table files as well as native and browser type declarations. Screen authors can edit YAML independently. Machine services still have separate native and browser transport, parsing and scheduling implementations. Wire and telemetry parity tests remain necessary.

## Verification

Remote receipt aaf007284d4b4714b01dddc8d386ec3e verified 26 generated files with zero stale results. Bun passed 230 tests in 15 files with 2,102 expectations. The native machine suite passed 1,581 checks, the cross-language comparison passed 15 turns and the shared parity suite passed 45 scenarios spanning 478 turns. The native plugin policy compiled with strict warnings in syntax-only mode. This run did not execute the full WebAssembly plugin interpreter, hardware or a stand-alone TypeScript type check.

The shared runtime qualification snapshot now includes all eight new generated files. The check above used the complete contract and host trees. The narrower runtime snapshot still needs its separate integration run.

Integrated runtime receipt `6b157932e69f463489306930d0b375e1` confirmed all 26 contract outputs and passed the shared native and browser tests with matching traces.
