# Small-screen interface design guidance

This guide turns both conversations into design decisions for Smoothie Control. See the [source inventory and findings](small-screen-ui-sources.md) and the [full Deep Research report](deep-research-report.md). Apply the [project screen rules](../screen-design-rules.md) when authoring. Treat framework ideas below as proposals.

Later user review decisions are maintained in the authoritative screen rules and [operator recording guidance](../operator-recording-guidance.md). Apply the R40 typed pending-icon, actionable uncertainty and embedded viewport requirements across all applicable layouts; distinguish those approved design decisions from research suggestions and unverified implementation.

## Purpose, architecture and screen composition

- Define the operator, task, starting conditions, success and cost of a mistake before choosing screens. Use the operator's vocabulary and mental model for labels and categories. Give each screen one primary job, a clear title or context cue, the information needed to decide and the controls needed to finish.
- Rank content by frequency, urgency, risk, prerequisites, relevance to the active task, relationships, expertise and whether it must persist across routes. Keep high-frequency routes short and urgent status easy to find. Separate monitoring, control, configuration and diagnosis. Put common paths first, with contextual shortcuts and advanced details on demand. Keep categories stable across machine states.
- Make the primary fact or action the focal point. Use position, contrast, scale, weight and spacing consistently. Align related labels, values and controls and keep placements stable as data changes. Preserve enough context to act without switching screens or remembering values. Spend scarce space on decisions and controls, with redundancy where it improves perception.
- Match layout to geometry and input. Round or short panels may need different grouping and priority from wide displays. Retain meanings, labels and action behavior across variants. Plan for long translations, large values and unavailable states before settling the layout.

## Navigation and workflow

- Use visible tabs for a few frequent peer areas, a shallow hierarchy for many related functions, a launcher for independent destinations, and a list/detail structure for collections. Side-by-side views work when there is room for both. Reserve lateral movement for genuinely distinct peer views, and use continuous scrolling for overflowing lists.
- Give Back a predictable logical destination and Home a stable route. Make destinations distinguishable from commands. Restore selection, scroll position, focus, filters and valid drafts on return where appropriate. Avoid empty intermediary screens and dead ends. Use transitions only where they clarify direction or context and preserve meaning without animation.
- Follow the natural task order. Check prerequisites early, skip irrelevant steps and split longer workflows at meaningful decisions. Show position and remaining work when it helps. Let the operator inspect and correct important parameters without redoing later steps unnecessarily. Support interruption, explicit cancellation where possible, and a clear completion or recovery state.
- Pair a visible novice path with optional shortcuts for experienced operators. Keep essential destinations and actions available without a hidden swipe, drag or long press.

## Input and touch

- Ask only for necessary data. Reuse reliable information, offer visible context-appropriate defaults and prioritize choices and presets over typing. Use a short visible selection for a small choice set and continuous searchable lists for large sets.
- Choose controls by range, precision, frequency and consequence. Sliders suit approximate bounded changes, steppers suit small precise changes, presets suit common fixed choices, coarse/fine steps bridge large ranges and numeric entry suits exact values. Use switches for clear binary states and selection controls for explicit alternatives. Keep labels visible while editing and show units, precision, bounds and increment. Separate a draft from an applied value.
- Accept equivalent valid formatting, validate near the field and explain how to fix errors. Preserve other valid values during correction. Show intended changes before a consequential commit.
- Measure the usable hit area and spacing, including at rounded edges. Test reach, occlusion under the finger, glare, mounting angle, vibration, gloves and less precise motion. Keep neighboring high-consequence actions well separated. Give pressed, focused and selected states distinct cues and permit cancellation of an unintended press where the interaction supports it.
- Treat Android's 48 dp and the 7–10 mm physical starting range as ergonomic references. The web accessibility target-size criterion uses 24 CSS px with exceptions. Validate panel dimensions and conditions directly. [Android target size](https://support.google.com/accessibility/android/answer/7101858?hl=en) · [WCAG 2.2](https://www.w3.org/TR/WCAG22/#target-size-minimum)

## Information, feedback and recovery

