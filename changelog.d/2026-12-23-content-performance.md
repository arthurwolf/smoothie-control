### Changed
- Browser canvas drawings validate geometry and colors without building temporary lists for every shape.
- Card comparisons reuse directory listings while checking for changes and case collisions.
- The panel emulator processes serial traffic in blocks and uses fewer filesystem queries for directory listings and space checks.
- Emulator builds reject oversized card overlays before reading file contents.
- The screen census counts each layout once for both family and project totals.

### Fixed
- File management buttons in the printer demo now expose their captions to assistive technology.
