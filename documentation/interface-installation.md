# Installing and switching interfaces

For configurable long, double and triple presses, their defaults, contextual screens and YAML export, see [Button gestures](button-gestures.md).

## Filament preparation

On a supported single-extruder printer, open **Filament** and use **Hotend controls** to choose a target appropriate for the installed material. Check the measured and reported target temperatures. Each **Load** press advances the indicated 1 or 5 mm. **Unload** reverses by the indicated amount. Each request uses 1 mm/s. Wait for the controller to report Idle before the next press. **Print flow** changes the print multiplier separately. The offline demo simulates these tasks.

Feed is disabled by default. A host profile author must verify that the installed Smoothieware V2 build supports active-tool E jogging and that the configured tool, heater and temperature label describe the same physical extruder. Smoothieware V1 and multiple tools are unsupported. Keep the controller's own protection enabled. The software checks cannot determine which material is loaded.

In the browser, open **Connection → Documented machine profile**. Use the existing controller profile with these settings.

- Set `firmware_generation` to `v2` and `firmware_version` to the exact build returned by the controller's firmware query.
- Enable `jog` and `jog.extruder` in `capabilities`. Keep `E` out of `axis_map`. Enable `query.machine_config`, `query.firmware_identity`, `query.status`, `query.temperature` and `query.job_progress` for the required observations. Heater changes separately require `set_output`.
- Map one readable `heater` in `output_map` with `tool` set to the number 0, `role` set to `hotend`, `readable` set to true and `unit` set to `celsius`. Its identifier must match the measured hotend label in the M105 report and use `celsius` in `units`. Use the printer's actual limits and the M104 write mapping with parameter S.
- Choose Smoothieware V2 in the connection form and allow machine changes for this connection. The console permission is unnecessary. Verify the controller firmware from **Filament** when prompted.

An embedded panel can opt in with explicit `generation=v2`, `control=1`, one `hotend` in `outputs` and `filament_build` set to the URL-encoded exact firmware build. This preset assumes tool 0, heater T and a 0–300 °C mapping. Use a documented machine profile instead if the mapping or limits differ. Read-only panels cannot feed filament.

The controller must report Idle without an active or paused job. Feed requires a current measurement and target from the same observation. Both must fall within the mapped heater range and be at least 170 °C, with the measurement within 5 °C of target. These are admission checks, not a recommended material temperature.

## SD card layout

An SD card uses this layout:

```text
config.yaml
data/
  screens/
    src/
      workshop/
        interface.yaml
        package.yaml
        home.yaml
        ...
      shared/
        device-v1/responsive/interfaces.yaml
        ...
  fonts/
    montserrat-12.bin
    ...
```

Each immediate subfolder of `data/screens/src/` is one interface, except `shared` (the shared screen library) and names starting with `.` (temporary upload folders). The folder name is the interface's identity on the card: the panel refers to it as `sd:<folder>` (`flash:<folder>` for the same layout on the interface flash, `builtin:demo` for the demo embedded in the firmware). Names start with a lowercase ASCII letter and contain at most 48 lowercase letters, digits, hyphens or underscores. Install at most 64 interface folders. The directory scan is bounded to 256 entries. Paths are case-sensitive.

The files in a folder are its content: there is no file inventory and no hash list to keep up to date. Edit any screen with a text editor, copy a folder to install it, delete a folder to remove it. A screen that refers to `shared/<path>` reads `data/screens/src/shared/<path>`; any other path is relative to the interface's own folder.

The small `interface.yaml` describes the interface:

```yaml
schema_version: "0.1"
id: "workshop"
title: "Workshop panel"
description: "Positioning, tools and jobs for this workshop."
```

All four fields are required; additional fields are rejected. The ID must exactly match its folder name. The title allows 80 UTF-8 bytes and the description 240; neither may be blank or contain control characters. The complete document is limited to 4096 bytes.

