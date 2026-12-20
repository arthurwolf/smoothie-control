### Added

- File list on every size: a table with Select and Play per file, a mark on the selected file, and the file name pinned in the review title next to Start.
- Printer demo: opening a paused print from Home, with its name and percentage; a new simulated print cannot replace a running or paused one, and choosing another file no longer renames it; a count of checked bed corners with front, rear, left and right named on the map.
- Favorites: Undo after removing an entry, and a note when an entry still needs its name and destination. An unfinished entry is no longer reported as a duplicate.

### Changed

- Work systems are called G54 to G59.3 everywhere. The active one is marked in the list, and the target and the active system are both named on its page and on the zeroing page.
- Job times read as hours, minutes and seconds. Progress, elapsed and remaining time sit together on every size, with the percentage on the Home Job tile.
- Start, Cancel, Resume, overrides, Z adjustment and file selection say why they are unavailable. Start needs an idle machine.
- A panel with machine control locked shows its machine controls disabled with the reason, instead of refusing after the tap.
- Reference axes, Enclosure, Files, Work systems and Display and sound keep one name on every route. Home now only means the dashboard.
- Fan is edited and shown in percent, with the 0–255 value second. Heater and fan drafts are labelled "Saved draft" and the Apply button repeats the value.
- The home Z offset draft now survives Back, like the heater and fan drafts. It still clears when the controller connection changes.
- The lathe's first movement menu uses Radial X and Longitudinal Z.
- Plotter media and pen pages name missing registration or pen lift above their buttons instead of below them.
- Connection, health and network pages show separate rows for link, firmware, configuration and panel network, each with its own state.
- Long names that were cut on round and bar displays are shorter and complete.
- Web app: the panel comes before the display options, the controls sit beside it without moving it, and Setup scrolls into view and takes focus. Shortcut entries start empty instead of pointing at Home.

### Fixed

- Marlin-inspired and Smoothie GLCD: the Home screen opens again. Its narrow layout asked for a minimum height above its maximum, so the whole screen was rejected.
- Refresh shows Checking…, then the result, No reply or Not sent. This includes Refresh on Reference axes.
- Messages no longer push the panel down or cover Stop.
- Number fields accept a leading zero, select the old value on focus and state the permitted range. The error clears once the value is corrected.
- Picking a secured Wi-Fi network moves the focus to its password field and no longer reports a wrong password.
- Arrow keys move in the pressed direction, drawings no longer take the focus, and Back on the first screen keeps the focused control visible.
- A jog map opened from one axis, its exact entry and its homing button all keep that axis.
- Readings such as "Unknown" or "stale -> stale C" name what is missing.
- Cards on the axis readings page no longer cut off their last line, and the endstop reading fits its card. Measured and target values fit on 256×144 displays.
- The fan page adds the output name to its title only when the machine has several fans.
- The feed, flow and speed pages say "Choose a value" while nothing is chosen, instead of showing 100 % as the next value beside a disabled Apply.
- The Wi-Fi actions Connect, Disconnect, Test and Forget each have their own symbol.
- A refused request reads "Controller rejected the request" and stays on the screen it belongs to.
- "Use +0.1 mm" on the exact movement page fills in the preset distance instead of 0.
- The Connection, Connection review and Console pages no longer show a bare "Unknown" when the controller has not reported a capability.
- Live Z steps are disabled, and the tool pages stop showing the last tool as current, while the controller is disconnected.
- Work system names no longer show an impossible system such as "G55.5" when the controller reports a fraction; the screen says there is no reading.
- Building the SD card content works again: the packager no longer mistakes the screen generator's own data folders for interfaces.
- Panel settings pages (display, inputs, Wi-Fi, Ethernet, interfaces, storage, login, programs on the Pi, controller setup, special presses, favorites) have the same footer as machine pages: Back on the left and Stop on the right. On the long bar both stand at the right edge, which leaves more rows visible.
- Larger displays name these pages "Panel · …", so panel settings are told apart from machine settings.
- Live Z adjustment shows the reported Z and the total adjustment as two tiles, says that steps may not show in the reported Z, and uses the free height for larger step buttons.
- The "Est. left" label on the job timing page lines up with the other labels on narrow and round displays.
- The Stop button on panel settings and gesture pages opens the interface's own Stop page, and "Detect machine" opens machine discovery, in every interface set and the printer demo; before, some of these links led to a page the interface did not ship.
- Footer buttons no longer wrap or get cut: the 360 px round display gets its own job review and motion layouts in every interface set. On 172 px wide displays a footer with three or more buttons puts its middle actions (such as "XY map") on a row above Back and Stop; on pages too large for a separate narrow layout (absolute move, job, run) the footer buttons that do not fit continue on a second line.
- Heater cards on the round home screen show their reading on up to two lines without a symbol, so "Hotend · no data" and "Hotend 215 → 220 °C" fit.
- The favorites editor's remove button reads "Remove" (spoken label "Remove favorite"), so it fits narrow displays.
- Printer demo on displays up to 319 px wide (such as the 172 px bar) gets its own layout: label-size captions on up to two lines, long captions such as "Simulate load complete" without a symbol, and half-width buttons at least 120 px wide, so "Example mesh" and "Home" fit. Wider displays keep their symbols. Pages that cannot take a separate layout (the demo pages that also supply the shared Wi-Fi and display settings screens, the absolute move page and the single-axis move page) allow two-line captions in their narrow layout instead, keeping their symbols. On 800×480 the move page footer gives "Absolute move" enough width.
- Universal (small panels) absolute move on the 172 px portrait display shows Stop again: its footer kept a fixed 40 px height after it started wrapping, which hid the second row.
- The "Enter XY" footer button on absolute move gets its own line on 172 px wide displays instead of being cut.
- Wi-Fi network names, signal and security in the network list, and the selected network line, wrap between words (up to three lines in the list) instead of splitting words such as "secured"; a name without spaces still breaks where needed. The "Needs internet" title on the live data page wraps beside its symbol on narrow displays.
