# Shift notes · case register

[Implementation plan](2026-12-20-shift-notes.md) · 335 checks across 125 walks. Case links open the original walk. The second column names the implementation section in the plan. Run these checks on every applicable consumer.

## Morning

Case | Package | Change or test
---|---|---
[M001][shift] | Shell | Refresh then Back at the original coordinates. Title and both exits stay fixed.
[M002][shift] | State | Replace raw diagnostics with request, outcome and a details route.
[M003][shift] | State | Show Checking immediately, last success time and one matching result.
[M004][shift] | Routes | Reserve Home for the dashboard. Use Reference axes at entry and arrival.
[M005][offsets] | Origin | Inspect G55 without changing G54. Use the same ordered grid for activation.
[M006][offsets] | Origin | Label the inspected system, active marker and reason beside each missing axis.
[M007][offsets] | Origin | Switch to G55. Every fast origin link must name it.
[M008][offsets] | Origin | Give Z equal hit area and baseline with X and Y.
[M009][focus] | Origin | Enter focus from Prepare and verify only Z reaches review.
[M010][focus] | Health | Rename Material to Enclosure wherever the page only reports the door.
[M011][focus] | State | Distinguish missing door observation from open and closed.
[M012][focus] | Health | Keep camera and autofocus availability above related actions.
[M013][focus] | Motion | Select Y, alternate Map and Exact and verify Y survives both.
[M014][files] | Routes | Align visible Files links, title and accessible names without changing actions.
[M015][files] | Files | Identify never queried, empty, pending and failed lists separately.
[M016][files] | Files | Make the direct path field recognizable and operable without selecting a row.
[M017][connect] | Setup | First visit shows Connect without retry language.
[M018][connect] | Setup | Change transport. Remove obsolete hints and stale errors.
[M019][connect] | Setup | Name the profile chooser and its empty state.
[M020][print] | Routes | Bypass a single safe preparation choice while preserving Back.
[M021][print] | Home | Verify only the recommended available task has strong fill.
[M022][print] | Home | Keep useful dashboard readings visible even while status is missing.
[M023][recovery] | Routes | Alternate recovery siblings ten times. One Back reaches the parent.
[M024][recovery] | Guard | Compare unknown, Alarm with no messages and verified clear. Never imply clearance from silence.
[M025][recovery] | Health | Display distinct link, identity, configuration and network outcomes.
[M026][recovery] | State | Use Refresh with the scope adjacent to it, including in accessibility names.
[M027][recovery] | Job | Make recovery as reachable as peers when the file is unconfirmed.
[M028][turn] | Routes | Put named tool details one step from preparation.
[M029][turn] | Routes | Bind detail links to their own tool IDs through reordering.
[M030][turn] | Shell | Reveal the next tool completely on focus and show continuous overflow.
[M031][turn] | Shell | Fit a short title in the side rail including the first character.
[M032][turn] | Motion | Name radial X and longitudinal Z before entering an axis editor.
[M033][heat] | Edit | Leave an unsent heater draft. Mark it on the parent and restore it.
[M034][heat] | Edit | Show zero only when known. Distinguish an empty draft from a missing target.
[M035][heat] | Heat | Lead with the actual filament task and separate flow adjustment.
[M036][heat] | Edit | Give temperature input a field boundary and preserve zero as editable.
[M037][heat] | Heat | Remove repeated units without dropping device identity or range.
[M038][heat] | State | Show stale age from that heater’s timestamp.
[M039][flow] | Edit | Compare current and proposed flow in the same unit, including absent current.
[M040][flow] | Guard | Explain why presets and Apply are unavailable on both entry paths.
[M041][flow] | Edit | Enter a value between presets and verify the exact reviewed number.
[M042][convert] | Health | Resolve both detection links to the same read-only action.
[M043][convert] | Health | Show detected equipment before unsupported device detail.
[M044][convert] | Health | Replace boolean dumps with short capability states.
[M045][convert] | Shell | Check the first and last service rows at the scroll boundary.
[M046][step] | Motion | Identify the session preset as a source for an Exact draft only.
[M047][step] | Motion | Change mode twice without growing history or losing axis.
[M048][step] | Motion | Keep a persistent selected-step indicator when focus moves.
[M049][step] | Motion | Expose the distance preference from movement and retain the old service path.
[M050][pen] | Health | Show registration availability on the media task.
[M051][pen] | Health | Preserve pen identity and report unmapped lift without presenting generic tools as pens.
[M052][pen] | Origin | Start at sheet origin and keep the full machine-system picker secondary.
[M053][pen] | Origin | Enlarge fixture codes together and retain suffixes through G59.3.
[M054][revision] | Files | Read three revisions with sizes, using continuous scroll where needed.
[M055][revision] | Files | Select a row without inserting a line above it.
[M056][revision] | Files | Separate list selection from direct path validation and scope both actions.
[M057][revision] | Files | Update the manual-path action on valid edits without a prior row selection.
[M058][revision] | Shell | Reject selection and verify the recovery controls stay inside the viewport.
[M059][ready] | Routes | Distinguish file list, review and active job in navigation and title.
[M060][ready] | Routes | Merge duplicate routes only when arguments, state and return agree.
[M061][ready] | Guard | A selected file alone cannot clear missing checks or enable Start.
[M062][ready] | Job | Carry the exact active file or explicit absence into cancellation review.
[M063][ready] | Files | Keep one persistent selection identity and remove duplicate captions.
[M064][ready] | Files | Preserve the compact list’s readable name and review sequence as a control.
[M065][cool] | Edit | Use percent for the fan. Keep raw diagnostics secondary and round-trip both endpoints.
[M066][cool] | Heat | Change filament opens the actual supported manual task and retains the job.
[M067][cool] | Heat | Display nozzle and bed readings together, including one stale channel.
[M068][cool] | Heat | Name a single fan once. Disambiguate multiple mapped fans.
[M069][cool] | Origin | Label what reported Z includes and what remains unknown.
[M070][watch] | Routes | Make operational task links look like tasks, with no procedure-only intermediary.
[M071][watch] | Job | Idle workflow starts at Files and suppresses controls that require playback.
[M072][watch] | Routes | Empty custom commands offer a real setup path or disappear from the menu.
[M073][watch] | Home | Put job progress and timing ahead of Menu and Tune.
[M074][compact] | Heat | Open the matching heater directly from its dashboard reading.
[M075][compact] | Home | Keep the compact target and its reading together through scroll.
[M076][compact] | Edit | Give precise increments usable targets and equivalent spacing.
[M077][large] | Home | Highlight only the current sidebar section, including child pages.
[M078][large] | Heat | Verify the large layout also opens the correct heater directly.
[M079][large] | Shell | Compare rail rectangles on Job, Motion and Settings under the same viewport.
[M080][access] | Input | Detection updates availability without overwriting Auto or an explicit override.
[M081][access] | Input | Auto names detected state. Forced modes retain their own selection.
[M082][access] | Shell | Compare the panel footer with machine settings and the bar rail.
[M083][network] | Setup | Selecting a secured network must issue no connection attempt.
[M084][network] | Setup | Differentiate Connect, Disconnect, Test and Forget and gate by prerequisites.
[M085][network] | Setup | Read security per network after scrolling past the first row.
[M086][network] | Setup | Keep the failure, selected name and useful diagnostic visible together.
[M087][motion] | Input | Toggle reduced motion across supported roots and reopen to verify persistence.
[M088][motion] | Setup | Retain independent settings when gesture assignments are unsupported.
[M089][motion] | Setup | Collapse absent assignments while preserving configured order.
[M090][motion] | Setup | Generate gesture help from the effective assignments once each.
[M091][motion] | Setup | An empty favourites list leads to a reachable builder or names the actual host.
[M092][timeout] | Edit | Clear invalid timeout feedback after correction and when leaving the field.
[M093][timeout] | Edit | Replace the initial zero with 30 and accept a valid leading-zero form.
[M094][timeout] | Routes | Use Display and sound consistently in both menu and heading.
[M095][timeout] | Edit | Use spare width for labelled fields, range and unit.
[M096][active] | Origin | Compare fast origin and full picker after a reported fixture change.
[M097][active] | Origin | Put active system and scope before confirmation from either path.
[M098][active] | Origin | Preserve the detailed missing-coordinate reason as a positive control.
[M099][handover] | Job | Keep verified motion state visible while file identity remains unknown.
[M100][handover] | Health | List what was actually checked, missing evidence and the alarm route.
[M101][pause] | State | Format 59, 60, 308 and 3600 seconds consistently without losing precision.
[M102][pause] | Job | Display accepted request separately from confirmed pause.
[M103][pause] | Home | Promote Job while playing, with progress when known.
[M104][pause] | State | First unresolved query is Checking until its deadline.
[M105][monitor] | Job | Match sidebar and body on an externally started run.
[M106][monitor] | Routes | Repeatedly activate the current sidebar link. Back depth must stay constant.
[M107][monitor] | Origin | Distinguish work, machine, displayed position and endstop evidence.
[M108][compare] | Job | Replay identical permissions and telemetry across families. Pause eligibility must agree.
[M109][compare] | Job | Keep elapsed, estimated remaining and byte quantities readable on the short bar.
[M110][door] | Shell | Check the longest door reading with the actual title and footer in place.
[M111][door] | Job | Compare elapsed and remaining in one glance on wide and narrow roots.
[M112][maintenance] | Health | Put each missing communication prerequisite beside its own check.
[M113][maintenance] | Health | Retain independent firmware and configuration results when only one succeeds.
[M114][maintenance] | Health | Bind every unknown to an explicit subject, including network address.
[M115][inputs] | Health | Bring communication, power, alarms and inputs together under Health.
[M116][inputs] | Health | Replace a bank of missing input marks with supported rows or one absence reason.
[M117][inputs] | Health | Remove link decoration from noninteractive unavailable values.
[M118][inputs] | Routes | Use the same detection name from diagnostics and settings.
[M119][console] | Edit | Separate finishing text entry from sending a console request.
[M120][console] | Health | A failed read-only query on a live link stays in console with retry.
[M121][console] | Health | After console failure verify Back and Reopen console actually work.
[M122][keys] | Input | Replay Down on a grid with simulation disabled and assert the target ID.
[M123][keys] | Input | Back on the first screen preserves a visible focus target.
[M124][keys] | Input | Distinguish focus outline, recommended fill and selection mark.
[M125][change] | Setup | Scroll the active interface into view without making it the default switch command.
[M126][change] | Setup | Show the selected package loading and suppress duplicate launches.
[M127][change] | Routes | Remove tautological descriptions while retaining distinguishing constraints.
[M128][change] | Routes | Use Settings for the same destination. Distinguish machine preparation.
[M129][map] | Motion | Show an available work area or a named reason for its absence.
[M130][map] | Origin | Check active fixture and Z-only scope before any write.
[M131][map] | Motion | Prioritize exact distance and its action over unrelated navigation.
[M132][map] | Edit | Test signed distance, zero replacement and invalid input recovery.
[M133][axis] | Motion | Select Y before opening Exact from the dial and compare direct entry.
[M134][axis] | Motion | Hide an impossible plane and explain a temporarily missing coordinate.
[M135][axis] | Motion | Show selected axis, units and readable step labels on the dial.
[M136][training] | Demo | Return Home while paused and reopen the same file at the same percentage.
[M137][training] | Demo | Browsing an alternate file cannot replace or rename a paused one.
[M138][training] | Demo | Disable repeated midpoint advance and separate practice controls from playback.
[M139][training] | Files | Preserve the clear demonstration order of choosing, reviewing and starting.
[M140][hybrid] | Routes | Preserve the operation chosen on hybrid hardware without implying checks passed.
[M141][hybrid] | Guard | Test missing preflight facts even when a file has been selected.
[M142][hybrid] | Origin | Keep one fixture identity format through review and confirmation.
[M143][hybrid] | Files | Change file must let the new candidate replace the previous review target.
[M144][readonly] | Guard | On a read-only panel disclose the lock before the first attempted command.
[M145][readonly] | Guard | Explain denial locally and retain read-only routes.
[M146][tiny] | Files | Keep the selected file identifiable while Start remains in view.
[M147][tiny] | Shell | Separate tiny file actions from fixed navigation and Stop.
[M148][tiny] | Files | Give the revision-bearing filename priority over secondary metadata.
[M149][probecheck] | Health | Name probe state, reference and position separately.
[M150][probecheck] | State | Show the probe refresh outcome, including no reply.
[M151][probecheck] | Origin | Link from Probe to work origin with the intended axes preserved.
[M152][drafts] | Edit | Compare home Z, heater and fan draft restoration after Back.
[M153][drafts] | Edit | Reserve Apply for the real request and mark intermediate edits Draft.
[M154][portrait] | Origin | Keep measured Z and its limits of interpretation together.
[M155][portrait] | Origin | State when each Z adjustment takes effect at the point of choice.
[M156][portrait] | Origin | Show reported Z and total adjustment separately above the portrait steps.
[M157][phone] | Shell | Remove a timed notice and verify the host and panel do not move.
[M158][phone] | Setup | Disable relaunch during package loading and identify the demo being loaded.
[M159][phone] | Setup | Keep the usable panel in the phone viewport on entry.
[M160][buttons] | Input | In two-button mode show a single focus cue for the next action.
[M161][buttons] | Setup | Switch simulated input without moving the displayed panel.
[M162][buttons] | Input | Use Next and Click consistently in the simulation and shortcut legend.
[M163][presets] | Setup | Mark a fixed demo as independent of preview machine selection.
[M164][presets] | Setup | Distinguish simulated enablement from actual controller detection.
[M165][presets] | Setup | Verify Fit includes all panel edges after toolbar and viewport changes.
[M166][graphwalk] | Setup | Enter must open the graph result highlighted by search.
[M167][graphwalk] | Setup | Suppress unrelated graph edges when isolating a selected destination.
[M168][graphwalk] | Routes | Use the same title for graph, menu and opened screen.
[M169][graphwalk] | Demo | Remove redundant completion exits while keeping one predictable return.
[M170][hostsetup] | Setup | Bring the connection form into view when Setup opens.
[M171][hostsetup] | Setup | Present Connection before package import for first-time operators.
[M172][hostsetup] | Setup | Change transport twice and check every required field and hint.
[M173][hostsetup] | Edit | Give density a named scale and preview. Show volume as a percentage with a mute state.
[M174][shortcuts] | Setup | Choose a favourite by screen name without requiring a filename.
[M175][shortcuts] | Setup | Incomplete favourites stay unsaved and can be undone.
[M176][shortcuts] | Setup | Reopen, inspect and remove a newly created favourite.
[M177][jump] | Shell | Replay the laser Y menu tap after status expiry. Require zero movement requests.
[M178][jump] | Shell | A movement notice must never cover or steal the Stop hit area.
[M179][jump] | Motion | Preserve the Exact slot and show its specific eligibility reason.
[M180][named] | Motion | Compare dial shortcut arguments on all axis-bearing families.
[M181][named] | Routes | Enter the same editor by menu and shortcut. Both restore their actual caller.
[M182][named] | Motion | Keep the numeric field and move action dominant at each size.
[M183][increment] | Motion | Show both increment magnitude and mode on a hundredfold change.
[M184][increment] | Origin | Compare Z readings with equally prominent frame labels.
[M185][increment] | Motion | Use the same Fine and Coarse vocabulary in menu and switch.
[M186][relief] | Job | Identify the running file across handover, including unknown identity.
[M187][relief] | State | Compare formatted time on handover, sidebar and detail.
[M188][relief] | State | Separate pending load from genuinely missing handover data.
[M189][conflict] | Shell | A refusal stays with the attempted selection and never obscures Stop.
[M190][conflict] | Home | When selection is blocked, emphasize the active job instead of Files.
[M191][conflict] | Files | Never repeat a denied selection automatically or copy it to manual input.
[M192][leveling] | Demo | Store individual corner checks, including after a detour.
[M193][leveling] | Demo | Present the front edge at the bottom of the physical diagram.
[M194][leveling] | Demo | Label the mesh orientation through every supported root.
[M195][leveling] | Demo | Zero to three unique checks cannot finish leveling.

