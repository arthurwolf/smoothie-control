# Repairing small machine panels

Read the [operator and input rules](screen-design-rules.md) first. Use this as a lookup table. A symptom earns a trial, never an automatic rewrite. Start with the smallest edit that addresses a visible problem. If the task is already easy and the change merely makes a different picture, keep the original.

## Find the right unit of work

1. Record the route the operator chose and the resolved definition. Include literal alias arguments, controller profile, theme, selected root, input scheme, state and display. A screenshot from the same filename with different arguments can show another task.
2. Trace the visible element through repeats, components and the generator. A repeated button can appear twice from one authored node. Editing an expanded instance will lose the change on regeneration.
3. Reproduce the problem with a connected synthetic machine. Compare its capability list with the arguments. Unknown readings, empty device lists and unsent commands are legitimate states.
4. Sort cases by what must change. A missing label belongs in text filtering, a bad destination symbol in the icon map, and an uneven row in presentation. If all authored bounds are correct but pixels overlap, inspect the painter before changing every screen.
5. Assign one owner per cause. Use the same rule across families only after testing the shortest and longest labels, fewest and most devices and both sides of any size switch.
6. Count aliases, distinct definitions, rendered states, visually reviewed pairs and approved changes separately. A common helper reaching every definition does not imply a visual improvement everywhere.

## Decision and content checks

| Symptom | Trial | Reject the trial if |
|---|---|---|
| Home title says Home | Use the configured machine name | It obscures which machine is connected |
| A heading disappeared with explanatory prose | Preserve the task name through text filtering | A second heading still repeats it |
| Title becomes Unavailable | Keep the task heading and name the missing prerequisite near the control | The operator cannot identify what is unavailable |
| Two links have the same generic symbol | Use the same specific Tabler symbol on the entry and destination | A play or power symbol makes navigation look like execution |
| A text block describes the whole workflow | Move teaching to documentation and keep the immediate consequence | A warning, prerequisite or needed distinction vanishes |
| Passive information looks tappable | Put related readings on one quiet surface | The real entry field no longer stands out |
| Two readings have no frame of reference | Group by axis, coordinate system or selected tool | Repeated labels push the active frame out of view |
| A number is ambiguous | Show the unit right beside it, once | A formatted binding already supplies that unit |
| A missing value looks like zero | Use a short local unknown state | A real measured zero is treated as absent |
| Live value and draft look identical | Label current and requested values separately | An unconfirmed request can look applied |
| Disabled controls fill the window | Show the immediate blocker and the available recovery path | It invents a capability or removes an exit |
| A device list is empty | Recheck filtering after mapping and show the missing function | A hidden row leaves an orphaned status or stale selection |
| An editing action is buried below status | Pair value, unit and editor before secondary diagnostics | The target device or frame becomes ambiguous |
| Repeated destinations differ only by a parameter | Make the parameter visible at selection and arrival | The active selection can change while a request is pending |
| Two primary actions compete | Emphasize the normal next step | A destructive action becomes the default or looks routine |

## Layout checks

| Symptom | Trial | Reject the trial if |
|---|---|---|
| Empty band below a pair of rows | Give peer rows equal growth with a useful minimum | The footer moves or a long list loses scrolling |
| One link expands below fixed peers | Put the siblings on the same sizing policy | A warning or non-interactive value also expands |
| Only the parent grows | Inspect child height, basis, minimum and shrink at each level | The hit box stays small despite a larger surface |
| Row widths follow label length | Give peers equal growth and zero basis, reserve a minimum for each | One label no longer fits or a fixed switch stretches |
| Full-width labels crowd icons | Reserve icon and gap before measuring text | An icon steals the last meaningful word |
| Short labels sit in a corner of tall cells | Center icon and caption together vertically and horizontally | The caption clips or every row is harder to scan |
| Large menu has many tall strips | Try two columns for independent short destinations | A conditional sibling leaves a hole or focus order changes |
| Odd number of destinations | Keep the final item readable and aligned with its role | Extra width suggests false priority |
| Dense list clips the next likely choice | Remove redundant group copy, then try a smaller inter-row gap | No extra useful action fits or groups become indistinguishable |
| Almost full list has a sliver of a row | Reveal it on focus within the list | Footer, header or outer page scrolls instead |
| A single item fills the body | Bound its growth or group it with its live status | It becomes disconnected from the relevant reading |
| Switch and row caption are staggered | Align their centers and grow the whole hit region coherently | A small adjacent Off control moves against a larger neighbor |
| Inputs look like status text | Use the theme field surface and clear selection state | Focus is distinguishable by hue alone |
| Section labels overpower live values | Increase the important value first, then measure the title | Larger text pushes a required control out |
| Several layers of padding consume width | Choose a shared outer inset and a smaller group gap | A border touches the content or adjacent targets merge |
| Grid becomes ragged under translation | Measure the longest label and use a list when needed | An ellipsis hides the part that distinguishes choices |
| Widely separated unit and value | Lay them out as one reading | Minus sign, decimal point or unit can wrap away |
| Blank region inside a chart or canvas | Verify data availability before reclaiming its space | Populated data later collides with controls |
| Small key marks look like paint defects | Compare the effective input scheme and hint owner | A real caption is hidden or the hint points to the wrong action |

