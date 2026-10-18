# Exhaustive recorded-screen catalog

Scope: all 81 graph files under `docs/research/panel-research/data` whose schema contains a screens array; index.json is excluded. All 2,077 recorded nodes are retained exactly once. The coverage registry lists two additional interfaces without graph files: cnc-mazak-matrix-nexus and cnc-haas-2000s-control. These are corpus gaps, not invented screens.

## Taxonomy and interpretation

Eleven categories and 41 functional screen types form exactly two levels. Primary purpose is inferred from functional title, terminal identifier and documented labels/features. This is an analytic taxonomy, not the manufacturers' own menu hierarchy. Ancestor breadcrumb identifiers are explicitly ignored when they misleadingly contain home/settings; translated MillPlus labels and initially unmatched labels were curated. Composite screens receive one primary purpose and retain all features/conditions for secondary interpretation. Confidence is classification confidence, not visual authenticity. Most assignments are automated functional-name matches; they must not be described as independent expert review of every screenshot.

## Images and provenance

All 2,077 image assets exist: 1,473 screenshots, 550 reconstructions and 54 photographs. Every row retains original image type, alt, source, locator, notes and resolved source document, and all screen evidence entries with precise locators. Renderer must visibly label reconstruction captions. Existing does not mean independent validation of crop accuracy or licensing. Paths resolve relative to docs/research/panel-research. Source_file records the graph path, not a new download.

## Reconciliation

The exact (interface_id, screen_id) multiset equals source graphs; duplicate keys = 0, unassigned records = 0, unresolved category/type references = 0, missing image files = 0, missing screen evidence = 0, unresolved image source documents = 0. Graph hashes and per-interface counts are embedded for independent verification. Coverage's dedup_key values have no exact repeats; closely related Ruida controller generations and Universal's separate desktop/panel surfaces are flagged as related candidates rather than silently merged.

## Coverage limits

Exhaustive classification of the recorded corpus is not exhaustive mapping of every manufacturer's complete firmware. Existing research coverage is mostly partial. LED/button panel states, soft-key bars, overlays and full screens are intentionally included and preserve their source_kind. Unknown hardware/version detail and source caveats remain in original evidence. No product screens from the authored 1,867-screen redesign are included.