## Afternoon

Case | Package | Change or test
---|---|---
[A01][again-mill] | Motion | Keep Y on the handoff from wheel to Exact without a move.
[A02][again-mill] | Motion | Compare useful distance controls with the Home target at the original size.
[A03][again-runjob] | Job | Keep Pause next to the relevant time when playback permits it.
[A04][again-runjob] | Job | Preserve confirmed running state in the rail when the name is missing.
[A05][again-datum] | Origin | Retest the shortcut after changing to a non-default system.
[A06][again-datum] | Origin | Place the last cross-check before the committing action, including on short roots.
[A07][again-read] | Guard | Disable the denied command in advance while allowing inspection.
[A08][again-read] | Files | Reject a row and inspect the next command payload for leaked paths.
[A09][again-read] | Shell | Dismiss a refusal without losing recovery controls.
[A10][again-door] | Health | Align enclosure label and arrival title across each route.
[A11][again-door] | Shell | Reveal the bottom reading as a complete line.
[A12][again-filament] | Heat | Preserve a precise unsupported-filament reason.
[A13][again-filament] | Heat | Keep Flow out of manual filament handling.
[A14][again-turn] | Motion | Preserve turning vocabulary in both compact and wide menus.
[A15][again-stable] | Shell | Repeat the remembered tap after a refresh and compare the emitted target.
[A16][again-stable] | Routes | Differentiate dashboard return and referencing on all axis views.
[A17][again-focus] | Origin | Keep the active fixture and Z-only scope through the entire focus review.
[A18][again-wireless] | Setup | Selecting a secured network prompts for a password without reporting failure.
[A19][again-wireless] | Setup | Return from the network picker to Scan or the intended password field.
[A20][again-temperature] | Edit | Retain measured temperature when editing a proposed target.
[A21][again-temperature] | Shell | Check the final temperature line after metadata removal.
[A22][again-gestures] | Setup | Unsupported gesture assignments consume no blank rows.
[A23][again-file] | Guard | File selection never implies machine readiness.
[A24][again-file] | Origin | Carry the same fixture code through each confirmation step.
[A25][again-file] | Files | Parse the recorded dialect without treating an actual numeric suffix as size.
[A26][again-scope] | Origin | Confirm the laser path still writes only its reviewed axis in simulation.
[A27][again-draft] | Motion | Preserve axis and draft through a round trip.
[A28][again-browse] | Files | Test a locked listing containing filenames ending in numbers.
[A29][again-revision] | Guard | Refresh missing supported checks on review entry and keep manual retry.
[A30][again-preference] | Setup | Persist and restore the changed display preference after a cold launch.
[A31][again-shortcut] | Setup | Provide an actionable route from empty favourites where the host permits.
[A32][again-phonebefore] | Setup | Open connection from a scrolled phone view and focus the form.
[A33][again-phoneafter] | Setup | Keep the now-visible form inside the viewport after validation errors.
[A34][again-shortlabel] | Origin | Keep the full coordinate link readable in compact layouts.
[A35][again-corners] | Demo | Return to the diagram after a single corner and verify the correct mark and count. Offer a reset for a second practice round.
[A36][again-hardware] | Input | While scrolling to Off keep both device and state visible. Pair with D09.
[A37][again-paused] | Demo | Reopen a paused job through Home as the control for D01.
[A38][again-singlebefore] | Routes | With one task measure a direct entry and one Back.
[A39][again-missingtask] | Routes | Removing the wrapper cannot hide the only viable task.
[A40][again-onechoice] | Routes | Retain the single-action shortcut when configuration arrives late.
[A41][again-several] | Routes | Two valid operations must remain separate choices with their own arguments.
[A42][again-keyfocus] | Input | Verify visible focus on first movement and on return after pointer use.
[A43][again-axes] | Routes | Preserve the Reference axes name within the list of individual actions.
[A44][again-sounds] | Routes | Keep sound discoverable in the menu even when the heading shortens.
[A45][again-emptybed] | Demo | Read the example mesh before acceptance without changing any checks.
[A46][again-completebed] | Demo | Four unique checks enable acceptance. A repeat cannot increment the count.
[A47][again-accept] | Demo | Acceptance reports a practice result and leaves hardware untouched.

