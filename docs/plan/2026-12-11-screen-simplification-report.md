# Screen simplification: savings report (Task 26, interim, 2026-12-11)

Interim: Tasks 16, 18-22 and 24-25 are open or partly done. Values are measured with `tools/screen-trace/census.py`; the working tree also holds other sessions' changes.

## Totals

| Measure | Before | After | Difference | % |
|---|---|---|---|---|
| files | 584 | 821 | +237 | +40.6% |
| bytes | 68,833,209 | 37,291,272 | -31,541,937 | -45.8% |
| lines | 1,933,167 | 1,050,636 | -882,531 | -45.7% |
| roots | 5,000 | 2,829 | -2,171 | -43.4% |
| nodes | 103,044 | 57,362 | -45,682 | -44.3% |
| variants | 4,416 | 2,008 | -2,408 | -54.5% |
| when variants | 1,303 | 280 | -1,023 | -78.5% |
| placeholder roots | 1,942 | 292 | -1,650 | -85.0% |
| expr bytes | 660,586 | 319,347 | -341,239 | -51.7% |
| over 200k | 103 | 50 | -53 | -51.5% |
| largest | 257,736 | 256,180 | -1,556 | -0.6% |

## Per set (files / bytes / roots / nodes, before -> after)

| Set | Files | Bytes | Roots | Nodes |
|---|---|---|---|---|
| cnc | 28 -> 59 | 2,848,553 -> 1,337,882 (-53.0%) | 203 -> 127 | 3,986 -> 2,072 |
| laser | 32 -> 60 | 3,535,598 -> 2,013,542 (-43.0%) | 250 -> 179 | 5,022 -> 3,195 |
| lathe | 33 -> 59 | 4,202,725 -> 3,139,090 (-25.3%) | 261 -> 207 | 5,585 -> 4,332 |
| marlin | 32 -> 64 | 3,069,309 -> 386,928 (-87.4%) | 240 -> 94 | 4,229 -> 665 |
| plotter | 29 -> 60 | 2,958,401 -> 1,279,841 (-56.7%) | 209 -> 133 | 4,043 -> 2,078 |
| printer | 30 -> 61 | 3,238,229 -> 935,761 (-71.1%) | 224 -> 95 | 4,401 -> 1,452 |
| prusa | 31 -> 63 | 3,023,642 -> 342,877 (-88.7%) | 233 -> 87 | 4,134 -> 570 |
| shared-screens | 128 -> 94 | 13,501,840 -> 9,762,808 (-27.7%) | 878 -> 670 | 20,076 -> 14,426 |
| smoothie-glcd | 32 -> 64 | 3,069,067 -> 446,126 (-85.5%) | 240 -> 101 | 4,235 -> 777 |
| universal | 52 -> 79 | 6,691,349 -> 4,778,930 (-28.6%) | 563 -> 343 | 10,700 -> 7,465 |
| universal-large | 78 -> 79 | 12,253,523 -> 3,833,450 (-68.7%) | 884 -> 217 | 20,289 -> 6,943 |
| universal-small | 79 -> 79 | 10,440,973 -> 9,034,037 (-13.5%) | 815 -> 576 | 16,344 -> 13,387 |

## Where things moved

- Identical screens: one copy under `examples/shared-screens/machine-v1/common/`; icons under `examples/shared-screens/icons/`.
- Placeholder variants: replaced by screen-level `requires` except parametric screens.
- `universal-small` / `universal-large`: foreign size classes removed.

## Accepted rendering differences

Removed dead buttons (351 cases, 20 screens); engine placeholder for unmet requirements; one home screen layout on large round displays; internal wording for missing values while disconnected. Details: plan section 5.

## Not verified or not measured

- Decode timings (Tasks 21, 22), heap and compile time on firmware (Task 24).
- Emulator run fails: image larger than its partition. No physical panel check.
- 4 native and about 140 TypeScript test failures remain; the TypeScript set exceeds the earlier baseline only in cases explained in plan section 5.
