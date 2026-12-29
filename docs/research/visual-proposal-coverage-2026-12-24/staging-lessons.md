# Isolated proposal staging: strict YAML parser and fixture boundaries

2026-12-25 R17: generic PyYAML dump was semantically equivalent under PyYAML but rejected by the actual runtime parser (`yaml_syntax: Unexpected indentation`), 36/36 drafts. Preserve original source formatting; patch precise node fields and wrap only necessary contiguous child nodes. Verify parsed structured equality and original ordered semantic node signature, then run the real renderer. A generic YAML parser is not a runtime proof. [Initial failed batch](../astra-visual-pilot-2026-12-24/r17/initial-parser-failure-batch.json) · [Successful source-preserving retry](../astra-visual-pilot-2026-12-24/r17/pair-ledger.json).

R16: storage dependency `pi-data-storage.yaml` must be staged when opening shared storage. Explicitly simulated named probe capabilities did not restore actual probe fields, so avoid repeating that fixture change without diagnosing the renderer's machine/profile binding or route context. Never treat a heading-only render as full form coverage. [Repair fixture provenance](../astra-visual-pilot-2026-12-24/r16/fixture-provenance.json).

R18: UI node IDs are stable within the resolved size/profile variant, not globally across every root. A list of guessed IDs from multiple roots can match unrelated controls (and sometimes containers), so stop on ambiguity. Select exact active variant's authored navigation IDs, use visible hit-tested interactive controls and verify path. Read actual RenderFrame.focus_id, not an absent host-snapshot runtime field; send real Cross arrows and only activate a verified expected focus. Both 640 and 800 media routes then passed actual read-only start-to-return journeys. [All attempts and source provenance](../astra-visual-pilot-2026-12-24/r18/build-provenance.json).

- R19: DOM innerText line-breaks character-wrapped filenames; use exact RenderFrame.text plus geometry and actual reading scroll rather than substring. Keep first failed geometry and test logs.

- R20: Generic serialization repeated a native parser failure; use source-format patches first and preserve transparent wrapper styles from existing peers. Wide positive and unchanged control must be distinguished; count unique original IDs rather than repeated screenshots.

- R21: replication of verified R20 geometry via source-formatted patch and existing peer row style passed all 24 actual read-only journeys; explicitly preserve wide controls and select exact route node IDs from authored variant rules.

- R23: when immutable bundled YAML differs from current source, override and hash-check both current-original and isolated-draft assets; do not silently compare stale bytes. Two-column grouping may reveal controls in a crowded workspace but can waste space where baseline already fits. Verify and report negative cases.
