### Added

- `tools/inventory_coverage.py` checks saved reports for missing layouts and duplicate rows.
- `tools/authoring_checks.py --freeze` tests a fixed copy of the inputs.
- `tools/authoring_drift.py` compares the files recorded in two runs or one run and the current checkout.
- `tools/pi_action_evidence.py` for Pi action counts by screen group, profile, setting and denied setup edge
- `tools/screen_inventory.py --locate KIND` for component locations, authored node identifiers and consuming interface families
- `tools/inventory_evidence.py` for replaying saved layout selectors and checking screen paths against the Pi action inventory
- `--explain` for saved variant constraints and visibility and enabled rules inherited from parent controls

### Fixed

- The Pi check follows each step from the entry screen, including gestures.
- Look under `referenced_by` for the screens that use the missing path.
- Shared redirect counts per interface and per physical file
- Package membership and destination checks across the component and Pi action inventories
- Inventory success summary after catalogue and documentation checks
- Count refresh preserving catalogue formatting and rejecting changed inputs
- Redirect arguments and fallback links, including navigation parameters named like controls
- Pi route diagnostics for missing starts, malformed targets and isolated destinations
- Panel index diagnostics for duplicate screens and broken transitions
- Explicit shared icon prerequisites for nine interface packages
- Storage recheck coverage for both Pi pack installation and active screen checks