## Geometry, input and state checks

- **Round.** Test the actual upper and lower chords. Check both edge targets. A safe central title does not prove a footer fits. Reduce decoration before losing the task name.
- **Short bar.** Measure the first actionable row after reserving the rail. Test both orientations. Inspect the active key prefix and the final character of the shortest label.
- **Wide.** Keep linked readings near their controls. Try parallel groups before stretching a single list. Sidebar progress needs units even when the main area has them.
- **Compact.** Preserve target minimums. Use continuous scrolling and a visible exit. Never use pagination to conceal a failure to fit.
- **Variant boundary.** Test just below, at and above each relevant threshold. Record which root rendered. A default-root edit can disappear entirely on the next display.
- **Touch.** Press the center and edges, then drag from within the row. A scroll must not fire an action. Adjacent small controls need distinct hit regions.
- **Physical controls.** Traverse in both directions. Check initial focus, focus reveal, end of list, selection and return. Distinguish the focused item from the current setting.
- **Conditional data.** Exercise zero, one, several and maximum devices. Remove the selected item while the view is open. Keep a safe exit when nothing remains.
- **Numbers.** Compare zero, unknown, stale, negative, largest supported and long unit forms. Check decimal alignment and the sign before increasing type.
- **Requests.** Compare ready, pending, denied, uncertain, completed and disconnected states. Preserve guards, arguments, delivery semantics and the recovery route.
- **Appearance.** Test light and dark, long translations and mirrored layout. Check pressed, focused, disabled and selected states separately. Avoid hard-coded colors.
- **Return.** Enter through the real link, leave, reopen and resize. Check draft, scroll and selection restoration against the same target. Invalidate context when the controller changes.

## Worked examples from the renders

The numbers below refer to the [independent sample](panel-random-check.html). These are diagnoses and trials. Only a paired render demonstrates what a particular trial did.

