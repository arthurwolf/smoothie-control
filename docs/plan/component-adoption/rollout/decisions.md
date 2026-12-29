# Component decisions

History: see decisions.archive.md for baseline captures and fixed-panel compilation.

## Printer demo bed mesh

The mesh is an explicitly simulated 3 × 3 rear-to-front grid in demos/3d-printer/source/content.json. Compare dimensions in demos/3d-printer/source/author.py at mesh_inspector. Checked the menu path at all 20 presets. Confirmation still requires all four corner checks. Two-button simulated panels with touch activation passed both three- and four-corner cases in core test 241. History and corner returns still require interaction checks.

- The table keeps signed heights aligned with labeled columns on roomier screens. The round display also needs two adjacent actions. Stacking them clipped Manual leveling in the trial. The short rail retains three lines.
- At 172 × 640 the four-column table clipped hundredths and the nine-row alternative exceeded the 512-node document limit. The definition list exposes all nine readings with explicit positions. Check the narrowest translated label before final acceptance.
- A trial of leveling_heatmap with the same nine heights put the positive label at the blue end although positive cells were red. The legend and readout collided at medium size and the confirmation fell below the fold. A histogram would discard bed locations. Retain the exact numbers.
- The production proposal evidence is separate. See packages/contracts/src/machine.ts, MachineSnapshot and HostObservation, and the shared machine-v1 common probe and leveling screens. Neither of those surfaces receives the demo grid.

## Work system inspection and origin confirmation

The coordinate details and zero-origin confirmations form 74 destinations. See design_system.py for index selection and final_structure.py for the visual contract. The 33 extended detail screens had been comparing a literal route with a missing parameter. The controller now has to report exactly the inspected index before X, Y and Z appear. A neutral tag marks a different or unknown frame. A permission alert stays separate. The active-frame label and value share one row in the confirmation. The compact layouts keep the existing short forms. The wider layouts use less space between controls to avoid clipping the positions when the warning appears. Tests in core test 212 cover simulator request guards, known, inactive and stale readings. Remaining coverage includes combinations of configured axes, themes and input modes.

## Continuous lists and job review

The contract in contracts/components/navigation/pagination.yaml exposes only page changes. Both variants select a numbered slice. The project rule in docs/screen-design-rules.md under Lists scroll continuously applies to every operator list, including generated choices, local storage and gesture settings. The 12 destinations with list primitives are indexed separately in pagination.jsonl. Other layouts may have repeated rows or conditional choices. These have the same continuous traversal requirement. Distinct operations such as confirmation and preparation have their own targets and return context. A numeric slice cannot replace that navigation. Recovery owns Retry and an optional last job. The capability placeholder offers Discovery and Available tools. Neither represents a collection with a page number.

The membership record includes every source digest, layout count and list occurrence count. Recheck if the contract, screen policy, runtime or affected source changes. The individual image proposals for job review, dashboard shortcuts and live monitoring are in proposals.csv. A stepped workflow can still use a position indicator or a named sequence when backed by actual progress.

## Job timing

The original proposals supplied a finish timestamp absent from MachineJob. A trial confined to the two durations in printer/job at 800 × 480 kept the permission warning but moved Print monitor from y = 371.5 to 413.8 in a viewport whose footer begins at y = 432. The 48-pixel control no longer fit. The same trial on run-printer did not affect the visible running panel. Compare its active layer and temperature rows separately.

The dedicated Job timing page has a taller row on wide rectangles. It can show remaining hours directly instead of requiring a minutes conversion. Both packages/machine/src/telemetry_store.ts and native/machine/src/telemetry_store.cpp supply seconds with the unit second. The component falls back to the snapshot when an input is null, so the entire component is conditional. Only a running job with both durations known, nonnegative and in seconds qualifies. Otherwise the independent cards retain stale and missing indicators. This affects the shared screen with nine callers and Universal Large. Universal Small has no such wide row.

## Baseline and audit

The baseline index links one simulated idle view per authored destination to the original source, route, frame and image digests. All 528 decoded at the requested dimensions and had nonuniform pixels. There were 374 different image digests. This initial scan cannot prove interaction or equivalence across callers. The source index from facts.py covered 3,364 layouts. Runtime recovery and capability views require separate simulation.

Run `python3 -B docs/plan/component-adoption/audit.py` from the repository root. The current checker reconciles source membership, registered kinds, pair keys, proposal keys and image evidence. Tests remove a pair, repeat a comparison, break an image reference and falsify a source digest in memory. All four were detected. Detailed matrix, decision and test evidence checks are still under development. The checker must continue to fail until those records are complete.

## Interface selection and storage

Alerts bind their root visibility to dismissal. See contracts/components/display/alert.yaml and native/core/src/layout.cpp. A separate visible_when loses precedence. A first trial showed Switch failed without any error. The author now supplies bindings.visible, which the shared expander combines with dismissal. Applied the same correction to every conditional coordinate alert. Compared the generated syntax trees after normalizing only the location of that guard. The two device destinations are generated by examples/shared-screens/author.py. Screen storage keeps its disabled action so users can identify the unavailable function. The empty chooser hides its notice while a selection loads.

