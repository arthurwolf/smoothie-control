# Six supplementary browser interface families

An isolated headless browser replay used the prior compiled qualification bundle and a synthetic loopback controller. It produced 3,642 settled initial JPEGs across Marlin, Plotter, Prusa, Smoothieware GLCD, Universal Small and Universal Large. The first sweep retained 3,593 frames. A targeted replay waited for runtime operations to complete and recovered all 49 unsettled rows (Marlin 7, Plotter 1, Prusa 12, Smoothieware GLCD 12, Universal Small 6, Universal Large 11). Each JPEG hash and resolved destination matched the capture record and the authored route or alias.

The viewport presets use engine dimensions 256×144 compact, 360×360 round and 1280×720 desktop. Browser preview scaling affects the JPEG dimensions. These are historical initial-state captures from before the shared title and About copy repairs. Simulated controller presence proves the view only. No output, override, movement or other machine action was activated.

The first visual pass covered four compact and round routes per family. The reconciliation below includes all subsequent initial-frame reviews. The recovered round Smoothieware GLCD Flow % frame shows the value, decrement and increment controls, Apply, Back and Stop without clipping in the initial view. The scroll marker remains visible. Applying the value was outside this visual check. The JPEG SHA-256 is `adb9c1aed866dad9fa204a66d5bf658f70224096388a9d18667872e42a76a448`. Alternate-state review is tracked separately.

Byte-identical JPEG matches extend review by 361 additional initial route/geometry rows. Each receiving route links to its inspected frame.

The 3,642 captures reduce to 2,330 exact JPEG identities across families and presets. One review per verified matching image saves 1,312 duplicate image reads. Destinations and dynamic states still use their own inventory rows.

| Family | Routes per preset | Compact unique | Round unique | Desktop unique |
| --- | ---: | ---: | ---: | ---: |
| Marlin | 204 | 163 | 165 | 156 |
| Plotter | 201 | 160 | 162 | 152 |
| Prusa | 203 | 161 | 164 | 155 |
| Smoothieware GLCD | 204 | 163 | 165 | 156 |
| Universal Large | 201 | 198 | 198 | 188 |
| Universal Small | 201 | 198 | 195 | 190 |

The compact and round Home and Machine health screens were also inspected across all six families, with desktop overviews for the same routes. The individual route files hold image hashes and observations. In the historical standard round layout, five families shorten the Machine health heading to “Machine…”. Universal Small fits both words with its compact typography. Connected and Idle fit in these six replayed cases. The Prusa round home also loses “controls” from the Extended controls caption. Check both issues against the rebuilt sources before changing the relevant component.

The compact Cancel selected job, After an interruption, and Set current work origin screens were inspected across the six families from seven exact-distinct 384×216 captures of 256×144 viewports. All three warning texts fit. Thirteen distinct round images likewise retained the warning copy, with older title ellipses and some choices below the continuous scroll edge. The separate Marlin wheel replay exposed the entire [recovery link](../marlin/job-recovery.md).

The compact Job, Alarms and sensors, Connection, and Live machine status screens were inspected in 21 distinct images for 24 family-route entries. The visible labels, readings and guidance fit. The remaining scroll positions and controller error states need separate replays.

The round Prepare, Media setup, Load and align, and Marlin Configuration and Advanced menus add 20 reviewed initial rows from 14 exact-distinct images. The recorded title ellipses and one indicator collision are historical; the current common title and scroll repairs need targeted renders if these consumers lack matched evidence. The media routes were also checked in their unavailable branch.

Machine diagnostics and Care and inspection were reviewed at 256×144 in all six families. Diagnostics shows its first three destinations and an unset SD reading; Care and inspection uses one identical image across all six routes, with readable menu and footer.

The compact console and the three live diagnostic pages add 24 family-route inspections from 15 distinct frames. The historical console copy and disabled send state fit. Observation-only summaries and fixed footer controls are readable; scrolled readings and populated values need separate replays.

The three live diagnostic pages also have reviewed round captures across all six families (18 distinct frames). The observation summaries and first unset readings fit. Current shared title typography still needs matched comparison on these routes, and populated values need a separate fixture.

The desktop corpus added 8 initial 1280×720 route assessments by exact JPEG byte match to directly inspected desktop frames. Each receiving route links to the original visual finding and records the common SHA-256. Alternate states and interactions still require independent evidence.

Four visually inspected desktop unavailable-state frames cover 119 additional initial rows, including 115 byte-identical assessments. All four retain complete guidance, the Available tools link and the fixed footer. The replay evidence is limited to the unavailable branch.

Four further desktop inspections cover 32 initial rows through exact image matches. The representatives are Zero G59, Tool 3, Feed override and Hotend °C. Disabled coordinate and tool requests were readable, and the override presets fit. The Hotend Apply appearance remains a current-replay question. No machine action was invoked.