| Case | Weak or misleading result | Better outcome and how to get there |
|---|---|---|
| [Fans](panel-random-check.html#s1) | A new symbol still leaves two tiny rows | Grow the whole repeat row. Compare every toggle center and the Off action. Try a full list too. |
| [Heaters](panel-random-check.html#s3) | A generous parent contains two fixed children | Start at the repeated button. Try a taller row with a small consistent gap. Keep the independent heater arguments. |
| [Tune job](panel-random-check.html#s6) | Identical chevrons distinguish nothing | Use the destination fan and switch symbols. Preserve the separate flow and feed actions. |
| [Print](panel-random-check.html#s10) | Bigger type moves Cancel farther below the edge | Keep legible values and examine group spacing. Verify full focus reveal before claiming the cut is fixed. |
| [More controls](panel-random-check.html#s12) | Centering every tile can squeeze long captions | Compare a short tile and Installed peripherals on the narrowest applicable width. Retain the list alignment if that wins. |
| [Settings](panel-random-check.html#s14) | Saving a few pixels can expose only a fragment | Count complete destinations before and after. Keep the larger gap if no useful row is gained. |
| [Info](panel-random-check.html#s17) | Two left-edge labels float in tall cells | Test centered stacked icons. Both destinations must remain distinct without the icons. |
| [Absolute move](panel-random-check.html#s18) | An empty canvas could be mistaken for wasted space | Test a valid position and the unavailable state separately. Keep the canvas and explain a missing position locally. |
| [Configuration](panel-random-check.html#s21) | Reworking a balanced grid just to register a diff | Keep its four labeled destinations. Use it as a control when tuning the fixer. |
| [Cancel job](panel-random-check.html#s22) | Equal styling could suggest equally routine outcomes | Preserve the consequence, disabled state and safe way back. Exclude it from generic menu transformations. |
| [Workspace guide](panel-random-check.html#s24) | A last growing entry looks more important than its peers | Compare the height of all five choices. Share space across the group while preserving order. |
| [Home Z offset](panel-random-check.html#s27) | Improving a sidebar caption can be misreported as fixing the editor | Verify the unit, then assess the editor separately. Count the sidebar fix once per shared implementation. |

## Moving a successful trial to the catalogue

Keep the full guide here. Send the model only the matching trials from [the example bank](research/kilo-screen-fix/examples.json) and synthetic images. Use local checks first. A screen with no applicable edit is **uncovered**, even when a model would like it. Distinguish uncovered, failed render, rejected candidate, explicit keep and visually approved change.

For a recurring win, implement the condition in the generator or shared component. Preserve unrelated edits by comparing two isolated generations. Inspect every changed route and argument mapping. Reject any unintended change to order, capability, guard, binding, accessibility name, asset, variant, machine command or return. Repeat the size and state checks above. Hold out a fresh family before promoting the rule. Record misses as new counterexamples. Never deploy a folder of draft YAML over generated sources.

## Feedback evidence index

The 2026-12-14 snapshot has 79 saved events, 70 with screenshots, 45 distinct images and no drawings. Numbers below are local review database row numbers in save order, not durable screen identifiers. For each issue compare the recorded route and version to the current render. Keep review data local. The table covers requests and follow-up checks, not claims that the screens have been repaired.

| Events | Evidence and reusable check |
|---|---|
| 1–5, 9, 47, 51 | Speed presets, Drawing finish, Turning preflight, Item help and Job recovery. Check meaningful titles, icons, missing help and availability reasons. A screenshot or verdict alone cannot justify removal. |
| 6–7, 44–45 | Z offset on bars. Emphasize the offset and distinguish the editable field from passive text. |
| 8, 22, 26 | Fan setpoint, local programs and spindle setpoint were deferred. Revisit with representative state. |
| 10, 23, 31, 46, 48 | Good verdicts for datum review, babystepping, jog, status reached from Hotend and heater presets. Use as regression controls on the recorded layouts. |
| 11–14, 17, 20–21, 32–39, 49–50 | Presets, movement, cancellation, settings and axis readings. Check unused width and height, avoidable scroll, priority, gaps, range and first-view axes. Recheck the active state before changing a preset range. |
| 15–16, 18–19, 40–41 | Axis observations, Tune and Zero G54. Track automatic sampling, repeated fan identity, parameter grouping and supported combined commands separately from appearance. |
| 24–25, 27–30, 42–43 | Timing, coordinate data, power and Home. Test missing and populated readings, plain labels and adjacent progress values. |
| 52–57, 69–72 | Fallback, Jog, Output editors, Home and Focus setup. Check centered contents, proportional peers and header clearance. Output editors was rated good with a spacing correction. |
| 58–64 | Timing, Jobs, Status and G59.1. Test readable byte and time units, field identity, prominent digits and one shared Work heading. |
| 65–68 | Tune and Alarms. Verify visible button edges without focus and a populated alarm fixture. |
| 73–75 | Demo absolute move and narrow Universal Large alarms. Check micro layout and size eligibility independently. |
| 76–77 | Heater presets. Test bypass of a lone onward route and Back history. |
| 78–79 | Output setpoint was the entry path. Motion was visible on the note, Job on the verdict. Replay Settings too, as requested. Compare rail geometry across the family. |

When preparing a batch, supply supported dimensions, the active root and a compact layout outline per distinct target. Include only relevant examples. Add consecutive route captures for persistent navigation and populated fixtures for state-dependent layouts. Keep model edits in the declared presentation fields. Record issues outside those fields for the appropriate owner even if the answer is “keep”. See the [grouped prompt and current runner](research/kilo-screen-fix/usage.md).
