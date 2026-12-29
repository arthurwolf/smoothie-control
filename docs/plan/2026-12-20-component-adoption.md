# Smoothie Control · Use the full component library across every screen

20 December 2026 · Implementation plan

**Review every active component against every supported screen. Implement every clear improvement wherever it applies.** Look for a broad range of useful components across all six categories, including components already used elsewhere. A change to hundreds of screens using two or three controls still leaves this task unfinished unless every other opportunity has been investigated and resolved.

The previous [screen review](../research/panel-controls.md) concentrated on sliders and progress bars. Keep good changes and reopen every screen, including those marked “Retain current controls” in the [old inventory](../research/panel-controls.csv). A successful render proves that a screen rendered. It says nothing about whether the operator could read it faster or complete the task more easily.

## 1. Establish both inventories before editing

- [ ] Rebuild the active list from [component definitions](../../contracts/components/) using the [loader rules](../../contracts/components/lib/load.ts). Reconcile names with the [registry](../../contracts/components/registry.json) and the checklist below. Record additions and removals. Leave the 39 archived definitions out of production. Resolve old gallery names against current definitions individually.
- [ ] Discover every screen source across the repository, including generated interfaces, shared destinations, aliases, firmware screens, demos, standalone and manual examples, and screens created at runtime. Trace generators to their output and routes to their callers. Record all supported display presets, size overrides, orientations, shapes, themes, parameters and input modes. Reconcile against the old 982 active files, eight manual examples, 11 interfaces and 20 presets. Explain every difference. Keep the unsupported C6 untouched. List historical exhibits, tests and component showcases separately and exclude them from adoption totals.
- [ ] Save a reproducible baseline before editing. Count direct and nested uses by kind, distinct screen and interface. Separate operator screens from demos and examples. Record source versions, capture settings and representative state data. Preserve actual before views for later comparisons.

## 2. Review the library in both directions

- [ ] **Start with each component.** Read its definition, actual behavior, required data, supported inputs and size constraints. Review both proposed uses in the [original comparison gallery](../component-pairs.html) for each matching kind. Record the fate of each proposal. Find additional matches in all interfaces, including places where ordinary buttons, text or containers currently perform the same job. A missing gallery example never excludes a component.
- [ ] **Then start with each screen.** Open it in the interactive renderer. Describe what the operator needs to learn or do next. Inspect navigation, grouping, comparisons, feedback, editing, recovery and return paths. Check the component shortlist against that task. Look for opportunities the first pass missed. Review the actual variants and reachable states, including empty, busy, stale, disconnected and error states where applicable.
- [ ] Maintain a cross-reference between the two inventories. For every component and screen pair, record a concrete applicability rule or a candidate decision. A shared rule may cover multiple pairs only when its required facts are checked for every member. For example, a history chart requires a series of measurements. Absence of a chart in the current markup says nothing about whether that data exists. Record the data source checked. Never prefill a retain decision or infer suitability solely from keywords.
- [ ] For each plausible match, record the source and route, relevant sizes and states, current problem, proposed kind, expected benefit and evidence. Compare uncertain alternatives in the renderer. Mark each as implemented and verified, already adequate, rejected with a specific reason, or unresolved. Missing bindings, broken components and failed checks remain open until investigated. Preserve links to the affected cases.
- [ ] Before repeating a change across generated files, review the candidate list for **all six categories**. Pilot distinct tasks across interfaces and display shapes. If the shortlist concentrates on a few controls, revisit the other categories before expanding the pilot.

### Questions to guide the search

| Area | What to investigate |
| --- | --- |
| Data | Could operators compare values, find an outlier or follow a sequence more easily than with repeated text rows? |
| Display | Can operators distinguish empty results, missing readings, warnings and confirmed outcomes at a glance? |
| Input | Does the task involve choosing one, choosing several, searching, entering an exact value or committing a request? |
| Layout | Which readings and actions belong together? What should remain visible while scrolling? |
| Machine | Can a dedicated readout or control convey the actual machine state and preserve command semantics? |
| Navigation | Can operators see where they are, reach related tasks and return without losing context? |

These questions are starting points. **Every name in the inventory below needs its own assessment.**

## 3. Implement and verify the improvements

