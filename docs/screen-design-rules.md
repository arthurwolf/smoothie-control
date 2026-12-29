# Screen and interface design rules

These rules apply to new and revised Smoothie Control screens, interfaces and adaptive inputs, across all display sizes and input methods. They are linked from the project’s `CLAUDE.md` so agents read them before interface work.

## Design around the operator's next decision

- Give each screen one primary task and enough context to finish it. Put frequent tasks close to Home and keep urgent state visible while the operator browses or edits. Keep monitoring, operation, settings and diagnostics easy to distinguish.
- Use stable labels, placement and exits. Restore focus, selection, scroll and valid drafts after a temporary detour. Keep essential routes available on supported touch and physical controls without requiring a hidden gesture.
- Read the effective input capability before mentioning a key or control the operator may lack. Give the same task an input-neutral instruction when that capability is unavailable. See [input capabilities](input-capabilities.md).
- Keep actual values, targets, drafts and pending requests distinct. Show units and the relevant machine, subsystem or coordinate frame. Make stale or unknown state explicit. Keep consequential commands distinct from navigation and show what is affected before commitment.
- Design for the smallest relevant panel and its inputs. Keep the primary decision visible as layouts adapt. Measure usable hit areas, spacing and legibility on physical panels under expected viewing and operating conditions. Reserve strong emphasis for meaningful changes and use a label or symbol alongside color.
- When creating or revising a screen, check for unused space in rows and columns. Use `layout.grow` on children when wider controls in a row or taller controls in a column improve readability, grouping, or touch targets. Give equivalent choices equal growth when they should share the spare space evenly. Preview the smallest relevant panel and a larger one to check label fit, wrapping, and the visibility of primary actions. See the [horizontal and vertical layout growth comparisons](layout-grow-screen-comparisons.html).

See the [small-screen guidance](research/small-screen-ui-guidance.md) for patterns and evaluation, and the [research findings and bibliography](research/small-screen-ui-sources.md) for their basis.

## Keep machine state and command outcomes visible

- Use a consistent place for the active job, relevant mode, authority and important alarms. Display only controller-supported signals and label stale or unavailable readings. Controller capabilities, host permission and task readiness are still separate checks.
- Present prerequisites before the final action and give the operator a direct route to correct a failed check. Keep job review and selection separate from starting operation. Make pending, denied and uncertain requests visibly distinct from completion.
- **Reference controls (R40 V08, approved design; implementation qualification pending):** On an actual typed home/reference request pending delivery, place the indeterminate spinner in the existing home icon slot of the owning control, not at a potentially clipped lower edge. Keep the ordinary glyph when idle and leave unrelated pending indicators unchanged. Retain the caption, existing disabled/refused/warning behavior, accessibility and hit areas. Use a legible static open-ring fallback under reduced motion. A delivery acknowledgement or spinner ending does not establish physical referencing completion; use the separately reported reference evidence. Audit direct and shared root variants, including formerly iconless tiny controls, rather than parsing English captions.
- For an alarm, show the condition, affected location, consequence and next action. Keep active alarms visible during navigation. Acknowledgment records awareness. Clearance, reset and restart require their own state transitions.
- Label operational Stop according to the command the host actually sends. Required protective functions belong to the machine’s safety architecture.

## Recover controller connections at the system level

- Mark a controller-operated interface once, on its entry screen, with `extensions: {"smoothie:requires-controller": true}`. The entry owns that policy for the whole navigation stack, including shared screens and plugins.
- Author operator screens for an established connection. Leave link-state checks, disconnected variants, reconnect navigation and connection copy to system recovery. Dedicated connection diagnostics may describe the transport when opened deliberately.
- On startup without a connection or after a connection loss, the shared runtime shows a temporary recovery screen and blocks ordinary screen interaction. Browser and desktop hosts show their connection profile editor. Firmware offers Retry connection with its configured controller and directs the operator to device setup for profile changes.
- When the controller reconnects, resume the same screen and keep valid local context. Require the operator to review and activate a command again when its controlling context changed. Use `machine.session_id` and `machine.connection_epoch` for operations that captured controller-specific context. Keep command delivery, telemetry freshness and host authorization checks in place.
- Verify startup offline, loss from an open task, blocked underlying controls, and return after a successful connection. Leave offline demos without the entry marker.
- **Prior connection (R40 V13):** Explain uncertainty in plain language; a previous connection recorded without correlated terminal evidence is not proof that a command was interrupted, nor proof that it completed. Keep the warning visible and actionable, offer read-only current reported state/job/coordinates where qualified, explicitly distinguish them from historical outcome, and direct unresolved cases to the responsible operator/technician. Never dismiss, suppress, reconstruct or clear uncertainty from Idle, reconnect, fresh telemetry or a restart. Avoid repeating an unnecessary warning only when genuinely complete operation/ownership evidence exists; the currently broad persisted marker remains until those requirements are separately qualified. See [V13 evidence](research/v13-prior-session-warning.md).

