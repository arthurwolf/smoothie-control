### Added
- Added a translucent queued-request toast to the shared runtime. Jogs, absolute moves, homing, babysteps, Z offset, tool and work-offset changes, overrides and output setpoints each show a notice (for example "X +20 mm", accumulating while jogs queue) that appears at the screen corner farthest from the last press, is 70 % opaque, lets every press through to the controls below, and fades out quickly when the machine has finished.

### Changed
- A jog is now accepted while the controller still reports Jog from an earlier jog, so moves accumulate. Axes with configured limits still wait for the previous motion to end. Jog screens and the XY jog wheel stay enabled in the Jog state.
- The machine service polls the controller state every 300 ms while a move is running.

### Fixed
- Fixed the jog wheel disappearing from the five-inch touch screens: status and position were polled once per seven rounds, so their readings went stale (5 s) between polls and hid the wheel; and every jog marked the controller state as unknown until the next poll. Status and position now take two of every three polling slots, and a jog no longer discards the state.
