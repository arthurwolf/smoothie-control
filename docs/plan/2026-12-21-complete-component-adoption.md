# Finish component adoption across Smoothie Control

**Keep working until every completion check below passes.** The 15-screen pilot is the starting point. The next agent owns implementation, verification, evidence and correction of failures through completion. Apply [the original plan](2026-12-20-component-adoption.md) in full, including its 114 named kinds. This continuation adds explicit coverage checks, persistence and a minimum gallery size. It takes precedence if the two plans differ.

**Working rule from Arthur, 2026-12-26.** While any build, render or test runs, keep implementing an independent change or verification tool. Preserve the running snapshot and collect its result when available.

## What remains open

The pilot changed 13 operator destinations and two printer demo destinations. It recorded 67 replacements and two new headings, counting layout variants. Twelve destinations appeared in the initial gallery. None of these totals establishes a complete review. Recheck all 15, including the three Universal Large destinations. Preserve the restored Live inputs design with rounded surfaces, centered muted captions and larger values.

The previous inventory found 933 operator files, 38 demo files and 12 examples, including eight manual examples. Resolving 455 aliases left 528 authored destinations and 2,456 declared route and parameter cases. With 114 kinds this gives **60,192 destination × kind pairs**, before runtime screens and variant-specific decisions. These numbers are reconciliation points. Explain every change. The live sources define the required set.

## Work continuously

- Read the project instructions, screen design rules and both plans. Use the existing component adoption section of docs/TODO.md. Maintain one active item and durable progress under docs/plan/component-adoption/. Record the next unresolved case, source versions, completed evidence, outstanding failures and exact rerun commands.
- On entry or recovery, inspect the ledger and actual files. Reuse evidence only when its inputs and relevant dependencies still match. Resume the earliest unfinished case. Avoid rebuilding completed infrastructure or restarting the pilot.
- Review opportunities across all six categories first. Then work through bounded batches of actual operator tasks. For each batch inspect, compare, implement, regenerate, exercise, correct, publish evidence and immediately begin the next. Keep independent work moving while checks run. A checkpoint, a successful batch, an interrupted test, a large evidence count or context compaction never ends the goal.
- Do not ask for routine approvals or end a turn to invite continuation. Repair failed tooling, retry failed checks and follow the project's monitoring rules. If a necessary external decision or permission genuinely prevents all remaining progress, preserve the open goal and report the exact obstacle, evidence, attempted recovery and remaining cases. Never declare success with an unmet requirement.
- Work directly and economically. Use an advisor only for a contribution you cannot make yourself. Avoid dynamic workflows and sub-agents unless they add no significant token cost. Save tokens by reusing checked work and processing structured evidence, never by dropping coverage.

## 1. Establish the denominator

Use [inventory.py](component-adoption/inventory.py), [routes.py](component-adoption/routes.py) and [contexts.py](component-adoption/contexts.py) as starting points. Preserve the original before and pilot after directories. Generate fresh snapshots separately. Check the registry against individual definitions and loader behavior. Compare against the old screen inventory, gallery and current generators. Include new active kinds and screens.

Trace all 11 interface families, shared libraries, firmware, demos, standalone and manual examples, generated variants, runtime-created screens and callers. Include gesture handlers, recovery, capability placeholders and any other runtime paths discovered. Resolve package-relative links from shared screens in the calling interface. Record arguments, inherited settings, entry and return paths. List fixtures, historical copies, showcases, archived components and unsupported C6 separately. Leave C6 untouched.

Build the supported matrix from actual selectors, capabilities and contracts. Start with all 20 recorded display presets. Include size overrides and boundaries, shapes, orientations, themes, supported controls, parameter combinations and reachable states. Record why excluded combinations cannot occur. Preserve reproducible before views before editing each source. Recover missing historical views from verified source snapshots or label a later baseline accurately. Never reconstruct a supposed before image by hand.

## 2. Require decisions in both directions

- **Component first.** For every kind inspect its definition, expansion, binding requirements, data availability, input paths, size limits and actual behavior. Revisit both proposals in [the original gallery](../component-pairs.html) for every matching kind. Reconcile the previous 212 proposals and eight active kinds without proposals. Seek additional uses throughout the project.
- **Screen first.** Inspect every destination in the interactive renderer. Identify the operator's next decision, readings, available actions, risks, feedback and return path. Reopen every previous retain decision. Examine alternatives for ordinary text, containers, buttons and existing components. Compare plausible alternatives visually in relevant sizes and states.
- **Cross-reference.** Keep a machine-readable ledger keyed by stable destination and kind, with linked case records for differences by caller, variant, size, state and input. Record the observed facts, source references, candidate, benefit or concrete reason against, decision, affected instances, comparison and test evidence. Start unreviewed. A pair closes only as implemented and verified, already adequate with evidence, or unsuitable with a specific checked reason. Missing bindings, failed renders and untested candidates stay open.
- Shared rules require the predicate, facts checked for each member and an explicit membership list. Prove equivalent rendered content, behavior and context before sharing evidence. Filenames, keyword matches, missing markup and common templates alone prove no decision. Check whether real data exists beyond what the current screen displays.

