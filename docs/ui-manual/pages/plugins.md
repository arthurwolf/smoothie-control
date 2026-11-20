---
title: "Wasm plugins and host services"
section: "Guides"
description: "Use admitted guests when declarative actions are insufficient."
permalink: /pages/plugins/
---

## When to use a plugin

YAML handles screens, bounded expressions and literal actions. Use a plugin for a workflow that needs computation, terminal dialog replies, dynamic validated values or a programmatically generated canonical scene. The guest still uses the same host services and cannot bypass machine authorization.

The supplied SDKs target C, C++, Rust and AssemblyScript. AssemblyScript has TypeScript-like syntax but is a distinct language; arbitrary TypeScript/npm/browser applications are not Wasm guests.

## Declaration

```yaml
plugins:
  - id: alignment
    wasm_path: plugins/alignment.wasm
    permissions: [scene, navigation, dialogs, state, assets]
    limits: {max_queue_depth: 8}
```

This is a `package.yaml` fragment, not a complete package. Include the actual Wasm file in the package folder. Requested limits are subject to supported names and host admission; inspect the SDK/host budget reference before choosing them. Declaration, host policy, user authorization, machine capability and active session intersect; a listed permission is not automatically granted.

## Starting a guest

```yaml
events:
  activate:
    - {kind: run_plugin, plugin_id: alignment, entry: main, payload: {mode: inspect}}
```

The host verifies and loads the binary before starting it. `entry` goes into initialization metadata. ABI exports have fixed names: memory, sc_abi_version, sc_alloc, sc_free, sc_init, sc_on_event and sc_shutdown. Do not export an arbitrary `main` and expect the host to call it.

## Host operations

| Operation | Purpose |
| --- | --- |
| scene.present | Present a decoded canonical screen |
| navigation.request | Navigate or Back through the core |
| dialog.open / dialog.close | Owned modality and actual terminal replies |
| state.get / state.set | Namespaced session state |
| machine.request | Canonical intent through machine policy |
| sound.play | Platform sound policy |
| asset.read | Bounded pinned immutable bytes/text |
| lifecycle.finish | Settle parent and retire guest scope |

Requests use strict UTF-8 JSON. A positive accepted request ID means local reservation; a later keyed terminal response reports the real outcome. Do not block waiting inside an export or retry a trapped mutating export.

## Capability names

`scene`, `navigation`, `dialogs`, `state`, `assets`, `sound`, `machine.observe`, `machine.movement`, `machine.homing`, `machine.output`, `machine.console`, `machine.job`, `machine.connection`. The host rechecks grants after capability changes; revocation precedes guest notification.

## Sandbox and lifetime

No WASI, filesystem, sockets, dynamic linking, shared memory or threads are admitted. The module has bounded memory and supported instructions/imports. Browser guests run in a dedicated Worker; native guests use the admitted interpreter adapter. Stop/unload retires ownership, closes owned modality, invalidates old scenes/input and settles pending work. Hard termination cannot run guest cleanup callbacks, so host retirement is authoritative.

## SDK reference

The full ABI, envelopes, status codes and SDK source are bundled in the [SDK reference](../sdk-reference/). Start from those exact APIs, not a guessed language-specific wrapper. Compiling and installing a new guest requires its own qualification; a manifest declaration alone is not a runnable binary.