- [ ] Follow the [screen design rules](../screen-design-rules.md). Update authoritative generators and shared sources, regenerate outputs and check every caller. Apply improvements to every relevant occurrence. Record why a variant needs a different treatment. Preserve continuous scrolling, exact entry, units, command confirmation, machine interlocks, focus, drafts and return behavior. Never invent readings or weaken safeguards to fit a component.
- [ ] Render every supported route, parameter combination and size before and after. Share evidence only for demonstrably identical cases with a mapping to every caller. Inspect each distinct visual outcome, including round, narrow and short layouts. Check clipping, contrast, target size, scrolling, focus order and action reachability. Exercise actual supported touch and physical input paths in simulation. Verify state transitions and outgoing requests without actuating machinery.
- [ ] Run the project compilation, interaction and regression checks. Verify generated outputs and native/browser behavior where affected. Fix failures and repeat affected checks. Keep hardware evidence separate from simulation. Record unverified cases explicitly.
- [ ] Recompute usage from actual sources and rendered instances. Reconcile every change with the decision records. Report distinct kinds newly adopted, expanded, unchanged, removed and still unused by category. Separate repeated generated occurrences from distinct design changes.

## 4. Completion criteria

Deliver the updated interfaces, both inventories, the decision records, validation results and a before/after gallery **organized by component kind**. Show every adopted or expanded kind at least once, with its route, size, state and concrete benefit. Show every distinct use pattern and contrasting sizes where layouts differ. Link repeated applications to the full inventory.

- [ ] Every current kind has an evidence-backed disposition. Every screen, variant and caller is accounted for. No unreviewed pairs, unexplained exclusions or unresolved candidates remain.
- [ ] Every clear improvement has been implemented everywhere relevant and verified. Recheck all still-unused kinds against their strongest real examples. Explain any category with no changes and challenge repeated rejection reasons against actual screens.
- [ ] A final review compares the breadth of adopted kinds with the opportunities found. If only a handful of kinds changed, reopen the review and demonstrate what ruled out the rest. Never force an unsuitable component to meet a quota. File counts, screenshots and passing tests alone cannot establish completion.

## Active component checklist at planning time

114 kinds across six categories. Use these names as individual rows in the review records. Refresh the list at the start and again before sign-off.

**Data (10)**  
`bar_chart`, `data_table`, `definition_list`, `donut_chart`, `histogram`, `line_chart`, `pie_chart`, `progress_steps`, `table`, `timeline_chart`

**Display (25)**  
`alert`, `avatar`, `avatar_group`, `badge`, `banner`, `chip`, `code`, `empty_state`, `gauge`, `heading`, `kbd`, `key_value`, `label`, `meter`, `popover`, `progress_circular`, `rating_display`, `skeleton`, `snackbar`, `sparkline`, `stat`, `status_led`, `tag`, `toast`, `tooltip`

**Input (35)**  
`autocomplete`, `button_group`, `checkbox`, `color_picker`, `combobox`, `context_menu`, `date_picker`, `dropdown_button`, `fab`, `hold_button`, `icon_button`, `keyboard`, `knob`, `listbox`, `menu`, `multiselect`, `numeric_keypad`, `password_input`, `pin_input`, `radio`, `radio_group`, `range_slider`, `rating`, `search_input`, `segmented_control`, `select`, `slide_to_confirm`, `slider`, `speed_dial`, `stepper_input`, `switch`, `tag_input`, `textarea`, `time_picker`, `toggle_button`

**Layout (18)**  
`app_bar`, `bottom_nav`, `bottom_sheet`, `card`, `divider`, `drawer`, `fieldset`, `footer`, `navigation_rail`, `panel`, `scroll_area`, `section`, `sheet`, `spacer`, `splitter`, `stack`, `status_bar`, `toolbar`

**Machine (14)**  
`axis_jog_steps`, `axis_pad`, `clock`, `console_log`, `joystick`, `leveling_heatmap`, `network_status`, `power_status`, `sd_status`, `temperature_graph`, `temperature_view`, `time_remaining`, `wifi_status`, `z_control`

**Navigation (12)**  
`accordion`, `breadcrumbs`, `carousel`, `configurable_entry_list`, `menu_link`, `page_indicator`, `pagination`, `stepper`, `tabs`, `timeline`, `tree_view`, `wizard`
