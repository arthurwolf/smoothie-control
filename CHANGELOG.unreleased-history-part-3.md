# Continued unreleased fixes

These entries remain unreleased. Continued from [CHANGELOG.md](CHANGELOG.md).

## Archived 2026-12-05

### Fixed

- The cancellation confirmation title fits on constrained round screens.

- Machine SD explains which file actions are available, and Job Review retains the tool and work-system labels when readings are unavailable.

- Home keeps the first telemetry readings visible on constrained round and rectangular displays.

- Printer demo detours return to the original menu and restore focus after using on-screen Back.

- The on-screen Back button on the printer demo’s saved axis and filament shortcuts returns to the screen that opened Favorites.

- Browser and desktop package setup explain how to include shared screens and recover when an imported interface is missing one.

- On short, narrow rectangular panels, Work coordinates keeps all six coordinate choices visible and Machine SD keeps Review visible after file selection.

- Canceling a second Live Z offset edit in the printer demo restores the last committed local value.
- Leaving the printer demo’s stop confirmation returns to the running or paused job that opened it. Confirmed cancellation also appears on the shortest status screens.
- The browser preview releases the initiating press when opening the on-screen editor, so the first pointer action after editing can navigate normally.
- In the printer demo, Tune and its adjustment screens return to the running print. Tune opened from Home offers only the applicable return path. Confirmed heater, fan, speed and flow values survive reopening their editors during the demo session.
- In the printer demo, Back and Cancel from Print again return to the completed job. Starting the repeat keeps the selected file and resets progress. The smallest Home layout now shows when the demo print completes.
- Leaving the printer demo’s filament controls returns to the paused print or Prepare, including after opening the load, unload, extrusion or preheat controls. Simulated load and unload now confirm the result on the action itself and preserve the paused job status.
- Returning from the printer demo’s Bed leveling screen restores the calling Live Z offset, Prepare or Settings screen. The return path is preserved while checking corners or viewing the mesh. The active control confirms when a corner is checked or the demo mesh is accepted. The compact leveling selector places the four corners in a bed-shaped grid with a separate mesh action.
- Directional buttons favor nearby focus targets in the current row or column while retaining shorter diagonal paths between groups.
- Browser preview scrolling stays in place when the renderer mirrors an already-focused control into the browser.

- Home Z offset and Live Z show delivery status and suspend repeat submissions while a request is pending. Home Z offset shows millimetres in the entry prompt, and Live Z shows the clearance cue before the step controls. Short displays use a smaller Home Z Apply button so scrolling can reveal it in full.

- Feed, extrusion flow and laser-scale adjustments show request delivery status and prevent duplicate submissions while pending, including when switching between presets and the numeric editor.

- Output setpoint editors show request delivery, suppress repeated submissions while pending, and keep Off available during a pending nonzero request. Spindle menus show the editor for the configured unit. The editable draft is visibly labeled on compact layouts.

- Live Z adjustment and Home Z offset use the configured Z axis. Live Z remains available during a controller-reported hold when the profile allows in-job adjustment.

- The Raspberry Pi desktop return starts an independent display-switch service so stopping the desktop does not interrupt the return or its rollback. Panel diagnostics include the return service state.

- Firmware recovery points to the latest error and both interface storage locations when no interface loads.
- Firmware recovery distinguishes a pending interface save from the restart that follows a successful save.

- Gesture Help keeps the illustrated key label readable while its press indicator animates.

- Absolute move uses the available map width and height and keeps the action labels readable on round panels.

- Browser and desktop connection setup explains the accepted URL format when a controller endpoint is rejected.

- Compact jog and precise entry use the configured axis identifier, including when a profile gives a linear axis a custom name.
- Absolute move uses the configured X and Y identifiers for the reported position, travel bounds and target checks.

- The panel’s browser console supports keyboard navigation across its five tabs, return from the command field, browser Back between sections, and keyboard access to the file pickers and full-size screenshot. The compact layout gives each tab a 44-pixel touch target.

