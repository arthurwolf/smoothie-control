# Architecture pass two

```text
41 Round heading
42 Round acceleration units
43 Round speed label
44 Empty staged card
45 Missing demo
46 Reserved and invalid families
47 Case duplicate families
48 Shared tree shadow
49 Linked card ancestors
50 Hidden authoring subtree with screens
51 Invalid entry types
52 Non-screen navigation
53 Manifest prerequisite validation parity
54 Alias root shape
55 Collection cycle diagnostics
56 Component paths by variant
57 Per-family source breakdown
58 Index duplicate IDs
59 Index shape errors
60 Research index self-ingestion
61 Missing research basis
62 Duplicate JSON keys
```

## Design · 2026-12-27

| Scope | Evidence | Method | Verification |
|---|---|---|---|
| 41–43 | demos/3d-printer/motion.yaml:747–784 | Short demo heading, two-line labels, unchanged 92 px inputs | Same renderer, initial and focused views |
| 44–50 | firmware/tools/audit_sd_links.py:94–144 | Reuse content_tree folder grammar, reject ambiguous roots before traversal | Synthetic folders and repository audit |
| 51–55 | native/core/src/content_decode.cpp:374–390,414–426 | Shared manifest rules and screen target checks, portable diagnostics for recursive data | Valid and rejected fixtures |
| 56–57 | tools/screen_inventory.py:32–59 | Layout selectors and package membership separate from unique body counts | Shared and variant-only fixtures |
| 58–62 | tools/index_panel_research.py:13–27 | Validate identity, collections and source separation before exclusive output creation | Malformed batches and valid local corpus |

[JSON object member uniqueness, RFC 8259 §4](https://www.rfc-editor.org/rfc/rfc8259#section-4) · [YAML mapping keys](https://yaml.org/spec/1.2.2/#3211-nodes)
Round label revision after capture | 34 px splits the exponent. Use 42 px for labels and 84 px for inputs, with explicit line breaks. Compare focused fields at 160 px.
Inventory reconciliation · source scan 142fd1e0cf054c2b964480de2abfd79b · 211 shared screens vs 206 documented · update only the shared total.

## Inventory example

`python3 tools/screen_inventory.py --components --details`

| Family | Component | File | Layouts | Count |
|---|---|---|---|---:|
| cnc | sd_status | shared/machine-v1/diagnostics/overview.yaml | Base and variants 1 through 7 | 1 |

A layout number starts at 1 in the order saved in YAML. A package can include a shared screen without making it reachable from the home screen.

## Verification notes

| Check | Initial observation | Correction |
|---|---|---|
| Round replay | Missing move.yaml in capture fixture | Bundle local demo destinations |
| Round units | Superscript on a third line | 42 px label, 84 px input |
| File inventory | Snapshot tuples passed to the path validator | Validate names before reading bytes |
| Screen totals | 206 listed, 211 measured | Refresh shared count |
| Report | 1280 and 390 px | 63 paired rows and 130 image dialogs at each width |

[Exact test inputs and outcomes](../architecture-rework/pass-two.json)

| Inventory measure | Observed |
|---|---:|
| Family and component combinations | 419 |
| Family, component, file and layout combinations | 5,628 |
| Family, component and file combinations confined to variants | 373 |
| Example of variant-only use |  `axis_jog_steps` in `cnc/motion.yaml`, variants 4, 5 and 6 |

Shared files count once per consuming family here. The global inventory counts a shared file once across all families.

## Test history

| Attempt | Result |
|---|---|
| 16fe5182cc5840f1abe87e00fd88337c | Missing demo destination in the capture fixture |
| 5735f6705e364bf7980ef3d8e17a488a | Superscript still wrapped |
| f2fe0268e5f64d75a265186e1cf4c117 | Full focused units, byte-identical 300 px comparison |
| bbc5e95274d547eb9b00965f93c4c669 | 19 new tests passed, inventory received file pairs instead of paths |
| 142fd1e0cf054c2b964480de2abfd79b | All 57 tests passed, stale shared screen count |
| 055fd2a5b8da4251b5853d61e6f87d98 | Remote storage failure writing the test log, no accepted result |