## Lists scroll continuously

When a list does not fit, keep it in one continuous scrollable viewport. Do not split it into pages or add Previous page / Next page buttons. This applies to password styles, menus, settings, commands, search results, connectors, GPIO signals, modifier choices and long information views. This user instruction supersedes earlier prototype recommendations for paging complete rows.

- Touch users swipe or scroll the list. Mouse wheels and keyboard scrolling work too.
- Two-button, arrow and encoder navigation traverse the complete logical list, including offscreen entries. Moving focus reveals the focused entry within its own viewport without moving the surrounding screen or documentation page.
- Preserve the selected item and scroll position when the same list rerenders or the panel changes size. Different destinations and searches have separate positions. Returning to a list restores its context.
- Keep Back, Cancel and Apply available outside the scrolling list where practical. These navigate or complete a task; they are not page controls.
- Keep targets readable and usable. Scroll overflowing content instead of shrinking every row to squeeze the full list onto the screen. A partially visible row at a scroll boundary may signal more content; reveal the complete focused row whenever it fits in the viewport.
- Use an appropriate scroll affordance, such as a scrollbar. Avoid horizontal list overflow unless the content requires it. A crowded horizontal utility strip may scroll horizontally rather than introducing pages of controls.
- A button’s label and icon must fit inside the button. Do not put scrollbars inside individual buttons. Fit or wrap text, preserve icons and accessible labels, and provide a full-text reading view when needed.
- Long descriptions remain readable by touch and physical controls; an encoder user must be able to move through the reading content, not only focus Back.

Semantic grouping, character banks, search filters and navigation between genuinely different task screens remain valid. Do not use these to disguise arbitrary pagination of one list.

## Verification

For each changed list, check a small panel and a larger panel; touch scrolling; physical focus reaching an entry initially offscreen; selecting that entry; returning to the list; resizing with a retained draft; and readable labels without internal button scrollbars. Check empty and single-item results. Keep prototype/browser verification separate from native runtime and physical hardware acceptance.

For a changed task route, also check whether an operator can find the first action, understand current mode and command status, leave and return without losing context, and recover from a denial or disconnect. Include the most constrained supported geometry and input method.

## Current example and historical documentation

`docs/adaptive-input.html#scrolling` (chapter 12) demonstrates the current scrolling policy for all six adaptive input types. Earlier chapters remain published history and may demonstrate superseded pagination. Use the current policy when authoring interfaces; do not copy pagination from a historical chapter.

## Authoring from a real operator task