## Night

Case | Package | Change or test
---|---|---
[N/A1][ux3-mill] | Guard | Activate the existing alarm overlay from Home, in a scrolled list and during input. Verify reason, focus capture and contrast.
[N/A2][ux3-mill] | Guard | Test typed unlock against allowed and locked profiles. No silent grant, automatic reference move or implied restart.
[N/A3][ux3-mill] | Guard | When Alarm arrives with an empty detail array, suppress the all-clear headline in every underlying view.
[N/J3][ux3-mill] | Job | Replace competing Pause and Resume slots with the valid action. Separate cancellation physically and logically.
[N/S1][ux3-mill] | Guard | Drop the link while cutting in simulation. Show last job and uncertainty, retry the same profile and require fresh intent.
[N/J4][ux3-mill] | Job | Put current feed or its precise absence beside the Tune link. Hide unmapped process controls.
[N/J5][ux3-mill] | Shell | Reserve the pending line before Pause. Verify no second tap reaches Cancel as feedback changes.
[N/J6][ux3-mill] | Job | Retain externally reported names for display. Revalidate exact identity on cancellation or refuse with a specific reason.
[N/J7][ux3-mill] | Edit | Add a percent suffix, direct entry and useful presets including 70 where valid. Test a real feed reply and silence.
[N/J8][ux3-mill] | Job | Fold duplicate timing into Job. Keep meaningful transfer counts in optional detail.
[N/C1][ux3-mill] | Motion | Separate the axis group, mode switches and setup procedures without adding an intermediate menu.
[N/C2][ux3-mill] | Motion | Compare consecutive X and Y taps on a shared pad. Gate coordinated movement separately.
[N/C3][ux3-mill] | Motion | Show the live increment and units beside each affected axis, including after a shortcut.
[N/D1][ux3-laser] | State | Replay the synthetic Door token independently of enclosure telemetry. Do not infer a paused job or open lid.
[N/F1][ux3-laser] | Files | Locate entry 170 of 200 by search and continuous scrolling. Test both a full stream and a truncated source.
[N/F2][ux3-laser] | Files | Open from Home, Prepare and Job. One permitted request per stale folder, zero extra requests on fresh return.
[N/F4][ux3-laser] | Files | Complete exact paths from validated known entries. Clear stale suggestions on folder or session change.
[N/L1][ux3-laser] | Health | Separate unsupported camera, autofocus and framing from missing observations. Offer only valid manual focus routes.
[N/L2][ux3-laser] | Files | Compare a complete zero-entry reply, missing card error, partial listing and timeout.
[N/L3][ux3-laser] | Files | Distinguish pending selection from explicit denial and malformed fixture reply. Retry cannot trigger Start.
[N/L4][ux3-laser] | Files | Make the filename a review target. Verify row, icon, keyboard and scroll produce the intended events.
[N/P1][ux3-plotter] | Health | Show a single pen configuration reason, useful coordinates and a valid setup route when available.
[N/P2][ux3-plotter] | Origin | Lead with sheet origin and active work system. Retain the complete secondary chooser.
[N/P3][ux3-plotter] | Shell | Prefer a short horizontal bar title when possible. Keep Stop and its hint clear at both orientations.
[N/U1][ux3-retrofit] | Home | Keep a stable workspace rail. Spend the duplicated tile area on live task information.
[N/U2][ux3-retrofit] | Motion | Compare dial, steps and coordinates on the same snapshot. No synthetic zero, wrong disabled reason or clipped last axis.
[N/U3][ux3-retrofit] | Origin | Group common reference status, retain individual exceptions and label each eye action by axis and destination.
[N/U4][ux3-retrofit] | State | Normalize equivalent missing states. Keep unconfigured and expired distinct.
[N/H1][ux3-retrofit] | Health | Put observed commissioning checks above drill-down links. Never infer a passed test from presence alone.
[N/H2][ux3-retrofit] | Shell | Align typography of equivalent health readings, including fallback text.
[N/R1][ux3-printer] | Shell | Measure Stop badge clearance against the rendered bottom chord and all shortcut states.
[N/R2][ux3-printer] | Home | Apply the same icon-to-label sizing policy on round Home and Prepare.
[N/R4][ux3-printer] | Home | Centre related tile contents and reserve status space. Trace a duplicated Files route before collapsing it.
[N/R3][ux3-printer] | Heat | Compare bed-only, mapped cold nozzle, unknown nozzle and multiple heaters. Skip only a redundant chooser.
[N/T1][ux3-lathe] | Motion | Give X and Z readable priority. Show radius or diameter only if the convention is established.
[N/T2][ux3-lathe] | Motion | Keep turning steps in the editor and procedures in preparation. Omit an unconfigured rotary axis.
[N/T3][ux3-lathe] | Shell | Measure common tile type against actual free space on Home and turning preparation.
[N/W1][ux3-phone] | Setup | Lead with Connect and demo entry on a phone. Keep customization behind an explicit route.
[N/W2][ux3-phone] | Setup | Test missing baud, unsupported serial and a saved profile. Use transport-specific validation and separate permission choices.
[N/W4][ux3-phone] | Setup | Check connection success, failure and dismiss at 390 px. Return to the panel without traversing the entire form.
[N/W5][ux3-phone] | Setup | Use a single volume scale, label density units and prevent selection of unsupported transport.
[N/W3][ux3-phone] | Setup | Wrap or shorten long display and connection labels. Verify the selected value remains identifiable.
[N/M1][ux3-maint] | Health | Group machine service and panel preferences separately. Keep diagnostics and console findable.
[N/M2][ux3-maint] | Routes | Replace abstract All tasks groups with named, filtered task links or an accurate section name.
[N/M3][ux3-maint] | Routes | Use destination icons and align peer rows. Check mirrored directional icons independently.
[N/X1][ux3-prusa] | Routes | Distinguish movement, preparation, job tuning and preferences. Expose a named filament route where supported.
[N/X2][ux3-prusa] | Home | Remove repeated card headings around single links and check the number of immediately usable rows.
[N/G1][ux3-glcd] | Home | Put useful motion or job readings in Watch instead of stretching two unknowns.
[N/G2][ux3-glcd] | Routes | Remove duplicate Watch and Back only when the return is identical. Collapse unused cells.
[N/K1][ux3-keys] | Input | Compare unfocused host, focused panel and active simulated hardware. First accepted movement must reveal its target.
[N/K2][ux3-keys] | State | Replay slow polling on Home. Retain valid positions through refresh and clearly age expired values.
[N/K3][ux3-keys] | Routes | Use Prepare for milling preparation and Settings for preferences. Remove only equivalent Files shortcuts.
[N/V1][ux3-convert] | Health | Offer an explicit compatible interface choice after detection and retain the current package on failure.
[N/V2][ux3-convert] | Health | Place detection near the interface switch and commissioning tools rather than below unrelated preferences.
[N/V3][ux3-convert] | Health | Show detected equipment first. Group negative results as optional detail.
[N/S3][ux3-tiny] | Routes | Align Tasks, preparation and their page titles. Give equivalent links the same role.
[N/S4][ux3-tiny] | Home | Retest 256 × 144 with confirmed heater replies before reserving a compact temperature line.
[N/B1][ux3-marlin] | Home | Use available bar height for the progress and file group before enlarging navigation.
[N/B2][ux3-marlin] | Routes | Balance Main choices and remove the duplicate Info return when Back has that meaning.
[N/B3][ux3-marlin] | Shell | Measure Menu and Stop with hints enabled and disabled on short Marlin roots.
[N/Y1][ux3-desk] | Home | Scale coordinate digits on large panels and cap excessive tile growth.
[N/Y2][ux3-desk] | State | Suppress verified absent A and spindle. Keep mapped devices whose readings are merely late.
[N/H3][ux3-hold] | Job | Interleave Hold and progress in both orders. Show the hold without enabling an unsupported Resume.
[N/H4][ux3-hold] | Job | Retain a confirmed last result and review route. Idle alone cannot prove success.
[N/H5][ux3-hold] | Job | Rename navigation-only recovery to job status or diagnosis. Expose recovery only for an evidenced capability.
[N/O1][ux3-first] | Setup | First desktop visit offers Connect independent of the printer demo, package editor and profile import.
[N/Q1][ux3-focus] | Origin | Name focus height first with active system and Z visible. Preserve scope through review.
[N/Q2][ux3-focus] | Origin | Exercise the actual enclosure route and expose work start separately from focus. Verify both actions and symbols.
[N/I1][ux3-choose] | Setup | Mark the current interface without overwriting its name, list compatible choices first and separate the demo.
[N/I2][ux3-choose] | Shell | Align Tools and coordinates with sibling rows, including after scrolling.
[N/Z1][ux3-wcs] | Origin | Compare fresh Idle, selected, truly busy and stale jobs. Diagnose the actual blocker and keep the active system readable.
[N/E1][ux3-stop] | Guard | Trace navigation and command events separately. Make confirmation unmistakable and test send, refusal, uncertainty and acknowledgment on loopback only.

