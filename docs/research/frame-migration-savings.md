# Frame migration savings report (2026-12-09)

Task: move each interface set's repeated page header and footer into one shared frame file, and add the screen `icon` field (plan `docs/plan/2026-12-09-frame-migration-and-screen-icon.md`).

## Result in one paragraph

The engine support is built and works (screen `icon`, `title_bind`, `icon_bind`, `page.*`, frame composition, package default frame). The example interface sets are **not migrated**: measured on the real generated screens, frames do not pay for themselves. The generator keeps the migration pass (`examples/interface-sets/frame_pass.py`) behind `SMOOTHIE_FRAMES=1`, off by default, so the shipped tree equals the pre-migration tree byte for byte.

## Measurements (method: `generate.py` with frames off versus on, same generator revision, all `*.yaml` except theme, package and interface files; frame files counted in "after")

| Set | Bytes before | Bytes after (all sets framed) | Difference | Frame file |
|---|---|---|---|---|
| cnc | 2,848,553 | 2,848,553 | 0 (no screen shares a footer) | none |
| laser | 3,535,598 | 3,552,544 | +16,946 (+0.48%) | 63,465 |
| lathe | 4,202,725 | 4,242,675 | +39,950 (+0.95%) | 66,417 |
| marlin | 3,069,309 | 3,064,867 | -4,442 (-0.14%) | 67,029 |
| plotter | 2,958,401 | 2,974,385 | +15,984 (+0.54%) | 63,467 |
| printer | 3,238,229 | 3,278,067 | +39,838 (+1.23%) | 63,467 |
| prusa | 3,023,642 | 2,999,752 | -23,890 (-0.79%) | 63,832 |
| smoothie-glcd | 3,069,067 | 3,036,657 | -32,410 (-1.06%) | 67,036 |
| universal | 6,691,349 | 6,691,349 | 0 | none |
| universal-large | 12,253,523 | 12,268,219 | +14,696 (+0.12%) | 78,689 |
| universal-small | 10,440,973 | 10,394,271 | -46,702 (-0.45%) | 66,909 |
| **Total** | **55,331,369** | **55,351,339** | **+19,970 (+0.04%)** | |

Lines: 1,585,569 before, 1,588,535 after (+2,966).

Why it does not pay:
- Only 1 to 5 screens per set (about 40 of 423) have a header and footer that match their set's common one for every size class. The rest have their own footer buttons (Back plus screen-specific actions plus Stop), titles that differ per size class, machine-profile (`when`) variants, or extra rows between header and content.
- A frame must carry one header-and-footer variant for each of the roughly 65 size conditions the screens use, about 64 KB. Each migrated screen saves only a few KB.
- The generator therefore also has a gate: a set keeps a frame only if it is smaller than the copies it replaces. With the gate, two sets qualified (smoothie-glcd and universal-small, four screens each).

## Rendering equivalence (scene trace, `tools/screen-trace/trace.ts --ignore-ids`, 11,208 cases: every screen, 8 display presets, 3 machine states, through the Wasm engine)

- Frames on for all sets: 46 screens differed in some size class.
- Gated run (8 migrated screens in 2 sets): all migrated screens still differed in some presets (for example `smoothie-glcd/main.yaml` at 480x220 drew 31 nodes instead of 26). The cause is that the screen and the frame each choose their size variant by priority and the two choices disagree for some size classes. A frame cannot reproduce today's per-screen header selection exactly without per-screen frame variants.
- Not migrated, so no rendering change was accepted: the shipped tree renders identically to before (the generator output with frames off equals the pre-change tree).

## Memory and load time

Not measured. Composing a screen with a frame doubles the document held while a screen is open and multiplies variants (screen roots times compatible frame roots); no firmware or emulator run was made (Task 10 unverified).

## Unverified

- Firmware compile and emulator run with a frame (Task 10), physical panel.
- Compiled pack inventory for the default frame file (the compiler checks only a frame named by a screen).
- Four native tests (screen context menu x3, narrow demo home) fail identically on the committed HEAD snapshot (receipt run `h2`), so they are not caused by this work; one fixture-count floor was lowered from 1,000 to 400 because shared-screen deduplication by another agent shrank the fixture set to 580.

## What would make a migration pay

A footer slot (the screen supplies its own button row inside the frame) and frame variants keyed to the screens' own size classes would let most screens share the header and outer layout. That is a separate engine feature (`frame_slots` in the frame plan).
