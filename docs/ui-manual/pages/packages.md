---
title: "Packages and activation"
section: "Concepts"
description: "A package is a folder of files with a small metadata file; the host decodes each screen when it opens."
permalink: /pages/packages/
---

## Folder layout

```text
workshop-panel/
├── package.yaml
├── home.yaml
├── screens/
│   └── prepare.yaml
├── themes/
│   └── workshop.yaml
└── icons/
    ├── printer.png
    └── LICENSE.txt
```

Every reference is **package-root-relative** (or starts with `shared/` for the shared library on a panel). From `screens/prepare.yaml`, `icons/printer.png` still means the package's `icons` directory. Absolute paths, `..`, `.`, empty path segments, backslashes, colons, query strings and fragments are invalid. Percent escapes remain literal; `%2e` is not decoded into `.` by the core path normalizer. Avoid case-only filename differences; the staging tools reject ASCII case collisions.

## Package metadata

```yaml
schema_version: "0.1"
package_id: workshop.panel
package_version: "1.0.0"
entry_screen: home.yaml
# Optional theme: themes/workshop.yaml
```

`package.yaml` holds metadata only: `schema_version`, `package_id`, `package_version`, `entry_screen` (the home screen) and optionally `theme` and required capabilities. There is no file list and no hashes to keep up to date; the files in the folder are the content. A `files:` list left over from an older package is ignored with a warning. The package version is author metadata, not a promise that a version label is unique.

On an SD card or the interface flash a package is one folder, `data/screens/src/<folder>/`, next to a small `interface.yaml` whose `id` equals the folder name. Screens that refer to `shared/<path>` read `data/screens/src/shared/<path>`. See `documentation/interface-installation.md` in the repository (Installing and switching interfaces) for the full card layout, folder-name rules and limits.

`required_capabilities` declares host capabilities that the host must satisfy. `plugins` declares plugin IDs, paths, permission requests and resource limits. A declaration does not grant authority.

## What happens when an interface opens

The host reads `package.yaml` for the entry screen, then reads and decodes each screen when it is opened. Nothing is checked against a hash. The firmware names interfaces `sd:<folder>`, `flash:<folder>` and `builtin:demo`; the browser keeps its files in IndexedDB, keyed by interface id and path. Choosing another interface on a panel saves the choice and restarts; a new choice that does not display its home screen within 10 seconds reverts to the previous one.

## Updating a package

Edit the files and copy the folder again, or edit a screen in place (the panel and browser rewrite the file and keep the previous version as `<file>.bak` on the panel). Replacing a folder on the panel through an upload replaces it whole: files that are not in the upload disappear, and a rejected upload leaves the existing folder untouched. A ZIP is a distribution container; extract it before using the current folder picker. URL imports require readable HTTP(S) responses and normal origin policy.

## Storage is host-owned

Screen state and session state are not filesystem writes. Browser package storage, appearance settings and SD installation are distinct services. If IndexedDB is unavailable, the browser can offer bounded temporary storage; it explicitly reports that changes are not saved. Do not present this as persistent machine configuration.


## The activation boundary, opened up

<figure>
<img src="{{ '/assets/diagrams/activation-cutaway.svg' | relative_url }}" alt="Candidate manifest and bytes are inspected and decoded before immutable publication and activation. Failure reports a terminal result; previous verified revision remains a recovery option.">
<figcaption>Explanatory schematic; <a href="{{ '/assets/diagrams/activation-cutaway.svg' | relative_url }}">open the full-size vector diagram</a>. Activate the illustration for the image viewer.</figcaption>
</figure>

Note: this diagram and table describe the earlier candidate-inspection model (inspect, publish, activate). The panel firmware no longer has an inventory, publication or revision step (since 2026-11-20 it reads plain folders), and the diagram has not been redrawn yet. "Folder selected" is not equivalent to "screen rendered".

| Stage | Evidence it establishes | It does not establish |
| --- | --- | --- |
| Inspection | Candidate content passed the applicable checks. | A storage write or visible screen. |
| Storage | The files are available to readers. | Successful entry-screen rendering. |
| Selection | The host chose the interface and started the runtime. | Machine permission or physical execution. |

A failed candidate must produce a useful diagnostic rather than a partially loaded interface. On a panel, a failed boot or a new choice that does not display within 10 seconds falls back to the previous or next valid interface, and finally to a recovery screen; this is a boot rule, not a promise that every display error rewinds storage.

Copying files to an SD card is a different host procedure from browser storage. Neither path turns permission declarations into a grant to move machinery. See [machine integration](../machine-integration/) for authorization and delivery boundaries.