- The panel’s browser console keeps navigation usable during notifications and pending commands, reveals file actions on keyboard focus, protects configuration during load or save, and asks before rebooting. The Firmware tab enables reboot only when the panel reports a selected image.

- The browser workspace presents a Reload page action when startup fails and waits for successful startup before showing panel controls.

- A failed browser connection stops after one transport diagnostic, leaving the connection form available for another attempt.

- A refused controller connection explains that no commands were sent when the transport confirms that outcome.

- A browser or desktop connection that never opens no longer leaves a new command-in-flight warning on restart.

- Firmware recovery messages and interface details wrap at word boundaries where space allows.

- Firmware startup and maintenance notices use the available text area on short displays when there are no actions.

- Browser and desktop panel focus follows the current screen when a focused element is replaced, keeping keyboard input available after closing the context menu or editor.

- Long YAML diff lines scroll within the browser screen editor’s diff pane, keeping the form, preview and actions within the dialog.

- CNC, Laser and Printer Connection identify unverified controller firmware while Pi identity data is missing. On other hosts a direct link to Controller setup explains the Raspberry Pi requirement and offers Back.

- Connect, Disconnect, Test Wi-Fi and Forget now work in the browser and desktop network simulation.
- Focused Wi-Fi scan results fit in the scroll area on short displays.
- The printer demo’s ISS screen hides old readings when live data is off or offline and shows missing readings explicitly.
- Ethernet and Raspberry Pi Login keep Back visible while their settings scroll on compact displays.
- The Diagnostics refresh action and printer demo Move axes footer keep their captions readable on compact displays.
- Machine settings uses a shorter write-action label and explains the approved maintenance procedure in the guidance. The Reorder screen keeps Up, Down and Cancel readable on narrow panels, with full names for assistive technology.
- Reorder shows the selected entry's current position beside its fixed footer while the list scrolls.
- The three Universal Home layouts use shorter compact shortcuts. On tall, narrow panels, larger touch targets leave room for active-job captions.
- Job Start and Cancel show whether a request is pending, was never sent, was acknowledged, or has an uncertain outcome. They prevent duplicate submission while awaiting a result.
- Display and other settings fields show the saved value after a submitted edit is rejected.

- Short panels from 320 pixels wide show the controller file list and all available work-coordinate shortcuts earlier in the workflow.

- Resizing the display keeps the focused control visible when it fits inside the scrollable area.

- Desktop Settings keeps section names and connection status visible in narrow windows.

- Package setup shows when a directory choice or package validation is pending and disables competing imports until it finishes.

- The browser screen graph opens with search focused and keyboard navigation proceeds through the matching route list. Diagram cards remain clickable. Retrying a failed graph load returns focus to search.

- Firmware interface details support the panel Back control and restore the catalogue’s selected row and scroll position.
- Firmware recovery restores its original instructions after viewing the last error and reports when restoring a previous interface choice fails.
- Back from a screen opened through Favorites returns to the screen and control that opened Favorites.

- Browser and desktop connection setup distinguish choosing a serial port from opening the connection and disable serial connection when the host lacks support.

- The software Stop confirmation keeps its action label readable on round displays.

- The Absolute move coordinate editor uses a compact XY label that fits round display footers. The printer demo keeps Back and Move readable on compact displays and labels the X and Y fields.

- The browser and desktop interface chooser show pending operations and keep the active interface selected until a new package loads.

- Machine status distinguishes an offline last report from a current controller observation and suppresses stale position and disconnected job values.

- The authoring manual’s downloadable examples keep labels and controls readable on compact displays, and the Wi-Fi example keeps Back visible while its settings scroll.

- The printer demo keeps Absolute move visible in the Move axes footer on compact, round and wide displays. Returning from the axis or map screen restores focus to the shortcut used to open it.
- The printer demo opens axis screens in jog mode with six signed steps and keeps the map shortcut in the footer. Roomy Move axes layouts also show a simulated XY jog wheel and six direct Z steps beside the position readouts.
- Compact printer-demo jog screens show the six steps in two rows, grouped by direction.
- The compact printer-demo Move axes screen shows X, Y and Z together in one row.
- Printer-demo axis screens keep numeric entry and the return to jogging in the footer.
- The printer demo's Absolute move screen opens numeric target entry on the first activation.