`package.yaml` holds the interface's metadata: `schema_version`, `package_id`, `package_version`, `entry_screen` (the home screen), and optionally `theme` and required capabilities. A `files:` list left over from older cards is ignored with a warning. Metadata never replaces content checks: every screen is still decoded and validated when it is opened. A folder whose `interface.yaml` or `package.yaml` is missing or invalid is listed with its error and is never chosen automatically.

To convert a card written for older firmware (`interfaces/<name>/`, `shared/`, `revisions/sc-…/`), mount it and run `python3 firmware/tools/migrate_sd_layout.py <card-root>`. It only reports what it would do; add `--apply` to move `interfaces/<name>` to `data/screens/src/<name>`, `shared/` to `data/screens/src/shared/` and each complete `revisions/sc-<hex>` to `data/screens/src/imported-<first 8 hex>` (with its `interface.yaml` ID set to that name). It removes the `files:` list from every moved `package.yaml`, skips unfinished uploads (a `.staging` marker) and never overwrites an existing folder. Old files the new firmware ignores (`selection.0`, `selection.1`, `sc-platform/`, `.smoothie-screen-cache-*`) are left in place and reported as safe to delete. Output is JSON lines.

Every authored interface's Settings page links to `shared/device-v1/responsive/interfaces.yaml`. This shared screen shows the discovered titles, descriptions and folder names in a continuously scrollable list. The folder name distinguishes interfaces with identical descriptions. It emits the host command `interface.select` with that ID. The host exposes read-only catalogue data at `settings.interfaces.count` and `settings.interfaces.entries.<index>.id`, `.title` and `.description`.

## The screen compiler file

Firmware built with `CONFIG_SC_SCREEN_COMPILER_WASM` compiles screens on the panel with `data/system/screen-compiler-v1.wasm` from the SD card instead of a compiler inside the firmware. The firmware accepts only the exact build it was made with: it checks the file's SHA-256 before running it. `python3 firmware/tools/build_sd_content.py` copies the file into a staged card, and every release ships it next to the firmware image.

If the file is missing or comes from a different build, screens that already have current compiled packs still open, and the built-in demo and the interface chooser keep working. Any screen that needs compiling shows an error with the code `compiler_missing`. The message names `data/system/screen-compiler-v1.wasm` and the expected SHA-256. Copy the file from the release that matches the firmware to fix it. On the console, `storage status` reports `compiler=wasm` and the compiler's load and compile times.

When the running firmware was itself built with the Wasm compiler, updating firmware from the SD card (`fs ota PATH SHA256`) installs the compiler before it selects the new image. Firmware without it leaves the compiler out to stay inside its flash slot, so after updating from such a firmware, copy the file to `data/system/` yourself. Put the release's `screen-compiler-v1.wasm` in the same folder as the image. If the new image needs a compiler the card does not already hold, the update copies the file to `data/system/` and reads it back. If the file is missing or its SHA-256 differs from the one the image expects, the update stops and the running firmware stays selected. A compiler with a different ABI number gets its own file name, so the previous firmware still finds its own compiler after a rollback. A firmware image sent by the host import tool goes through the same check. It looks for the file in `data/system/` and at the root of the card, so copy the release's `screen-compiler-v1.wasm` to the card first. The import does not transfer the compiler itself.

See [screen files and compilation](screen-files-and-compilation.md) for compiled packs, errors and compiling on a computer.

## Choosing and switching

At startup the panel scans the folders and tries, in order: the remembered interface when it is valid, every other valid SD interface by folder name, every valid interface-flash interface, then the embedded demo. An attempt succeeds when its home screen reaches the display; a load failure, or no display within 10 seconds, moves on to the next candidate. When every candidate fails the panel shows a recovery screen that names the `data/screens/src/` folders to check.

Choosing another interface saves it and restarts the panel. The choice is remembered in nonvolatile settings as `v2:<id>`; selections saved by older firmware (revision names) are ignored, so the first boot after an update picks the first valid folder. A new choice is on trial until its home screen is displayed: if it fails to load or display within 10 seconds, the panel restores the previous interface and opens the interface chooser with the error. A switch does not authorize machine commands or change the machine connection.

