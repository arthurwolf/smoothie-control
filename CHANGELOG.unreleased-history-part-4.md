# Continued unreleased entries

These entries remain unreleased. Continued from [CHANGELOG.md](CHANGELOG.md).

## Archived 2026-12-09

### Fixed

- Restored header icons on generated screen variants that omitted them in compact layouts.

- The printer-demo running screen prioritizes Pause, Tune and Stop over simulation shortcuts, with Pause and Stop together on larger round displays.

- Small-round printer demo motion and extrusion settings leave space for the full numeric values.
- The compact printer demo dashboard shows the current simulated status alongside its main actions.
- The printer demo Prepare screen keeps its demo notice and navigation readable on small round displays.
- Shared Wi-Fi settings include the current round-display layout and keep controls reachable on small round panels.
- Connection status names the XY map and rotary controls when reporting optional movement availability, avoiding an implication that ordinary jogging is unavailable.

- Small round numeric entry retains short field names and units above the draft while keeping the keypad usable; browser assistive technology receives the full field name and description. Compact printer motion, extrusion and display timeout fields use concise names with their detailed descriptions retained.
- Shared display settings reserve more room for their scrollable controls on small round panels.

- Long Wi-Fi network names retain their signal and security marker in the printer demo on small round displays.

- Printer demo device-setting and live-data controls remain readable on intermediate round displays.

- Printer demo device settings and live-data pages no longer imply that their host actions are simulated.

- The printer demo live-position screen keeps its status and Wi-Fi recovery action readable on small round displays.

- The printer demo display settings keep brightness, timeout guidance and navigation readable on small round displays.

- The printer demo network-selection screen keeps its status and navigation readable on small round displays.

- The printer demo Wi-Fi device settings keep their status, fields and controls usable on small round displays.

- The printer demo About screen keeps its title and navigation visible on small round displays.

- The printer demo Z-offset editor shows its units and direction guidance on small round displays.

- The printer demo speed and flow editors retain their percentage labels and navigation on small round displays.

- The printer demo cooling-fan editor keeps its percentage target and controls readable on small round displays.

- The printer demo tuning menu keeps its controls and navigation readable on small round displays.

- The printer demo example mesh and its navigation fit small round displays.

- The printer demo corner-adjustment screen keeps its selected corner, paper guidance and confirmation readable on small round displays.

- The printer demo bed-leveling menu keeps its corner choices and navigation readable on small round displays.

- The printer demo Home axes screen keeps its clearance reminder and controls readable on small round displays.

- The printer demo axis controls keep position, exact entry and navigation readable on small round displays.

- The printer demo status fits on narrow portrait displays.
- The printer demo Temperature screen keeps its heading and navigation readable on small round displays.
- The printer demo Home screen scrolls its actions on very small round displays.
- The printer demo Files screen keeps file names and navigation readable on small round displays.
- The printer demo restores the selected file and list position when returning from File details.
- The printer demo file review and print confirmation fit small round displays and preserve the return path through confirmation.
- The printer demo keeps simulated print progress visible while its actions scroll on small round displays.
- The printer demo paused and stop-confirmation screens keep their actions readable on small round displays.
- The printer demo completion screen keeps follow-up actions and completion details accessible on small round displays.
- The printer demo filament menu keeps its actions readable on small round displays.
- The printer demo filament guides expose their instructions and simulated load and unload actions on small round displays.
- The printer demo preheat screen shows both simulated targets and readable presets on small round displays.
- The printer demo extrusion settings keep field labels and units visible beside the editors on small round displays.
- The printer demo Settings menu keeps its actions readable on small round displays.
- The printer demo motion settings keep field labels and units visible beside the editors on small round displays.
- The printer demo Move screen keeps axis actions and navigation visible on small round displays and returns to Motion settings in context.
- The printer demo coordinate map uses labeled, scrollable target editors on small round displays.

- Native panels show validation feedback beside the rejected draft so both remain readable.
- Native input editors reopen rejected entries with the draft available for correction.
- The desktop panel offers a reload action when application startup fails.

- The browser Wi-Fi simulator puts network readings first and distinguishes a paused connection from a disabled radio.

- Universal Small uses larger text and controls on mid-sized round preparation and reference screens. The Workspace guide puts its destinations first.

- XY, vertical, compact and exact-distance jog controls respect each configured axis speed limit when issuing movement requests. Vertical and compact controls disable steps beyond known travel bounds; the XY wheel marks unavailable sectors and suppresses out-of-bounds touch and encoder requests.

