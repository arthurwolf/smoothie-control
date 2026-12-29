# Smoothie Control architecture audit, 2026-12-23

Start with job cancellation. Nine of eleven packages now forward it to one shared page, yet the native cancellation check reads one file and searches for English button text. That is a useful small repair before any rewrite. It would also give every later screen refactor a way to prove that the operator can still back out.

## Scope and evidence

I inventoried the working tree including ignored files, excluding Git internals and installed dependencies. The base revision was `054b487b` with extensive concurrent edits. Paths and line numbers refer to the working files. The scan covered the root configuration and guides, assets, contracts, data, demos, desktop, distribution, docs, documentation, examples, firmware, native, packages, sdk, targets, themes, tools, ui and web. I checked source sizes and references across the tree and followed selected features through authors, generated files, consumers and qualification code. I counted research archives, local review data, installed outputs and binaries separately from authored code. For example, data contained 362,964 files and Git listed none under data/kilo-review. That is local storage, not evidence of product complexity.

This is a static audit. I parsed the screen sources and compared implementations. I did not read every line or inspect every media asset, run builds, exercise hardware or establish who introduced a decision. A test defect below describes its source as written, not the result of a test run. References are relative to the project root.

## Component and screen census

I read the eleven entries in `examples/interface-sets/catalogue.json` and parsed their YAML, including variants. I counted local files containing a root, then included common shared YAML and the machine pages declared by each package, following `web/src/interface_sets.ts:43–56` and `packages/browser-platform/src/content/interface_ids.ts:17–19`. I matched recursive kind values against the keys of components in `contracts/components/registry.json`. The union counts each file once. This measures direct source references. It cannot establish visibility, indirect template use, task completion or use in separately installed packages. Demos, the component lab and test fixtures were excluded.

| Family | Catalogue screens | Local roots including aliases | With shared files | Distinct registered kinds |
|---|---:|---:|---:|---:|
| Universal |49|89|151|33|
| Printer |16|71|148|32|
| CNC |21|69|139|32|
| Plotter |22|70|140|32|
| Laser |26|70|136|33|
| Lathe |32|69|128|32|
| Marlin |15|74|155|32|
| Smoothie GLCD |16|74|154|32|
| Prusa |14|73|154|32|
| Universal small |89|89|111|30|
| Universal large |88|89|112|33|
| Distinct files across families |388|837|931|35|

The 837 local roots split into 388 catalogue screens and 449 route aliases pointing to 72 distinct targets. The remaining 94 files are shared. The generator deliberately excludes stubs from the count in `examples/interface-sets/page_pruning.py:93–111`. A local alias is a real entry point worth preserving for saved links.

The 35 directly referenced kinds were `alert, axis_jog_steps, axis_pad, card, clock, code, configurable_entry_list, divider, empty_state, fieldset, gauge, heading, key_value, label, listbox, menu_link, meter, network_status, progress_circular, scroll_area, search_input, segmented_control, select, slider, stack, stat, status_led, switch, tag, temperature_view, time_remaining, toggle_button, toolbar, wifi_status, z_control`.

## Ten changes to the structure

### 1. Give each operator task one author

`examples/interface-sets/generate.py:865–874,3077–3104` builds controls inside a 3,170-line family generator, prunes them, rewrites text, polishes the result and moves some finished pages into shared storage. `examples/interface-sets/shared_tasks.py:1–19` assigns shared destinations near the end. Shared output still leaves the logic for an individual task scattered across passes.

Start with the console. Give one module ownership of its state, events, bindings and layout variants. Let each family supply availability and navigation. Compare expanded actions, disconnect behavior and Back destinations before moving another task.

### 2. Split the panel application by lifetime

The 4,144 lines of `firmware/main/composition.cpp` include editor capture through reload (1353–1865), machine requests (2101), plugin execution (2194), recovery and interface choice (2563–2842) and frame presentation (3039). An editor change requires understanding which late completions the main event loop can still deliver.

Extract an editor session that owns its request keys, origin and cancellation. Keep scheduling and service wiring in Application. Verify that leaving a screen during generation discards the old response and that a valid save still reloads once.

### 3. Separate browser startup from running sessions

`packages/browser-platform/src/composition/create_browser_application.ts:116–169,482–524` creates services, captures edits, restores storage, switches themes and tears resources down inside one factory. It already delegates storage work to ScreenEditService. The missing boundary is the lifetime of the operation.