After installing or removing folders from a computer, restart the panel (or request content recovery) to refresh the list; uploads through the panel (below) refresh it themselves. Restart the panel after replacing the card or changing font files: loaded font faces remain in memory for the current run.

In the browser, **Open SD interfaces** grants access to the SD root directory containing `data/screens/src/`. Its installations then appear in the shared Settings selector. Browser permission to that external directory must be explicitly granted again after reload; the selected package itself is stored locally and can be restored without regranting the directory. Browser previews model the same content and selection rules but do not establish physical SD, firmware or reboot acceptance.

The authored installation set is: `demo`, `cnc`, `laser`, `lathe`, `marlin`, `plotter`, `printer`, `prusa`, `smoothie-glcd`, `universal`, `universal-large` and `universal-small`. Their responsive screen variants share the selector; installations can use other home-screen paths through their package manifest.

Use `firmware/tools/build_sd_content.py --out <empty-directory> --fonts <generated-font-directory>` to stage the authored SD tree. It copies each authored interface folder whole to `data/screens/src/<folder>/` and the shared library once to `data/screens/src/shared/`, leaving out generator and test material (names starting with `.`, the `source/`, `tests/` and `__pycache__/` folders, and `*.py`, `*.pyc` and `*.md` files). It refuses symbolic links, special files, names that are not FAT-compatible (including trailing spaces or dots), paths longer than 512 UTF-8 bytes, case collisions, a `package.yaml` that still lists files, and an `interface.yaml` whose ID differs from its folder. The output directory itself must not be a symbolic link. The font directory must contain nonempty `montserrat-<size>.bin` files for sizes 12, 14, 16, 18, 20, 22, 24, 28 and 32, generated by `firmware/tools/generate_sd_fonts.py`. The stager rejects missing, empty, linked or oversized fonts and checks the generated format's table, glyph, character-map and kerning bounds. The firmware independently validates that format and stages decoded faces with checked allocation. Other binary-font formats are not supported. To add missing fonts of a staged tree to a mounted card without replacing existing files, run `build_sd_content.py --out <staged-directory> --publish-fonts <card-root>`.

Staging also compiles every screen for each supported board into `data/screens/compiled/` through `bun run screens:compile` (bun must be installed; a screen that does not compile fails staging with its file and line). `--no-packs` stages the YAML only, and the panel then compiles each screen when it first opens it.

Run `python3 firmware/tools/audit_sd_links.py [staged-directory]` to check every interface folder for missing literal navigation and asset references, including shared screens in the context of each interface. Without an argument it audits the repository sources. The tool emits JSON lines and returns a nonzero status for missing metadata, duplicate keys, invalid YAML or unresolved references. A forwarding page must lead directly to a screen. A second forwarding page fails the audit even if both files exist. It does not check dynamic navigation, reachability, asset decoding or rendering; device qualification remains separate.

To review a staged tree against an existing card without modifying either, mount the card read-only and run `python3 firmware/tools/build_sd_content.py --out <staged-directory> --compare-card <card-root>`. Add `--compare-prefix data/screens/src/printer` to limit a run to that staged subtree; the summary states its scope. The JSON lines identify missing, byte-identical and conflicting staged files using SHA-256, followed by counts. Results are emitted as they are checked; a read error leaves partial results without a summary and exits unsuccessfully. Only a successful exit with a summary represents a complete comparison of the stated scope; separate runs are separate point-in-time observations. ASCII case aliases, symbolic links and overlapping roots are rejected; other filesystem-specific case mappings are not validated. Unrelated card files are left alone and are not listed. This is not an update procedure; it does not authorize or perform replacement of conflicting files.

## Screen parameters

A screen can declare a finite set of string values for each parameter. The default must be one of those values.

```yaml
parameters:
  axis:
    values: [X, Y, Z]
    default: Z
```

An authored navigation action can open another version of the same screen.