- On the smallest round displays, gesture utilities keep their main labels readable, keep Save and Cancel visible during reordering, and reclaim space from empty shortcut lists.

- The screen context menu and Machine status keep the primary controls and readings legible on the smallest round displays.

- Output setpoints shows its empty state when the host has no controller profile. The smallest round Connection layout gives Config and Review priority and keeps transport status concise.

- On medium round panels, the Motion and coordinates menu uses a single-line heading and fits more destinations before scrolling.

- On medium round panels, Output setpoints shows mapped controls first and explains when no setpoints are available.

- Connection, Connection review and Preparation library keep controls and exits readable on round panels from 160 px upward. Compact layouts retain full accessible names and use shorter labels.

- Connection shows guidance for the current transport state. On 320–479 px round panels, Connection, Connection review and Preparation library use single-line headings and keep their main actions and footer readable.

- In the printer demo on round panels up to 200 px, Prepare uses a single-line header so encoder focus can reveal a complete action, with Back and Home still visible.

- On 320–479 px round panels, Settings shows more actions before scrolling. About puts the interface identity and research references below a shorter heading. Both screens keep Back and Stop visible.

- On 320–479 px round panels, Cooling fan shows its configured output and Off control sooner. If the controller disconnects, the panel keeps the delivery outcome and recovery route visible.

- Tune job names Feed, Flow and Laser presets separately from precise adjustment. On 320–479 px round panels, shorter rows make the preset links easier to reach while keeping Back and Stop visible.

- On 320–479 px round panels, Feed, Flow and Laser adjustment presets keep each percentage on one line. The unavailable Laser screen shows the full reason and recovery label.

- On Universal Small round panels, the compact heater readout uses “Actual” beside “Target” to keep both captions on one line each. The measured temperature keeps its full accessibility label.

- The Work coordinate systems menu puts coordinate choices first on short rectangular panels. Round panels from 320 to 479 px show the Work origins heading and keep Back and Stop in a fixed footer.

- On 320–479 px round panels, Job workflow uses a compact heading and keeps its navigation controls in a dedicated footer. Cancel job keeps both decisions together and shows request status and recovery guidance above the footer.

- Absolute move enforces configured feed limits after rounding the controller command.

- Linear jog enforces configured travel and feed limits after rounding the controller command.

- The desktop Opacity setting changes the panel's transparency on Linux. The Settings slider has an accessible Opacity label.
- The desktop Size and Opacity menus show custom values without marking a preset as selected. The Display menu marks only the active display. The Interface menu shows when an imported package is active.
- Desktop Settings stays above its panel when the panel is pinned above other windows.
- Universal / small panel keeps the machine-coordinate reading, Back and Stop visible on round Move axis screens. The round Axis readings page keeps displayed, machine, work and endstop values readable.
- Work coordinate selection and Zero work origin explain why their actions are unavailable while preserving the previous request outcome.
- Mid-size round Work offsets screens keep all six coordinate choices visible alongside Back and Stop.
- Mid-size round Machine SD shows manual path selection when the file list is empty, with Back and Stop kept in view.
- Mid-size round Output setpoint screens show the measured value alongside the draft and request controls.
- Compact round heater setpoints keep the controller-reported target readable beside the measured temperature.

- The desktop text menu disables editing actions that the focused field cannot perform.
- The Settings example explains whether changes save automatically or last only until restart. The Wi-Fi example shows when a scan is running and disables Scan when it cannot run.

- Before homing and Datum review keep their headings and Back and Stop actions visible on small round panels.
- Home Z offset review and Machine setup keep their headings and Back and Stop actions visible on small round panels. Machine setup shows Config readback on entry.
- Motion and coordinates, Preparation library and the Home Z offset editor keep their headings and fixed actions readable on round panels.
- Care and inspection, Prepare machine and Tune job keep their headings and fixed actions readable on round panels.
- Build surface, Workholding, Laser focus, Media alignment, Insert review, Coordinate reference and Motion-system inspection fit their headings and fixed actions on small round panels.
- Operation preparation and reference guides fit their headings and recovery actions on round displays and keep the reason visible when a capability is unavailable.
- Choose operation keeps the recovery reason, next action, Back and Stop visible on smaller round displays.
- Coordinate-system detail screens stay within the screen engine’s source limit on round displays.
- The Work coordinate systems list shows its choices immediately on small round panels.
- Fine and Travel positioning show axis choices on entry on small round panels.