## Fourth

Case | Package | Change or test
---|---|---
[D01][day1] | Demo | Pause → Back → Back must never show running controls for a paused file.
[D02][day2] | Demo | Attempt Finish from stale history at 0% and 50%. Progress and file stay unchanged until a valid transition.
[D03][day3] | Demo | Show both active targets on square Home. Use No job instead of a readiness claim.
[D04][day4] | Demo | Compare a PLA file with PETG preheat. Show file material and targets in review with a returnable preset detour.
[D05][day5] | Demo | Declining Stop says Stay paused or Keep printing, matches its accessible name and preserves state.
[D06][day6] | Demo | After Cancel, expose Choose another file on square as on landscape. Restore the selected row.
[D07][day7] | Input | Right, Down from Keyboard On must stay in the same column on directional input. Compare linear mode separately.
[D08][day7] | Input | On selecting Off, mark the active choice and place focus on a valid peer.
[D09][day8] | Input | On 256 × 144 keep Keyboard and its effective state visible throughout the choice and after Enter.
[D10][day9] | Input | Show the effective Reduced motion value in the focused row before and after activation. Verify persistence.
[D11][day9] | Setup | Keep the full unavailable reason visible on entry without swallowing the next setting.
[D12][day9] | Input | Escape restores the complete Special presses control above the footer.
[D13][day10] | Demo | Carry paused file and progress through the filament detour. Back returns to the same paused job.
[D14][day10] | Heat | Put current preheat state before Load and Unload without making navigation a heater command.
[D15][day11] | Demo | Separate unknown and empty filament. Do not offer unload completion for an already empty simulation.
[D16][day11] | Routes | Check Previous screen and Back from each filament caller. Merge only equivalent exits.
[D17][day12] | Setup | Fit two network names on the 360 circle with compact security and signal cues, continuous scroll and reachable Rescan.
[D18][day12] | Setup | Label fixture networks as simulated and never label a genuine scan as simulated merely because the demo opened settings.
[D19][day13] | Demo | On the 640 × 172 bar retain Benchy and percentage after Resume → Back.
[D20][day14] | Routes | Reserve the house for the dashboard. Use an axis reference symbol and name for simulated homing.
[D21][day14] | Demo | Record and show the last simulated reference event. Compare against a mere zero position after a move.

