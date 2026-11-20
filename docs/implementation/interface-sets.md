# Selectable interface sets

## Scope and design

The existing printer demo remains available. Eleven independent SD-compatible YAML packages add universal, printer, CNC, plotter, laser, lathe, Marlin-inspired, Smoothieware GLCD-inspired, Prusa-inspired, compact universal and large universal navigation. This is a source-only implementation request: do not compile, test, flash, connect or actuate a machine for acceptance.

The research explorer and its complete local graph corpus inform navigation, not claims of exact firmware reproduction. Encoder trees retain explicit back routes; controller families organize by task/mode; large screens group simultaneous status and controls. Partial research records remain partial.

Machine configuration discovery reads through the existing connected-machine transport. Its bounded parser produces `machine.interface_profile` visibility facts, supports hybrids, and leaves unknown classifications false. Discovery does not grant commands, expand machine capabilities or infer safe travel/output limits. Disconnection invalidates discovery. Unsupported configuration forms remain visible as unknown.

## Implementation plan and ownership

1. Content worker: read corpus and author `examples/interface-sets/<family>/package.yaml` with entry `home.yaml`, per-screen YAML and local inventory hashes. Catalogue IDs: universal, printer, cnc, plotter, laser, lathe, marlin, smoothie-glcd, prusa, universal-small, universal-large.
2. Machine worker: TypeScript public discovery contract, bounded configuration reader/parser, session lifecycle.
3. Native worker: corresponding C++ contract, machine service and ESP32 selection integration.
4. Main agent: browser bundled-package adapter and selector, discovery status/refresh, permission integration, documentation and source inspection.

## Acceptance boundary

Read source for all eleven package inventories, navigation/action contracts, snapshot projection, selection routes and lifecycle invalidation. No automated checks, tests, compilation, app launching or physical validation are permitted in this request. Source completion does not establish working runtime, visuals, device fit or physical safety.

## Browser host

The Interface selector above the preview loads one of the eleven bundled YAML packages as plain files (browser interface ids `builtin:<family>`, `browser:<package>`, `sd:<folder>`). The default demo and directory imports remain available. The browser remembers the chosen interface and restores it; edits rewrite the stored file. The host reads configuration after an explicit connection to a known Smoothieware generation and offers a read-only refresh button. Unknown firmware generations remain undiscovered. The host enables only the configuration-query capability automatically; all actuation capabilities and output maps remain explicitly configured.

The configuration status is visible beside the selector. Failure does not silently classify the machine. The control-permission checkbox now covers the existing typed override, babystep, Z offset, tool and work-offset intents used by the richer packages; service policy remains authoritative.

## Discovery limits and machine identity

The readback describes the configuration file on the controller SD card, which can differ from settings already loaded into firmware. V1 reads `/sd/config` then falls back to `/sd/config.txt`; V2 reads `/sd/config.ini`. Configuration reads use bounded response storage and Ctrl-Z framing. Raw configuration is not exposed in snapshots, UI messages or diagnostics. End the V1 file with a newline because its firmware `cat` implementation can omit a final unterminated line.

An enabled extruder indicates printer functions; enabled laser, spindle, temperature-control, fan switch and probe settings expose corresponding tools. Enabled M3 spindle switches also indicate CNC/spindle functions. Hybrid modules are retained together. Optional `ui.machine_type` (flat V1 key, or `[ui]` / `machine_type` in V2) can declare space/comma-separated types, including plotter and lathe where wiring alone is ambiguous. These are presentation hints only. Explicit host output mappings remain necessary for actuating heaters, fans or spindles.

## ESP32 selection and provisioning

Stage the families with `firmware/tools/build_sd_content.py --out <empty-directory> --fonts <font-directory>`, which copies each family folder whole to `data/screens/src/<family>/` (and the shared library to `data/screens/src/shared/`), leaving out the authoring README, generators and tests. Or copy a family folder to `data/screens/src/<family>/` on the panel SD card by hand, retaining its `interface.yaml`, `package.yaml`, screen YAML, `theme.yaml`, icon and license subdirectory (the folder name must equal the `id` in `interface.yaml`). These are content folders, not replacement firmware; see `documentation/interface-installation.md`.

At the adopted entry screen, physical Back opens the family chooser; recovery also offers **Choose interface**. Choose a family then **Use this interface**. The chooser offers the eleven families and the embedded default demo. The chooser lists the folders found under `data/screens/src/`; a missing or invalid folder shows its error and is never chosen automatically. Choosing a family stores `v2:<id>` in NVS and restarts the panel; a new choice that does not display within 10 seconds reverts to the previous one. No device was modified in this task.

## Native feature dependency

A concurrent native machine-parity owner supplied the richer job/observation fields and existing TypeScript override, babystep, Z-offset, tool and work-offset intent mirrors used by these YAML packages. Those implementations are present in the current shared source tree; this interface-set task neither ran nor claims their separate qualification.

## File selection and command controls

Both machine services now expose a bounded `machine.job_listing` snapshot. It contains actual returned root-directory paths, directory/selectability flags and completeness; refreshing or retiring a connection clears old entries. The YAML presents twelve entries per page, then separate review/start; manual full-path input remains available for files beyond the root listing. No fictitious filenames are supplied.

The manual command page uses the existing typed console intent. Browser connection setup has a separate opt-in for manual console commands; the explicit controller profile must also support console access. The absolute Z-offset page uses the existing Z-offset intent. Filament automation, probing/mesh cycles, laser firing/framing, pen hardware control and conversational/threading cycles remain visibly unavailable because their machine-specific contracts do not exist.

## Source-only completion audit

- Catalogue and all eleven `package.yaml` identities/entry paths read back (at that time with file inventories; they are metadata only now); 580 authored screens (52 in each general/specialized/universal family, 55 each in Marlin and GLCD, 54 in Prusa). Default demo source retained.
- Research synthesis and all 81 mapped graph records processed for authoring, with source references and hashes retained in the authoring index; no new research qualification claimed.
- Shared generator inspected for family-specific roots, conditional hybrid/peripheral gates, bounded real file listing, commands, explicit returns, compact/micro variants and large side-by-side workspace.
- TypeScript/native configuration contracts, output units, framing, reconnect/reset and listing projections inspected; browser selection/grants and firmware chooser/publication ownership inspected (this audit predates the plain-folder layout; firmware has no publication step now). Independent source reviewers found and resolved concrete deadline, unit, navigation, request-key and EOF-budget issues.
- No tests, typechecking, compilation, validators, browser runs, rendering, firmware flashing or physical-machine interaction were performed. Source delivery is complete; software/hardware qualification is explicitly unverified and requires a separately authorized task.
