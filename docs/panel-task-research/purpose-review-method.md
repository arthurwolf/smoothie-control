# Effective screen-purpose reviews

The source taxonomy and semantic corrections describe the current assigned purpose. `taxonomy-review.json` preserves the original review judgments. A later correction does not erase an uncertain historical judgment or automatically settle it.

`purpose-review-resolutions.json` contains explicit purpose-only replacements. Each accepted record binds:

- The exact interface and screen identity, authoritative source screen and original source type.
- The effective corrected category, type and complete current type-definition digest.
- Every superseded historical review by group, complete original-row digest and type at review.
- Explicit `screen_purpose` scope on both replacement and predecessor reference.
- A retained repository-relative evidence artifact and its file hash. Manual evidence binds the supporting PDF hash and state-specific page numbers. Explicit `source_code` evidence instead binds retained UTF-8 file paths, hashes and inclusive line ranges to the exact screen and interface record.
- A human-reviewed rationale. A matching hash verifies identity and integrity; it does not prove the source interpretation.

Digests of JSON objects use sorted keys, compact separators, UTF-8 and `ensure_ascii=False`. File digests hash the exact retained bytes. The authoritative source screen stays unchanged when a keyed mapping correction is applied, so its digest remains a reproducible pre-correction binding.

The validator accepts only exact historical uncertain claims as predecessors. It rejects missing bindings, wrong identities, stale types/definitions/evidence, empty or duplicate references, conflicting IDs or claim owners, and non-purpose scopes. Exact replay of an identical record is idempotent. Schema version1 deliberately permits only one-hop replacements of original review claims; resolution-to-resolution edges, including self references and cycles, are rejected. A later correction must bind the original claims explicitly rather than creating an implicit chain.

Invalid replacements suppress no historical claim. Remaining uncertain claims prevent resolution. Coverage preserves every original decision and exposes the effective status, validated resolution IDs, active uncertainty reasons and diagnostics separately. The completion audit and viewer use this same effective assessment. Physical references retain their review history but are explicitly inapplicable to screen-purpose counts.

Purpose acceptance does not settle entity identity, native imagery, runtime behavior, installed mode availability, empirical usage or workload demand. Additional capabilities on mixed screens remain annotations; they do not create automatic task matches.

Adding an unmapped type can still change the generic functional-type proxy: removing the last old type changes matching sets and may leave tasks unallocated or redistribute their attention. `brother-purpose-proxy-delta.json` records the actual affected rows and allocation groups. Individual screen scores remain unresolved. The separate conditional workload inputs and result sections are frozen and compared during qualification.

Focused regressions exercise binding failures, malformed inputs, explicit scope, replay/conflict behavior, remaining uncertainty and history preservation. Whole research tests, regenerated coverage/audit and actual viewer readback provide integration checks; none establishes full corpus visual or physical acceptance.

Source-code bindings require structured `line_ranges` in both the accepted resolution and the state-specific evidence artifact; free-form locator text alone cannot qualify a replacement. Every range must exist in the retained file, and the exact file bytes must match the recorded hash. Absolute/traversing or duplicate file paths, stale hashes, wrong state/interface identity and unknown evidence kinds are rejected. Omitted evidence kind retains the existing manual/PDF contract. These integrity checks do not prove installed firmware behavior or the purpose interpretation.
