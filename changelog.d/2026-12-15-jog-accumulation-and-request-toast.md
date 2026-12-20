### Added
- Added a translucent queued-request toast to the shared runtime. Jogs, absolute moves, homing, babysteps, Z offset, tool and work-offset changes, overrides and output setpoints each show a notice (for example "X +20 mm", accumulating while jogs queue) that appears at the screen corner farthest from the last press, is 70 % transparent, lets every press through to the controls below, and fades out quickly when the machine has finished.

### Changed
- A jog is now accepted while an earlier jog of yours is still moving, so moves accumulate. Smoothieware reports Run for every move; while your own jog is in flight and no file job runs, the machine service reports that as Jog, and the jog wheel, step buttons, Z controls, XY pad, joystick and jog screens stay enabled in that state. Axes with configured limits still wait for the previous motion to end. File jobs, Hold and Alarm still block jogging.
- The machine service polls the controller state every 300 ms while a move is running.

### Fixed
- Fixed the jog wheel disappearing from the five-inch touch screens: status and position were polled once per seven rounds, so their readings went stale (5 s) between polls and hid the wheel; and every jog marked the controller state as unknown until the next poll. The service now shortens its poll interval so one full rotation of query kinds always fits inside the 5 s stale window, so no reading goes stale between polls.