```yaml
kind: navigate
target: max-speed.yaml
arguments:
  axis: X
```

Use `parameters.axis` in a binding to read the resolved value. Omitted arguments use their defaults. Unknown names and values outside the declared choices reject navigation. Back restores the previous instance and its arguments. Recompile screen packs after updating the screen compiler or firmware.

A navigation argument can also use an event expression. This example keeps the currently displayed axis while opening its fine movement controls.

```yaml
kind: navigate
target: move-axis.yaml
arguments:
  axis:
    expr: parameters.axis
  mode: fine
```

The engine evaluates each expression in the originating screen. Every result must be a nonempty string of at most 64 UTF-8 bytes. The destination must declare the argument and allow the value. Failed evaluations and rejected values leave the current screen active. Defaults apply to omitted arguments.

To preserve a previously published path when consolidating screens, leave a small screen at that path with a fixed compatibility route. For example, this extension can appear on the old `move-z.yaml` screen:

```yaml
extensions:
  smoothie-control:route-alias:
    kind: navigate
    target: move-axis.yaml
    arguments:
      axis: Z
      mode: fine
```

Keep a valid root with an upgrade notice on the compatibility screen. Link new controls directly to the parameterized destination. The engine follows one compatibility route, using its literal arguments, before opening the destination. The old path cannot accept additional arguments. Keep machine request targets and input limits in the matching conditional branches when they differ between variants. Use bindings for read-only text and values that follow the parameter. A header icon can use `bindings.text` for its accessible name. Omit a fixed `a11y.label` so the engine uses the bound name while the icon still displays its asset.

A route with empty `arguments` that points into a shared library (`shared/...`) is a relocation: it passes the caller's arguments on to the shared screen, which validates them like any other call. A route with fixed arguments accepts none from its caller.

Update the app before installing sources that use these routes. If you distribute compiled packs, regenerate them with compiler ABI 3 for expression arguments and compatibility routes. Keep the previous app and its matching card contents available together for rollback.

To include adaptive packs in a browser build, compile the built-in packages with `sc-compile --target adaptive`. In the build workspace, run `python3 tools/screen-compiler/stage_web_packs.py <compiled-adaptive-directory> web/adaptive-packs` before `bun run web:build`. The compiler output directory here is `compiled/adaptive`. The browser considers staged packs for built-in screens with at least 64 KiB of effective source. It verifies the source and dependencies before using a pack and skips pack preparation when the matching definition is already cached. Saved edits and missing or invalid packs use the effective YAML.

A read-only position readout can follow the selected axis. Match each branch to the values declared by the screen.

```yaml
- id: axis-position
  kind: value
  bindings:
    value: "parameters.axis == 'X' ? machine.axes.x.value : parameters.axis == 'Y' ? machine.axes.y.value : machine.axes.z.value"
```

### Edit screen with AI

On a web build configured with a generation service, open the screen context menu by right-clicking or holding a touch on empty screen space and choose **Edit screen with AI**. For a screen with parameters, **This version** saves an override for the current combination of values. **All versions** edits the shared screen source. Saving the shared source leaves existing overrides intact. An override based on older source is marked stale and the browser displays the current shared source for that version.

If you assigned a panel-button gesture to open the screen context menu, use **Next** or **Previous** to highlight **Edit screen with AI**, then press **Enter** to open it.

Enter a multiline instruction and review the source-sharing choice before requesting a preview. The request includes the screen YAML, instruction, edit scope, current parameter values, and display dimensions and shape. Refinement sends the last valid candidate YAML along with the follow-up instruction. Compare the preview with the original or inspect the YAML. Use **Refine** to send a follow-up instruction, **Try again** to repeat the previous request, or **Discard** to exit. **Apply changes** saves the preview. **Undo screen edit** reverses that save if the affected files still match the saved revision.