Use a session owner for each active interface with explicit cancellation and a shared cleanup path for construction failure and shutdown. Simulate a theme change followed by disposal while a read is pending. No callback should update the retired view.

### 4. Keep navigation atomic while separating interaction modes

`native/core/src/runtime.cpp:109–154,489–558,1035–1059,1115–1116` puts reorder operations, Home interaction, alarm confirmation and overlay drawing around one model and transaction. Each mode can consume focus, Back and pointer events.

Keep the single C++ transaction and give each mode a small state object with event and cancellation methods. Make precedence explicit. Replay an alarm arriving during a reorder and check which layer receives Back and where focus returns.

### 5. Share machine protocol decisions across hosts

`native/machine/src/protocol/smoothieware_v2.cpp:3–8` and `packages/machine/src/protocol/smoothieware_v2.ts:3–4` repeat the 128-byte command budget, operation extensions, source revision and stop interpretation. These currently agree on the essentials. Future additions require two independent edits.

Generate the profile data once. Keep transport implementations separate and compare serialized requests and observed outcomes for the same recorded exchanges, including a partial reply and an interrupted job request.

### 6. Define machine requests once in the contract

`contracts/types/generate.ts:2–9` generates both languages, but `contracts/types/machine.yaml:12–19` embeds a C++ enum and field bag alongside a separate TypeScript union. A successful regeneration can faithfully reproduce a disagreement in the input.

Describe each operation and its required fields as data. Generate both declarations and validation cases from it. Start with probe search and check that both readers reject a missing axis and preserve the same units on valid requests.

### 7. Make shared screen roles explicit

`native/core/src/runtime.cpp:245,496,505,591,926–933` recognizes favorites, reorder and gesture help by path and even recognizes a particular list by identifier. Renaming a file can change input behavior while all YAML links still resolve.

Declare utility roles and required controls in a validated library manifest. Keep old paths as aliases. Move the reorder page in a fixture and verify selection, confirmation and return to the originating list.

### 8. Give the review tool a supported rendering API

`ui/src/runtime.ts:7–17` reaches into seven private browser rendering and input files and the web app’s display presets. `ui/src/review_configs.ts:2` also reaches directly into machine source. Sharing the engine is good. Those imports make internal reorganizations affect multiple apps.

Expose a preview factory and shared display definitions through package exports. Retain the review simulator as an injected dependency. Compare the same package, dimensions and input sequence through preview and the web application.

### 9. Define package membership once

The browser filters shared machine files in `packages/browser-platform/src/content/interface_ids.ts:17–19`. The demo repeats exclusions in `web/src/demo_package.ts:9–11`, and the embedded packager does so again in `firmware/tools/embed_demo.py:56–59`. A new shared directory inherits broad inclusion unless every builder learns about it.

Generate a file list per package with explicit common, feature-specific and optional assets. Compare browser and firmware lists for the same demo, allowing documented platform differences. Include a new unrelated shared folder in the comparison.

### 10. Separate research indexing from product generation

`examples/interface-sets/generate.py:3155–3170` scans local research after writing packages and rewrites a tracked index. The index has 83 records here. Git lists zero files under the input directory `docs/research/panel-research/data`. An empty glob on a clean checkout can therefore yield an empty index.

Make indexing an explicit research command. Keep stable evidence IDs with the authored tasks and preserve the existing index when evidence is unavailable. Compare a normal generation with and without the private corpus.
EOF # nofilter
## Ten missed opportunities and concrete mismatches

### 1. Evaluate component adoption by task

The census leaves 79 of 114 registered kinds without direct references. Across variants the source contains 25,987 button and 25,651 container kind values. Neither count measures unique visible controls. There is real reuse, including 548 menu_link and 129 axis_jog_steps occurrences.

Review the missing components against actual jobs. For example, compare the temperature view with temperature_graph where history exists, and evaluate stepper_input on constrained numeric adjustments. Keep the simpler control when the data or interaction does not justify a richer one. Record the choice, required telemetry, smallest usable display and encoder behavior in the catalogue. Do not set a percentage target.

### 2. Stop using English labels as program logic