Run core integration tests 204 and 212 with the shared device library and family packages present. The test for each of the 33 extended detail routes changes permission in both directions. The three published locked-coordinate examples retained the same pixels. Runtime behavior and privileged host operations were simulated.

## Credential fields

Review inputs.jsonl by destination and layout. Each field lists its identity, input class and declared limit. Effects list settings writes, local state changes and machine intents. The file captures the screen versions at the time of this decision. Regenerate with `python3 -B docs/plan/component-adoption/inputs.py` from the repository root and check for drift before reusing a decision.

The actual credential entry points are Wi-Fi in the shared device library, the printer demo and the manual example, plus Raspberry Pi login. All four declare password character entry with a limit of 63. The password_input definition sets an absolute maximum of 16. The pin_input definition accepts only digits and at most eight. Neither preserves the accepted alphabet and length. Wi-Fi setup must accept a valid key longer than 16 characters. The Linux login path submits a new password to the host. A panel-only PIN cannot perform either operation.

Check the remaining destinations against the same host contracts. Browser settings in packages/browser-platform/src/composition/host_preview.ts and firmware/components/sc_platform/system/settings_store.cpp store wifi.password. Native Linux dispatch in native/host-linux/src/sd_host.cpp handles pi_login.password. Network connection and Forget use the existing settings or clear them. Network discovery takes no password. MachineIntent in contracts/types/machine.yaml takes no password or PIN. The console sends a single authored or entered line. A password box would hide its target and truncate the command. The controller profile configures the endpoint, axes, rate and installation identity. Those are reviewable values. No PIN verifier exists in these contracts. The numeric draft example is a 0 to 100 quantity. The generic text example is a visible 40-character label. Neither example is a credential prompt.

The two runtime paths in native/core/src/connection_recovery.hpp either retry a controller connection through existing host configuration or navigate to Discovery and Available tools. Neither receives a credential. The role of the host profile editor is separate from the recovery view. A new local code prompt cannot authorize a controller operation. No input length, request or permission was changed.

## Calendar and clock entry

The date_picker stores a calendar day as a number counted from 2000. The time_picker selects an hour and minute within a day. In contracts/types/machine.yaml job_start carries an optional path. The file selection, pause and recovery requests never reserve a start time. Elapsed and remaining seconds in MachineJob are readings. Converting either into a clock entry would give the operator a control that cannot change the job.

The host setting display.timeout_s is 0 to 3600 seconds in firmware/components/sc_platform/system/settings_store.cpp. Zero disables the timeout. Gesture gap and long press are intervals in milliseconds. The demo duration and move timer measure elapsed intervals. None of these can be edited as a day or clock time without losing precision or changing the meaning of zero. The recovery retry is immediate. The missing-capability view only navigates. See inputs.jsonl for the request, setting, state and field inventory of each layout.

## Color selection

The color_picker commits packed red, green and blue values. OutputMapping in packages/contracts/src/machine.ts describes one scalar with a unit, range and write parameter for each spindle, heater, fan, switch or laser. No channel grouping connects three outputs to a color. Treating a power or speed value as a packed color would change the target quantity. The display brightness setting accepts 5 through 100. Preview brightness represents the same scalar. Interface selection loads a package, including its theme. The settings contract offers no per-token color write. The recovery routes have neither display editing nor output control.

## Operator ratings

The rating control accepts operator-entered scores, including zero to clear one. MachineJobListing reports paths, entry types, selectable flags and optional bytes. The job and program library actions handle selection, review, import, transfer and execution. They supply no quality record or score. The printer demo completion has progress and a filename. Its four corner checks are independent prerequisites with named locations. A star count would lose those identities. The generic numeric example accepts 0 to 100 and is not an ordinal score. No score input fits the recovery actions. Use the actual setting and machine request inventory for each destination, including cases with no writable controls.

## Free text and suggestions

The combobox and autocomplete contracts both require an authored list of up to ten text suggestions and accept at most 120 characters. Their popup copies text on selection and does not filter partially typed values. The controller browser uses live entries keyed by full path. The path limit is 128 and console input permits 127 characters. Endpoints and USB identifiers allow 256. A shorter field would silently exclude valid input. The prefix is a query against the current directory and can include a partial name that has not been listed.

An SSID can be typed or chosen from the actual scan, which changes with location. Do not seed static network names. The three password routes require credential entry without suggestions. Installation IDs identify an actual installation. The axes field accepts any nonempty subset of XYZABC without duplicates, including a single axis, and must reflect the configured machine. A preset can enable an axis it lacks. Favorite and gesture settings use validated destinations and macros from the selected package. The label is personal and the manual component lab explicitly exercises a local text draft.