Web builds enable generation with `VITE_SCREEN_AI_PRIMARY`, an HTTPS service endpoint. An approved fallback can be configured with `VITE_SCREEN_AI_FALLBACK` on an independent HTTPS origin. The fallback requires the user's consent in the editor. Kilo Auto Free can route requests to providers that retain prompts and responses. Share only public screen source and instructions. [Kilo Auto Free data handling](https://kilo.ai/docs/gateway/models-and-providers#kilo-autofree)

The editor accepts changes to the title and read-only text or value readouts. For example, on a maximum-speed screen authored with an axis parameter, select Z and choose **This version**, then ask to show the Z axis position in the upper-right corner. To add the readout for every axis, choose **All versions** and ask the readout to follow the selected axis. The compiler checks the generated screen and validates its static navigation targets against the local package before opening the preview.

During an **All versions** review, use the preview parameter controls to inspect another value. Original and Preview both use that value for comparison. Apply still saves to the shared source, and the live screen keeps the parameters it had when you opened the editor. In browser review, expand **YAML changes** to see the added and removed lines before applying.

When you re-import an interface in the browser, an unchanged source keeps its saved edits. If a new source revision affects an edit saved for one version, the editor marks that edit as stale. A package update that would overwrite an edited base screen or remove a screen with saved edits stops before replacing any files. Older manual edits saved without revision records cannot be identified during re-import.

On ESP32-S3, open the screen context menu with a touch hold or a control assigned to **Screen context menu**. Choose the edit scope and enter the instruction using the panel's text entry controls. Use **Show original** and **Show preview** to compare, then **Apply changes** to save. The panel offers the same **Refine**, **Try again**, **Discard**, and revision-checked **Undo screen edit** actions.

Use **<** and **>** on the touch keyboard to move within the prompt, or select **Cursor left** and **Cursor right** when using physical controls. **Enter** on the touch keyboard inserts a line break. **Done** finishes editing the instruction.

On ESP32-S3, enable `CONFIG_SC_SCREEN_AI_KILO_DIRECT`. With internet access, the panel builds the prompt and sends it directly to Kilo Gateway’s chat completions API using Kilo Auto Free. The panel verifies Kilo’s TLS certificate. The preview uses a local read-only machine snapshot, which stays on the panel.

The browser generation service uses the Smoothie Control screen-edit request format. The handler in `tools/screen-ai-generation/route.ts` connects to the Kilo Auto Free adapter in `tools/screen-ai-generation/kilo_auto_provider.ts`. Configure admission, quotas, the browser origin and an approved paid proxy on that service.

For a private staging network, run `bun tools/screen-ai-generation/server.ts`. Set `SCREEN_EDIT_BIND` and `SCREEN_EDIT_PORT` for the listener, `SCREEN_EDIT_CLIENT_IPS` to a comma-separated list of allowed client addresses, and `SCREEN_EDIT_TLS_CERT` and `SCREEN_EDIT_TLS_KEY` to existing certificate and key files. Load `SCREEN_EDIT_APPROVED_PAID_PROXY` from the approved proxy pool in the service environment. For browser tests, set `SCREEN_EDIT_BROWSER_ORIGINS` to the allowed browser origins. Point the host fallback setting to the listener's HTTPS `/edit` endpoint and use a certificate the host trusts. The staging listener admits six submissions per minute and checks the connecting IP directly. Run it on a private network with clients connecting directly.

Generation needs a connection to the configured service. If a request fails, return to the saved instruction and try again when the connection is available. If you already have a valid preview, you can return to it after a failed retry. The source on disk changes only when you apply the preview.

## Copying files over USB (MTP)

On the panels with native USB (the 1.85-inch round, 3.49-inch long-bar and 2.41-inch AMOLED ESP32-S3 boards), the USB port is a composite device: a serial debug console plus an MTP ("media device", like a phone or camera) function. The computer sees two storages, **SD card** and **Interface flash**, and lists their folders while the panel keeps running its interface; there is no maintenance mode or volume handoff. Linux file managers (GNOME Files through gvfs, KDE through kio-mtp), Windows Explorer and macOS MTP clients such as OpenMTP need no driver.

