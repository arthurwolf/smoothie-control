# Installing and switching interfaces

For configurable long, double and triple presses, their defaults, contextual screens and YAML export, see [Button gestures](button-gestures.md).

An SD card uses this layout:

```text
interfaces/
  workshop/
    interface.yaml
    package.yaml
    home.yaml
    ...
shared/
  device-v1/responsive/interfaces.yaml
  ...
```

Each immediate subfolder of `interfaces/` is one installation. Its name is its selection identity, independent of the package ID. Names start with a lowercase ASCII letter and contain at most 48 lowercase letters, digits, hyphens or underscores. Install at most 64 interface folders. The directory scan is bounded to 256 entries. Paths are case-sensitive; case collisions and filesystem links are rejected. Invalid or missing metadata does not become a selectable installation.

The small `interface.yaml` describes the installation:

```yaml
schema_version: "0.1"
id: "workshop"
title: "Workshop panel"
description: "Positioning, tools and jobs for this workshop."
```

All four fields are required; additional fields are rejected. The ID must exactly match the folder name. The title allows 80 UTF-8 bytes and the description 240; neither may be blank or contain control characters. The complete document is limited to4096 bytes.

`package.yaml` remains the existing executable-content manifest. It declares the entry screen, theme, files and hashes. Include `interface.yaml` in its inventory with its exact byte length and SHA-256, using media type `application/vnd.smoothie-control.interface+yaml`. Metadata never replaces package validation, and the interface title is never interpreted as a filesystem path. The package ID may be vendor-specific. The package entry screen is the interface's home destination.

Every authored installation's Settings page links to `shared/device-v1/responsive/interfaces.yaml`. This shared screen shows the host-discovered titles and descriptions, three installations per page. It emits the host command `interface.select` with the folder ID. The host exposes read-only catalogue data at `settings.interfaces.count` and `settings.interfaces.entries.<index>.id`, `.title` and `.description`. The catalogue is not arbitrary writable configuration.

A switch validates and loads the candidate package before replacing the current interface. Successful selection starts at the package entry screen, clears the previous interface's navigation context and persists the selection. Rejected package loads or failed persistence retain the current interface. Device selection is remembered in nonvolatile settings; browser selection is remembered in its local package database. A switch does not authorize machine commands or change the machine connection.

On the device the catalogue is scanned during SD content recovery, on the storage worker. After installing or removing folders, request content recovery or restart the application to refresh the catalogue. The recovery interface chooser uses the same metadata. If a remembered installation is missing or invalid, content recovery tries newest published selections before remaining valid installations; it does not invent a replacement metadata record.

In the browser, **Open SD interfaces** grants access to the SD root directory (the directory containing `interfaces/` and `shared/`). Its installations then appear in the shared Settings selector. Browser permission to that external directory must be explicitly granted again after reload; the selected package itself is stored locally and can be restored without regranting the directory. Browser previews model the same content and selection rules but do not establish physical SD, firmware or reboot acceptance.

The authored installation set is: `demo`, `cnc`, `laser`, `lathe`, `marlin`, `plotter`, `printer`, `prusa`, `smoothie-glcd`, `universal`, `universal-large` and `universal-small`. Their responsive screen variants share the selector; installations can use other home-screen paths through their package manifest.

Use `firmware/tools/build_sd_content.py` to stage the complete authored SD tree. It verifies package bytes and writes one physical shared library. Supported installations require the fixed, hash-pinned `settings.yaml` and shared selector. Admission decodes both documents. Every Settings root and variant must contain a visible, enabled button with exactly one unconditional navigation action to the selector, through unconditional ancestors. Every entry root and variant must similarly link directly to `settings.yaml`. Hidden strings, conditional buttons, lifecycle actions and inert targets do not satisfy this contract. Unsupported packages are omitted from the catalogue and rejected on activation.

Selection acknowledgement follows the new home frame, rather than event queue acceptance. The native host waits for candidate home assets and the renderer flush acknowledgement before completing the switch. Candidate startup replays current host roots, controls and viewport; failed trials retain the old runtime and release candidate ownership once. If a rollback write itself fails, the host reports `interface_rollback_failed`: the old runtime is restored but the durable selection is uncertain. Ordinary post-publication home-load failures restore the previous durable pointer and home. A power loss between durable commit and display is a distinct crash boundary: restart recovers the committed selection; cross-medium persistence and physical display cannot be made one atomic operation. Hardware presentation and power-loss recovery require separate device acceptance.
