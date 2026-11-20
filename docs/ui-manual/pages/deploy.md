---
title: "Import, update and deploy content"
section: "Guides"
description: "Keep content delivery separate from firmware and browser application builds."
permalink: /pages/deploy/
---

## Browser folder import

Extract a complete example package. Open Setup → Package setup and select its directory. Use the folder input when the native directory picker is unavailable. The browser copies the folder into its storage and starts it; if it fails to start, the previous interface is restarted.

## Browser URL import

Serve a package directory over permitted HTTP(S), ending the base URL with `/`. The server must expose `package.yaml` and all inventoried files with readable origin policy. Authentication and redirects must satisfy the loader's policy. A `file://` page cannot fetch sibling files as a normal web origin.

Do not disable browser security to make an import work. Use a server configured for the intended origin. The manual's example directories are served with a narrow loopback preview-origin allowance when using the supplied service.

## SD/package delivery

Copy the complete package according to the embedded host's documented installation/activation path. Preserve exact filenames and assets. On an SD card the package goes in its own folder under `data/screens/src/<folder>/` with an `interface.yaml` (id equal to the folder name); SD mount points, package roots, fallback content and recovery are firmware configuration, not invented YAML directives.

Never assume copying one edited screen onto an active SD card is an atomic package update. A host should validate a complete candidate and publish/activate it through its package service.

## Updating authoring sources

Keep a human-readable version and package identity. For generated demos, edit the authoring model and regenerate all documents together. Retain attribution files with redistributed icons.

## GitHub Pages documentation

This manual itself is ordinary Jekyll Markdown with local Liquid layouts, no custom runtime plugin and bundled assets. Its Gemfile pins Jekyll 3.10.0. Build with the supplied remote route and serve the static result locally. Publishing to GitHub Pages, changing repository visibility or exposing a machine panel publicly is separate authorization and is not performed here.
