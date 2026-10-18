# Icons and UI authoring manual

## Requested outcome and design

Make the existing panel UI easier to scan using a coherent free monochrome icon set, and provide a complete visual manual for authors of schema-0.1 content. The documentation follows the supplied Ilium manual's grouped sidebar, article breadcrumbs, on-page contents and previous/next navigation. It is a real Jekyll/Markdown site, served on loopback port 4328 by a dedicated user systemd service. The existing reference site on 4327 and browser preview on 18474 remain available.

Use pinned Tabler Icons 3.49.0, matching the installed browser icon family. Vendor a curated machine-oriented subset with its MIT license and provenance; use bounded transparent PNGs because both current platform asset loaders support raster images. Existing `kind: icon` and `button.asset` are the reusable content-level icon interfaces. Foreground tint is a renderer concern, with original alpha preserved; no new YAML macro, schema version or script interpreter is introduced. Text labels remain alongside icons and accessibility labels remain authoritative. All 30 screens and adaptive variants receive meaningful page/action icons, rather than decorative repetition.

The manual is grounded in contracts, schemas, both implementations and existing qualified demo behavior. It distinguishes valid YAML from general YAML features, screen-local editors from session state, browser preview from physical panels, and accepted fields from current platform limitations. Runnable examples are normal packages validated through the canonical parser and loader. Visual material includes actual screenshots, annotated screen anatomy, layout/safe-area diagrams, state/action flow graphs, icon catalogues and interactive examples.

## Inventory and acceptance

- [x] Vendor licensed icons and implement shared icon/asset behavior; update all 30 demo screens and validate accessible interaction, cleanup and theme tint.
- [x] Build the Jekyll shell and complete navigation/content inventory covering start, concepts, all 12 primitives, all actions, bindings, layout, themes, package format, input, plugins, machine integration, tutorials, examples and troubleshooting.
- [x] Provide copyable tested packages/code, actual screenshots and explanatory diagrams throughout; verify every internal page/asset link and visual interaction at desktop and narrow widths.
- [x] Build remotely, publish qualified panel preview and manual, install/start a task-owned loopback user service on 4328, verify HTTP/readback and service restart behavior.
- [x] Reconcile exact files, checks, limitations and changelog, then ask Arthur to review the complete documentation.

## Boundaries

No Git mutation, research-tree edit, controller command or firmware flashing. Coordinate demo manifest additions with the concurrent firmware fallback owner. Do not restart or alter the reference documentation server. Compile and execute application/browser qualification only in isolated whole jobs on ni-vm; local service serves already built static files. Documentation assets and final site belong in the project; temporary evidence stays in marked scratch.

## Icon qualification and publication

Remote receipt `866461f627b14c5a9681b35713fd27f8` passes production/tool types, Vite build, 36 tests with 15,204 assertions, 14 platform browser checks, 72 demo checks and 672 display/theme/route checks. The test-source type stage caught a narrowing issue in a nested inventory assertion; binding the already-narrowed file array fixes it, and manual-build receipt `e4f97441b6eb4f6499c8b5faa631564a` separately confirms test-source type exit 0. No production renderer/content change followed the icon snapshot. All 83 returned artifact hashes/lengths were verified; remote source mutation is empty and cleanup is verified. Five published build files returned HTTP 200 with matching hashes on port 18474. Actual Material round, Light desktop Prepare and Blueprint narrow interaction captures were reviewed for themed masks, labels, geometry and clipping.

## Manual qualification and source inventory

The manual contains 52 pages, all twelve primitive guides, all eight action kinds, generated screen/theme/package field tables, ABI v1, nineteen labelled diagrams, twenty-one actual browser captures and five complete learning packages. Receipt `8c844d4b0be5448895094663eef0d4c6` builds Jekyll and the preview, passes strict browser-test/manual-tool types, validates five packages/six screens/53 YAML snippets, and passes 232 browser checks across all pages at 1500 px and 390 px with 114 links. All 195 returned artifacts match their recorded hashes and byte lengths; source mutation is empty and remote cleanup is verified. Actual desktop/narrow home, icon catalogue and editor captures were reviewed. Final receipt `074ec099d38b4880b9a2534ceb54385b` passes all seven stages and 237 browser checks, including exact navigation inventory, clipboard/search/mobile navigation, all image close routes, all five real package imports and catalogue contrast. All 200 returned artifacts match their hashes/lengths; 460 current relevant source files match the qualified snapshot, with no drift. Remote source mutation is empty and cleanup is verified. The final catalogue capture confirms clean monochrome strokes without inverted figure backgrounds.