`examples/interface-sets/final_structure.py:41,66,80,262–273,485–488` identifies controls by phrases such as “Move by distance”, “Door”, “MACHINE STATE” and “All tasks”. Some operations also assume an exact child position. A wording improvement can silently change which transformations run.

Give source nodes stable task and control identifiers before generating captions. Rename every affected caption in a fixture and compare the resulting actions and layout roles.

### 3. Make the native corpus runner discover real screens

`native/core/qualification/interface_corpus.cpp:57–58` recursively visits interface-sets, excludes package.yaml and theme.yaml and decodes the remainder as screens. That admits the eleven interface.yaml descriptors, such as `examples/interface-sets/cnc/interface.yaml:1–4`, and misses the sibling shared-screens tree in direct enumeration. The same runner selects light.yaml for every family.

Enumerate by document role from the package inventory. Decode descriptors separately, visit shared bodies directly, then exercise them in the appropriate calling family and its theme. Report unique bodies and caller contexts separately. Other suites may cover individual pages.

### 4. Follow redirects in the cancel-and-return check

`native/core/qualification/interface_corpus.cpp:76–80` loads one response for each navigation and searches for “Keep job”. Nine cancel-confirm files now redirect, including `examples/interface-sets/prusa/cancel-confirm.yaml:16–20`. The runtime emits another read in `native/core/src/runtime.cpp:679–685`. The button is in `examples/shared-screens/machine-v1/common/cancel-confirm.yaml:170`.

Service the pending reads through the package resolver until the screen commits or fails. Keep the engine’s alias limit. Activate the stable cancel-dismiss action and verify the original screen instance, stack depth and absence of a job cancellation request across all eleven families.

### 5. Make unsimulated actions visible

`ui/src/review_machine.ts:76–80,189–196` begins with observed set to true and returns success unless a case supplies an error. The typed operations unlock and probe_search in `contracts/types/machine.yaml:15–19` have no switch cases. Unknown console strings already get a clear error at line 188.

Apply that same explicit result to unhandled typed operations. Require a simulated transition or a declared unsupported result for every intent. This concerns the review simulator only. I did not establish that a current button sends either missing operation.

### 6. Use one representation of the active work system

`ui/src/review_machine.ts:141–144,167` stores an index for a typed selection and the numeric suffix for a console command. G54 becomes 54, while `native/machine/src/protocol/gcode_serializer.cpp:234` maps index 1 to G54. `examples/interface-sets/cnc/coordinate-g59-2.yaml:81–83` expects indices 1 through 9.

Use one conversion table in the simulator for both routes. Compare the resulting value, unit and visible label for G54 through G59.3, explicitly rejecting unsupported cases.

### 7. Let the heater be colder than its target

`ui/src/review_machine.ts:59–72,116` writes the same reading to target and measured temperature, then evaluates fan thresholds immediately. The shortcut is convenient for a static preview. It hides the interval when the target has changed and the sensor has barely moved.

Keep a fast final-state preset and add deterministic sensor samples. Verify an initial cold reading, warming below the threshold, threshold crossing and stale telemetry. A full thermal model is unnecessary.

### 8. Make board build instructions select the stated board

All six ESP32 target manifests pair different board identifiers with the same generic command. Compare `targets/esp32-s3-waveshare-349-bar.yaml:8–20` with `targets/esp32-s3-qemu-virtual-360.yaml:8–20`. Without explicit selection the default path in `firmware/tools/target_job.py:155–166` returns the original defaults. `firmware/tools/remote_validate.py:114` lists four confirmable profiles.

Separate the generic validation command from the board-specific build recipe. Require explicit physical confirmation, use the emulator mode for virtual targets and mark unavailable recipes clearly. Compare the intended target with the resolved configuration before compiling. This is a metadata gap, not evidence that a wrong board was flashed.

### 9. Use one image support table

`packages/browser-platform/src/render/asset_cache.ts:19–31,60–67` initially admits WebP and AVIF, then the required dimension reader rejects them. The bundled interface glob in `web/src/interface_sets.ts:24–25` includes WebP and omits GIF, even though the reader handles GIF.

Distinguish recognized media types from supported package images. Derive bundling and admission from bounded decoders. Run a tiny valid file of each advertised format through package discovery and decoding, retaining all size checks.

### 10. Publish counts from the same inventory

