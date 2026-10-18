---
title: "Maintain and evolve a package"
section: "Guides"
description: "Treat schema, generated sources and host support as explicit compatibility boundaries."
permalink: /pages/migration/
---

## Pin the format

Use `schema_version: "0.1"` in manifests, screens and themes. A newer-looking field is not automatically an extension. Unknown ordinary fields are rejected so authors find unsupported assumptions early.

## Own the authoring source

For hand-authored packages, YAML is authoritative. For the printer demo, the JSON model and Python generator are authoritative and YAML is generated output. Document that choice beside the package. Keep generated manifest digests aligned with the final files.

## Review semantic changes

Changing IDs can discard drafts or focus continuity. Reusing IDs with different binding expressions across variants can reuse cached expressions. Changing push to replace changes state lifetime and return behavior. Changing a theme can affect text measurement and clipping. Test these as behavior, not only file diffs.

## Upgrade assets responsibly

Keep licensed sources and provenance. Regenerate PNG masks and manifests together. Verify alpha tint and labels on both host renderers before claiming parity. Do not leave a package referencing assets that were omitted from an embedded fallback's generated inventory.

## Host compatibility

A package's required capabilities, resource budgets, guest ABI and machine intents must match the host. Browser-specific image codecs or font metrics can reduce portability even when YAML validates. Keep platform limitations visible in release notes and the package README.

## Regression route

After a change: import from a clean candidate, traverse every route, exercise empty/unknown/disabled states, test keyboard and pointer, change variants/themes, retry a failed import and verify previous-revision recovery. Physical machine behavior needs separate controlled qualification.
