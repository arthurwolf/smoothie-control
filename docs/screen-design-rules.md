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
- For an alarm, show the condition, affected location, consequence and next action. Keep active alarms visible during navigation. Acknowledgment records awareness. Clearance, reset and restart require their own state transitions.
- Label operational Stop according to the command the host actually sends. Required protective functions belong to the machine’s safety architecture.

## Recover controller connections at the system level

- Mark a controller-operated interface once, on its entry screen, with `extensions: {"smoothie:requires-controller": true}`. The entry owns that policy for the whole navigation stack, including shared screens and plugins.
- Author operator screens for an established connection. Leave link-state checks, disconnected variants, reconnect navigation and connection copy to system recovery. Dedicated connection diagnostics may describe the transport when opened deliberately.
- On startup without a connection or after a connection loss, the shared runtime shows a temporary recovery screen and blocks ordinary screen interaction. Browser and desktop hosts show their connection profile editor. Firmware offers Retry connection with its configured controller and directs the operator to device setup for profile changes.
- When the controller reconnects, resume the same screen and keep valid local context. Require the operator to review and activate a command again when its controlling context changed. Use `machine.session_id` and `machine.connection_epoch` for operations that captured controller-specific context. Keep command delivery, telemetry freshness and host authorization checks in place.
- Verify startup offline, loss from an open task, blocked underlying controls, and return after a successful connection. Leave offline demos without the entry marker.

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
