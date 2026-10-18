---
title: "Glossary"
section: "Reference"
description: "Terms used consistently across content, runtime and platform services."
permalink: /pages/glossary/
---

| Term | Meaning |
| --- | --- |
| Package | Manifest plus inventoried immutable files |
| Revision | Verified immutable content identity, distinct from a human version label |
| Screen definition | Decoded document and its possible roots |
| Screen instance | One owned runtime lifetime with state, drafts and requests |
| Node / primitive | Typed component in a selected tree |
| Variant | Complete alternate root selected by viewport constraints |
| Logical pixel | Unit of runtime geometry before preview scaling |
| Safe square | Inscribed interaction region used for a round viewport |
| Binding | Bounded expression evaluated against a state snapshot |
| Unknown | Missing/invalid/unavailable value, never silently a plausible reading |
| Draft | Uncommitted or locally committed editor/selection value |
| Session | Runtime-owned state/lifecycle scope; not a durable settings database |
| Intent | Canonical requested machine operation before policy/protocol handling |
| Grant | Host-owned authority reference; content cannot mint one |
| Delivery state | What is known about bytes/acknowledgement, separate from physical outcome |
| Plugin | Admitted bounded Wasm guest using host operations |
| ABI | Fixed binary import/export and message contract |
| Activation | Publication and selection of a fully inspected candidate revision |
| Host | Platform composition providing rendering, input, storage and services |
| Setting | Persisted preference owned by the host, read as `settings.<key>` and written with `set_setting` |
| Host root | `settings`, `network` or `live`: an object the host replaces as a whole and content reads |
| Registry | The host's fixed list of setting keys with type, range and effect |
| config.yaml | Flat dotted-key file at the SD card root that stores the settings on the device |
| Command key | A `set_setting` key such as `network.scan` that asks the host to act and is not stored |
| Focus order | The visible, enabled, interactive controls that next and previous can reach |
