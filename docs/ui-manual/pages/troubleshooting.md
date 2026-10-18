---
title: "Troubleshooting"
section: "Guides"
description: "Find the symptom, check one thing at a time, and get your screen working."
permalink: /pages/troubleshooting/
---

Something not showing up? Start with what you can see. Keep the diagnostic message: its file path, line number or delivery status often tells you where to look.

| What happened? | Start here |
| --- | --- |
| Import failed, or the package never opened | [Package does not activate](#package-does-not-activate) |
| A screen opens, but something is missing or cut off | [Screen missing or clipped](#screen-missing-or-clipped) |
| The diagnostic names a YAML line or field | [Invalid YAML or fields](#invalid-yaml-or-fields) |
| A value disappears when you leave a screen | [Editor value disappears](#editor-value-disappears) |
| An image or icon is blank | [Asset invisible](#asset-invisible) |
| A button makes no sound | [Sound absent](#sound-absent) |
| A machine command fails or its result is uncertain | [Machine request fails](#machine-request-fails) |
| A Wasm plugin will not start or stops responding | [Plugin rejected or retired](#plugin-rejected-or-retired) |

## Try a small, local screen

For a package, rendering or button problem, try the [Hello walkthrough]({{ '/pages/first-screen/' | relative_url }}). It uses local screen state and needs no machine connection. Press **Mark ready**: **Ready** should appear.

If Hello works, compare your package with that small example. Change one thing, regenerate the manifest after saving, then import again. If Hello also fails, keep its diagnostic and check package admission or host setup before changing your screen layout. This check tells you nothing about whether a machine command reached a controller; use the machine section below for that.

## Package does not activate

First check that you selected the extracted package folder containing `package.yaml`, rather than its parent folder or the ZIP file. Then match the diagnostic to this table. The [package guide]({{ '/pages/packages/' | relative_url }}) explains the manifest and inventory.

| Symptom | Inspect | Correction |
| --- | --- | --- |
| Digest or byte-length mismatch | Saved file bytes versus manifest | Regenerate inventory after the final edit |
| Missing file | Exact path and folder picker selection | Include the complete extracted package |
| Invalid path | Slash direction, root relativity, case collisions | Use normalized package-root paths |
| Unsupported capability | Manifest and host capability policy | Remove only genuinely optional requirements or use a capable host |
| Storage unavailable | Setup storage status and diagnostic | Retry storage or explicitly choose bounded temporary storage |
| URL import denied | CORS, redirects, mixed content, directory URL | Configure the server/approved origin; do not bypass browser policy |

## Screen missing or clipped

Check visibility expressions, variant winner and safe-area geometry. Unknown visibility hides a node. An enabled parent condition can disable descendants. A fixed-width child may overflow a narrow parent. Use a growing scroll body with persistent navigation and check the selected logical display, not just browser window width.

## Invalid YAML or fields

Quote `schema_version: "0.1"`. Use spaces, unique keys and supported primitive fields. Do not use general YAML aliases/includes or CSS strings. A button does not accept children; an icon requires a real asset path. Fix the reported line/column and reimport after regenerating digests.

## Editor value disappears

Determine whether the screen was retained or replaced. Drafts belong to an instance; replace plus reopen creates a new instance. A committed value is `screen.draft_<id>`, not an automatically saved configuration property. Session assignments survive navigation within the runtime but are not durable settings.

## Asset invisible

Check the active revision, exact path, media type, decoded dimensions and actual transparency. A monochrome icon with an opaque background becomes a filled mask. A late failed image load should report a diagnostic without replacing a newer node. SVG is not admitted by the browser raster loader.

## Sound absent

Use the host's explicit audio unlock gesture, check appearance/audio settings and the device output. The browser may reject autoplay. Keep visible confirmation; do not repeatedly replay sound in a retry loop.

## Machine request fails

Inspect connection state, selected profile, current grant/capabilities and the terminal error's delivery state. A syntax-valid request can still be unauthorized or unsupported. If bytes may have been delivered, inspect actual machine state before retrying. UI state is not proof of stopped motion.

## Plugin rejected or retired

Check Wasm ABI version, fixed imports/exports, bounded memory, supported instructions, declared asset digest and effective permissions. A positive local request ID is not completion. A trap or Worker termination retires the scope; do not replay mutating requests automatically.