- Pick a display for the decision. Use a value and unit for a reading, actual alongside target and range for comparison, a bar for measured progress, a trend for change and a table for exact aligned comparisons. Show useful precision and comparable units/scales. Summarize groups and let operators inspect detail.
- Acknowledge input quickly. Distinguish received, pending, executing, completed, rejected, cancelled and uncertain outcomes as applicable. Keep unrelated interaction available while work runs. Show determinate progress only with a valid measurement and provide a safe cancellation route where supported.
- Distinguish loading, empty, ready, disabled, disconnected and error states. Explain what happened, what it affects and what can be done. Put field errors beside the field and persistent problems where they remain visible. Use unobtrusive receipt feedback for routine success and preserve consequential results long enough to act.
- Prevent invalid actions early. Explain blocked controls and rely on service authorization and interlocks for actual command eligibility. Use explicit outcome-based confirmation for significant irreversible effects. Provide undo or restoration for reversible changes. Keep routine interactions free of repetitive confirmations.
- Preserve the state and identity of the affected object after a failure. Uncertain delivery calls for readback before retry. Acknowledge an alarm independently of clearing its cause. Explain degraded operation and any missing capability.

## Operator awareness and accessibility

- Identify machine, operating mode, control authority, active job or operation and relevant frame or subsystem wherever confusion is plausible. Distinguish manual, automatic and remotely controlled operations. Explain automation in the language of the task, including when human action is required.
- Show a command beside the value or subsystem it affects. Use spatial and directional correspondence where the display accurately represents the physical system. Make units and meaningful comparisons visible to avoid mental conversions.
- Preserve important status during other tasks. Label old readings stale and unsupported or missing readings unknown. Reserve strong visual emphasis for abnormal conditions, differentiate severities, avoid repeated alerts and make past events available for diagnosis.
- Use legible type, tested contrast and redundant labels, icons or shapes for important distinctions. Provide visible focus, meaningful action names and alternatives to gesture-only interaction. Consider audible or tactile cues where helpful, while preserving a visual route. Feedback must remain understandable with motion reduced.

## Pattern choices

| Need | Pattern |
| --- | --- |
| Understand overall state or one running job | Overview dashboard or dedicated status view with supporting detail |
| Browse, find or compare | Scrolling list, visual grid, search, detail, comparison table or trend |
| Change parameters | Bounded editor or settings list. Use a focused wizard and review summary for a genuinely ordered procedure |
| Offer secondary choices without leaving context | Selection dialog or sheet with a clear dismissal and returned focus |
| Explain absence or conclusion | Empty, result or contextual help state with a concrete next action |
| Make exceptional state prominent | Persistent alarm with severity and recovery detail. Use a nonblocking notification for routine events |

Fitts's law suggests sizing and positioning controls to ease acquisition. Hick–Hyman describes the cost of choosing among alternatives. Proximity, similarity, common regions, alignment and figure–ground cues communicate grouping and emphasis. Familiar patterns and clear labels improve discoverability. A visible mapping from control to result reduces guesswork, while visible state reduces recall, attention tunneling and missed changes. Distinct styling directs attention when used sparingly. Treat these as design lenses. Evaluate density against scan time, depth against choice overload, target size against useful content, automation against predictability, and confirmation or feedback against interruption cost.

## Design and verification workflow

1. Inventory tasks, operators, use conditions and input methods. Map the normal route plus empty, unavailable, interrupted, cancelled and recovery routes.
2. Sketch screen hierarchy and specify, for each screen, purpose, decision, primary action, persistent context, entry and exits. Compare alternative patterns by the cost of completing the whole task.
3. Review representative renderings for hierarchy, focus order, clipping, target separation, error copy and state changes. Run routes by touch and available physical inputs. Exercise return, variant changes, long content, denied actions, disconnects and partial outcomes.
4. Test realistic tasks with representative operators on target hardware under expected conditions. Record completion, time, first-action accuracy, steps, depth, backtracking, missed controls, accidental activations, recovery time, glance time, input burden, feedback latency, learning, retention and perceived difficulty as relevant. Record geometry previews and physical results independently.

