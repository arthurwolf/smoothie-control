# Screen and interface design rules

These rules apply to new and revised Smoothie Control screens, interfaces and adaptive inputs, across all display sizes and input methods. They are linked from the project’s `CLAUDE.md` so agents read them before interface work.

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

## Current example and historical documentation

`docs/adaptive-input.html#scrolling` (chapter 12) demonstrates the current scrolling policy for all six adaptive input types. Earlier chapters remain published history and may demonstrate superseded pagination. Use the current policy when authoring interfaces; do not copy pagination from a historical chapter.