The strongest fixed choice with typing was the serial baud rate. The actual eight values come from baud_to_speed in native/host-linux/transport/serial_transport.cpp. A combobox trial showed Unknown in the entry and clipped its heading on the 360 px round panel. A second trial placed Rates beside the field and clipped the default on a 172 px portrait panel. Moving Rates to the label row preserves the full-width edit box. An inline listbox lets the operator see the draft while choosing. The toggle controls only visibility. Test 243 selects all eight options and checks typed entry after a resize and a transport change.

## Sample history

Each destination in series.jsonl was checked for numeric arrays, state writes, refresh actions, repeated data and bound item lists. The only numeric vectors define canvas coordinates. The two recovery roots in connection_recovery.hpp select a retry or connection editor. Neither owns samples. No parameter, theme or input supplies a measurement stream to a screen. Recheck these decisions if the host starts retaining history.

The machine snapshot carries the latest measurement and validity per identity. The lists in content_encode.cpp contain mapped devices, tools and file entries. Even file sizes are keyed display strings. Settings hold shortcuts and commands. The gesture and program lists hold selectable entries. The binding functions can split text into strings and reduce lists, but cannot append numeric samples. The hello plugin in sdk/c/test/hello.c counts input events and draws its own scene. No refresh action maintains a numeric buffer.

A temperature graph needs at least two samples from the same heater. A sparkline needs a sequence with a stable scale, even for a single sensor. A line chart can compare multiple traces, but joining instantaneous readings across axes, tools or bed positions suggests a false progression. The demo mesh preserves two spatial coordinates in a table. Jog increments are independent choices. For a timeline the job elapsed and remaining durations give neither transition times nor a sequence of state or tool spans. Review the eight original alternatives in proposals.csv. A new recorder would need to track sampling intervals and reset across controller changes, remapping and stale intervals. Drawing from the latest snapshot cannot recover those events.

## Heater readings

The temperature view reads the mapped sensor under machine.temperatures or the separately reported machine.targets value. Use custom source to avoid substituting the standard hotend when a mapping is absent. Show one decimal only when that preserves the full number. Keep the existing status and age logic for stale, missing and unmapped data. Short and narrow layouts keep compact labels. The heater picker retains the entire row as a navigation action with identity from the repeat item. A temperature view by itself cannot open a device.

The separate narrow layout for fan and switch rows exceeded the 512-node cap. Wrapping the action in the existing row kept the full name and all sixteen slots. Stale output readings now expose the explicit Off command and suppress toggling. The controller permission and selected device still gate the request.

## Score display

The read-only stars in contracts/components/display/rating_display.yaml clamp values to a bounded score. MachineJob, MachineSnapshot and MachineJobListing in packages/contracts/src/machine.ts expose completion, measured quantities and file metadata. None reports a review score. Signal strength has a physical unit, file completion has a denominator, and four successful corner checks identify locations. Converting any to a star grade would introduce a scoring rule without a source. The demo and manual examples have no score producer among the state writes recorded per destination in series.jsonl. Neither recovery route has a rated entity. See the Jobs and Review job comparisons in proposals.csv.

## Interval selection

The two handles in contracts/components/input/range_slider.yaml require a pair of writable endpoints with a common scale and ordered values. For each layout inputs.jsonl records the numeric fields and request or setting destinations. Output, override, jog, offsets and timeouts take scalar values. A slider beside an exact editor writes the same draft twice. Temperature and target are observed and requested values. Configured travel limits constrain movement and cannot be changed through the motion controls. X and Y can be in either order. The demo motion and extrusion fields even use different units within each pair. The gesture gap and long press are separate recognizer settings, and the brightness cycle is an ordered sequence of presets. No file request selects a preview interval. Recovery exposes no writable bounds. See both live heater proposals.

## Tag entry

The six slots in contracts/components/input/tag_input.yaml drop duplicates and join the retained labels with commas. The file query accepts one prefix. Favorites and gestures bind a single path or macro identifier. A comma in a path, command, credential or network name must survive literally. The controller profile accepts concatenated axis letters such as XYZ. Gesture brightness values are the strongest list candidate. The firmware reads an ordered numeric array with brackets in firmware/main/gesture_settings.cpp and validates the whole action before saving. Joining independent strings would lose the array syntax, type and order after slot reuse. The manual text example has one editable string. Demo selection and runtime recovery supply no editable label collection. See inputs.jsonl for every text field and setting, and proposals.csv for both file proposals.

## Device list states

A blank list gave no way to distinguish a configuration read in progress from zero mapped devices. The empty_state title now follows the actual configuration status. Its visibility is the inverse of the union of the repeat gates, including the independent heater and hotend branches. The 44 records in device-empty.jsonl give each layout selector, row source, gate and message. A structural check reconstructed each predicate from the repeat nodes and compared it with the shipped expression across 186 layouts. Simulation test 247 exercised loading, failed, one, three, sixteen and zero devices on all 44 destinations, with no machine requests. A permanent banner would take space from populated lists. The full theme and input matrix remains a separate check.

## Target coordinates

