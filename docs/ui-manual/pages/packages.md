---
title: "Packages and activation"
section: "Concepts"
description: "The manifest inventories immutable bytes before a candidate becomes active."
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

Every reference is **package-root-relative**. From `screens/prepare.yaml`, `icons/printer.png` still means the package's `icons` directory. Absolute paths, `..`, `.`, empty path segments, backslashes, colons, query strings and fragments are invalid. Percent escapes remain literal; `%2e` is not decoded into `.` by the core path normalizer. Avoid case-only filename differences; portable inventories reject ASCII case collisions.

## Manifest fields

```yaml
schema_version: "0.1"
package_id: workshop.panel
package_version: "1.0.0"
entry_screen: home.yaml
# Optional theme: themes/workshop.yaml
files: []  # Replace with generated records before importing.
```

This fragment explains the outer structure; `files: []` is not a useful complete package. Download a complete example or generate records as shown in [Your first screen](../first-screen/).

Each record has `path`, `byte_length`, lowercase SHA-256 `sha256` and `media_type`. The manifest itself is excluded from the inventory. Include every screen, asset, theme and declared Wasm binary required by the package. The package version is author metadata; the immutable revision derives from inspected content, not a promise that a version label is unique.

`required_capabilities` declares host capabilities that admission must satisfy. `plugins` declares plugin IDs, paths, permission requests and resource limits. A declaration does not grant authority.

## Activation sequence

![Candidate inspection, immutable publication and active revision]({{ '/assets/diagrams/activation.svg' | relative_url }})

The coordinator validates the manifest, inspects each file, validates documents, then requests publication. The browser stores verified revisions in IndexedDB and switches its active pointer through the activation path. A failed inspection or publication produces a structured error; the previous verified revision remains the recovery option.

## Updating a package

Edit sources, regenerate the inventory, increment the human-readable version, and import the complete folder. Do not edit an already activated browser revision in place. A ZIP is a distribution container; extract it before using the current folder picker. URL imports require readable HTTP(S) responses and normal origin policy.

## Storage is host-owned

Screen state and session state are not filesystem writes. Browser package storage, appearance settings and SD installation are distinct services. If IndexedDB is unavailable, the browser can offer bounded temporary storage; it explicitly reports that changes are not saved. Do not present this as persistent machine configuration.


## The activation boundary, opened up

<figure>
<img src="{{ '/assets/diagrams/activation-cutaway.svg' | relative_url }}" alt="Candidate manifest and bytes are inspected and decoded before immutable publication and activation. Failure reports a terminal result; previous verified revision remains a recovery option.">
<figcaption>Explanatory schematic; <a href="{{ '/assets/diagrams/activation-cutaway.svg' | relative_url }}">open the full-size vector diagram</a>. Activate the illustration for the image viewer.</figcaption>
</figure>

A package crosses several boundaries before it can be presented. Inventory describes the candidate; inspection verifies its bytes and decoded documents; publication records an immutable verified revision; activation selects that revision through the host coordinator. These stages have different failure results. “Folder selected” is not equivalent to “screen rendered.”

| Stage | Evidence it establishes | It does not establish |
| --- | --- | --- |
| Inventory | Expected paths, lengths and digests. | That supplied bytes match. |
| Inspection | Candidate content passed the applicable checks. | A storage write or visible screen. |
| Publication | Identifiable verified revision is available to readers. | Successful entry-screen rendering. |
| Activation | Host revision selection and runtime start are accepted. | Machine permission or physical execution. |

A failed candidate must produce a useful diagnostic rather than a partially loaded interface. Keep the previous verified revision as a recovery option; selecting recovery is a host operation, not an automatic promise that every display error rewinds storage. The currently visible runtime can retain its old revision while a replacement loads, so active storage metadata alone does not prove what is on screen.

Browser publication uses IndexedDB and host-owned revision bookkeeping. Copying files to an SD card is a different host procedure. Neither path turns manifest permission declarations into a grant to move machinery. See [machine integration](../machine-integration/) for authorization and delivery boundaries.
