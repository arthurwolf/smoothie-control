# Manual structure and visual guides

## Scope and design

Append a labelled exploded-page chapter to the existing screen-anatomy page, then add substantive diagrams where spatial allocation, transformation, lifetime or selection is easier to understand visually. Keep the Jekyll manual's existing navigation, shared assets and native image viewer. No runtime, research, registry-generated component page or firmware changes.

The site review selected five companion topics: layout allocation, library expansion, editor state, variant selection and package activation. These explain different relationships rather than repeating the page skeleton. Existing component galleries and actual screenshots retain their own purpose; no invented telemetry or claim of physical rendering is introduced.

## Source inventory

- `docs/ui-manual/pages/screen-anatomy.md`: bottom chapter; complete six-node YAML; numbered legend; containment, properties and lifecycle explanation; cross-links.
- `docs/ui-manual/pages/{layout,component-library,state,variants,packages}.md`: appended visual chapters with accessible prose/tables and full-size vector links.
- `docs/ui-manual/scripts/generate_infographics.py`: deterministic native SVG authoring with shared plate typography, grid, arrows and numbered badges.
- `docs/ui-manual/assets/diagrams/{exploded-page,layout-budget,component-expansion,editor-lifetime,variant-tournament,activation-cutaway}.svg`: six labelled self-contained schematics with SVG titles/descriptions.
- `docs/ui-manual/scripts/qualify-infographics.ts`: focused remote browser verification, affected-page links, desktop/390 px overflow, loaded images, keyboard enlargement, Escape and native-resolution vector captures.
- `docs/ui-manual/scripts/qualify-remote.sh`: explicit `--infographics-only` mode, preserving the existing full qualification path; Jekyll build and example decoding remain required.
- `docs/ui-manual/README.md`: generator and focused qualification instructions.
- `docs/TODO.md` and `CHANGELOG.md`: task checklist and user-visible change record.

## Verification and publication

Whole-job ni-vm receipt `38a7ed45913f4448b260239f91bf7801` passes dependency setup, Jekyll, example decoding and browser verification (all exit 0); source inputs are immutable and remote cleanup is verified. Five learning packages/six screens and 230 YAML fences decode successfully. Chromium passes 261 checks, covering six affected pages at 1500 × 1000 and 390 × 844, six native-resolution SVGs and 219 internal links. Public resource requests are rejected. Loaded images, descriptive alternatives, single page headings, horizontal overflow, keyboard image opening, full vector resolution, Escape closure and SVG label bounds are checked.

Visually inspected all six native-resolution diagrams and the twelve affected-page viewport captures. Inspection identified crossing labels on the exploded planes; the labels were moved clear and requalified. Added an explicit decode-to-tree connection in the library expansion guide. All six chapter HTML files and six SVG assets were then published to the existing dedicated manual service on loopback port 4328, assets first and HTML by atomic replacement. Twelve HTTP readbacks match qualified SHA-256 values. The manual service remained active; the reference manual on port 4327 and panel preview on port 18474 still return HTTP 200. No service restart, runtime build or firmware operation was performed.

Publication was restricted to the twelve owned artifacts. A concurrent wrapping change altered an older paragraph in `pages/layout.md` after snapshot creation. Its source is preserved. Before publishing layout, HTTP readback confirmed the live page still contained the original paragraph; the qualified artifact preserves that published paragraph and adds the new pixel-budget chapter. Publishing the newer wrapping paragraph belongs to its owner's fresh manual build. Concurrent home/tutorial and generated component-page work was neither overwritten nor claimed verified by this receipt.

Initial attempts exposed a missing local output directory and installed dependency symlinks; both failed before remote execution. A later snapshot failed inventory/hash validation during concurrent edits. The final run used a private source copy excluding dependencies and the live `_site`, with explicit package source/manifests. No compiler guard or source-integrity check was bypassed.

## Limits

The diagrams are explanatory schematics, not runtime screenshots. Perspective planes indicate containment, not `z` order. Pixel allocation assumes the stated 360-pixel row. Optional library parts depend on props. Local editor state is not telemetry or machine configuration; activation acceptance is not proof of rendering or machine execution. Full-size links support detailed inspection on narrow screens. This documentation change does not qualify runtime, firmware, hardware or every manual page.

## Changelog

2026-10-15: authored, rendered, visually refined, remotely qualified and published six visual guides and matching explanatory chapters, with the primary exploded-view chapter appended at the bottom of screen anatomy. Added focused documentation qualification so this update can be checked without rebuilding unrelated runtime changes owned by concurrent agents. All twelve published files have verified HTTP readback; current wrapping/home/tutorial changes retain separate ownership and qualification.

## Three-depth correction and preview recovery (2026-10-15)

Restored the existing compiled preview on loopback port 18474 using transient user service `smoothie-control-preview.service`, with restart-on-failure and background CPU/I/O limits. The requested round/chord URL and both referenced application assets return HTTP 200. The service survives the agent shell; reboot autostart was not configured. No application rebuild or firmware operation was performed.

Corrected `scripts/generate_infographics.py` anatomy generation and `assets/diagrams/exploded-page.svg`: depth 0 contains root 1; depth 1 contains siblings 2, 3 and 6; depth 2 contains children 4 and 5 of parent 3. Dashed branches express ownership. Remote Chromium receipt `c3b243cf008c4c4698307fbf9e496495` returned two valid screenshots, visually inspected at 1100 × 1000 and 390 × 844. Narrow fitting preserves the whole drawing but fine labels require the existing full-size view. Published only the SVG by atomic replacement, without rebuilding or replacing concurrent manual pages. HTTP readback matches source SHA-256 `09d4c79c5c0f8d4ae8d24b7ba211cefa408f45dd9555fc01d1cb2480e82ad9aa`; the preview URL still returns HTTP 200.

The first CLI screenshot attempt loaded the SVG but Snap could not write captures into the remote source directory; its shell guard falsely reported success and is not accepted as visual evidence. A retry initially failed before execution because its output directory was absent. The final retry used Playwright protocol screenshots with explicit file validation. No runtime tests, hardware access or unrelated publication were performed.

Changelog: corrected the exploded view from screen-order slabs to three branching tree-depth planes, restored the stopped compiled preview, and verified the published SVG and preview endpoints.