The last reported position and the editable destination can differ. The two numbers in the editor previously relied on the order of the axes in the position readout. Each field now has a persistent axis label, with mm beside the pair. A keypad trial left too little room to see the map on the round panel. The existing fields retain exact entry and the separate Go action.

The three records in target-coordinates.jsonl cover nine layouts, eleven rendered views and incoming routes from all eleven interface families. The X, Y, mm and Go bounds matched their visible rectangles in every listed view. Simulation test 214 opened and closed the editor with buttons and checked for unintended requests. Changing the session, connection, motion state, job state or move capability disarmed the map before a simulated tap.

## Round process progress

The 32 px ring fits the two-column process monitor with the numerical percentage beside it. On the three-column printer job page the same ring left just 30.48 px for the caption at 360 px. Keep the linear indicator there. The portrait bar also needs the full tile width for the number.

The simulator replayed a running job at 32 percent for 18 callers on 320 and 360 px round panels. All 36 pairs retained their ordered actions and enabled states. The 12 distinct final images were inspected at native size. The print monitor pairs Adjust flow with Pause to keep Cancel fully visible. At 320 px the Recovery guide starts at the lower scroll edge. The file round-progress.jsonl records visible Cancel height in pixels and the image hashes by caller. The laser observation caption still truncates at 320 px.

## Laser power

The native and browser telemetry stores report laser power in percent from 0 to 100. The simulator sent 37.25 percent power during a job at 32 percent completion. The indicator has no alarm threshold. The exact reading stays in its own text field, including zero. Invalid samples suppress the indicator and stale samples show Stale.

On the 172 px portrait panel a 32 px dial cut the reading to “37…”. A meter under the number left all digits visible. The same meter fits the other open-height layouts of Laser, Universal and Universal Small. Short landscape variants retain the number and unit alone. Universal Large has room beside the number for a dial, which keeps the tile the height of its neighbours and distinguishes power from the progress bar above. The meter trial added a row and pushed the next observations down.

The 63 matched renders in laser-level.jsonl record clipping separately from the presence of the reading. On the 320 px circle the Power caption fits but the operator still needs to scroll to see the full reading. The six shortest views with partially visible Adjust laser scale and eleven with partially visible Recovery guide remain under review.

## Heater targets

The configured device identifier selects both the measured temperature and the target. Each card repeats as a unit, preserving the original index for the preset link. A nested key-value component exceeded the 512-node limit. The lighter text row fits all sixteen slots. On short panels the extra row pushed the second heater below the scroll edge, so those layouts retain the direct links.

The heater-cards.jsonl records cover 200 caller and preset combinations across eleven families. Of these, 108 showed two targets, 72 showed one and 20 used short layouts. Both sides retained the same button identifiers and availability. None of the 200 final frames showed a partially clipped button. The fixture used 24 °C measured and 210 °C requested for the hotend, 22 °C measured and 0 °C requested for the bed.

## Card readiness

The host observation contract accepts a boolean for card presence. It has no mount result, capacity, busy flag or readiness report. Native content encoding preserves the difference between absent, present and unknown. The sd_status default maps presence to Ready. At 360 × 360 and 800 × 480 the proposed indicator read Ready after the simulator supplied presence alone. That overstates what the host knows.

The three diagnostics destinations show host slot presence directly. The interface chooser and Screen storage use settings.storage_recheck_available, which firmware/main/host_services.cpp derives from the screen pack service. Recheck hashes screen sources. The mounted program picker reports listings and import requests for multiple kinds of media. Neither service identifies an operational SD card. A controller file listing cannot certify the host slot either. The two runtime recovery factories know about connection or capability failure. None of these input paths supplies the missing readiness state. Reopen for a host that reports mount or device status separately.

## Supply thresholds

In native/machine/src/host_observation.cpp the supply accepts only state, voltage and current. The numeric range is a validation bound. It gives no nominal rail or warning threshold. The power_status expansion uses the success colour for every nonnegative voltage with its default thresholds. The simulated supply was off at 0 V and 0 A. Both sizes showed a green lamp. Setting guessed thresholds would classify different supplies by the wrong standard.

Three power destinations and three diagnostics destinations read voltage. The power pages also read state and current. Keep independent validity, unit and state checks. Laser power is a percentage of a different quantity. Other screens share the same missing rail limits, including command routes that can change outputs. None gains a valid supply health indicator by moving it to a different task. Reopen if nominal limits become part of a verified machine profile.

For both reviews, observations.jsonl indexes each source, layout, host reference and machine intent. The common contract checks and the four controlled comparisons are in host-indicator-trials.json. The reference index supports discovery. The decisions follow from the host data contract and the actual lamp and label behaviour.

## Door observations

The host reports open, closed or unknown. An amber lamp appears beside the open reading, a dark lamp accompanies closed, and an unknown or absent observation has no lamp. The word remains visible independently of colour. These readings report the switch and cannot establish machine safety. No command gate depends on the lamp. The three Live inputs destinations retain their previous appearance and source bytes.