`README.md:17,29` refers to 1,867 screen files. `examples/interface-sets/README.md:5–21` lists 423 machine-specific screens. The current catalogue totals 388. The generator also hard-codes authored-unverified in `examples/interface-sets/generate.py:3120`. None of those figures identifies how many tasks have actually passed on a board.

Generate the documentation table from the catalogue and show aliases and shared content separately. Link acceptance records to a content revision, host, viewport and task. Preserve unknown status where there is no evidence.

## Additional findings

### Shared assets depend on a demo and on prior output

`examples/interface-sets/generate.py:3124–3132` copies the printer demo’s icons and license first, then copies a used Tabler icon only if the destination does not exist. An existing output can survive a source update. All 263 shared PNGs currently match the same names under assets/icons/tabler/png byte for byte, including the 61 demo copies. There is no current mismatch.

Make the canonical asset and its license the source for every consumer. Compare a clean generation with an incremental generation after changing one icon. I found 90 distinct literal shared PNG names in the family and shared YAML with a simple filename search. Dynamic names, other consumers and compatibility needs make that count insufficient for deleting any asset.

### Interface selection downloads everything up front

`web/src/interface_sets.ts:43–56` includes all local paths and the common library. `web/src/interface_assets.ts:23–37` fetches eight at a time and retains every buffer before returning. Even a single unused common asset can fail the batch. The current common library includes 263 PNGs.

Measure cold selection requests and bytes before changing the loader. Separate offline installation from an interactive preview, or package the same verified files into a single downloadable archive. Preserve complete offline availability and failure reporting.

### Theme registration repeats the same list

`packages/browser-platform/src/storage/settings_repository.ts:4–8` enumerates ten theme identifiers. `web/src/application.ts:10–20` maps imports and `web/src/desktop/themes.ts:2–13` lists labels separately. The identifiers agree now, but a typed array of allowed themes can still omit a valid one.

Derive selectable entries and persistence validation from the same catalogue. Keep host styling separate. Check that every supported theme can be selected, saved and restored.

### The engine dependency exception has a deadline

`native/core/src/internal.hpp:12–23` includes the platform configuration for trace profiling. `tools/targets/dependency-allowlist.json:3–8` records this exception through 2026-12-31. The dependency checker already gives a useful boundary.

Move the trace choice into a platform-neutral build definition as the exception proposes. Compare trace-on and trace-off builds and retain the checker.

### Old comments point maintainers to a removed engine

`native/core/src/components.cpp:2`, `native/core/src/template.cpp:4` and `native/core/src/svg_parser.cpp:6` still refer to matching TypeScript implementations. The current packages/core/src tree has an engine wrapper, frame reader, gesture tester, exports and tests. The named source directories no longer exist.

Point these comments at the contracts and parity fixtures. Keep the shared C++ engine as the single implementation. A second layout engine would recreate the maintenance burden the project already removed.

### Plugin policy has two owners

`native/plugins/src/capability_policy.cpp:4–15` and `packages/plugins/src/policy.ts:5–16` each maintain capability names and operation classification. Generate the classification tables from the plugin contract and compare both hosts against the same expected decisions. Retain independent host enforcement and local grant checks. This is a maintenance recommendation from source inspection, not a runtime assessment.

### Shared frames are a useful counterexample

`examples/interface-sets/generate.py:29,3100–3104` defaults shared frames off. The prior comparison in `docs/research/frame-migration-savings.md:5–19` recorded no reduction for CNC and increases for laser, lathe and printer. The extraction rule in `examples/interface-sets/frame_pass.py:1–8` requires matching headers and footers across sizes. The measurement predates this census.

Keep the default until current measurements justify changing it. If repeated headers are the maintenance issue, share the authoring function independently of the serialized frame format. Compare generated bytes, memory and navigation for each family.

## Suggested order

1. Repair discovery and cancellation checks first. Use one direct page and one redirect as controls, then check every family. Record actual screen identity after navigation.
2. Fix simulator results and coordinate units. Use the same intent examples when splitting machine contracts. Keep test simulation isolated from physical commands.
3. Move one task through the proposed architecture. The console exercises editing, machine state, aliases and review without requiring a redesign of every screen. Compare behavior before extracting the next task.
4. Use the verified package inventory for documentation, assets and adoption decisions. Track successful operator tasks per display alongside component counts. A higher component count alone cannot show that the panel is easier to use.
