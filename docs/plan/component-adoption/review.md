# Component adoption review in progress

The [comparisons](gallery.md) show twelve pilot cases. Each pair uses a simulated connected idle machine, light theme and the same viewport. The full review remains open.

## Counting rules

The [baseline](before/components.csv) and [pilot](after/components.csv) count authored instances across roots and variants. Counts include alternatives that cannot appear together. Nested counts follow registry expansions. The [screen inventory](after/screens.jsonl) records source hashes, aliases, parameter domains, variant selectors and navigation actions. The [interface inventory](after/interfaces.csv) counts each statically referenced destination once per package, excluding alias stubs. A caller can reference the same destination many times.

| Scope | Files | Distinct kinds before | Distinct kinds in pilot |
| --- | ---: | ---: | ---: |
| Operator | 933 | 9 | 16 |
| Printer and plugin demos | 38 | 4 | 7 |
| Examples including eight manual examples | 12 | 2 | 2 |

Seven component showcases bring the file total to 990. The separate historical and fixture groups contain 51 and five files. Excluded from adoption are those groups, showcases, archived definitions, unsupported C6 content, generated manual copies and prior review snapshots. Primitive progress bars do not count as library components.

Run inventory.py with --output pointing at a fresh empty directory, then routes.py and contexts.py with that directory. The optional --reuse argument to inventory.py takes a previous inventory directory and checks file hashes and registered names. Rebuild without reuse when the scanner changes.

## Navigation

The 983 in-scope files resolve to 528 destinations through 455 aliases. The [route list](after/routes.jsonl) expands declared parameters into 2,456 cases before display and state selection. The [contextual links](after/contexts.csv) retain the original interface when a shared screen navigates to a local destination. All 32,779 authored references resolved in both snapshots. Comparing package, caller, target, resolved path and arguments with multiplicity gives identical results. Job screens changed order during concurrent work. This comparison does not establish focus order or guard equivalence.

Nine additional shared destinations come from runtime actions. See native/core/src/runtime.cpp lines 503 and 589 for reorder, context, favorites, gesture help, item help, machine controls and brightness. See native/core/src/gesture_context.hpp lines 6 and 7 for screen context and machine status. The connection recovery and missing capability views in native/core/src/connection_recovery.hpp also need runtime checks.

## Pilot decisions

- Controller profile replaces two selects with segmented controls for version and transport. Keep the existing draft and Save events. Verify the incompatible version warning separately from the capability-selected root.
- Printer file details use key/value rows above actions and a definition list below on roomy layouts. Keep compact layouts short. This is the only new data component so far and occurs only in the demo.
- Wi-Fi scans use an empty state only when the scan has no results and no error. A trial showing both an error and an empty prompt gave conflicting instructions.
- Machine observations show the host network independently from controller transport. A host link cannot establish a controller session. Group related readings on wide layouts. Keep the Universal State and File sidebar unchanged. A broader card conversion changed that persistent sidebar in the trial.
- Tool detail emphasizes the movement warning without changing permission checks or the command. Compare the disabled action on both round and rectangular screens.
- Special presses uses four more menu links, leaving the switch and restore action distinct. Stacking the Back icon alone still left Home with a zero-width label box at 172 pixels. Four-pixel horizontal margins and gaps resolved the overlap in the portrait render.

## Verification so far

The baseline captured one initial view per destination. Controller profile, printer file details, shared Wi-Fi results and Special presses each rendered at 20 presets. Controller preview selected the Pi layout explicitly. The ten generated observation and tool screens have initial after captures. These checks do not cover the full parameter, input, theme or state matrix.

Six focused test files passed locally on one core, 168 tests and 27,268 assertions, after all three build hosts failed to respond at 2026-12-20 09:39 Paris time. The remote attempt omitted examples/yaml_scalars.py and two printer tests timed out. Its cleanup connection also failed. Repeat with the complete examples helpers. The focused files are browser-platform tests 080, 186 and 187 and core tests 202, 241 and 243. No physical evidence or machine actuation.

The 114-kind review, 212 original proposals, full visual and interaction coverage, rendered usage counts, native qualification and final regression checks remain open. No unexamined pairing has been classified as unsuitable.