The 525 pairs in door-states.jsonl compare the immediately preceding sources with the indicator change, with each caller and preset recorded. In 495 the full lamp fit. In 22 it was offscreen, four clipped it and four omitted the whole reading. All button identities and enabled states matched. The gallery separately uses the rollout baseline. Two captures of the final 360 px laser monitor had identical frame nodes with minor paint variation in 30 pixels. The gallery uses the capture paired with the original source.

## Playback adjustment

The first toolbar trial cut off Adjust laser scale at 320 pixels. Giving it 1.5 times the width of Pause kept the full caption and exposed door and power together. On the 172-pixel portrait bar even the paired label was truncated, so the adjustment retains its own line. At 256 × 144 the toolbar minimum cut into the state and percentage. A plain row preserves their space. On the 640 × 172 bar it also exposes Cancel. The command order remains Pause or Resume, adjustment, Cancel, Recovery guide.

The 378 playback comparisons use the preceding generated sources as controls. The 12 round printer cases include the corrected gap. The latest power, progress and door records use fresh captures for all 156 affected views. The door count is now 500 visible, 20 below the viewport, one clipped and four missing. The six round printers reveal the full Recovery guide when focus advances from Cancel. Other partial views still need scroll checks.

## Home door placement

Universal Small showed the complete door observation in every tested Home preset and on the 320-pixel circle. The micro layout retains the task grid. Wider laser-only layouts trade the Machine state heading for the door observation so a long state keeps its original width. Test 206 checks open, closed, unknown and a switch to a printer profile. The updated 63 Home comparisons use the initial rollout sources. Across the 525 door records, 511 lamps are visible and 14 need scrolling.

## Settings group visibility

The first grouped Settings trial used two section components. Each introduced a visibility binding even without a collapse control, so the browser could no longer recognize the interface selector as a permanent destination. Fixed groups inside scroll_area preserve the selector. The 20 matched comparisons in settings-scroll.jsonl cover 700 × 400 and 800 × 480. Test 250 follows physical focus to Diagnostics, resizes and selects it by touch. The permanent sidebar still puts some links on a scroll boundary.

## Wide origin choices

On the 27 extended origin destinations with a full-width task area, a row stack groups the visible zeroing choices. Each button keeps its own visibility, permission and activation rules. A segmented selector would imply a persistent selection. These actions open separate command paths. A second stack pairs the consequence with the reported system. The first trial left Positions at the scroll edge with the lock warning visible. At 700 × 400 and 800 × 480 all 108 locked comparisons now show Positions in full. Every visible axis choice occupies the same row and retains at least 64 px height. The narrow layouts retain their vertical order. The permanent sidebar reduces the room available for the active system and clipped No reading in a separate trial.

## Command review

The three manual consoles have an outgoing line, a draft and a context guard. The host exposes no ordered stream of controller replies. Putting the outgoing line into console_log would label it as output for assistive technology. In a separate rendering trial I omitted quick commands, labelled the box “Command to send” and used the same committed 68-character line in both views. The shared 800 × 480 console left only 12.2 of 64 px of Diagnostics visible. On both round layouts Send lost over 15 px of height. Universal Large retained both buttons but the log introduced a second scrolling area for one line. Keep code for review and leave activation with the guarded button. See console-trials.json for each destination and measurement.

## Controller replies

The console_log contract takes a single text history from the host or the screen. The MachineSnapshot contract exposes measurements, active alarms and job data. It has no console transcript. The layout references and actions in observations.jsonl and the state writes in series.jsonl identify what each destination can display and store. No screen accumulates replies. Alarms identify active conditions, and file history stores paths. Neither establishes the order or content of controller replies. The recovery screens can display connection status before a command channel exists.

Diagnostics and discovery can request specific observations. The query action identifies the requested capability. A quick command in console_log immediately sends a literal console line instead, bypassing that choice of query and relying on separate console authorization. The 15 query destinations have no reply history to justify that change. Revisit these decisions if the host exposes an ordered transcript or the console component supports typed queries.

## Reported duration

The clock in text mode shows the last controller report. Its elapsed mode would count panel time through a pause or delayed report. Keep time_remaining when both durations are usable on a running job with enough height. On the 360 px square, even the smaller countdown clipped Cancel. Use separate readings on the rectangular Job layout from 241 through 399 px high and at least 320 px wide. Universal Small already uses separate readings. On round panels a trial with larger digits reduced the visible height of Cancel, so retain the compact text. Keep the existing shorter layouts on the bars.

Each row in elapsed-clock.jsonl identifies the destination, callers and simulated state. All 40 square-panel cases showed the complete Cancel control. The clock field records the reported digits where the clock component rendered. Its absence can indicate the combined countdown or a different layout. Test 244 checks the zero, stale, negative and wrong-unit cases separately.

## Round Health