1. Trace the entry button through aliases to the screen that paints the pixels. Record its arguments, machine profile, shared consumers, selected size root and exit. A file name can describe an old route. Inspect the live destination with a populated example before interpreting a blank preview.
2. Follow the [project content rule](../CLAUDE.md#screens-are-an-interface-not-documentation-decided-2026-12-08). Put procedures and teaching in documentation. Keep controls, live values, short names, consequences and immediate reasons. Remove prose-only detours and route past a single-link page only after checking other profiles, arguments, guards, returns and any state the page owns.
3. Name the task even on an unavailable view. “Job recovery” survives a missing job. “Unavailable” alone leaves the operator guessing. Avoid “screen” in names. Name the configured machine on Home. Pair a task-specific symbol with the same destination label at entry and arrival. A play triangle suggests starting a job, even when it opens a file picker.
4. Put the decision above supporting detail. Show the relevant axes together first, progress beside its percentage, a large centred offset beside its unit, and edit and presets together for each distinct override. Distinguish an input from the page with a contrasting field. Keep passive text transparent or group a whole related set on one surface. Align equivalent controls on both axes with a visible gap and edge inset. Centre a stacked symbol and caption as one unit.
5. Present a missing value at its point of use (“No reading”). A stale value, no mapping and unsupported operation have different meanings. Name the missing function (“Pen lift not configured”). Use the host’s live observation channel when available. Never invent automatic refresh, another axis, a combined command or a percentage range to satisfy a design sketch. Verify the controller contract, capability, limits, target identity, permission and outcome first.
6. For repeated hardware, test zero, one, several and the largest supported configuration, including a mapped device with a missing reading. Check that the selected fan, heater, switch, tool or axis is still the target after navigation. An empty preview needs a valid sample or a specific explanation. Keep simulated values in review fixtures.

## Fit the task to the panel

- On a row use equal `grow: 1`, `basis: 0` and a usable minimum width for peers. On a column reserve header, status and footer first, then share remaining height. Stretch across the other axis on the parent. Inspect actual bounds after theme padding and physical sizing. A growing parent can still leave fixed-height children stranded at the top.
- On a wide panel try two related groups side by side before adding scroll. On a short bar check the side rail and first actionable row. On a circle check the actual top and bottom chords. Keep a legible short title ahead of a decorative icon. On a compact rectangle keep the main action and exit readable. Preserve continuous scroll where content genuinely overflows.
- Check every applicable size class, including the boundary either side of a variant change, with long translations, mirrored layout, light and dark themes, large signed values and missing data. Compare the same route, parameters, inputs, state, theme and dimensions. Verify the first action and return in the interactive renderer. A screenshot cannot prove a command succeeded.

## Edit screen YAML directly

The YAML in `examples/interface-sets/`, `examples/shared-screens/` and `demos/3d-printer/` is the source of truth. Edit the actual screen and the applicable size variants. Families and sizes can diverge independently. Follow route aliases first. For a family-only change, give that family a local body instead of changing every caller of a shared page. Preserve existing links, arguments, state and Back behavior.

Never run or import the historical screen generators or their rewriting passes, including during tests, builds or documentation updates. They overwrite independent edits. Never select controls by English captions. Use stable IDs and typed actions. Read and test the saved YAML. Compiling it into runtime packs and generating contract bindings remain supported.


## What the 30 comparisons taught us

Use the [rendered examples](panel-design-study.html) when deciding whether a shared change is appropriate.

| Signal in the render | First change to try | Guard against |
| --- | --- | --- |
| The heading is an icon alone | Check copy filtering before changing layout. Job recovery lost its title because a phrase was both a heading and removed advice. | A short title disappearing in an alternate state |
| The first useful choice sits below a second heading | Remove the repeated group introduction. Keep the actual increment on Fine motion. Compare the nine work systems in case 20. | Losing the first entry on small panels that used to remove the introduction themselves |
| Four short independent links occupy tall strips | Try two equal rows on a roomy rectangle. Keep symbols and captions together. | Splitting conditional alternatives, actions with different consequences or labels that need the full row |
| A brief status and two rows leave a blank band | Let the rows grow after text and exits have been measured. Pair each axis observation with the control for that axis. | Scaling captions or making the observation itself look actionable |
| Distinct pages share a generic icon | Reuse the destination map. Give different devices distinct symbols. Check the compact title without the symbol. | Correct primitive assets but broken component icons or short-display rail prefixes |
| A field or menu looks broken | Identify the missing observation, unavailable feature or absent selection locally. Compute the empty state from the final visibility conditions after machine filtering. | Fabricated data, hiding a valid zero or leaving an orphaned status line |

For a shared change, compare the entry routes, ordered actions, arguments, enable conditions and variant selectors before and after editing. Count distinct destinations separately from aliases. Check a touch press and a focus move in the runtime as well as opening the screenshots. Record which screens received visual review and which were only checked automatically. Recheck the rendered result after editing.

### Feedback and evidence

As of 2026-12-14 03:34:38 Paris time the reviewer recorded 79 events across 45 entry paths. These include 37 notes, 30 bad verdicts, nine good verdicts and three deferrals. The [feedback evidence index](screen-repair.md#feedback-evidence-index) groups the full history by issue. Match notes to the actual visible route, version, viewport, fixture and screenshot. A good verdict can include a correction. A verdict alone gives no reason. Reproduce old issues before applying a change.

The [operator workflow review](operator-workflow-review.html), [size study](plan/2026-12-07-all-size-screen-improvements-execution.md), [filename pass](plan/2026-12-08-screen-design-pass.md) and [simplification report](plan/2026-12-11-screen-simplification-report.md) explain the evolution of the designs. Use [the research guidance](research/small-screen-ui-guidance.md) for task ordering, visibility, recovery and evaluation. Current content, machine and scrolling rules take precedence over historical illustrations.

## Repairing a family of screens

**Embedded viewport and recording interaction (R40 V07/V14):** A Control viewport may be temporarily narrowed by a host to reveal the observed work area, but the engine must lay out the actual current size and preserve access to critical controls, warning visibility, hit coordinates, focus and a usable full-size override. Never crop the warning or visually scale a control independently of its input mapping. Test entering/leaving temporary width and hover/focus recovery; normal saved width stays unchanged. A touchscreen demonstration contact cue represents only the actual observed input and is independent of the UI semantics. See [operator recording guidance](operator-recording-guidance.md) for the recording scope, audio and pacing.

**Project-wide feedback scope (Arthur, 2026-12-26):** Unless explicitly restricted to one screen or revision, UI feedback applies to every relevant screen, machine family, interface set and display size, including shared bodies and YAML variants. Identify the common component or behavior, audit all eligible call sites and alias consumers, repair exceptions, and verify representative geometry plus each relevant route/state. Do not apply feedback only to the screen in the video; retain machine-specific requirements and existing safety/delivery guards. Use exact source and before/after evidence, never extrapolate untested behavior.

Use the [repair guide and worked examples](screen-repair.md) to classify a defect, find a counterexample and test a change in isolation. For a small automated experiment use the [draft fixer](research/kilo-screen-fix/usage.md). Its suggestions cover a subset of the rules. A passing draft still needs independent inspection. Keep an untreated comparison group and count unchanged views, including those for which no rule applied.

## Lessons from fifty operator views

See the [50 saved changes and separate Kilo trial](research/screen-layout-trials.html). Each comparison holds the source route, arguments, state, theme, renderer and dimensions constant. In the first group the original is the checkout immediately before this pass. In the trial it is the saved checkout after this pass. Do not mix the two baselines.

| Look for | First repair to try | Verify in the render |
|---|---|---|
| A large gap between positions and their matching buttons | Remove growth from the wrapping parent, measure the contents, then center the group. Stretch alone can leave a second empty row. | The position and the action share an axis column. Test with rotary axes hidden. |
| A pane with only two visible jog directions still scrolls | Check for a basis computed from every possible row. Let only visible rows contribute height. | At both signs and each axis, compare the effective increment, units and availability. Keep access to the task below. |
| A control looks clipped to its row | Compare its hit rectangle with the row bounds. A 100% child may measure against the entire pane. | The four Home controls must each fit one row. Check adjacent hits as well as paint. |
| A row of readings is bisected at the scroll edge | Remove inner padding in the passive tiles before reducing gaps between independent actions. | Count newly complete readings. A newly visible caption without its value does not count. Keep gesture and focus reveal. |
| The active frame, tool warning or job state looks like metadata | Give the immediate prerequisite body text and normal foreground contrast. | Preserve the consequence, target and unit. Avoid promoting all captions together. |
| A short menu has two or three tall destinations | Center icon and name together. On shorter rows keep them inline and increase the distinguishing words first. | Compare the longest caption. Physical key badges are neither dropdowns nor confirmation icons. |
| A single-axis or parameter screen has an unexpected layout | Inspect the chosen conditional root, including its arguments. A default-root edit may never paint. | A pixel-identical proposal is uncovered by this trial. Do not count it as a repair. |
| A switch seems detached from its device name | Put the name and control on one surface. Align their centers before enlarging either one. | Check Off, toggle and label separately with missing, one and several readings. Never infer that a larger row enlarged the switch. |
| A centered group seems to solve an empty screen | Verify that the empty state is intentional. Keep a single message centered, allow long populated lists to scroll from the start. | Never center content into unreachable negative scroll space. Check the first and last item. |
| A light theme makes draft and current value hard to distinguish | Strengthen the reported value, pair the draft with its unit and separate review from presets. | Do not change the enabled or selected states to create contrast. |

For a draft run reject lost previously visible labels, new control overlap and invalid documents locally. Send only different, viable renders to a vision model. Give it complete-target counts for both sizes and the rules specific to those candidates. Ask for the strongest usable choice and a concrete visual reason. Include an unchanged control. Treat a model choice as a proposed edit and preserve evidence for disagreements. Promote the rule only after comparing the edited YAML with its baseline. A repeated icon or font change can affect hundreds of files without solving a single navigation problem.

## Rules from the December feedback review

Apply these to every matching screen, including shared components, generated variants and demos. Check [the repair guide](screen-repair.md#feedback-evidence-index) for examples. The [grouped design prompt](research/kilo-screen-fix/grouped-prompt.txt) is the starting point for filename batches.

### Make the first view useful

- Name the task even when it is unavailable. Use a specific title icon, a short label such as “Info”, and a local reason for unavailability. Keep demo boilerplate and operating instructions out of the work area. Retain any essential simulation indicator in the surrounding shell.
- Put the key value and the controls that use it before secondary readings or explanation. On Status and Axis positions, use spare space for larger axis letters, signed values and units. Show all configured primary axes together on entry, including on circles. Never invent Y on a two-axis machine.
- Factor repeated context out of each cell. A centered “Work” heading over X, Y and Z saves a line per reading. Keep machine and work frames distinct, with enough context in accessible names. Keep the active system and the system being edited unambiguous. Keep “Progress” and its percentage on one line, value on the right in left-to-right layouts.
- Format quantities for humans. Show 10,200 bytes as “10.2 kB”, 2,800,000 bytes as “2.8 MB” and 308 seconds as “5m 08s”. Use consistent units, zero-pad subordinate fields and test rounding at unit boundaries. Preserve the underlying values and exact counts where needed. Distinguish zero, stale and “No reading” in place. Remove legends that explain a dash.
- Prefer live observations. For time-sensitive readings, request a configurable refresh interval with one second as the starting example. Use the supported observation channel and respect controller limits. File missing refresh support as a runtime requirement. Keep a working manual fallback until automatic updates and error states are verified.

### Make controls recognizable and balanced

- Leave a visible gap between the header and the first control, between neighboring actions and at panel edges. Inspect the painted surfaces, including on short bars. Where an action merges with its background, give it a visible themed border or distinct surface in normal and disabled states. A focus outline alone disappears when focus moves.
- Give editable fields a distinct fill, persistent leading label and trailing edit symbol. For example, show “Path” before the filename and a pen inside the trailing edge. Reserve space for the text, cursor and key hints. A placeholder disappears while typing. The symbol must not suggest a separate button unless it is one.
- Center a short standalone state such as Idle. Center an icon and caption together within tall actions, including a single fallback such as Available tools. Keep lists and longer text aligned for scanning. Preserve clearance for physical key badges.
- Give equivalent jog steps, directions and presets equal shares of usable width and proportionate height. A helper link should not dwarf the main actions. Recover unused space for meaningful type and targets. Avoid giant strips and arbitrary caps that move the gap to the footer. Center compact groups when they fit and start overflowing groups at the top.
- Group a parameter, its current value, Edit and Presets together. Keep Flow separate from Feed. Repeat per configured device, retaining identity through navigation. Validate percentage ranges against each controlled quantity. Combined operations such as zeroing all configured axes require explicit controller support and the same scope, permissions and confirmation as the individual operation.

### Design the route and the size together

- On micro and short landscape panels, minimize title height and try a right-hand rail for Back and persistent actions. Put X and Y above the absolute movement control so it can use the main area. On wide panels split related content into columns before accepting avoidable scrolling. Preserve continuous scroll and focus reveal when necessary.
- Define shared rails once per layout. At a fixed viewport, switching Job, Motion and Settings must preserve rail width, edge, padding and button positions. Change selection without moving the shell. Compare consecutive frames with different titles, long values and selected styles. A single screenshot cannot establish stability.
- After capability filtering, bypass a page whose only useful content is one safe navigation link. Carry its arguments through, skip the redundant history entry and make one Back return to the last meaningful screen. Test direct entry, cycles, focus restoration and transitions between zero, one and several choices. Never auto-activate a command, confirmation, input or page with necessary state or explanation. Center the remaining action if a meaningful fallback must stay.
- Treat Universal Large as a large rectangular workspace. The feedback asks for sizes larger than 800 × 600. Audit both dimensions and the boundary, including 800 × 600 and 1024 × 600, before changing eligibility. The historical generator used 600 × 400. Track the mismatch across generator, catalogue, review matrix and package selection. Exclude unsupported sizes at the source and verify a valid alternative family. Do not repair a narrow workspace by squeezing its sidebar or deleting roots from unrelated families.
- Review populated and empty states separately. Show a realistic active alarm as well as a clear panel, populated presets and power readings, a selected coordinate frame and appropriate device mappings. Use labeled synthetic fixtures only. Missing evidence calls for another fixture. A missing help topic, title or route requires checking the originating action and content selection.

## Size buttons together

Use the [page-wide rule selected in the button study](research/button-sizing.html#scale). Packaged screens declare `smoothie:button-fit: "page"` inside the screen’s `extensions`. Omitting it gives the same default. Save measured sizes in each applicable YAML layout. Set the text role to the nearest safe theme size for older renderers. For stable fits, write explicit font and icon pixels in node extensions. For layouts with varying space, let the engine grow the authored role at runtime. Keep generated choices in `examples/button_sizes.json`, guarded by screen, selector, node identity, caption and original role. Recheck after changes to layout, translations or themes.

- Fit text-only and icon-and-caption buttons together by text role across the resolved page. Fan and Temperature must share a size even when one has a much shorter name. Include offscreen peers. A text-only button needs no icon space or gap. Leave rotated, icon-only and multiline controls alone. Keep Back, Setup, Refresh and Stop in the bottom navigation area at their original size.
- After layout, preserve hit boxes, theme padding and key gutters. Reserve at least 6 px or 5.5% on each horizontal edge and 4 px or 12% on each vertical edge, whichever is larger. Leave a gap of 30% of the font size, rounded up.
- Find the largest common single-line font that fits with an icon at least its original size and 85% of the font. Cap type at 36 px and 1.85 times its starting size. Grow the icon second, up to 1.45 times the font inline or twice the font above. Prefer stacking when it buys larger type, or when the widest aspect ratio is at most 2.6 and stacking costs at most 1 px.
- For plain buttons use the font size alone. For inline icons divide the taller of font and icon by the shortest group member’s height. For stacked buttons use the sum of font, icon and gap instead. Below 48% use 90% of the fitted font and icon sizes. Otherwise use 80%. Round to whole pixels, preserve original minima, then remeasure before painting. Leave the group unchanged when it cannot fit. These thresholds come from a small operator review.
- Use `extensions: {"smoothie:button-fit": "fixed"}` on a screen or button to retain theme sizing. For a button with deliberately specified sizes, use `extensions: {"smoothie:font-size": 18, "smoothie:icon-size": 24}`. Either size pins that button outside the group, with the other dimension defaulting to the theme. Use positive sizes of 1–512 px that fit the target. A text role supplies the base typography. A layout width or height sets the touch target.
- Check the longest translated caption, the smallest supported panel, keyboard hints and the device’s nearest available font. Never shrink a touch target to adjust visual density.

## Make the number easy to read

Run `python3 docs/plan/component-adoption/check_numeric_controls.py` after changing an adjustment. It checks the signed icon assets and the slider’s draft against the adjacent readout or exact editor in each layout. Use the [per-control inventory](research/panel-numeric-controls.csv) to locate a control. Layout zero is the default, followed by the variants in file order. Verify actual size and clipping in the renderer.

- Centre a numeric input or dedicated value in its available box. Use the largest legible type that leaves padding for the sign, decimal point, units and input hints. Measure the actual text after layout so changing digits cannot move a control. Keep table columns aligned and leave prose, filenames and editable text alone.
- Put a horizontal slider’s label and track on the left. Reserve roughly a quarter of the row on the right for a contrasting, centred value box spanning both lines. Bind it to the same draft as the thumb. Keep an existing exact input as the readout when one is already present. Check the lowest and highest values, missing data and dragging before commit.
- For a button that changes a value by a step, use the filled Tabler rounded square minus or plus icon. Show the unsigned amount with its unit and axis where needed. Apply the page button fitting rule above, stacking the icon over the amount when it fits and placing the amount to the left of the icon on short rows. Set the button extension `smoothie:step-sign` to `+` or `−` so this placement and the accessible name follow the resolved step. Keep the signed action in the accessible name. Never remove the sign from a position, absolute preset or command.
