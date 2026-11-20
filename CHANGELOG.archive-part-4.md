- Added scroll-aware focus in both cores: focus traversal now reaches interactive nodes hidden by a scroll window, scrolling reveals the focused node with an 8-unit margin (`packages/core/src/layout/reveal.ts`, native counterpart), and focus moves to the nearest visible node when a scroll hides the focused one. Covered by `093-focus-reveal.test.ts`; the layout components (app bar, card, footer, sheet, status bar, toolbar) and the component registry gained the matching contract fields and defaults.

- Added a QEMU virtual 360x360 board (`SC_BOARD_EMULATED`) and a UART1 debug-protocol option (`SC_DEBUG_UART`) for emulation-only testing, plus debug-client, remote-validation and target-job tooling updates. Emulation is not hardware qualification.

- Added an independently reviewed ten-record purpose decision matrix, with explicit parent acceptance boundaries and a source-supported MASSO jogging correction queued for consumer qualification.

- Added retained-source evidence for MASSO tool/offset controls and three Mazatrol menu destinations, distinguishing visible composite content from unknown selected-screen contents.

- Added six source/context/image scope matrices for FluidDial About, Haas Settings, three Heidenhain MOD records and MASSO F3, with a comparative HTML chapter. Conditional branches, tab aggregates, mode variants and child destinations remain distinct; no purpose hold or numerical output changed.

- Added exact-source horizontal/vertical MASSO F3 image comparison: both depict v4.01.3a jogging controls, while documented Home behavior remains unlocated in the images. No classification or numerical output changed.

- Added a MASSO jogging scope matrix distinguishing directly pictured controls, text-only Home behavior and the separate probing destination; the version and coordinate-semantics limits remain explicit, with no classification or demand change.

- Added an independent composite-record methodology proposal with scoped function annotations, seven baseline-checked examples and explicit preservation gates; classifications and demand models remain unchanged. Added a bounded one-operator CNC stopwatch case-study annotation, distinguishing observed cycle times from adjusted standards and screen attention. Both findings are published as chronological research-viewer chapters; focused desktop readback passes, while mobile/full offline acceptance remains open.

- Added four retained-source findings for TNC 640 touch controls, Hurco configuration/preferences and MASSO F3 jogging, preserving unresolved purpose, installed-configuration and dominance limits without changing classifications or workload values.

- Added four source-checked Haas Settings and Heidenhain MOD findings, documenting separate facets, mode-dependent menus and inferred route limits while retaining all four purpose holds. Classifications and workload values remain unchanged.

- Verified focused Marlin explorer purpose/history presentation: Tune resolution, retained historical uncertainty, Configuration hold and reconstruction labels remain distinct. Full corpus visual and runtime acceptance remain open.

- Fixed the FluidDial About review rationale through exact retained firmware-source evidence: the obsolete no-identity-fields claim stays historical, while a new mixed-purpose hold remains active. Qualification passes 218 Python tests and 27 Bun tests / 237 assertions; eight catalogue/workload files are byte-identical and uncertainty remains 86 screens.

- Added five FluidDial/Haas source-purpose findings, identifying explicit firmware-version evidence behind a stale About rationale and retaining documented composite boundaries; exact historical correction remains under review, with no classifications or numerical results changed.

- Added three further source-checked Fanuc purpose findings, retaining uncertainty for the broad control area, custom-content destination and configurable operator panel; existing types and numerical results remain unchanged.

- Added a source-checked Fanuc20-TA software operator-panel follow-up retaining mixed-function uncertainty: configurable groups and machine-builder switches prevent a defensible single dominant type. Classifications and workload results remain unchanged.

- Fixed speculative ESP32 interface prefetch decoding to check expansion headroom before allocating a neighbouring screen; refused documents retain verified cached bytes for navigation.

- Fixed ESP32 display-library qualification by excluding examples that require disabled widgets and explicitly retaining the custom allocator hooks across static-library linking.