Alarms, Link and Files fit together in a toolbar at 320, 360 and 480 pixels. The shared screen keeps Connection as the accessible name. At 320 pixels in Idle, the nine shared callers show only the top 9.83 pixels of All observations. During Hold the alarm count pushes that link below the fold. Keep the continuous list so the longer links retain their full labels. Simulated button focus revealed and opened the last link in Idle for all ten callers at all three sizes.

## Unnamed jobs

When a controller reports a running job without a filename, the elapsed field can read 5999:59. A larger clock alone still left the operator to convert minutes to hours. The combined countdown shows 99:59:59 elapsed and 1:05:09 left. It needs two valid, nonnegative readings in seconds. When the estimate is missing, a text clock enlarges the elapsed report without counting through stale intervals.

On a 320 × 240 panel the combined display displaced the missing filename warning. On the 640 × 172 bar it displaced Pause. Keep separate fields there. Use the small countdown on rectangles at least 320 pixels in both dimensions, including both Universal Large layouts. All 154 pairs in unnamed-jobs.jsonl kept the warning and Pause visible. The 36 comparisons at 319 pixels high were identical. The named job comparisons remain applicable because the change is confined to the mutually exclusive unnamed job branch. The source comparison in named-job-equivalence.jsonl covers all 21 destinations and preserves the original control trees.

## Host card presence

24 December 2026. This revises Card readiness for the three diagnostics destinations. A true presence flag says nothing about a successful mount. The original component trial displayed Ready and the first integration test expected it. All 17 layouts now use a key and value row for Present and reserve sd_status for Unknown and Missing. The previous trial remains in the record. The five-step sequence in card-presence-dec24.json checked 11 callers with 82 route and size combinations. It records scene text even when the row requires scrolling. Physical detection, focus and scroll access are separate checks.

## Probe setting switches

The 42 members of probe-switch-touch.jsonl each bind every switch to a Boolean session field and invert that same field on change. On 41 Extra settings pages the seven independent preferences include Double touch and Progressive search. Bolt circle geometry uses one switch for Clockwise. Keep these controls for immediate changes to the draft. A toolbar toggle would separate each setting from its label, and a select would add an opening step for two choices. This evidence concerns the setting, not execution of a probe routine.

The browser simulator compared the initial thumb to the authored default and the keyboard replay in switches232.json. After keyboard focus revealed each row, a touch down at its centre had to press that row. Touch up had to change just that switch. All switch states were checked after resizing to 480 × 480 and back and after a second tap restored the defaults. This passed for 288 controls at each of four presets (360 round, 800 × 480, 172 × 640 and 640 × 172). The four presets are indexed as 0, 3, 5 and 6. The records identify the exact source, session key, receipt and outcomes for each member. This does not establish touch-only scrolling, persistence across navigation or restart, or physical performance. No probe cycle was authorized.

Follow-up on 24 December. Retain the existing switch on each of the 42 destinations in probe-switch-callers.jsonl. Every control matched the session field and initial value in probe-switch-touch.jsonl. The browser runtime replayed the touch adapter’s press cancellation and scroll events before tapping a revealed target. In 740 of 1,152 control and size combinations the first visit required scrolling. Only the intended setting changed. All selected states survived Back and a second visit from the authored parent. Tapping again restored each original state. The same sequence passed through a synthetic caller in probe-switch-reopen.jsonl. An earlier raw pointer replay failed to scroll in six of eight cases because it omitted the adapter’s scroll translation. These are engine input simulations, not physical gestures or a test of the browser event listener. The caller harness starts at the direct parent. It does not test the entire path from Home or persistence across restarts. These decisions apply to the existing session switches only.

## Probe setup footer

On 25 December the 41 forms in probe-footer.jsonl moved Review out of the scrolling fields. Back and Review now split the existing 48 px strip. Raising the strip to 52 px in the first trial hid more of the value on the 256 × 144 panel. The final version preserves the visible area of every field and the number of preview drawing operations across eight presets. The smallest view still shows only part of a value at the scroll boundary. The original form guard matches the document requirement. The button identities and navigation targets remain unchanged.

The browser simulation requested the review page on all 328 taps (receipt 87a40dcee4654be6acecaaa0815e8a2b). The pre-edit documents are in probe-footer-baseline.jsonl.gz. The inventory recorded 41 direct uses in operator screens (receipt 9d0c878009b14113b2fea61c841f8381). Full keyboard, theme and unavailable-state coverage remains open.

For the switch decisions above, probe-switch-footer.jsonl supersedes probe-switch-callers.jsonl. Reopening Extra settings from the 41 changed parents preserved each of seven switches at four sizes (1,148 checks, receipt 6ecc450b957b4e9381d69f7d85931980). The four checks for the unchanged inspection route retain their original receipt. These checks cover one simulated session only.

## Fan presets on short printer demo panels

On 25 December the grouped buttons alone still took a swipe to reach on the 256 × 144 panel. Moving the simulation warning onto the title line made both actions fully visible without shrinking their height. The group has no selection highlight because a slider value between 0 and 100 matches neither endpoint. It writes the same numeric session values as the original buttons. The two simulated touch sequences in fan-presets-dec25.json used no scrolling. The taller layouts retain their original controls pending separate review.