- Jog screens put the Absolute move shortcut in the scrollable body, leaving room for Back, Exact and Stop on compact panels.

- Shortened the Alarms and Tune job headings for compact panels and labeled the exact-distance jog editor.

- The full screenshot review resumes matching saved model results across renderer rebuilds, runs up to 12 configurable model requests concurrently, and stops if the capture browser closes.

- Smoothieware V2 serial connections accept the initial USB welcome without using its acknowledgement for a machine command.

- Raspberry Pi shows Select on controller for an eligible reviewed USB import without requiring a prior network transfer.

- Smoothieware V1 program selection now checks the reported controller file path when the firmware includes a file-open report.

- Raspberry Pi Job and Run screens show the last Pause delivery result separately from controller playback state.

- Raspberry Pi recognizes an explicitly reported Smoothieware V1 pause after reconnecting.

- Text and number dialogs on the ESP32-S3 and Raspberry Pi use the adaptive keyboard so the draft, keys and touch targets fit the display.

- Special presses keeps the current control scheme selected when invalid timing prevents a switch.

- Special presses and Favorites settings give adjacent fields and tester actions room for their focus rings.

- Native buttons show a single themed Busy caption while a request is pending.

- The Raspberry Pi host opens authored runtime dialogs and returns choice or cancellation results to the screen engine.

- Firmware runtime dialog controls fit short and narrow displays and accept touches only within the visible field and choices.

- Browser and desktop runtime dialogs wrap long filenames and other unbroken text within the dialog.

- Browser and desktop numeric dialogs accept decimals within range and keep the dialog open when the field is empty.

- Reduced outer spacing in bundled interface screens so keyboard focus remains visible on short displays while retaining the existing footer button sizes.

- Raspberry Pi Job and Run screens use a stable Pause control ID so layout edits cannot break authorization.
- Raspberry Pi can offer Pause for controller-observed running playback with an authorized profile, including jobs selected outside the panel.

- Browser and desktop screens keep exact-fit captions and status values on one line when the shared engine rounds layout widths.

- Keep the empty Machine controls message readable on compact panels.

- Output editors hide observed readings whose units do not match the editor, preventing normalized spindle values from appearing as RPM or fan percentages as PWM.

- Show the Job timing title once and keep its observation guidance above the readings.
- Show one Stop button in More controls and keep it in the fixed footer.
- Raspberry Pi desktop switch commands use a dedicated runtime directory writable by the panel account.
- Give unavailable accent buttons the same subdued styling as other disabled buttons.

- Keep wrapped instructions readable when a sidebar narrows the content area.

- Show guide titles once and keep the lead instructions at the top of the guide.

- Carousel position dots stay circular as the panel width changes. The Navigation lab’s slide captions wrap on narrow panels.

- Native displays render the expand and collapse arrows used by shared controls. They also render angle glyphs used by Pagination, Carousel and Breadcrumbs.

- Raspberry Pi opens screens that use shared components. Controller setup keeps selector choices in the draft and shows the fields that match the selected connection type.

- Desktop warnings and confirmations leave the whole panel visible.

- Successful storage recovery clears the waiting-for-storage warning in the browser and desktop.

- Browser confirmations appear above the workspace so they leave panel content readable.