Potential shared tooling includes reusable screen and editor patterns, parameter metadata, state-preserving navigation, request and freshness indicators, common alarm and localization semantics, density-aware sizing, audits for geometry/accessibility and route instrumentation. Evaluate these ideas against the shared engine and existing contracts before making them product requirements.

## Industrial panel guidance from the Deep Research report

The [full report](deep-research-report.md) includes annotated sources, pattern decisions, worked CNC and laser layouts, and a review checklist. These are the additions to apply when designing operator-facing Smoothie Control screens.

### Persistent state and navigation

- Give the operator a stable place to find machine identity, active job, mode, connection, alarm state and control authority. Show interlock or safety status only when the controller supplies it reliably. Keep connection, operational state, selected mode and permission independent. An online controller can still be paused, faulted or ineligible for a particular action.
- Prefer visible routes to the few main workspaces. Put protected setup and maintenance behind appropriate authorization. Keep ordinary collections scrollable within each workspace. Reserve full-screen interruption for cases that need immediate attention and preserve a route to relevant context.
- On compact screens, prioritize state, immediate work and one meaningful route to details. A medium panel can pair the operation with a preview or diagnostics. On larger panels, use the additional space to bring related information together. The report's four-to-five, seven and ten-to-twelve inch layouts are design examples. Choose by actual display shape, input and room for the task.

### Physical interaction and numeric editing

- Treat the report’s roughly 10–12 mm secondary, 12–15 mm frequent and 15–20 mm or larger adverse-condition targets as conservative prototype starting points. Measure the clipped hit region and spacing in millimetres. Validate with the actual grip, gloves, visibility, mounting and vibration. Separate high-consequence controls from frequently used neighbors.
- Use numeric entry appropriate to the value, including sign and decimal controls only where valid. Give the current value, proposed value, unit, step and bounds enough room. Preserve the draft during editing and correction. Distinguish invalid inputs from unusual but permitted ones. Make conversions explicit and retain meaningful precision and locale-appropriate formatting.
- Keep focus movement, selection and editing distinct from machine requests. Where supported, physical controls can improve continuous adjustment. Give controls unmistakable labels, maintain stable focus, and verify release and interruption behavior against the controller contract in simulation or a machine-disabled setup.
- Prefer stable digit widths for changing readings and enough row height for simultaneous reading and selection. Check ambient contrast in motion and under glare. Keep meaning legible in grayscale and across themes, including when color or audible feedback is unavailable.

### Readiness, commands and alarms

- Make readiness checks early and actionable. Identify the selected job and the relevant workspace, units and setup. Present the checks the controller can actually establish, explain unavailable checks, and give the operator a route back to correct a specific item. Keep preview, controller job selection and starting operation distinct.
- Show a command’s requested, accepted, executing and final outcome where the protocol exposes those phases. Use a persistent pending indicator for lengthy operations, prevent repeat activation while the same request is outstanding and show an uncertain outcome after ambiguous delivery. Reconcile from controller state before retrying.
- Write alarms in terms of condition, affected location, consequence and next action. Keep active conditions visible until the controller indicates clearance. Treat acknowledge, clear, reset and resume as separate actions and states. Keep an ordered history with timestamps, affected subsystem, transitions and enough job context to diagnose the incident.
- Keep routine success, warnings, prompts and historical events distinguishable from response-required alarms. Use review or confirmation in proportion to consequence. Offer undo for truly reversible edits and a clear draft policy when leaving a screen.
- Keep operational control and machine safety functions distinct. The safety architecture and risk assessment determine protective functions. A general-purpose touchscreen, authoring confirmation or theme conveys no safety rating.

### Validate the complete task

Use the shared machine-service state and supported actions to drive views. Exercise the authoring patterns in fixtures or simulation for connection loss, stale state, pending requests, permission changes, concurrent alarms and an attempted resume with unmet prerequisites. Test representative novices, experienced operators and maintenance staff across lighting, stance, noise and gloves. Measure mistaken actions, repeated taps, alarm-response accuracy and recovery time alongside time and task completion.