Four further compact inspections cover 9 initial rows at 256×144. Coordinate and tool request guidance fits. The historical Feed override scroll cue overlaps a partially visible preset label. The Hotend fixture declares an explicit Celsius output mapping and output capability.

The round corpus adds 15 initial 360×360 assessments by exact image match to documented visual inspections. A repeat look at Zero G59, Tool 3, Feed override and Hotend °C confirmed the historical notes. The visible 50% label clears the round scroll cue. The compact screenshot catches the next preset label under the cue because the content boundary falls at a different height.

Six compact frames cover 37 additional initial rows, including 31 byte-identical matches. Homing, Filament preparation, Live Z adjustment and Stop request retain their visible guidance. The clipped Feed and Flow values reproduce the defect covered by the [shared numeric preset repair](../host/numeric-preset-fit.md). No machine action was invoked.

Seven historical desktop images cover 56 additional initial rows, including 49 byte-identical matches. Feed preset wrapping also occurs at 1280×720. The historical Jog A hint covers the end of the first preset label and needs a current replay. The other reviewed axis, coordinate and Hotend preset frames show fully readable visible guidance and controls.

The [rebuilt Jog A comparison](../smoothie-glcd/jog-a.md#rebuilt-browser-comparison) resolves the historical first-preset hint collision on Smoothieware GLCD desktop, compact, and round browser views and on Universal compact.

The [current Feed override replay](../smoothie-glcd/override-overview.md#rebuilt-compact-result) confirms the compact 75% row clips above the cue. One wheel event reveals its full label and leaves the fixed footer in place.

## Initial capture reconciliation

The table counts retained captures whose exact JPEG hash appears in the corresponding route note. A missing hash identifies an evidence link to reconcile or a frame to inspect. A present hash identifies a linked historical artifact. Current builds, interaction and alternate states have separate evidence requirements. The largest gaps are Universal Large and Universal Small at desktop size. Recent desktop inspections include the two Universal families’ alarms, console, movement, and settings surfaces. The historical Universal Large console clips both advisory endings in the sidebar layout.

| Family | Compact linked / captured | Round linked / captured | Desktop linked / captured |
| --- | ---: | ---: | ---: |
| marlin | 204 / 204 | 204 / 204 | 204 / 204 |
| plotter | 201 / 201 | 201 / 201 | 201 / 201 |
| prusa | 203 / 203 | 203 / 203 | 203 / 203 |
| smoothie-glcd | 204 / 204 | 204 / 204 | 204 / 204 |
| universal-large | 201 / 201 | 201 / 201 | 201 / 201 |
| universal-small | 201 / 201 | 201 / 201 | 201 / 201 |

The [current Universal Large console replay](../universal-large/console.md#rebuilt-desktop-reproduction) confirms both advisory endings are still clipped beside the sidebar. The word-wrapped text receives a one-line layout height.

The Universal Large desktop advisory batch reviewed all 13 retained initial frames. Turning cycles, Machine and peripherals, Material / enclosure and Probe and reference each lost an advisory ending in the historical sidebar layout. Their notes link to the rebuilt console reproduction.

Five Universal Small desktop advisory frames show the complete copy. Turning cycles, Machine and peripherals, Machine configuration and Probe and reference supply full-width comparison views for the clipped Universal Large sidebar cases.

Six additional Universal Small desktop inspections cover Machine SD jobs, homing, bed calibration, fan and Hotend presets, and media alignment. The guidance fits in all six. The empty job selection controls need a current state check.

The compact Machine SD jobs batch covers six linked initial captures from Universal Small, Universal Large, Marlin, Prusa, Plotter and Smoothieware GLCD. The incomplete-listing advisory fits, and the historical accent-filled selection button stands out despite the missing listing. The route notes link to the current disabled-state check.

Seven Universal Small desktop guide previews add coverage for alarm review, artwork review, build surface and four maintenance guides. The baseline repeats the title in each guide, with readable guidance and a visible footer. The [shared guide heading repair](../shared/guide-heading-duplication.md) records the current source change.

Seven further Universal Small desktop previews cover chuck, clearance, connection, enclosure, coarse motion, job review and focus setup. Four carry the known duplicated guide title. Job review exposes the expected initial empty selection with further guidance below the scroll cue.

Eight Universal Large desktop previews add About, feed, flow, laser scale, alarm review, artwork review, axis observations and live Z. Their notes link historical copy issues to the shared repairs and flag Apply appearance for a current render-model check.

Exact JPEG reconciliation links 36 additional initial rows to reviewed evidence at the same preset. The per-route links cover the visible fixture state only.

The updated reconciliation verifies 3,642 linked initial captures out of 3,642 across these six families by checking each retained JPEG digest against its family route or canonical shared-route note. The other 0 initial captures still need review links. Alternate states, interaction and other target renderers are tracked separately.

Eight additional desktop frames cover 32 initial rows across the supplementary families by exact JPEG comparison. Reviewed surfaces include the maintenance launcher, four guides, coarse motion, connection and the full-width console.

Nine additional round frames cover 55 initial rows. One capability-unavailable frame accounts for 40 rows across the supplementary families. The remaining notes record the visible scroll boundaries, repeated guide headings and truncated baseline titles.

Twelve additional compact frames cover 47 initial rows by exact JPEG comparison. The A fine baseline clips the units on both signed actions and links to the shared caption repair. The other notes record visible guidance, disabled appearance and scroll boundaries.

Eight additional desktop frames cover 32 coordinate and datum rows by exact JPEG comparison. The G55–G59 labels, unreported active system and simulated work readings fit. Coordinate reference and Datum review repeat their historical headings and link to the shared repair.

Eight additional desktop frames account for 32 initial rows. The More controls baseline shows a duplicate Stop entry and links to the shared cause.

Twelve compact previews add 29 initial rows through exact JPEG matching. These include movement, media setup, preparation, observations and Hotend.

Eight desktop job and motion previews cover 32 initial rows. The notes connect the repeated guide headings, prominent empty selection buttons and overlapping jog hint to their shared repairs.

Nine more round initial frames cover 9 Marlin and Plotter routes. The notes document title truncation, the expected simulated values and the lower scroll boundaries.

Eight desktop observation, configuration and motion frames cover 32 initial rows. The notes preserve the unknown readings and flag the first preset hint overlap and repeated headings.

Eight desktop axis and movement-guide images cover 32 initial rows. Signed increments and axis navigation fit in the desktop layout. The guide note links the repeated body title to the shared repair.

Eight desktop diagnostics and output frames cover 32 initial rows. The notes record the complete axis observation layout and link duplicate historical guide titles and long spindle labels to their shared repairs.

Eight desktop preferences, probe, storage and output frames cover 32 initial rows through exact JPEG matches. The notes flag wrapped preset units, repeated historical guide titles and the synthetic spindle mapping discrepancy.

Fifteen native-size retained compact previews cover 30 initial rows through exact image matching. The notes cover coordinate selection, maintenance and cancellation guidance, output mapping and the historical override scroll cue.

Fifteen additional compact frames cover 30 initial rows. The baseline A-axis captions clip their units. The file and material guides repeat their headings, while the laser navigation and ordinary X and Z captions fit.

Nine round alarm and axis captures add nine initial rows. Differences in text density expose different rows before the scroll edge. The notes link repeated guide titles, ellipses and historical scroll-cue overlap to the shared findings.

Eight additional desktop overviews cover 32 initial rows by exact JPEG match. Spindle mapping and thermal guidance repeat their historical titles. Status readings, the Stop advisory and both tool selection advisories fit in the inspected states.

Eight desktop overviews add 36 shared-route mount rows. Their frame digests and applicable families are recorded in the canonical shared-route notes. Ethernet and Raspberry Pi Login share the unsupported browser state. Program libraries, storage, Wi-Fi, Brightness and contextual actions have separate observations.

Nine round browser frames cover 48 shared-route mounts. The route notes capture clipped historical program library footers, the incomplete Favorites empty-state guidance, and Reorder instructions and actions that need current-renderer reproduction.

Twelve compact browser previews cover 42 shared-route mounts. The notes record the historical library footer problems, cropped utility navigation, and the program, help and context empty states.

Eight desktop utility overviews add 28 shared-route mounts. Initial empty, unavailable and synthetic connected states retain their visible labels and exits. Populated overlay and reorder interaction remain separate.

Eight desktop tool and work-coordinate overviews add 32 initial rows. The simulated unset states, distinct zeroing guidance and named-axis requests fit. The historical inspection title repeats.

Twelve compact utility previews add 13 shared-route mounts. Their notes flag historical exit visibility and selector clipping, and distinguish direct-entry fixtures from populated overlays.

Nine round utility previews cover 21 initial captures. The notes record historical clipping in Machine controls, Wi-Fi and Controller setup, plus the visible Special presses diagram.

Twelve compact observation and editor frames add 24 initial rows. The notes record the split historical override digits, visible draft controls, and readings that require scrolling.

Eight desktop motion and operation overviews cover 24 initial routes. The notes document visible navigation and guidance, plus historical first-layer heading duplication and the prominent empty Job review action.

An exact-digest audit reconciled every retained capture with its family or canonical shared note, including 360 shared mounts. Four further shared utility reviews close the Marlin round initial viewport column at 204 of 204. Alternate and scrolled states retain their own coverage requirements.

Nine further Plotter round utility mounts have reviewed frames, including the controller selector, network scan and historical empty-state clipping.

Eleven further reviews complete the Plotter round initial viewport column at 201 of 201. The observations distinguish historical title truncation, lower scroll boundaries and the initial job and overlay states.

Nine Prusa round entries add evidence for the initial console, job, navigation and shared controller states. The historical title truncation, selector clipping and lower scroll positions are recorded per route.

Seven browser reviews complete the Prusa round initial viewport column at 203 of 203. The remaining evidence concerns other sizes, runtime states and input.

Nine Smoothieware GLCD round reviews cover the heated bed, connection, console, diagnostics, homing, job and shared setup states. The historical selector clipping and truncated headings are recorded.

Five further reviews complete the Smoothieware GLCD round initial viewport column at 204 of 204. The remaining round initial gaps in this corpus are in the Universal families.

Nine Universal Small round operation previews add initial maintenance, connection, console and coordinate coverage. Denser typography keeps several advisories fully visible despite historical heading truncation.

All retained round initial captures now have linked notes for the six families. The final Universal Large batch flagged Favorites and Reorder for current-layout checks and recorded historical footer clipping in the two program selectors.

Seven Universal Large compact device views add 7 evidence links by exact JPEG comparison. The notes record the initial scroll edge, permanent footer visibility and historical program selector caption wrapping.

Sixteen additional Universal Large and Universal Small compact initial views cover guides, coarse motion, the heated bed and G54. Guide observations link to the shared heading repair.

Twelve desktop initial captures add Universal Large heated-bed and maintenance views and Universal Small About, overrides, axis observations and live Z. The historical guide headings link to the shared repair.

Sixteen reviewed JPEGs account for 40 additional initial rows through exact byte equivalence. Compact tool and zeroing views retain their warnings. Desktop preparation, reference, job and adjustments views share evidence across three families.

Sixteen compact and desktop JPEGs add 26 linked initial views, including axis observations, heated-bed mapping, controller setup and home Z offset.

Sixteen compact and desktop JPEGs add 24 linked initial views across maintenance guides, fine motion, A-axis jogging and device utilities.

Sixteen compact and desktop JPEGs add 24 linked initial views across tooling, clearance, status, mounted media, A-axis detail and Hotend setpoint.

Sixteen compact and desktop JPEGs add 24 linked initial views. They cover setup, connection, G54, feed presets, reorder, screen context, storage and tool selection.

Sixteen compact and desktop JPEGs add 20 linked initial views across coordinate selection, zeroing, tool selection, Wi-Fi and About.

Sixteen more initial views cover compact coordinate selection and desktop axis observations, heated bed, tooling and chuck inspection.

Sixteen initial views add compact coordinate selection and desktop connection, setup, control menus and coarse motion.

Sixteen additional initial views cover compact coordinate reference, custom macros and cutting guidance, plus desktop motion and coordinate selection.

Sixteen additional initial views cover datum guidance, machine discovery, drawing completion and desktop work coordinates.

Sixteen additional views cover compact drawing and enclosure guidance and desktop coordinate, macro, cutting and diagnostic screens.

Sixteen additional views cover compact More controls and cooling, plus desktop diagnostics and simulated peripheral discovery.

Sixteen additional views cover compact Cooling review and Favorites utilities, plus desktop drawing workflows. The historical compact Edit favorites fallback needs a current-source check.

Sixteen additional views cover Favorites, feed and fine motion on compact panels and enclosure, More controls, cooling and Edit favorites at desktop size.

Sixteen initial views cover first-layer guidance, filament preparation, feed, flow, fine motion and Edit favorites.

Sixteen additional initial views cover flow, Special presses and gesture setup across compact and desktop layouts.

Sixteen additional initial views cover gesture setup, Hotend mapping, Info, homing and insert inspection.

Sixteen additional initial views cover interface selection, item help, insert inspection and the job cancellation guide.

The [compact Universal Large alias replay](../universal-large/move-x-fine.md#current-compact-alias-replay) verifies X fine through direct graph navigation and the coarse route's Switch to fine link. The historical compact capture keyed as X fine shows X coarse, so it establishes a historical mismatch and the current replay supplies the fine-route visual evidence.


### Current round heading recheck

Current matched-engine Chromium renders at 360×360 with synthetic connected-idle status show the full Machine health heading in Marlin, Plotter, Prusa, Smoothieware GLCD, Universal Large and Universal Small. Five use two lines and Universal Small fits one. The Prusa Home action now reads More controls and both words are visible. Keep these headings in the checked round initial view. All six health renders show Connected · Idle, the empty alarm summary and the first diagnostic destinations. Other interaction and machine-state acceptance remains in the family rows.