## Override draft readouts

The six destinations in override-drafts-dec25.jsonl use a key and value pair in 42 layouts. A percentage such as 93% can be a valid draft without matching a preset. The expression still reads the requested feed, flow or speed field. The line says Choose a preset when that draft is unset. Preset buttons keep the accessible current label. The joined button group contract gives every item its static text as the accessible name, so its visual highlight alone would lose that distinction.

A first stacked version clipped Review draft in 57 available cases on the 240 px circle. Reducing the vertical padding to 4 px and the gap to 4 px fixed all 57. The replay repeated the small round variant at diameters 240, 280 and 319 px. Other size variants were unchanged by this correction. The ledger distinguishes the source tested from the final source where only the unused round variant changed.

On 25 December the simulator compared 918 cases across 11 interfaces. In 588 of them a touch on 50% changed the displayed draft to 50%. The 330 unavailable cases had identical node lists before and after. Separately, 170 comparisons with the original inventory exercised direct focus and button activation on the revised screens. The runtime produced no external request on activation. These tests use a synthetic caller with route parameters and a simulated machine. They do not prove physical input, focus traversal or a return through every caller. Additional preset numbers use the comparison index 20 for a 240 px circle, 21 for 480 × 200, 22 for 600 × 180, 23 for a 280 px circle and 24 for a 319 px circle.

## Percentage controls after the December changes

The seven records in percentage-controls-dec25.jsonl recheck 133 decisions after the fan and override edits. The fan writes one simulated duty percentage. Each preset screen writes a single draft percentage for the chosen parameter. Neither task selects an interval, rating, date, time or color. No field accepts a credential, free text, suggested text or tags. The groups are finite choices on a continuous screen, with no page cursor.

No layout consumes controller replies, supply readings, card status, scores or a history of samples. Universal Large does read job progress and remaining time. Those individual observations do not contain a time series or a clock setting. A filename there does not establish card readiness. The current source hashes, state writes, input definitions and references per layout accompany the component decisions.

## Probe entry panels

Each of the 41 setup forms and 15 geometry forms in probe-panel-dec25.jsonl has a scrolling area beside a drawing. A panel fills that area without adding another title or border. A slider would make exact distances and feed rates harder to enter. The existing number fields keep their bindings and units. A wrapping row puts the label beside the field when both fit. At 800 × 480 this raised the number of fully visible fields across the 56 forms from 226 to 332 out of 372. At 256 × 144 the first field still needs scrolling or focus for a complete view.

The first candidate reduced the visible height of one field on each of Effective radius and Stock envelope. Restoring the top inset and taking two pixels from the bottom kept both titles on one line on the 360-pixel circle. The final candidate lost no visible numeric field height. On 39 other round views the preview width fell from 78.47 to 77.08 pixels. The drawing keeps its aspect ratio and drawing command count. The Angled corner comparison showed the complete drawing. Other drawings still need individual visual inspection.

Simulation covered 372 fields at eight sizes. Run 266 supplies baselines, 269 supplies initial edits, 271 accounts for the Repeatability sample buttons in focus order and 272 replaces both corrected forms. Run 273 checked the Review destination on all 328 setup views. Runs 270 and 274 in probe-switch-panel.jsonl rechecked touch, Back and reopening for the 42 switch pages, including Clockwise on Bolt circle geometry. See probe-panel-receipts-dec25.json for the remote runs. These checks cover simulated input and navigation only.

## Rechecking changed sources on 25 December

The remote inventory (c7252b4fb02942c1be4d237114f89b87) read 650 authored destinations. Of 445 destinations with stale decisions, 353 matched the earlier input, series and observation records in every layout after excluding the file hash and record type. See matching-contracts-dec25.jsonl for each old hash, current hash, extracted facts and the original reasoning section for each of 17 kinds. This comparison checks the required data and action contracts. It cannot certify appearance. The other 90 authored destinations and two runtime factories need separate review.

The only free text in this group is a literal console line, network name or password. A 63-character password exceeds the password component’s limit of 16, and the numeric keypad accepts at most eight digits. The percentage slider and number field edit one scalar, so there is no second range endpoint. Neither those settings nor the remaining switches, step choices and offsets accept dates, times of day, colors, scores or tag lists. The state writes store selections, drafts, context guards and current values. They provide no sample history, ordered replies or review scores. The supply still has no nominal voltage limits. Card status needs a separate review because the diagnostics layouts now distinguish presence from readiness.

## Extra settings and setup spacing

The 41 Extra settings pages use the same seven independent switches and five numeric fields. Readings is a count. Slow feed, spread, target and tolerance have separate ranges and steps. Keep exact entry and the existing focus order. Wrapping rows put each label and unit beside its shaded field when space permits. At 360 × 360 square, three complete fields fit instead of two. At 1024 × 600, all five fit instead of three. The first field still needs scrolling on the two short bars.