- Tool selection keeps its heading readable on round displays. On small panels, the reported tool, request feedback, Back and Stop remain visible while the tool list scrolls.

- Output setpoint, Heater presets, Cooling fan and Spindle keep the main delivery outcome and fixed actions visible on compact round displays, including after a lost connection. Heater presets keep measured and target temperatures separate and wrap preset buttons with their units intact.
- Fine and Travel positioning keep their headings, Back and Stop readable through intermediate round display diameters. The mode menus use shorter headings and retain both fixed actions on constrained round layouts.
- Axis readings and Reference axes keep their headings and fixed actions readable on round displays, including Reference Refresh at intermediate diameters.
- Tool detail keeps its heading and fixed footer readable on round displays. On compact panels, the reported tool stays visible while the controls scroll.
- Zero work origin shows the reported active coordinate system above the axis choices on short round displays and keeps request outcomes visible while scrolling. Round layouts keep the heading and footer readable through the transition to larger sizes.
- G54 origin confirmation keeps the coordinate-system name, Back and Stop readable across round display sizes.
- Work coordinates keeps a shorter heading and the compact active-system readback on round displays through 319 px. The coordinate chooser and detail screens also keep the title, Back and Stop visible across the small-round breakpoints.
- Feed, Flow and Laser adjustment screens keep their headings, Back and Stop readable on round displays through 319 px and wrap percentage shortcuts into multiple rows.

- The Raspberry Pi Mounted media screen identifies retained import results as the outcome of the last attempt.

- The desktop Reload interface command reopens the active imported package at its entry screen and reports the result.
- Desktop startup preserves an interface imported while the default package is loading.
- Programs on this Pi names the file that disappeared after a library refresh.
- Mounted programs disables Import when a media refresh invalidates the selected file.

- Browser and desktop Favorites explain when saved shortcuts use an unsupported version or contain unreadable data and preserve the saved record.
- Drawing setup keeps the Tools recovery action visible on the smallest round panel when the machine profile has no plotter.
- Resetting simulated settings restores the Normal network condition in browser and desktop previews.
- Job cancellation on 160–240 px round displays keeps Keep job and Cancel in view and shows delivery outcomes in the heading. The reviewed filename and full guidance scroll below it.
- Interrupted-job recovery on 160–240 px round displays keeps Connect, Refresh, Back and Stop visible. Recovery shows Refresh delivery outcomes and suppresses duplicate reads while a request is pending. An encoder can scroll through the last reported job path and recovery instructions.
- Pause and Resume guides on 160–240 px round displays keep the heading, Current job, Back and Stop readable and support scrolling the guidance with an encoder.
- Job workflow, Machine file, Before start and Cancel a job on 160–240 px round displays keep primary links and footer actions readable. The guides support encoder scrolling through their full instructions.

- Alarm review and Alarms on 160–240 px round displays keep headings and footer actions readable. The alarm details, refresh and connection actions use shorter visible labels.
- Native dialogs use the theme's compact caption size for descriptions on round displays under 200 px, giving long alarm messages more room.
- Small round Alarms screens distinguish previous observations, no reported alarms and unavailable data while keeping the reading and connection actions in view.
- Round peripheral guides and Diagnostics keep their titles and first actions readable. Disconnected Thermal, Cooling, Spindle and Probe guides link directly to Connection.

- Job review on 160–240 px round displays keeps the reported filename, job state and footer actions visible together. With no file selected, the idle state fits beside the missing-file notice.

- The desktop Size menu shows the current window scale when it falls between preset choices.

- Short rectangular Work origin screens retain access to all six coordinate-system details and their zero confirmations.

- Machine dashboards show connection status while offline or reconnecting. Narrow Universal dashboards show the detected machine role when it becomes available. Universal dashboards retain focus on Move axes, Choose file and Current job when a detected profile changes the layout and the shortcut stays available.

- Bed and calibration keeps the recovery action visible on short rectangular displays, explains when the machine profile is missing or still loading, and opens Machine configuration after a profile read failure.

### Changed

- Machine interface About screens explain configured capabilities and link directly to Connection.
- The printer demo About screen explains what operators can explore in the simulation.

- The printer demo Settings menu identifies its device settings alongside demo controls.

- Job review keeps Start in the footer and shows the selected file and delivery status above the process checks. Relevant checks include the reported tool, work coordinate system index and enclosure door state.

- Filament and output panels hide numeric readings when the controller is disconnected or the configured output units do not match the panel.