Each file a computer copies is written to a temporary name and only appears under its real name after the last byte arrived, so an interrupted or cancelled copy never leaves a half-written screen in place. Temporary files are not listed. Copies, deletions, renames and new folders take the same path as the panel's own editor: compiled screen packs of an edited source are discarded before the source changes, and the panel picks up the change. Changes made by the panel while a computer is connected are announced to it, so a refreshed folder view shows them.

Copying a whole interface folder into `data/screens/src/` installs it; restart the panel (or request content recovery) to refresh the interface list, as for a card edited in a card reader. Files of 4 GiB or more are refused (FAT limit). MTP has no partial overwrite: a changed file is always replaced as a whole.

The CrowPanel Advance 5.0 has no native USB; manage its card with the framed-console `fs` commands (`firmware/tools/sd_shell_client.py`) or a card reader.

## Physical qualification limits

The pilots below were run with firmware that stored interfaces under `interfaces/` with hash-pinned `package.yaml` inventories and selected them in place. Their measurements and observed routes remain valid evidence for that firmware; the folder layout and restart-based switching above have not yet been physically qualified on these panels.

The pilots used the USB mass-storage function that MTP has replaced (volumes handed to the computer in maintenance mode). Composite S3 USB limits each event-processing batch to one event before servicing console traffic. This is latency hardening, not a physical reliability qualification: synchronous SD operations and host scheduling delays can still interrupt supervision. Later round-panel sessions lost supervision with host-owned SD and with application-owned SD; the exact cause remains unproven.

On 2026-11-16 the original 1.85-inch round S3 passed one isolated CNC installation pilot. Create-only USB mass-storage publication added 244 files (6,047,365 bytes, including the manifest), and independent card reads matched the manifest, home, jobs and all nine font files. After host unmount, application reclaim and a fresh normal startup, the chooser displayed the exact installation folder and title. Selecting it rendered `cnc-home`; Files opened `cnc-jobs`, and Back returned to `cnc-home`, with machine authorization disabled throughout. A subsequent fresh boot automatically restored CNC and repeated Files → Back, with healthy local operation and inspected submitted framebuffers. This establishes this SD-backed route and observed restoration, not optical panel condition or every screen and variant. Exact raw stored-preference readback, the other eleven packages, corrupt/removal/interrupted-write cases and the other displays remain under qualification.

The same pilot measured matching read-and-hash results of 48,882 bytes in 399,024 microseconds for the CNC home document and 90,984 bytes in 507,257 microseconds for jobs. These are individual SD file inspections, not complete screen-load times or comparable flash/cache measurements. Existing card files and fonts were preserved; no firmware update was needed for this pilot.

The 3.49-inch long-bar also passed CNC Home → Files → Back and automatic selection restoration after controlled reboot, with inspected submitted framebuffers and machine authorization disabled. Its exact saved revision and full manifest digest passed independent preference integrity checks. The reboot returned its preserved confirmed fallback; the separately restored trial remained unconfirmed and rolled back. Four packages (CNC, demo, laser and lathe) and all nine fonts passed complete card readback. An interrupted Marlin installation remained untouched, was excluded from the chooser and produced a visible repair warning. Only the CNC route was exercised; this does not qualify every screen, the other packages or destructive power-loss recovery. Matching home/jobs SD read-and-hash measurements were 109,607 and 136,922 microseconds respectively, with the same byte counts and digests as the round pilot.

The round panel also completed three alternating firmware-worker reads of an identical 141,211-byte screen file from SD and flash, with matching SHA-256 throughout. Median read-and-hash times were 682.057 ms from SD and 44.895 ms from flash. Tracing and injected input were off, and no screenshots were transferred during measurement. These are warm file inspections using different SD/flash read-and-hash implementations; they exclude parsing, layout, presentation and persistent-cache creation/loading. Existing content was reused without card or flash writes.

## Serial provisioning command