## 3. Implement and verify every useful improvement

Apply each accepted change everywhere the same need exists. Edit generators and shared sources at their authoritative location. Regenerate in isolation and preserve concurrent work. Check every affected caller and derived output. Preserve units, exact entry, permission checks, confirmation, target identity, focus, selection, drafts, scrolling and navigation. Use real supported bindings. Label simulated fixtures. Never actuate machinery.

Render the full supported matrix before and after. Inspect every distinct outcome. Verify clipping, contrast, readable values, missing data, action reachability, empty and populated lists, busy, stale, denied, disconnected, error and recovery states where applicable. Exercise touch and supported physical controls in simulation, including focus reveal, return, resize and draft retention. Compare outbound requests and verify blocked actions send nothing. Run required compilation, generation, interaction, native and browser regression checks. Repair and rerun failures. Distinguish simulated, native and physical evidence.

## 4. Publish hundreds of changes in HTML

Update [the comparison gallery](../component-adoption-gallery.html) and [the review record](../component-adoption-review.html) in docs/. Preserve prior chapters and append results as batches finish. Follow the offline documentation rules. A Markdown report alone cannot satisfy this request.

**Show at least 300 distinct verified changes as before/after pairs, with more where useful.** This is a minimum evidence sample. The exhaustive review continues beyond it. Do not require a change on an unsuitable screen or force a kind into the interface.

- Give each comparison a stable ID linked to an implemented change, component kind, interface, route, task, size, state, source revision, operator benefit and verification. Use actual matched renders with identical inputs, data, theme and dimensions. Show the previous and current result side by side. Make both images openable at full resolution.
- Count one materially distinct change once. A second size, state or caller counts separately only if it demonstrates a different implemented improvement with its own explanation and evidence. Repeated generated copies, aliases, crops, theme swaps, unchanged pixels, duplicate pairs and multiple labels for one change add zero. Prior comparisons count only after revalidation against current work. An intentionally preserved appearance can have its own record outside the visual count.
- Group by kind and provide filters by category, interface and task. Cover every adopted or expanded kind, distinct use pattern and contrasting layout. Show how many examples are visible and how many qualify. Keep the gallery usable with hundreds of images through local thumbnails and on-demand full views. Check offline loading, links, keyboard controls, zoom and mobile layout.
- Link the exhaustive screen, component, proposal, decision, change and test records from the review page. Report unique destinations separately from caller paths, replacements separately from additions, and direct, nested and rendered counts separately by kind, category and scope. Publish the evidence shortfall if fewer than 300 qualify. Reopen missed opportunities and continue. If exhaustive review genuinely cannot support 300 useful changes, document the conflict for the user and leave the requirement unmet. Never pad the gallery or silently relax the threshold.

## 5. Final audit and stopping rule

Build and run a repeatable checker that derives expected sets independently from current sources. Compare exact keys in both directions. Equal totals can hide duplicates and omissions. Test the checker against a missing pair, a duplicate comparison, a broken evidence link and a stale source. Require failure in each negative test. Publish the command and results. Human visual assessment remains necessary.

- [ ] Every current kind, category, destination, caller, variant, runtime route, original proposal and supported matrix case is accounted for. All scope differences and exclusions have evidence.
- [ ] The expected pair set matches the reviewed set exactly. Every case maps to a valid decision and current evidence. Zero unexplained gaps, stale records, unresolved candidates or unverified implementations remain.
- [ ] Every clear improvement has been applied everywhere relevant. Recheck every unused kind against its strongest real opportunities. Challenge repeated rejection reasons and narrow adoption across a few kinds. Record the counterexamples inspected.
- [ ] All required builds, interaction checks, regression checks and visual inspections pass on the final sources. Counts reconcile to actual changes. Both HTML pages work offline and the gallery has at least 300 qualifying comparisons.
- [ ] Recompute the final inventories after the last edit. Resolve any drift, rerun affected checks and publish final totals, paths and limitations.

**If any box is unchecked, take the next unfinished action immediately. Only close the goal when all boxes pass.**