- Special presses identifies the selected button and press beside its assigned action.

- Edit favorites shows which favorite is being edited and disables move and remove actions when none is selected.

- Browsing choices in Special presses and Edit favorites keeps the existing selection until the operator confirms a row.

- Special presses puts gesture help and favorite editing above the assignment form.

- Bundled machine interfaces link to shared Display settings, which show a storage warning before editing temporary preferences.

- The interface chooser marks the active installation and shows switch failures beside the list.

- Screen storage puts Recheck all screens first and explains when to use it.

- The interface chooser uses the installation name for untitled entries and skips empty descriptions.

- Wi-Fi scanning keeps Rescan above the results and pauses network selection while a scan runs or after a scan failure. Choosing a network or going back restores focus to Scan.

- Wi-Fi puts the radio and network scan beside connection status, with connection and save errors above the credential fields. In the printer demo, Back from Wi-Fi settings opened from Live data restores the Live data screen and its shortcut focus.
- Printer-demo settings restore the original menu and shortcut focus after returning from motion, extrusion, Wi-Fi, display, live data or About.
- Printer-demo pause, stop confirmation and completion show the selected file and simulated progress beside the available actions.

- Manual console explains when command sending is unavailable and requires reopening the editor after the controller connection or console permission changes.

- Connection review shows the live controller state and offers direct access to Connection, Alarms and status refresh.

- Machine diagnostics puts controller connection state, Refresh, Connection and Alarms first. Alarms links directly to Connection for troubleshooting.

- Cancel confirmation expires when the reviewed job leaves active playback, even if a later job uses the same path.

- Job monitors show when Pause or Resume is awaiting a controller observation.

- Job review keeps the confirmed file visible and requires a fresh review after the selected job or controller session changes. Choose another file restores the existing list when review was opened from it. The file list keeps the confirmed path while the encoder browses other rows.

- Bed and calibration shows reported Z reference, probe and position beside the relevant setup actions.

- Filament preparation shows the measured hotend temperature and controller-reported target beside the hotend and flow controls.

- Home Z offset uses bounded, screen-local entry and explains when the new reference takes effect.

- Work coordinate selection and origin zeroing use the controller readiness checks on the detail screens. Zeroing explains which stored origin it changes.

- Settings puts Machine health, Connection, interface selection and Wi-Fi setup at the top.

- Jogging checks for an active job as well as a fresh Idle report before offering movement.

- Software stop shows the reported machine state and keeps one explicit stop action in the footer.

- Cancel selected job shows the reviewed job and cancellation state beside Keep job and Cancel job now. A file or connection change requires reopening the confirmation.

- Job recovery shows the last reported file and job state beside direct connection, refresh, alarms and active-job controls.

- Machine health summarizes controller connection and reported alarms beside direct links to their detail screens.

- Connection displays operator-readable controller states, including connecting, disconnecting and failed.

- Bundled alarm screens show all reported messages and identify when displayed observations are from a lost connection. Read alarms opens the full message history in a view that supports physical scrolling.
- Long read-only browser and desktop dialogs open at the first line, preserve paragraph breaks and keep Done visible while the message scrolls.
- Bundled job reviews send the reviewed file path with Start so the controller service can reject a changed selection. They explain when Start is unavailable on the current connection.
- Tune job shows current reported percentages on the corresponding override editor links.
- Workspace dashboards identify a reported running, paused, suspended or starting job on the Job shortcut. Universal dashboards keep their primary shortcuts together on short landscape displays.
- The Machine SD file picker distinguishes a disconnected or retained listing from a connected empty list. Short-landscape panels show the first file row alongside Refresh, Select and Review.
- Connection setup locks the submitted fields while opening a connection, including while the port picker is open.
- The firmware recovery interface chooser scrolls continuously and restores its place after viewing an interface.
- Firmware tracks the entry screen of the newly loaded interface so Back can open its catalogue after a package switch.
- Programs on this Pi explains when a selected file disappears and hides actions tied to its previous review.
- Operator guidance pages name the destination on their next-action buttons.

- Probe and reference shows the probe signal and reported Z with clear unavailable states and a controller status refresh.

- Live Z adjustment puts the reported Z position beside both signed steps and requires the appropriate controller capability during a job.

- Precise override editors show the reported percentage beside the draft and use the same capability checks as the direct presets.

- Job lifecycle links directly to the selected-file review across the bundled interfaces. The standalone preparation guide uses a title that describes its purpose.

