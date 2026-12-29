# V08 — Reference button pending-state visibility

Arthur's R40 review: replace the bottom moving bar on reference controls with a small spinning circle in the existing icon slot. A clipped button bottom must not hide feedback. Apply across relevant machine families and sizes, not just the plotter.

**Stage, not release:** 1,155 authored YAML files audited; 150 typed home request nodes, all buttons, in four authored screen bodies with eight aliases. 132 have a glyph; 18 deliberately iconless tiny-variant buttons (six each in lathe, universal-small, and shared common) need the same home glyph/slot. Candidate changes are asset-only for those 18; exact parsed remaining YAML fields unchanged.

The candidate marks actual request-owner pending state via typed home intent, not captions or guessed machine state. It does not modify request generation, permitted actions, readiness, delivery outcomes, or physical homing semantics. It stops at the existing delivery boundary. Browser paints an indeterminate rotating ring in the icon box, with static ring under reduced motion; generic busy controls remain unchanged. Native candidate paints a static open ring and preserves its existing button caption; animation on actual native display not yet demonstrated. No machine operations performed.

Browser renderer mock test: 26 passed, 123 expectations, including idle/pending/refused/other request and unchanged label/disabled/icon geometry. First two isolated setup attempts failed because dependencies were unavailable, then exact pinned cached dependencies resolved locally. No actual Chromium or native build proof yet. Tiny icon layout, native visual and engine wire qualification must pass before adoption.

Exact private staged sources and evidence: `/media/arthur/tmp/iris-v08-reference-spinner-20261226/`. `home-inventory.json` lists all candidate node paths/IDs/screen variants and actual enable bindings. No production code changes have been applied; project-wide scope rule is saved in CLAUDE.md and screen-design-rules.md.


## Qualification R2 (staged, not dispatched)

Exact 4,280-file current-source snapshot and candidate at /media/arthur/tmp/iris-v08-reference-spinner-20261226/qualification-r2/, manifest SHA256 8192c1ad4e1d3047e626048e7e654c93bb0a38e8946059d1b3cbb16234bf3b9d. Canonical contract YAML regenerated, 26 outputs current; exact pure C++ typed owner/home/busy fixture 11 observations passed. Runtime insertion narrowly rebased to preserve unrelated probe pacing changes. Real Chromium qualification plan covers 25 authored roots + eight alias consumers with 66 pairs and 28 extra state cases (94 captures), checks actual computed animation transforms, reduced-motion fallback, ordinary busy state, guards, caption and exact icon/clip geometry. Source before/after uses the same freshly built passive preview engine, not historical binary equivalence. No actual input replay, machine dispatch or visual capture yet. Native static open ring is only a candidate; native raster/animation unverified. No production adoption. See [global Control recording scope](../operator-recording-guidance.md).