On Angled corner, adding Sampling, Positioning, Tolerance and Results headings took four simulated swipes to traverse the switches at 800 × 480. The same fields without headings took three. On the 640 × 172 bar the counts were 14 and 11. This comparison guides the layout choice. It does not establish a verdict on section for other routes.

On 256 × 144 the setup view left only 45 pixels for a 48-pixel Extra settings button after scroll indicators. Reducing the gap above and below the form made room for the full button. The first simulation overshot Progressive search by forcing a minimum swipe of 25 pixels. The corrected test centered the target and required full visibility before touching it. It toggled each switch, returned to setup, reopened the form and restored the original values. Each of the 328 setup views also requested the Review page on a separate tap. See probe-spacing-dec25.jsonl for 4,336 exact edits and probe-switch-spacing.jsonl for 2,296 switch checks. The output file exceeded the remote worker limit during the first numeric run. The rerun used lossless compression.

## File and recovery contracts

The recheck in contracts-dec25.jsonl covers 90 authored destinations with changed input, series or observation records and two runtime factories. It also checks card status for the 353 destinations in matching-contracts-dec25.jsonl. Each record links its applicable kind to the earlier contract comparison. The remote scan c7252b4fb02942c1be4d237114f89b87 supplied the layout evidence. Current source hashes matched for every member.

Controller files, File browser and the two Universal job selectors expose a 120-character prefix and a 128-character path. The current directory and recent paths change with the connection. A ten-item authored list cannot follow that selection. Autocomplete and combobox cap text at 120 characters. Tag entry would split literal commas. The 127-character manual console line has the same length and punctuation problem. It is outgoing text, with no received transcript. The printer demo file selector sets a sample identity, name and duration. It has no writable date, time of day, credential, color or score.

The motion demo edits feed in millimetres per second and acceleration in millimetres per second squared. They cannot share ordered endpoints. The other numeric inputs in the 90 destinations are scalar actuator settings, percentage drafts or offsets. Neither a jog preset nor the state of a fan or switch defines a range. The repeated items identify devices and tools. The bound lists contain file rows. No numeric sample array, accumulated reply stream or operator score is available. The power readings still lack a nominal voltage and warning thresholds. See the Sample history, Supply thresholds, Controller replies and input contract sections for the comparisons.

The recovery factory can show the last file while motion is unknown. Host setup returns before the buttons. Local setup adds Device setup and its failure message. Connecting and closing disable both actions. The capability placeholder links to Discovery and Available tools. Neither factory collects values, exposes a card reading, reports a supply range or owns historical samples. A retry is a connection action, not an incoming command transcript.

None of these 445 destinations reads the host card flag. Mounted programs has a media type, entries, displayed paths and import messages. Its selected medium cannot establish the state of the panel slot. The diagnostics pages that pair a presence value with separate Missing and Unknown states are outside this group.

## List traversal

The 25 December inventory records 13 authored destinations containing list primitives. Probe history now joins the earlier twelve. Its report items occupy one scrollable list. Selecting a run opens its detail and History restores the list. The report count is not a page count. The other lists select files, gesture settings, favorites, contexts or examples. Both pagination variants replace a numbered slice and break continuous traversal. Job review and dashboard proposals in proposals.csv lack a page source.

Each traversal-dec25.jsonl record identifies the list layout indices, variant selectors, repeated data and outgoing links or runtime controls. Lists built from repeated device rows also scroll continuously. Screens without a list use named destinations, commands or direct controls. Numbered page changes cannot preserve those target identities. For the 82 changed probe forms the recorded spacing comparison verifies that only layout and field presentation changed. The two runtime factories expose individual recovery choices.

## 26 December · status labels and motion modes

The [screen comparison log](../../../component-opportunities.html) records the review of 72 unused components requested on 2026-12-26. The printer demo uses a badge for static notices with enough height, except on the mesh screen where expansion exceeded 512 nodes. Motion menus pair the active mode with its step distance. Hardware discovery uses one section with a chip per reported device. Keep the section hidden when no devices are present or the profile is unknown. A ready profile does not mean a job can start.

The [numeric control check](../check_numeric_controls.py) verifies the pairing of sliders and readouts. Machine travel limits and baud rate are string drafts. Keep their precision and review actions intact.

[Desktop confirmation and simulation evidence](desktop-confirmation.md)

## Print complete

[stack](completion-choices.jsonl) | 256 x 144 | Choose another file: 0 px -> 40 px | 20 displays x 2 choices x 2 inputs | Print again -> print-confirm.yaml | Choose another file -> files.yaml

## Filament guide

[stack · 5 layouts · 42 incoming links](filament-members478.jsonl) | [20 displays × Load / Unload × History / Menu × touch / button](filament-choices463.jsonl) | Confirmation fully visible before scrolling · 144/160 → 160/160 | Load at 800 × 480 · 17/60 px → 60/60 px | Unknown · Unload disabled | Loaded / Unloaded · [18 activation checks](../../../proof-matrix/receipts/filament-guide-bda96c68761c.json)