Debug firmware can receive isolated packages over its existing framed serial connection using `firmware/tools/sd_import_client.py`. The original round panel's rescue supervisor owns its serial connection while supervising; do not open a competing client. Reserve the exact physical panel before any command. Use its stable serial identity, rather than a changing `ttyACM` number, and close other serial clients first.

The command defaults to 115,200 baud. Pass `--baud 460800` before the subcommand only for firmware explicitly built with the matching debug UART rate; native USB treats the baud setting as nominal. The journal and connection event retain the chosen baud. Baud selection does not change chunk limits or retry behavior.

The command provides `state`, `status` and `upload`. Its JSON-lines output reports actual operation results. `state` reads the last completed and active transfer identities in the current firmware session. `status` reads one retained operation without acknowledging, aborting or replaying it; supply the exact `--transfer` and `--sequence` from the upload's error or journal.

Stage content with `build_sd_content.py`. Set `SC_PANEL_PORT` to the reserved panel's exact stable serial path, `SC_SD_STAGE` to that staged tree and `SC_IMPORT_JOURNAL` to a new journal file in your task's marked scratch directory. Check `state` first. The example transfer base below is accepted only when no transfer is active and the reported last identity is below 100:

```sh
python3 firmware/tools/sd_import_client.py --port "${SC_PANEL_PORT:?Set the reserved panel serial path}" state
python3 firmware/tools/sd_import_client.py --port "${SC_PANEL_PORT:?Set the reserved panel serial path}" upload \
  --staged-root "${SC_SD_STAGE:?Set the staged tree}" \
  --transfer-base 100 --journal "${SC_IMPORT_JOURNAL:?Set a new task journal path}"
```

`--staged-root` uploads every folder under the staged `data/screens/src/` (each interface plus `shared`) and the staged fonts. To upload less, use repeatable `--folder NAME=DIR` arguments (each `DIR` becomes `data/screens/src/NAME` on the card; `NAME` is the interface id, or `shared`), or `--fonts` for a directory containing all nine generated sizes. Do not combine `--fonts` with `--staged-root`. Every folder and all requested fonts are read and retained in memory before serial connection; changing those source files afterward cannot change the transmitted bytes. Hidden files and folders (names starting with `.`) are skipped; symbolic links are refused. A journal is created exclusively and each operation intent is flushed before transmission. Existing journal files are never replaced. Progress reports completed payload bytes, mutations and files; publication remains a separate result.

Each folder is written to `data/screens/src/.incoming-NAME/` first. Publication checks that `package.yaml` and `interface.yaml` decode and that the interface id equals the folder name, then replaces any existing `data/screens/src/NAME` as a whole (files that are not in the upload disappear) and refreshes the panel's interface list. A rejected or aborted upload leaves the existing folder untouched.

Journal synchronization speed can dominate small serial chunks. A local comparison of twenty durable records took 4.403 seconds on the temporary disk and 0.059 seconds on the build disk. Use a new journal on the mounted build disk in a marked task-owned directory for the physical pilot; measure the actual upload before expanding to all folders. Both operation intent and completion remain synchronized individually. Retained operation status is queried immediately after a pending admission; the 50 ms delay applies only between repeated pending status queries. This avoids an unconditional delay without retrying any mutation.

An upload publishes content without activating an interface, initializing machine configuration or restarting the panel. Font publication reports that a restart is required. Firmware support for serial font publication, physical FAT behavior, transfer speed and worker stack headroom must be qualified on the selected panel. A host regression or an acknowledged chunk does not establish physical publication or rendering.

Exit zero means the requested command completed; exit two means validation or a known operation failed; exit three means a mutation or its acknowledgement has an unknown outcome. On an unknown outcome, the command stops without retrying or automatically aborting. Preserve the journal and inspect the reported identity. Neither the journal nor the session watermark is a restart-safe device identity allocator: after a board reboot, an old status may be unavailable and must never authorize replay. Read the card's `data/screens/src/` folders back (for example through the shell `ls`/`cat` commands or MTP) before deciding what to do next. An incomplete or conflicting installation remains preserved.
