# Plan: per-size screen files with build-time includes

Note (2026-11-26): with compiled screen packs (`docs/plan/2026-11-20-compiled-screens-plain-folders.md`), variant pruning now happens at compile time for each target viewport. Per-size files remain an authoring choice. The manifest file list this plan refers to no longer exists.

Companion study: `docs/per-size-screen-files-study.md`. Package size is not a constraint (user decision 2026-10-20). Runs on its own branch, separate from the Wi-Fi slowness investigation.

## Goal
Every screen is shipped as several flat, single-size YAML documents. The device and the browser load only the closest one. Authors write a common file plus `include:` fragments with per-size versions; a build step expands them. No runtime merge, no runtime include.

## Decisions (assumptions recorded; change only with the user)
1. File name grammar: `<name>[.<shape>-<size>].yaml`; shape `rect` or `round`; size `<w>x<h>` for rect, `<diameter>` for round; bare `<name>.yaml` is the fallback.
2. Selection (identical in `packages/core` and `native/core`): shape must match exactly; among same-shape candidates take the largest that fits within the viewport, else the smallest that exceeds it; tie-break by closest aspect ratio, then by file order in the manifest; fallback file last. A smaller-authored file on a larger panel reflows through the flex engine (no scaling).
3. Candidates come from the package manifest (logical screen -> list of concrete files with sha256), never a directory scan. Navigation targets stay logical.
4. The `variants:` field is removed from the screen format. Existing priority/density predicates are retired, not kept alongside.
5. Includes are expanded only at build time. Fragments are build input and are not shipped. Include depth cap 4, cycles rejected, node ids unique after expansion (builder checks), relative asset paths rewritten.
6. Ship a small set of size classes chosen from the panel research and the boards the project supports (about 6 to 8 incl. round 240/320/466 and rect small, 480x480, 800x480, 1024x600).

## Work items (work the earliest unchecked; check off only after verification)
- [ ] 1. Inventory: all screens (36 in `demos/3d-printer`, 4 in `examples/shared-screens`), generators (`demos/3d-printer/source/author.py`, `examples/shared-screens/author.py`), fixtures using `variants`, every reader of `variants` in both cores (`rg variants` in `firmware/components/sc_core`, `native/core`, `packages/core`), manifest code. Post a claim to the chatroom first; many files are dirty from other agents: edit around their hunks.
- [ ] 2. Spec first: update `contracts/spec/serialized-fields-v0.1.md`, `layout-and-input-v0.1.md`, `content-format-v0.1.md`, `docs/shared-screen-libraries.md`, the project `CLAUDE.md` architecture rule, and the screen-authoring spec; add the grammar, selection rule, manifest schema and include syntax with examples.
- [ ] 3. Selection function: TypeScript and C++ with a shared fixture set and a parity trace test (cases: exact match, between sizes, aspect tie, wrong shape, only fallback, none).
- [ ] 4. Manifest: schema and validation extension (logical screen -> files), activation checks hashes of every listed file; staging and revision code updated.
- [ ] 5. Resolver wiring: navigation, the idle prefetcher and the definition cache key on the resolved concrete path; prefetch resolves logical targets first.
- [ ] 6. Build tool (Python, under `tools/`): expands includes, picks per-size fragment versions, validates ids/paths/depth/cycles, emits flat per-size files and the manifest section. Unit tests including each error.
- [ ] 7. Convert the generators and regenerate all screens, shared libraries and fixtures. No hand edits of generated output. Compare each emitted size against the old variant it replaces (layout trace parity where applicable).
- [ ] 8. Remove `variants` handling and the old selection code in both cores; update all callers and fixtures.
- [ ] 9. Verify: full TS and native test suites, parity traces, browser render at desktop and 390 px, remote firmware build through ni-build, QEMU or host lifecycle checks. Do not use USB or flash; ask the user for device acceptance.
- [ ] 10. CHANGELOG `[Unreleased]` entries; firmware size report against mainstream (per `/home/arthur/dev/smoothieware/CLAUDE.md`) at the very end.

## Constraints
No git commands beyond what the user authorizes on the branch; no USB/serial access (other agents hold it); compile only via ni-build; scratch under `/media/arthur/tmp` or `/media/arthur/build`; coordinate through `ilium chat` for shared areas (manifest, composition, fixtures).

## Acceptance
All screens ship per-size flat files; both cores select identically (parity test green); no `variants` remains; Wi-Fi opens by loading one size file; docs and CLAUDE.md match the implementation.