Early attempts exposed missing Ruby development headers/link library, an undeclared GFM parser, a missing example screen identifier, and narrow ABI-symbol overflow. The remote runner now extracts matching development/runtime packages into its private job, explicitly injects header/library configuration into extension subprocesses, and installs the pinned GFM parser. Environment-only configuration attempts were ineffective; no system Ruby or RubyGems installation was modified. Canonical examples now decode and long prose symbols wrap while code blocks/tables retain local scrolling.

Exact source groups:

- `assets/icons/tabler/{LICENSE,README.md,catalog.json,rasterize.py,svg/*.svg,png/*.png}`: pinned MIT originals, provenance and 54 alpha masks.
- `packages/browser-platform/src/render/{node_reconciler.ts,scene_renderer.ts,accessibility_bridge.ts}`: themed icon/button masks, accessible semantics, correlated leases and cleanup.
- `demos/3d-printer/source/author.py`, all thirty generated screen YAML files, `package.yaml`, `icons/*.png`, `icons/LICENSE.txt`, `README.md`: adaptive icon-bearing content and exact inventory.
- `web/src/demo_package.ts`, `web/scripts/qualify-{demo,design}.ts`, `packages/browser-platform/src/test/080-printer-demo-integration.test.ts`: real asset bundling and complete-package verification.
- `docs/ui-manual/{Gemfile,_config.yml,.gitignore,README.md,tsconfig.tools.json}`, `_layouts/manual.html`, `_data/navigation.yml`, `_includes/icon-catalogue.html`, `index.md`, all `pages/*.md`: Jekyll source and complete navigation/content.
- `docs/ui-manual/assets/{css/manual.css,js/manual.js,diagrams/*.svg,screenshots/*.png,icons/*,schemas/*.json,downloads/*.zip}`: local presentation, interaction, visual explanations, canonical schemas and portable downloads.
- `docs/ui-manual/examples/{hello,navigation,local-editor,status,component-lab}/`: five complete package directories with real manifest digests.
- `docs/ui-manual/scripts/{generate_diagrams.py,generate_reference.py,build_examples.py,qualify-examples.ts,qualify-browser.ts,qualify-remote.sh}`: source generation and isolated executable qualification.
- `docs/ui-manual/service/{serve.py,smoothie-control-manual.service}`: loopback static serving, exact-origin readable examples and user-session startup/recovery.

## Limits and unresolved dependencies

Browser qualification uses Linux Chromium, not Safari/Firefox or a physical panel. The preview's logical geometry is not embedded display emulation. Native icon recoloring and firmware embedding are owned by the firmware lane; the browser/manual changes do not establish physical parity. Plugin, audio and machine examples describe actual contracts but do not exercise real speakers, device permissions or machine motion. The learning packages make no machine/plugin requests. Physical provisioning and any controller authorization remain separate. No browser/manual source dependency remains unresolved. Hardware qualification and controller authorization remain explicitly outside this documentation/browser deliverable.

## Changelog

Added a licensed machine-oriented monochrome icon vocabulary to every printer screen and adaptive variant using the existing icon/button asset components. Added a complete illustrated Jekyll authoring manual with concepts, tutorials, all primitive/action/field references, practical machine patterns, five importable examples, local-only visuals and a dedicated user service. The source and qualification work preserve schema/public ABI, research assets, other agents' changes and device authorization boundaries.

## Publication and review

The qualified static site contains 173 files and is live at **http://127.0.0.1:4328/**. Every served file was fetched and compared byte-for-byte with its qualified artifact. The user unit is enabled and active, starts with the user session, serves only loopback, uses the prescribed background slice/affinity, and has `Restart=on-failure`. An explicit task-owned service restart changed its process identity and returned HTTP 200. An allowed preview origin receives exactly its own CORS value; an unrelated origin receives none. Existing reference port 4327 and panel preview port 18474 remain HTTP 200.

Review entry points: [manual home](http://127.0.0.1:4328/), [first screen](http://127.0.0.1:4328/pages/first-screen/), [complete examples](http://127.0.0.1:4328/pages/examples/), [icon catalogue](http://127.0.0.1:4328/pages/icons/) and [updated printer panel](http://127.0.0.1:18474/?display=esp-round). Request Arthur's review of the complete manual. Source is written, remotely compiled, tested and run in Chromium; local static publication and service readback are verified. No physical-device or machine-motion claim follows.
