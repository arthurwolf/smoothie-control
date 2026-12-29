# Smoothie Control

## Try the printer panel demo

A research-informed [30-screen 3D printer demo](demos/3d-printer/README.md) is included. With compiled web assets available, run `PORT=18474 bash web/scripts/serve-preview.sh`, open http://127.0.0.1:18474/ and choose **Printer demo** in the header. Use the top display selector to choose the 360 × 360 round ESP32 panel, its square equivalent, or desktop/portrait/wide formats through 4K. The four style buttons apply immediately. **Fit** scales the preview to the workspace; **100%** shows logical pixels with scrolling. Display and zoom are retained in the URL. **Setup** opens package, connection and appearance tools. The demo uses illustrative local state and sends no machine commands.

Smoothie Control is a proposed configurable control-panel framework for CNC machines. Its first priority is Smoothieware. Future compatibility with Marlin, GRBL and other open-source firmware is secondary. All machine types are intended to be supported from the first release, with ready-made interfaces across the machine types rather than one example alone: 3D printers, laser cutters, CNC mills and routers, pick-and-place machines, lathes and other CNC equipment.

The project now contains shared runtime contracts and source implementations, browser and firmware hosts, plugin and machine services, and an interactive browser demonstration. Implementation and qualification boundaries are recorded in `docs/implementation/`; browser execution does not establish physical-machine or embedded-display behavior. The requirements below preserve the original product direction and research provenance.

Configure physical buttons, encoders and joysticks using the [panel control wiring guide](documentation/control-wiring.md).

## Selectable machine interfaces

The [eleven interface packages](examples/interface-sets/README.md) add universal, 3D printer, CNC, plotter, laser, lathe, Marlin-inspired, Smoothieware GLCD-inspired, Prusa-inspired, compact universal and large universal layouts alongside the default demo. The browser **Interface** selector loads the bundled YAML; the ESP32 source provides an SD family chooser. Universal variants use advisory configuration discovery, including multiple machine roles together. [Implementation and installation notes](docs/implementation/interface-sets.md) describe selection, configuration hints and limits.

The [screen inventory](examples/interface-sets/README.md) lists the current family screens, forwarding files and shared screens. The interfaces include shared dashboards, focused operator workflows and machine-conditioned page versions. Browser **Machine & peripherals** controls preview detected-role and peripheral combinations; simulation denies panel machine commands. See [adaptive-page authoring](docs/implementation/interface-redesign.md).

This addition is **source-only and unqualified**: no compilation, tests, browser rendering or firmware flashing were performed for the interface-set request. Unsupported machine-specific routines are visibly unavailable. Existing machine authorization and configured limits still apply.

## Screen files and compilation

Screens are YAML files in `data/screens/src/` on the card. The panel compiles them into packs and recompiles when you edit them. See [screen files and compilation](documentation/screen-files-and-compilation.md) for the card layout, what you may edit, errors and compiling on a computer.

## Shared device screens

The eleven selectable families link to one Wi-Fi setup, network-selection and interface-selection library under `data/screens/src/shared/device-v1/responsive/`. Their machine-specific files remain under `data/screens/src/<family>/`. Common screens inherit the caller's theme, and Back returns to the caller; choosing another interface validates and activates that package through the host.

A screen refers to a shared file with a `shared/...` path. Different hardware geometries can select different library directories explicitly. The staging tool stores shared files once. See [shared screen libraries](docs/shared-screen-libraries.md) for the layout, YAML links, geometry/versioning rules and current software-versus-device verification boundaries. This focused qualification does not establish acceptance of every machine-specific screen.

## Create or improve a panel interface

