# Study: one file per screen size, plus includes (2026-10-20)

Status: design study only. Nothing implemented. Reviewed by the built-in advisor only (not the browser Frontier route).

## What exists today
- A screen file holds `variants:` (full root each, no merge, chosen by min/max size, shape, exact density, then priority; first wins ties). Spec: `contracts/spec/serialized-fields-v0.1.md:28`, `layout-and-input-v0.1.md:5`.
- Wi-Fi: 68 KB, five full roots. 36 demo screens, most with 7 priority entries. The shared library is generated from the demo by `examples/shared-screens/author.py` (it loops over `[screen] + variants`).
- The device decodes the whole file even though it uses one root. Cost scales with all variants.

## Proposal, as understood
1. One file per size: `wifi.square-480x480.yaml`, `wifi.round-320.yaml`. The runtime loads only the closest one.
2. `include:` so a base file holds what is common and pulls fragments that themselves have per-size versions.

## Recommendation: flatten at build time, keep the device simple
The no-merge rule is deliberate (TypeScript and C++ cores must behave identically). A runtime include would be a parser and merge feature in both cores with parity tests. Instead:
- Authors write includes and per-size pieces. A build step ("precompile") expands them into flat, self-contained, single-size documents.
- Device and browser only ever see flat files. Core changes shrink to one function: pick the closest size file. That function is geometry, so it exists in both cores with a parity trace test.

## Filename grammar (your two examples differ, so unify)
`<name>[.<shape>-<size>].yaml`
- `wifi.rect-480x480.yaml`, `wifi.round-320.yaml` (diameter), bare `wifi.yaml` = fallback for anything unmatched.
- Selection: shape must match; among same shape take the largest file that fits the viewport, else the smallest that exceeds it; tie-break by aspect ratio; fallback file last.
- Open question for you: when a 480x480 panel gets a 320-authored file, should it scale, or reflow? I suggest reflow (our flex engine already does this), with the fallback being a warning, not an error.
- Keep density only if the existing exact-density predicate must survive; I'd drop it from filenames.

## Candidate list lives in the manifest, not a directory scan
Listing the SD directory is slow and unverified. The manifest already lists files with hashes. Extend it:
```yaml
screens:
  - logical: shared/device-v1/wifi
    files:
      - {shape: round, size: [320, 320], path: shared/device-v1/wifi.round-320.yaml, sha256: ...}
      - {shape: rect,  size: [480, 480], path: shared/device-v1/wifi.rect-480x480.yaml, sha256: ...}
      - {fallback: true, path: shared/device-v1/wifi.yaml, sha256: ...}
```
Navigation targets stay logical (`navigate: shared/device-v1/wifi`). The resolver maps them to one concrete path; the prefetcher and the definition cache key on the concrete path.

## Authoring syntax (build-time only)
```yaml
# wifi.yaml  (common part, authored)
id: wifi
title: Wi-Fi
root:
  kind: column
  children:
    - include: parts/wifi-status        # resolved per target size
    - include: parts/wifi-credentials
    - kind: button
      id: scan
      text: Scan
      events: {press: [{set_setting: [network.scan, true]}, {navigate: shared/device-v1/wifi-networks}]}
```
```
parts/wifi-status.yaml                 # default fragment
parts/wifi-status.round-320.yaml       # round override, replaces the default for round-320 targets
parts/wifi-status.rect-480x480.yaml
```
Build output per target size: one flat file with every include inlined.

## Directory tree
```
shared/device-v1/
  wifi.yaml
  wifi.round-320.yaml          (generated)
  wifi.rect-480x480.yaml       (generated)
  wifi-networks.*.yaml
  parts/ (authored fragments, build input only, not shipped)
```

## Problems to expect
1. Node ids must stay unique after inlining; events and bindings that name ids must still resolve. Rule: ids inside fragments are prefixed, or declared unique per fragment, and checked by the builder.
2. Relative paths (icons) inside fragments resolve relative to the fragment at build time, then are rewritten.
3. Include cycles and depth: reject cycles, cap depth (suggest 4).
4. Fixture matrix grows: each screen x each shipped size x each theme. Fixtures need generation, not hand editing.
5. Which sizes to ship: too many files means large SD packages and a manifest explosion; too few means scaling quality drops. Choose a small set (about 6 to 8 classes) from the panel research.
6. Size selection mismatch: a panel size between two files may look worse than today's priority rules, which can express ranges. Keep range-based predicates in the build output metadata if needed.
7. Dirty tree: dozens of fixtures are modified by other agents and the SD interface-switching work touches the manifest and revisions. This migration must be coordinated through the chatroom.

## What changes
- Specs: `serialized-fields-v0.1.md` (variants field), `layout-and-input-v0.1.md` (selection rule), `content-format-v0.1.md` (manifest screens mapping, filename grammar), `docs/shared-screen-libraries.md`.
- Project `CLAUDE.md` architecture rule (selection exists in both cores) and the screen-authoring spec docs.
- Generators: `examples/shared-screens/author.py`, `demos/3d-printer/source/author.py`; new expander tool.
- Cores: size-selection function plus manifest resolver in `packages/core` and `native/core`; prefetcher and cache keys.
- Regenerate all 36 demo screens, shared screens, fixtures.

## Rough work inventory
1. Decide grammar and size classes (needs you).
2. Expander and builder tool plus its tests.
3. Manifest extension and resolver in both cores, parity trace tests.
4. Port generators, regenerate screens.
5. Update specs and CLAUDE.md.
6. Device measurement.

## Caveat on the original problem
Smaller files should cut the Wi-Fi decode about 5x and let the memory guard admit it for decode-ahead (about 1 MB headroom instead of 5.4 MB). That is a prediction. "Minutes" is much more than 5x, so a single `trace navigation` run on the device should come first to confirm the cause before the redesign is justified by it.