- Running adjustments places direct feed, extrusion flow and laser power presets beside the reported percentage, with unavailable readings called out.

- Work coordinates shows the controller-reported G54–G59 selection beside direct choices and gives the G54 origin editor a distinct entry.

- Reference axes places each supported axis’s reported homing status beside its Home action and offers a status refresh. Home actions are disabled during jobs and when the controller is disconnected.

- Generated machine interfaces now put six signed distance buttons directly on each jog screen, so a routine jog takes one press after choosing an axis.
- The generated jog screens offer a Precise move editor for entering a signed distance and explicitly requesting the move.
- The printer demo offers the same six simulated jog steps, with a separate Precise move control for exact position entry.
- The printer demo includes an Absolute move work-area map with simulated travel, a live simulated position, and numeric target controls.
- On roomy rectangular displays, generated machine interfaces show the XY jog wheel and vertical Z control directly on the movement screen when the required axes and jog capability are available.
- Rectangular panels with enough room, including 600 × 450 displays, show a larger XY jog wheel beside direct Z controls; the wheel uses larger step labels.
- Movement-wheel navigation hints sit in a reserved corner so they do not obscure a jog step.
- Roomy movement screens offer direct exact-distance entry with a choice of available axes; fine and coarse positioning respect configured speed limits.
- The printer demonstration offers direct simulated exact-position entry from its movement wheel, with axis selection and return to the wheel; compact layouts keep the field visible and the wheel hint clear of movement labels.
- The movement screen puts axis shortcuts before fine and coarse positioning options, with a shortcut row on short displays.
- Axis jog screens show the reported position in the heading and keep Precise move in the footer, leaving room for all six jog buttons on short and round displays.
- Direct jog controls require a current millimetre-axis reading. Axis screens report unavailable positions and explain when the controller's jog dialect cannot move a degree-based axis.
- Fine and coarse positioning use the same jog readiness checks and show the controller's reported units.
- The wide movement screen shows the Z position and provides six direct up and down steps beside the XY wheel.
- Job review explains why Start is unavailable when the selection changes or the connection drops, shows when the controller reports playback, and offers a status refresh.
- Queued Start requests retain the selected controller path and reject a changed selection before sending playback.
- Job review recognizes a controller file selected by its relative path when the controller reports the same file with its /sd/ prefix.
- The controller file browser shows which entry is highlighted and puts Review selected job near the reported selection.
- Heater presets and numeric setpoint screens show measured temperature and the controller-reported target, with explicit stale and unavailable states.
- Heater presets use a single row on wide, short displays and two rows on other layouts so routine targets are visible with less scrolling.
- Smoothie Control screen reviews fall back from Particle 1 to Kilo Auto after gateway rate-limit or overload responses and record the fallback route.
- The Smoothie Control screen review dashboard shows live elapsed times, capture and save stages, and model retry countdowns.
- The Smoothie Control screen review dashboard uses the terminal's configured text color for all rows.
- The Smoothie Control screen review runner saves results in the project's `data/kilo-review/` directory by default.
- Generated interface screens center the title and its leading icon together, use the title typography role on regular displays, and paint the title on the page background.
- Physical-control key hints draw below captions and use reduced opacity on compact controls where the badge can share caption space.
- Firmware size at the end of this work versus the pre-plan commit `8230f207` (optimized app image, bytes; includes other work since then): round +20,432 (5,408 free in its 5 MiB slot), bar +256,144, 2.41 +82,560, CrowPanel +171,184; static internal RAM -11,492, +30,936, +30,388, +5,876. Debug images and detail: the final size report in `docs/plan/2026-11-20-compiled-screens-plain-folders.md`.
- On firmware built with the Wasm compiler, firmware updates from the SD card (`fs ota`) and host firmware imports install the screen compiler module that the new image pins before they select the image. They take the module from beside the image (or from the card root for imports) and stop when it is missing or its SHA-256 is wrong.
- The first visit to a screen compiles it once (a "compiling" placeholder shows); the old screen prefetcher and persistent screen cache are gone, and `storage status` reports pack and read-ahead counters.
- Raspberry Pi Connection screens show the configured controller endpoint and generation separately from the firmware verification result.
- Raspberry Pi program lists show the size of the highlighted local file.

- ESP32 interface storage: the USB mass-storage backend is replaced by an interface-flash volume (`interface_flash.cpp`) exposed over MTP, with OUT-transfer handling (`mtp_out_transfer.hpp`) and host tests; the rescue client and remote validation tools were updated to match.