- The printer demo status screen fits at 800×480 without unnecessary scrolling.
- The More controls screen uses the same shorter title as its navigation links.
- The mouse wheel scrolls through disabled controls while those controls stay disabled.
- Output Reference explains when no output or probe mappings are available.
- Bundled machine screens hide the playback percentage when the controller reading is stale or unknown. Job and Run screens also show read-only playback when the connected controller reports an active job without a panel-selected file. They now also identify controller-reported paused jobs when the panel has no selected file.
- Screen-edit prompts now show how to keep a generated readout inside a round display.
- Explicitly focusing a control after scrolling now reveals the whole control when it fits in the scrolling viewport.
- Focus rings stay visible on accent-filled controls in the bundled themes.
- About screens now give a concise account of each bundled interface and its research sources.
- Browser preview controls wrap at narrow widths so the display selector stays accessible next to round layout controls.
- Keep labels and controls inside the visible circle in round preview layouts that use corner floats. Touch can reach controls outside the inscribed square.
- Keep Back and Stop at the bottom of the jog screen, with Exact and Map available in the scrollable controls on standard-height displays.
- Raspberry Pi image builds can fetch and verify the pinned display fonts when the build host has no cached copy.
- Local and mounted program library titles and actions fit smaller panels, with the controls wrapping onto another row where needed.
- Running adjustments uses distinct labels for numeric percentage editors and override overview screens.
- Universal dashboards use the same CNC title capitalization at every display size.

- ESP32 USB debug pointer commands now exercise touchscreen gestures, including a long press to open the screen context menu.
- ESP32 touch gestures release their contact when the renderer takes over for scrolling, list selection, or text entry.
- ESP32 loads the screen context menu and machine status from bundled content, including on SD interfaces that lack those files.
- Compiled screens can use the Screen context menu gesture without failing to decode.
- Keep the printer demo advisory, timeout label, and simulated heater action readable on small panels.
- Keep jog step presets legible on small screens by labeling the group with its unit.
- Keep signed A-axis move amounts legible on round panels and expose the configured unit context in the accessible description.
- Let interface titles wrap on round and narrow portrait displays, and shorten the Manual console title and Send label to fit.
- Keep the More controls menu link readable on small panels.
- Keep override percentages and default jog steps legible in compact preset rows.
- Back returns to the previous preview screen after opening a page from the screen graph.
- Fit all shows the entire screen map on narrow browser windows, including large interface packages.
- Explain Raspberry Pi availability when Ethernet or login settings are opened directly on another target.
- Native text and number fields inset and vertically center their values and placeholders.
- Keep keyboard hints clear of labels and values. Narrow controls without room for a hint remain reachable with the same keys.
- Keep the Wi-Fi name placeholder readable beside keyboard hints on compact panels.
- Identify package.yaml when the browser cannot read an interface manifest.
- Keep Back and the reorder actions visible while utility screen content scrolls.
- Keep Reorder instructions scrollable and fit the Save label on round panels.
- Fit the unavailable message on compact Edit favorites screens.
- Keep Special presses captions readable and center the labels inside the demonstration.
- Keep keyboard hints off passive canvas artwork while retaining keyboard access to it.
- Keep browser and desktop list rows attached during repaints with unchanged option keys.
- Keep the Machine SD job path example readable on round and narrow displays.
- Name spindle editor links by their units so RPM and normalized values are easy to distinguish.
- Add edge padding to the plugin test screen so its focused button border stays visible.
- Show immediate permission denials on the first Plugin Hello frame.
- Keep the unknown firmware option readable in narrow connection settings.
- Keep keyboard commands readable on narrow portrait displays in the firmware and browser preview.
- Show the New password placeholder in Raspberry Pi login settings when the password field is empty.
- Reserve space for scroll indicators so they stay clear of scrolling rows.
- Compact printer demo screens show the scroll indicator only when the list overflows.
- The browser's simulated Controls card leaves the panel preview visible and clickable when expanded.
- Next and Previous move the cursor in the screen context menu. Enter confirms the highlighted action, including Edit screen with AI.
- The USB rescue client can reinstall firmware when rescue reports no selected application slot.
- The ESP32-S3 screen context menu waits for its compiled definition when the screen cache is cold. Applying or undoing an AI edit also waits for the compiled definition before reloading.
- Back on a compile-error screen at the root of an interface returns to its home screen.
- The ESP32-S3 rescue supervisor can read application boot status when it includes a USB trace.
- Delayed network requests from an old controller session no longer change or close the current connection.
- The Raspberry Pi network transport delivers complete WebSocket replies received just before the controller closes the connection.
- Starting a controller job requires a fresh selection after a failed attempt to select a replacement program.
- The Raspberry Pi mounted-media picker rejects a selected program if the scanned file identity changes before import.
- The Raspberry Pi program importer rejects a stale mounted-media path if the volume disappears before the importer opens it.
- Raspberry Pi cancels active touch gestures when the input stream overruns or reports a read failure.
- Raspberry Pi clears interrupted keyboard input and keeps modifier state separate for each connected keyboard.
- The Raspberry Pi mounted-media picker displays candidates returned by the importer.
- AI screen editing examples show how to place a read-only value in a corner while preserving the existing screen layout.
- Smoothieware V2 playback uses named progress and explicit pause reports to distinguish running from paused files. Byte counts alone no longer declare a job running.
- Smoothieware idle playback reports preserve acknowledged selection and explicit completion. An unexplained stop clears stale job progress. V2 elapsed-time reports accept the firmware’s padded percentages.
- Raspberry Pi program imports serialize free-space checks and file publication. Imports interrupted by removal or replacement of the source file leave no staged entry.
- Raspberry Pi screen timers advance using elapsed time in the live app and during scripted waits.
- Raspberry Pi distinguishes firmware verification from USB device identity and displays a saved USB serial mismatch.
- Moving focus to the item reorder controls preserves the picked entry. The shorter action layout keeps Save and Cancel reachable on round displays.
- Raspberry Pi rejects malformed controller network origins and ports before opening a connection.
- Raspberry Pi clears the displayed controller verification and stale telemetry together when the link drops.
- Raspberry Pi program intake rejects invalid text encoding. Import and library scanning refuse symlinks in place of the program directory, and the list skips filenames with control characters.
- Raspberry Pi waits progressively longer between repeated controller firmware verification failures, up to 15 seconds.
- Retired plugin scopes are now unloaded when the navigation stack returns to the depth the plugin started at, and pruned before the retention check, so repeatedly opening and leaving a plugin no longer exhausts the plugin records (100 load/retire cycles verified on the round panel).