- Added an explicit unknown-evidence contract for research tasks: missing numerical usage models require a deliberate declaration, unknown workflow phases display visibly, and hypothetical decisions retain unknowns without numerical episodes or nonuse claims. Qualified with 215 Python tests and 27 Bun tests / 237 assertions; existing numerical results are preserved. Isolated proposed-task generation retains unknowns without numbers; full isolated consumer qualification passes. Proposed-task rendered acceptance remains unverified after browser security rejected local-file access; Ruida proposals remain unadopted.

- Changed the exact Fanuc MEMORY-mode program-contents classification from jogging to job control through a source-bound purpose resolution, preserving source/history and exposing the separate unresolved hypothetical jogging-task association. Qualification passes 207 Python and 26 Bun tests / 234 assertions; the published delta report confines changes to 51 Fanuc score rows and six allocation groups while preserving nine inputs and thirteen hypothetical numerical sections. Focused desktop viewer readback passes; 390 CSS pixel mobile interaction acceptance remains partial.

- Added thirteen source-checked Prusa/Ruida task-association findings, separating existing task concepts, conditional/composite holds and two pending task proposals without changing demand models. Published independent full task-record proposals and explicit adoption gates; neither task is added to the registry or numerical models. Isolated consumer qualification identifies missing-model verification rejection and blank unknown-phase display without introducing numerical placeholders.

- Added an exact-source Siemens810T purpose follow-up retaining four mixed or ambiguous menu-tree holds and documenting the legible printed-page locator; classifications and workload models remain unchanged. Corrected PDF69 to printed2-49 in graph and catalogue; integrity checks preserve all2,102 classifications, ten input/result files and thirteen hypothetical numerical sections.

- Added exact source-bound purpose resolutions for three Okuma output-configuration pages while retaining historical judgments and runtime/usage limits. Added validated industrial diary evidence to the completion audit separately from population-prevalence screening and workload models.

- Changed the ESP32 renderer to cull each node against the repaint strip before any draw descriptor is set up. A per-frame plan (`NodePlan`) records the extent a node can touch: its bounds, widened by the measured text that overhangs them, or its clip for nodes whose content LVGL places itself (images, icons, inputs, lists, progress bars, canvases, busy and error states). Earlier only the node's own, usually wide, clip was tested.

- Changed the ESP32 renderer to cull each canvas and SVG primitive against the repaint strip as well. The per-frame plan records the surface box every primitive can reach (`draw_extent.hpp`, padded for anti-aliasing and stroke width; images and non-finite geometry are never culled), so a strip that misses a gauge tick or arc skips its draw descriptor. Rows of a list below the strip are no longer visited, and the round-display bezel mask is drawn as one rectangle per side for each run of rows with the same edge instead of two one-pixel rectangles per row. Pixel output is unchanged.

- Changed the ESP32 renderer to measure text once per presented frame instead of once per repaint strip. The value text, font, line spacing, button icon geometry and text layout of every node are computed when a frame is presented, and again only when the theme or the SD font files change; painting a strip no longer measures anything.

- Changed the ESP32 renderer to resolve each node's colours and opacity against the theme once per presented frame, to measure canvas text lines (face, width and position) there too, to stop copying the whole theme on every present (only the text styles are kept, and a repeated theme no longer invalidates the plans), and to build the dialog and recovery colours only when one is shown. Painting a strip no longer looks up a theme token or measures a canvas label.

- Added a bounded least-recently-used memo of laid-out text to the ESP32 renderer (`CONFIG_SC_DISPLAY_TEXT_CACHE_ENTRIES`, default 128 entries, texts up to 512 bytes, 0 disables), keyed by text, face, spacing and box. A screen rebuild reuses the line breaks and measurements of unchanged captions. Variant of caching rasterized text runs as images: LVGL 9.2.2 software blending has no A8 destination to rasterize into, so the cached result is the layout, not pixels, and the output is identical.