Open the [UI authoring manual](http://127.0.0.1:4328/) for the actual screen YAML, concepts, tutorials, the thirteen primitives, the 150-component library, actions, layouts, themes, plugin/machine boundaries and five complete downloadable examples. The illustrated Jekyll/Markdown source lives in [docs/ui-manual/](docs/ui-manual/README.md). Its dedicated `smoothie-control-manual.service` user service starts with the user session and serves the qualified static site on loopback port 4328. The printer demo uses 54 MIT-licensed Tabler monochrome icons across all thirty adaptive screens.

## Component library

The screen format has thirteen primitives (`container`, `text`, `button`, `icon`, `image`, `canvas`, `svg` and others) and a **YAML component library** of 150 ready-made kinds in seven categories (layout 18, display 25, input 35, navigation 10, data 10, machine 52, and a feedback category currently without entries). A library component is one file in `contracts/components/<category>/` that declares props, theme parts, events, state, accessibility and safety notes, plus one expansion template built from primitives. `bun run components:build` validates the registry and generates the JSON schema entries, the TypeScript and C++ registries and one manual page per component; `bun run components:check` fails when any generated file is stale and `bun run test:components` runs the registry tests. Both runtimes expand the same registry, so the behavior is shared and only text measurement and painting are host-specific.

The component work also added a drawing vocabulary (paths, groups, repeat, gradients, rings, ellipses and an `svg` node), an expression language with a closed function table and a `time` root, timers and animation, margin, absolute and overlay layout, text wrapping, per-component theme overrides and color ramps, and control schemes with key hints. The specification is `contracts/spec/components-v0.1.md` with gap dispositions in `contracts/spec/components-gaps-disposition.md` and `contracts/spec/controls-and-indicators-v0.1.md`; the authoring guide is `contracts/components/README.md`. The manual covers it under "Component library guides" ([docs/ui-manual/pages/](docs/ui-manual/pages/)): overview, canvas drawing, svg, expressions, timers, layout additions, theming, machine components, authoring a component, and browser versus ESP32 differences.

Status boundaries: the machine components use the Wave 6 requests (override, babystep, Z offset, tool and work offset) and richer snapshot fields. Corresponding native machine-parity source is now present; its separate qualification remains owned by the native parity task. Marlin and GRBL adapters are not provided (Smoothieware only). The ESP32 display behavior of the library has not been verified on the physical panel.

## Authoritative records and current authorization

- `prompt.md` preserves the available literal conversation. `prompt.raw-transcript.json` retains raw overlapping records, transport repetitions and provenance. Do not rewrite speech-recognition wording as corrected quotations. Continuous-audio completeness is not guaranteed.
- This README contains the expanded, readable requirements. `CLAUDE.md` is the compact execution brief and retains existing project tooling instructions. Where literal speech and clarified requirements differ, preserve both and identify the clarification.
- `research-goal.md` supplies one copyable `/goal` command for a separate research agent. Preparing these documents does not launch that command. Research is currently stopped by Arthur's instruction; resume only through the separately authorized handoff.
- The research goal authorizes a local documentation corpus and research-viewer code. It does not authorize product firmware, a browser product interpreter, machine actuation, commits, public hosting, paid inference, purchases, external messages, account changes or execution of downloaded third-party code.

## Intended product: shared content, two runtimes

Most interface content lives on the SD card: text, layout structure, instructions, images and executable plugins where needed. ESP32 firmware is a framework that loads and interprets that content. A browser runtime, written in TypeScript, interprets the same definitions and assets through the same behavior and host ABI contract. The two runtimes should behave essentially identically; pixel-for-pixel rendering is unnecessary.

Most screens are individual YAML files. Paths are relative to the SD-card content root and link screens and assets. A button target can identify a YAML file to parse and render or a Wasm module to load and run. Exact YAML syntax, path-resolution rules, navigation history and error behavior are design questions, not implemented contracts. Do not silently select a schema or fabricate examples as deployed behavior.

There is one general-purpose Wasm plugin API and host ABI, rather than separate screen-plugin and script-plugin classes. Plugins may draw shared themed primitives and screens, create screens, interact with the user, communicate with and act on the machine, and play sounds. ESP32 and browser expose the same logical contract. The intended UI analogy was spoken as “Ratatouille”; it may refer to Ratatui-like composed primitives, but that interpretation should remain cautious until confirmed. The literal transcript keeps the spoken spelling.

Rust, C, C++ and TypeScript were mentioned as possible authoring languages. Research actual Wasm toolchains and limitations before promising support. In particular, browser TypeScript and arbitrary TypeScript-to-Wasm compilation are different claims. VM choice, ESP32 resource limits, host calls, asynchronous operations, isolation, capability permissions and ABI versioning remain undecided. OTA updating of SD content and possibly firmware is a desired direction, not a delivered feature.

## Layout, themes and inputs

One C++ engine lays out and runs every screen. The ESP32 firmware compiles `native/core` natively; the browser, desktop app and editor load the same source compiled to WebAssembly through `@smoothie-control/core`, so a screen behaves the same on the panel and in the browser. Only text and image measurement come from each host. See [the engine page](documentation/engine.md) for the build and test routes.

- Layout should adapt in a CSS-flex-like way to different screen sizes and shapes, including round panels. Information density may change with available space. Authors can optionally supply different definitions for different screen sizes. Exact breakpoints and shape constraints remain open.
- Themes are fully configurable: shared primitives and content should adapt to theme changes. Four defaults are intended: one light theme and three dark themes — Material/Google-like, cyberpunk and engineering/blueprint. The earlier “edgy riggy” transcription was subsequently clarified as engineering/blueprint; retain the original wording in the transcript without treating it as an unresolved theme choice.
- Support touch, rotary encoders, physical buttons and a joystick. Research navigation that works across these inputs; do not assume a touch-only experience.
- Support direct serial communication with Smoothieboard and its HTTP interface through the board's Ethernet connection. Smoothieware is primary; other firmware adapters are secondary. Browser transport feasibility, protocol/version details and authorization for machine actions remain open.

## Research scope and sampling

Build deep, evidence-backed coverage of **at least 50 distinct machine/interface combinations**, spanning the machine types above. About 90% should be small physical panels and 10% desktop controllers: for a 50-entry corpus, roughly 45 physical and 5 desktop interfaces. Aim for roughly 10% pre-2000, 10% from 2000 through 2010 inclusive, and 80% post-2010. Assign an era using the researched interface/version date, not a manufacturer's founding date or the retrieval date. If a year cannot be established, mark it unknown; do not force a bucket.

These are approximate sampling targets, not permission to pad coverage. Repeated models using the same controller and materially identical navigation count as one interface unless primary evidence demonstrates a distinct interface. Record the exact machine, controller, software/firmware and version/revision separately. A controller-generic manual is useful evidence but must not imply an unverified machine installation. Unknown version information blocks an exact-version completion claim.

Use dynamic, independent parallel research workflows. Give workers disjoint machine/family ownership and one common evidence schema; merge and deduplicate centrally. Rebalance work as sources are discovered or blocked. Start with a small high-quality pilot to validate evidence and explorer rendering, then keep expanding. Do not stop at a plan, target list or shallow 50-row catalogue. Preserve durable checkpoints and a coverage ledger for resumption.

## Primary sources and evidence preservation

Create `docs/research/panel-research/`. Suggested responsibility boundaries:

- `data/`: per-interface screen graphs and a merged index.
- `sources/`: downloaded primary manuals and documentation, grouped by interface.
- `assets/`: screenshots, permitted video stills, panel/machine thumbnails and faithful SVG reconstructions, with provenance.
- `inventory.json`: downloaded-source inventory, original URLs, retrieval date, media type, byte count, checksum, version, rights/access notes and download status.
- `coverage.json`: resumable evidence/depth/visual status, deduplication key, era and physical/desktop classification, blockers and next concrete steps.
- `index.html` and local viewer sources: full-page research explorer.
- `comparative-synthesis.md`: research-paper-style synthesis after substantial corpus completion, with citations and limitations.
- `verification/`: graph/data checks and desktop/mobile viewer evidence.

Prefer manufacturer/controller manuals, official documentation and official demonstration videos. Download source material and screenshots where access and reuse permit. Cite a URL plus PDF page/section, video timestamp or other precise locator and version for every screen and transition. Record both PDF file-page index and printed page when they differ. Link-only, failed and blocked retrievals must be distinguished from local downloads. Respect access restrictions, robots policies and source rights. Keep the corpus local; publication or hosting of third-party manuals needs a separate assessment. Never execute downloaded code.

Map the full **documented** navigation depth: initial/home screen, other main screens, dialogs, modes, features, displayed text and graphics, deeper settings, nested flows, action/button labels and return routes. Distinguish navigation from machine operations. Record conditions such as machine state, options, configuration, authentication or maintenance access. Every graph node and edge must cite evidence. Do not infer a Back action, hidden menu or missing text because it seems conventional. Unknown and undocumented areas stay explicitly open.

At minimum, each interface record needs identity/version, sources, screens, transitions, visuals, unknowns and coverage. Each screen needs a stable ID, title, visible labels/text, features, state/depth, precise evidence and image provenance. Each transition needs source/destination IDs, the actual action label or input gesture, conditions, direction/type and precise evidence. Keep raw source facts separate from researcher interpretation and future product suggestions.

## Local visual explorer

Deliver a real full-page local HTML explorer that can be opened from the delivered folder; bundle its data and required assets locally and avoid external runtime dependencies. The left pane lists machines with actual machine or panel thumbnails. Clicking a machine selects its graph on the right. Place the initial screen centrally with connected screen cards around it; deeper and return routes remain accessible.

Every node should visibly contain its actual screen image. If imagery is missing or oblique but primary evidence establishes the screen's content and geometry, provide a faithful evidence-based SVG reconstruction, prominently labelled as a reconstruction. Cite its source and preserve uncertainty. If evidence cannot support a faithful visual, show an explicit missing-visual state and mark that interface partial; do not invent a polished screen as if observed. Text-only cards do not satisfy completed visual coverage.

Connect nodes with directional arrows. Each transition has a circular indicator showing the button/action needed, with readable detail for long labels and source links. Distinguish return paths and deeper routes. Provide pan, zoom, fit/reset, node details, source navigation and usable interaction on desktop and mobile. Large graphs must remain readable at detail scale. Images should open at full size in a native `<dialog>`, closeable by image/backdrop click or Escape. Verify the rendered viewer at desktop and 390 CSS-pixel width, including selection, pan/zoom, evidence links, local resource loading and image-dialog behavior.

## Completion and comparative synthesis

Maintain explicit statuses: discovered, partial, blocked and evidence-backed complete. A homepage, product summary, duplicate controller or handful of main screens is not complete coverage. Count an interface as complete only after its full documented navigation depth, action labels, text/graphics and per-node visuals are mapped and source/version provenance is established. Document undocumented boundaries separately; “full documented depth” never means unknown screens were proven absent.

Report the actual complete count separately from partial and blocked records, and report sampling/deduplication exceptions honestly. Validate graph references and citations, local source/asset existence and inventory checksums. Cross-check a sample against the original manuals, including deeper and return routes. Show verification evidence; do not claim coverage or usable delivery from source inspection alone.

After substantial evidence-backed coverage, write a comparative paper with methods, corpus/sampling, evidence-derived navigation families, comparison, limitations and recommendations. Derive the families from observed interfaces rather than imposing Arthur's speculative examples. Compare navigation depth, information density, screen/task organization, input compatibility, settings access, return behavior and machine-state effects. Recommend two or three genuinely distinct navigation structures that the future product could let users choose, explaining tradeoffs and which evidence supports each option. Separate observations, inferences and recommendations. If the corpus remains incomplete, label the synthesis provisional and identify exactly what is missing.

## Hardware note (preserved original README)


Note: hardware used for prototyping: « Waveshare ESP32-S3 1.85 pouces IPS Round Display Development Board 360x360 TFT LCD Support WiFi Bluetooth pour HMI/LVGL GUI/Ardu37 », see the .md file with more details.


### Live interface graph

Use **Screen graph** beside the interface chooser to inspect the selected package, search its screens, pan/zoom the map and jump to a screen. The live screen is highlighted. Conditional routes and history-dependent Back actions are labelled; plugin-created screens cannot be inferred from YAML. Opening a screen runs its normal lifecycle actions. See [graph integration and limits](docs/implementation/interface-graph.md). This feature is source-reviewed only; compilation and runtime verification were not performed.