- Raspberry Pi emulator downloads report missing files before decompression and leave the existing cache usable when a download fails.
- Browser package re-import preserves saved screen edits and reports a conflict before replacing an incompatible edited screen.
- Compiled screen-edit previews reject packs built for a different display size or shape.
- Parametric screen icons announce the selected axis, coordinate system, tool, or other target to assistive technology.
- The printer demo's Raspberry Pi Settings links display icons for Ethernet and login.
- Cold screen loads avoid parsing YAML twice when the compact definition fits the cache budget. A screen that exceeds that budget still loads through normal source validation.
- Settings > Choose interface on the Linux host now switches to the chosen interface right away and remembers it (the switch was applied only in the live loop, after the touch event).

- Raspberry Pi images start only the selected fullscreen service and preserve the permissions required by the networking helper.

- The design qualification no longer relies on timeouts around Home/Back transitions (it waits on the runtime surface's lifecycle and pending state), and its draft-edit check turns the simulated control scheme off first, because with a control scheme active Enter opens the on-screen entry editor instead of committing in place.
- Reloading the web app no longer starts the remembered interface by itself: the stored interface is offered under Setup ("Select stored interface") and starts only when chosen. The desktop app still reopens its interface.
- The design qualification waits for the committed screen (exposed as `data-screen-instance`, `data-lifecycle` and `data-pending` on the display surface) instead of a fixed delay after Home and Back. Fixed type errors in the web test and tools typechecks.
- The debug console treated `reboot rescue` and `reboot download` as file-shell commands, which broke `rescue_client.py supervise`.
- MTP uploads whose size plus 12-byte header exactly fill the 4096-byte USB buffer (for example 4,084 bytes) no longer lose data.

## Archived 2026-12-05

### Fixed

- Job and running screens keep the completion status, guidance and first action visible together on short displays.
- Job monitors lead with connection recovery when job state is unknown and show an empty selection only after the controller reports idle.
- Job monitors show refresh progress and let operators retry a failed observation read without queuing duplicate requests. Opening Recovery guidance preserves the outstanding refresh and its eventual result when returning.

- Machine preparation and inspection guides explain a failed controller profile read and link directly to Machine configuration to retry it.

- Machine inspection guides keep prerequisites and concrete instructions together on short displays. When a guide is unavailable, the recovery reason and Available tools link fit in the initial view.
- Inspection guides, Workspace guide, Machine health and Output Reference keep their headings and fixed Back and Stop actions readable on compact round panels.
- The About screen keeps Back reachable on small round panels, including when opened from Care log.
- Compact round Workspace guide puts Preparation library first, and disconnected Machine health keeps Connection near the top. Output Reference distinguishes mapping discovery and connection problems from a controller that reports no mappings.

- Universal preparation menus explain why operation choices are unavailable and link to Connection or Available tools. They show operation choices once the current controller profile is ready.

- Machine preparation screens start with the checklist. On short displays, unavailable screens explain why and keep Available tools in view.

- The bundled machine dashboards keep primary actions in view on horizontal long-bar displays. Narrow machine dashboards state the connection condition clearly, and Prusa’s More button fits on the vertical long bar.

- Marlin and Smoothieware GLCD Home screens put the connection state first, clear old file and progress readings when the link drops, and keep Main menu and Tune readable on both long-bar orientations.

- Compact printer demo guides show the essential filament instructions beside the simulation action and keep all nine example bed-mesh readings visible. Display settings explains the zero timeout value next to its editor.

- The printer demo keeps homing and bed-corner actions, motion and temperature editors, and the Live Z direction cue visible on short displays. The file browser title fits round displays, and the fan screen uses one readout for its local setting.

- Wi-Fi distinguishes reported radio status from the action to turn Wi-Fi on or off. Narrow screens give the status room and show signal strength in the network details.

- The printer demo keeps the next job action visible on compact displays. Start confirmation names the selected file, and the running view shows Pause beside the job progress in the initial view.

- The printer demo labels the nozzle and bed preheat targets, keeps the first preset visible on compact screens, and restores the Prepare or Filament selection when returning.

- Special presses help shows an explicit empty state when no bindings are available, without reserving space for an empty list.

- Machine status puts alarm information first so it is visible when the panel opens on a compact display.

- On small round displays, Machine SD and Work offsets keep Back and Stop readable and retain the full label for choosing a coordinate system.

- Directional hints preserve room for button captions when reserving a separate hint gutter would clip the label.

- Tool choice and detail report request delivery and suppress repeat submissions while a tool change is pending. Tool detail shows the tool identifier only while the controller reading is current.
- Job and process monitors identify completion as unconfirmed when the controller is offline or has supplied no current observation.
- Completed jobs show the reported file separately from running controls and state when the controller supplied no filename.
- Process monitor headings use the compact title style to fit round panels.
- Prepare on Universal interfaces offers Tool selection when the controller supports tool changes, including machines without a spindle.

- Refreshing the firmware web console file tree preserves selections and the active folder when they still exist, reapplies the filter, and updates the download count. Keyboard actions ignore rows hidden by the filter.

- The printer demo places the rear-left and rear-right bed-leveling controls on their corresponding sides across the wide layouts.

- Software Stop shows whether the latest request was sent, acknowledged or uncertain while keeping the reported machine state visible.

- Active Job places Pause and Resume side by side so the available action fits above the scroll edge on small displays.
- Active Job and process monitors show the delivery result of the latest Pause or Resume request alongside the reported job state.
- Job guidance puts the next screen link first on compact and round displays. The job workflow menu labels Pause, Resume and Cancellation links as guides.
- Alarm, Machine SD and Network guides put their destination links above the guidance so they are reachable on short and round displays.
- Connection places Refresh, configuration and review actions together beneath the controller status.
- Machine and peripherals explains when configuration reads are unavailable or in progress and puts the Connection link next to the read action.
- Machine status puts Details and Refresh beside the controller state before the measurement list.
- Axis observations includes units for current machine positions and labels unavailable positions and references after a disconnect.
- Individual axis details distinguish displayed, machine and work positions, flag stale readings, and surface Refresh beside the connection status.
- Thermal, cooling, spindle and probe guides put their destination links above the inspection guidance.
- Heater, fan and spindle presets show whether requests are pending, acknowledged, unsent or uncertain.
- Live diagnostics put Refresh or connection guidance first and label stale or unavailable voltage, current and signal readings.
- Jog increment, homing and work-origin guides put the link to their controls above the guidance.
- Reference axes shows homing request delivery separately from the reported axis reference and keeps pending feedback when the operator returns.
- Work-coordinate details show the reported G-code coordinate system and label stale or unavailable observations.
- Work-coordinate selection and origin confirmation show request delivery separately from the reported active coordinate system.

- Machine SD brings controller files, including partial listings, into the initial view on constrained screens and keeps the selected path beside Review.


## [Unreleased] - Archived 2026-12-06

### Fixed

- Preparation, inspection, status and Software Stop screens use clearer headings on 160–240 px round displays. Their Back and Stop labels fit on one line, including in Corner floats. Mill Reference also fits the standard round display.
- The compact round Software Stop screen shows the physical emergency stop guidance without scrolling.
- Back and Stop stay on one line on the compact round Work offsets screen.
- Manual movement uses a compact heading and keeps Back, Move to and Stop on one line on full-size layouts.
- Reference axes keeps the axis status readable beside each Home action and fits the Refresh footer label on one line in full-size layouts.
- Axis observation headings use a compact title so the axis and full task name fit on round layouts.
- Unavailable Jog screens use the compact title style on full-size layouts.
- Fine and Travel positioning directs operators to Jog A for degree-based movement when the A axis reports an angular position.
- Unavailable Jog screens identify the requested axis and offer Connection or Manual movement according to controller status.
- Reference axes shows the travel-clearance reminder before the homing controls.
- The Chuck and stock guide fits its heading and footer labels on 160–240 px round displays.
- The Turning reference and Turning datum guides fit their headings on 160–240 px round displays.
- Turning reference explains why the guide is unavailable and links to Machine configuration after a profile read failure.
- Unavailable screens distinguish a fixed interface restriction from a missing, loading, failed or unsupported controller profile. Heater presets, output setpoints and override controls explain the restriction for the selected control. On 160–240 pixel round displays, these screens keep the heading, reason, and Tools or Controller action readable, with Back and Stop visible.
- Fine and Travel positioning and axis observations identify the requested axis and link to Connection or Machine status when its reading is unavailable.
- The Tools, Controller and G54 zero confirmation headings fit on small round panels.
- Machine status waits for a current controller status report before displaying axis positions.
- Tool selection and details show an explicit unavailable reading when the controller omits the current tool.
- Work offsets labels an unavailable active system when the controller omits it.
- Work coordinate details show the reported active system before coordinate selection and zeroing review. They label the reading as unavailable when the controller omits it.

- Artwork review and Drawing review point to Review job for confirmation of the controller-selected file. Job review displays the reported filename when opened without a locally reviewed selection. It directs operators to Machine SD to choose the file before starting.

- The Lathe interface exposes configured Y controls and readouts when the controller reports an additional machine role that uses Y.

- On short round displays, Machine SD shows the selected controller path above Review without a separate card heading.

- Machine SD keeps Back and Stop on one line on the smallest round Corner floats layout.

- Machine SD gives the selected filename more room on compact round displays, including Safe square mode.

- Moving focus to Review on compact round Machine SD screens brings the selected filename into view when both fit.

- Short round displays show the active work coordinate system in full on Work offsets.

- Firmware web console uploads ask before replacing an existing file and stop when the destination cannot be checked.

- Firmware web console uploads report how many files were verified and identify a failed transfer without counting skipped files as uploaded.

- Firmware web console file transfers expose their final results to screen readers without announcing every progress update.
- Firmware Web Console transfer cards identify completed, incomplete, failed and cancelled operations in their headings.
- Firmware web console hides the progress bar on failed, partial and cancelled file transfers so the result is clear.

- Firmware web console history restores unfinished command text after browsing back to the prompt, canceling reverse search, or accepting a search with no match.

- Screenshot copy failures in the firmware web console explain when clipboard access is unavailable and direct operators to download the PNG.

- The firmware web console refreshes the running firmware version and confirmation status after a restart, including brief restarts that do not trigger the offline banner.

- The firmware recovery reading hint no longer overlaps the title on short landscape panels.

- Firmware content operations report write-protected storage explicitly.

- Jog screens keep input focus when switching between signed steps and exact distance entry.

- Tool selection shows all four choices on short rectangular displays, and Tool details shows the controller-reported tool before the request control.

- Compact Tool details keeps the reported tool visible during scrolling and shows when the reading becomes unavailable after a disconnect.

- Fine and Travel positioning show the reported position before the movement controls and explain when moves are unavailable.
- Positioning and axis observation menus show axes that use controller-configured identifiers.
- Fine and Travel positioning menus explain why axes are missing while the controller connects or when it reports no axes.
- Maintenance record screens explain what to enter in the machine maintenance log.

- Review job puts Choose file first when a connected controller has no file selected and shows the missing-file status beside it on short, wide displays.

- The printer demo’s XY jog wheel stays fully visible on large desktop displays and centers the step labels over their touch regions.

- Back from Move axes in the printer demo restores Prepare and its previous focus.

- Choose operation explains unavailable machine discovery and offers a recovery link in fixed-family interfaces.

- Motion and coordinates, Care and inspection, Observed machine state, Prepare machine and Tune job show more choices on short rectangular displays.

- Machine review guides show their instructions on short rectangular displays, and Machine setup reveals configuration readback and tool selection on first open.

- Job guides show their instructions beside the next action on short rectangular displays, and the Job workflow menu shows more choices before scrolling.

- Interface preferences puts the jog-step choices first and shows the selected step in millimetres.

- Machine setup identifies configuration readback as a destination and explains how to change settings through controller maintenance.

- Absolute move explains missing XY position data and hides the empty map until a position is available.

- The Marlin-inspired and Universal Large About screens use shorter visible headings that fit round displays.

- Holding a gamepad direction repeats focus movement through operator controls.

- A gamepad button held while focus returns to the panel must be released before it can activate a control.

- Browser and desktop plugins get a separate Worker startup window before the guest execution deadline begins.

- The firmware web console requires a single name when creating files or folders and reports storage errors before attempting to create a file.

- Absolute move keeps the work-area map visible beside its position and movement controls on short, wide displays.

- Absolute move labels last-reported coordinates and draws the travel line only when fresh position telemetry confirms motion.

- Job review’s Choose another file action restores the calling list and its focus when opened from file selection.

- Physical controls can scroll long About, Item help and Machine status text before moving focus to the next control.

- Renaming a file or folder in the firmware web console rejects path separators so the action stays in the current folder. Open folders and the current selection follow the new name.

- Nested files in the firmware web console keep their names visible on narrow screens and place their actions on a separate line with larger touch targets.

- The firmware web console reports incomplete file copies and keeps the selected source available for retry.

- The Raspberry Pi desktop shows a retry message when a failed return to Smoothie Control restores the desktop.

- Firmware recovery points to the interface installation guide by title so the instructions wrap at word boundaries on compact panels.

- Short landscape job monitors reserve room for controller state and recovery actions alongside Pause and Resume delivery feedback.

- Returning from the firmware interface catalogue opened during recovery restores the recovery screen without starting another content scan. Show last error prioritizes content and storage failures and directs operators to invalid entry details when appropriate.

- Browser and desktop Connection setup distinguish cancelled serial selection from blocked access and leave the connection form available for retry.