[shift]: ../research/shift-notes.html#shift
[offsets]: ../research/shift-notes.html#offsets
[focus]: ../research/shift-notes.html#focus
[files]: ../research/shift-notes.html#files
[connect]: ../research/shift-notes.html#connect
[print]: ../research/shift-notes.html#print
[recovery]: ../research/shift-notes.html#recovery
[turn]: ../research/shift-notes.html#turn
[heat]: ../research/shift-notes.html#heat
[flow]: ../research/shift-notes.html#flow
[convert]: ../research/shift-notes.html#convert
[step]: ../research/shift-notes.html#step
[pen]: ../research/shift-notes.html#pen
[revision]: ../research/shift-notes.html#revision
[ready]: ../research/shift-notes.html#ready
[cool]: ../research/shift-notes.html#cool
[watch]: ../research/shift-notes.html#watch
[compact]: ../research/shift-notes.html#compact
[large]: ../research/shift-notes.html#large
[access]: ../research/shift-notes.html#access
[network]: ../research/shift-notes.html#network
[motion]: ../research/shift-notes.html#motion
[timeout]: ../research/shift-notes.html#timeout
[active]: ../research/shift-notes.html#active
[handover]: ../research/shift-notes.html#handover
[pause]: ../research/shift-notes.html#pause
[monitor]: ../research/shift-notes.html#monitor
[compare]: ../research/shift-notes.html#compare
[door]: ../research/shift-notes.html#door
[maintenance]: ../research/shift-notes.html#maintenance
[inputs]: ../research/shift-notes.html#inputs
[console]: ../research/shift-notes.html#console
[keys]: ../research/shift-notes.html#keys
[change]: ../research/shift-notes.html#change
[map]: ../research/shift-notes.html#map
[axis]: ../research/shift-notes.html#axis
[training]: ../research/shift-notes.html#training
[hybrid]: ../research/shift-notes.html#hybrid
[readonly]: ../research/shift-notes.html#readonly
[tiny]: ../research/shift-notes.html#tiny
[probecheck]: ../research/shift-notes.html#probecheck
[drafts]: ../research/shift-notes.html#drafts
[portrait]: ../research/shift-notes.html#portrait
[phone]: ../research/shift-notes.html#phone
[buttons]: ../research/shift-notes.html#buttons
[presets]: ../research/shift-notes.html#presets
[graphwalk]: ../research/shift-notes.html#graphwalk
[hostsetup]: ../research/shift-notes.html#hostsetup
[shortcuts]: ../research/shift-notes.html#shortcuts
[jump]: ../research/shift-notes.html#jump
[named]: ../research/shift-notes.html#named
[increment]: ../research/shift-notes.html#increment
[relief]: ../research/shift-notes.html#relief
[conflict]: ../research/shift-notes.html#conflict
[leveling]: ../research/shift-notes.html#leveling
[again-mill]: ../research/shift-notes.html#again-mill
[again-runjob]: ../research/shift-notes.html#again-runjob
[again-datum]: ../research/shift-notes.html#again-datum
[again-read]: ../research/shift-notes.html#again-read
[again-door]: ../research/shift-notes.html#again-door
[again-filament]: ../research/shift-notes.html#again-filament
[again-turn]: ../research/shift-notes.html#again-turn
[again-stable]: ../research/shift-notes.html#again-stable
[again-focus]: ../research/shift-notes.html#again-focus
[again-wireless]: ../research/shift-notes.html#again-wireless
[again-temperature]: ../research/shift-notes.html#again-temperature
[again-gestures]: ../research/shift-notes.html#again-gestures
[again-file]: ../research/shift-notes.html#again-file
[again-scope]: ../research/shift-notes.html#again-scope
[again-draft]: ../research/shift-notes.html#again-draft
[again-browse]: ../research/shift-notes.html#again-browse
[again-revision]: ../research/shift-notes.html#again-revision
[again-preference]: ../research/shift-notes.html#again-preference
[again-shortcut]: ../research/shift-notes.html#again-shortcut
[again-phonebefore]: ../research/shift-notes.html#again-phonebefore
[again-phoneafter]: ../research/shift-notes.html#again-phoneafter
[again-shortlabel]: ../research/shift-notes.html#again-shortlabel
[again-corners]: ../research/shift-notes.html#again-corners
[again-hardware]: ../research/shift-notes.html#again-hardware
[again-paused]: ../research/shift-notes.html#again-paused
[again-singlebefore]: ../research/shift-notes.html#again-singlebefore
[again-missingtask]: ../research/shift-notes.html#again-missingtask
[again-onechoice]: ../research/shift-notes.html#again-onechoice
[again-several]: ../research/shift-notes.html#again-several
[again-keyfocus]: ../research/shift-notes.html#again-keyfocus
[again-axes]: ../research/shift-notes.html#again-axes
[again-sounds]: ../research/shift-notes.html#again-sounds
[again-emptybed]: ../research/shift-notes.html#again-emptybed
[again-completebed]: ../research/shift-notes.html#again-completebed
[again-accept]: ../research/shift-notes.html#again-accept
[ux3-mill]: ../research/shift-notes.html#ux3-mill
[ux3-laser]: ../research/shift-notes.html#ux3-laser
[ux3-plotter]: ../research/shift-notes.html#ux3-plotter
[ux3-retrofit]: ../research/shift-notes.html#ux3-retrofit
[ux3-printer]: ../research/shift-notes.html#ux3-printer
[ux3-lathe]: ../research/shift-notes.html#ux3-lathe
[ux3-phone]: ../research/shift-notes.html#ux3-phone
[ux3-maint]: ../research/shift-notes.html#ux3-maint
[ux3-prusa]: ../research/shift-notes.html#ux3-prusa
[ux3-glcd]: ../research/shift-notes.html#ux3-glcd
[ux3-keys]: ../research/shift-notes.html#ux3-keys
[ux3-convert]: ../research/shift-notes.html#ux3-convert
[ux3-tiny]: ../research/shift-notes.html#ux3-tiny
[ux3-marlin]: ../research/shift-notes.html#ux3-marlin
[ux3-desk]: ../research/shift-notes.html#ux3-desk
[ux3-hold]: ../research/shift-notes.html#ux3-hold
[ux3-first]: ../research/shift-notes.html#ux3-first
[ux3-focus]: ../research/shift-notes.html#ux3-focus
[ux3-choose]: ../research/shift-notes.html#ux3-choose
[ux3-wcs]: ../research/shift-notes.html#ux3-wcs
[ux3-stop]: ../research/shift-notes.html#ux3-stop
[day1]: ../research/shift-notes.html#day1
[day2]: ../research/shift-notes.html#day2
[day3]: ../research/shift-notes.html#day3
[day4]: ../research/shift-notes.html#day4
[day5]: ../research/shift-notes.html#day5
[day6]: ../research/shift-notes.html#day6
[day7]: ../research/shift-notes.html#day7
[day8]: ../research/shift-notes.html#day8
[day9]: ../research/shift-notes.html#day9
[day10]: ../research/shift-notes.html#day10
[day11]: ../research/shift-notes.html#day11
[day12]: ../research/shift-notes.html#day12
[day13]: ../research/shift-notes.html#day13
[day14]: ../research/shift-notes.html#day14
