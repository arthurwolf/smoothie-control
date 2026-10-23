# WAZER phase participation: design and implementation plan

## Goal and scope
Extend the existing, explicitly hypothetical WAZER attention world with authored phase nonparticipation for existing canonical-linked states. This supplies conditional zero demand only in named phases of a finite analytical workload. It is not observed nonuse, a documentary route, measured frequency, exhaustive controller use, or a safety judgment. No product interface changes.

## Design
Use an optional list `phase_nonparticipation` in hypothetical-panel-attention.json. Each item has `state_id`, `phase`, `basis` equal to `analyst_assumption`, and a nonempty `reason`. Rules may target only the fourteen WAZER states with existing canonical task links listed in current-score-gap-audit.json#/participation_followup/states. Do not create tasks, new frequencies, durations, UI shares or probabilities. No rules for Brother or source-only states. Existing positive participation wins only through rejection of conflicting rules, never silent override.

An authored rule assumes that this state's declared owner set is exhaustive for this phase of this selected analytical workload. Reject unknown/duplicate state-phase, foreign world, wrong basis, missing reason, and a phase with an existing binding for this state. In every generated profile and named case, also reject a rule if any of this state's declared owners has positive event_count in the selected workload. This guard preserves missing allocation as unknown when a task can happen but no screen binding was authored. A bound owner with zero events in one case does not justify an unbound rule across other cases.

Valid rules make the otherwise unbound state modelled with zero episodes and zero attention in that phase; pass the authored explanation to explicit_nonuse_reason. Do not allocate leftover owner UI, manufacture a route, or alter receipts. Preserve documentary hold configurations, all source-only/composite exceptions and all unruled phases. Steady-state can aggregate known positive and explicit-zero recurring phases; it remains unknown if any recurring phase is unresolved. Existing commissioning exclusion applies.

## Files and ownership
Worker owns only hypothetical_panel_attention.py, hypothetical-panel-attention.json and test_hypothetical_panel_attention.py. Parent owns derived outputs, publication, changelog, TODO and integration. No Git mutation, product code, source registry or historical chapter edits.

## Implementation tasks
- [x] Write real-code failing regressions: explicit close-door maintenance rule produces conditional zero; no rule stays unknown; positive-owner lift-nozzle debugging rule rejected; bound-phase conflict, unknown/duplicate/foreign state, wrong basis and missing reason rejected. Existing Brother unknown and documentary holds remain unknown.
- [x] Implement optional rule validation and per-case owner-event guard; keep default/missing list behavior unchanged. Author only rules whose absence of declared owner events is verified across all profiles/cases; record exact rules and exclusions. Keep no-rule selected-owner gaps unknown. Verify task UI/active/event budgets and existing positive raw state contributions are conserved.
- [x] Run focused regression red/green plus full research Python suite, report exact commands/counts and failures. Parent independently reviews code/data and regenerates models and bundles without rewriting historical chapters; then verifies rendered statuses and explanatory copy.

## Review focus
Empty rules preserve baseline. Positive owner in an unbound phase never becomes zero. Source-only/Brother worlds stay unchanged. Optional cases and phase vertices are guarded, not merely reference values. Recurring sum excludes commissioning and retains unresolved phases.

## Acceptance
Test counts and model input fingerprints are evidence of specific checks, not whole-goal completion. Numerical changes must be explained as authored conditional assumptions. Preserve baseline source records and historical chapter bodies. New estimates remain incomplete-source contribution scores.


## Source-task-only phase follow-up
The three existing source-task-only states (maintenance, output-check and total-cut-time) already have positive conditional bindings and source-specific owner budgets. A separate opt-in `source_phase_nonparticipation` list may name only these three states. Keep their canonical task IDs empty and keep all current positive bindings, numerical inputs and documentary classifications unchanged. This is a separate adopted workload-purpose hypothesis: the Maintenance menu represents navigation, output-check is the bounded selected test aggregate, and total-cut-time represents the authored runtime-assessment owner. Their complete documentary purpose remains unproven.

Rules use the same explicit analyst basis and owner-completeness explanation as the first extension, but their eligibility is independently validated: exact three-state inventory, WAZER conditional world, empty canonical task list, nonempty source-prefixed declared owners matching existing bindings. Reject wrong/duplicate states or phases, existing binding conflicts and any declared-owner event in every selected profile/case. Do not transfer source-specific owners into the canonical task registry or invent additional functions.

Candidate six rules: Maintenance day-to-day; Output Check setup/day-to-day; Total Cut Time setup/day-to-day/debugging. Their absence preserves unknown participation. All residual attention and task/UI/active/event receipts remain unchanged. Expected positive phases already exist; the new rules only make the remaining named phases explicitly zero within this finite workload. Brother needs a different semantic decision and is outside this change.

- [x] Add failing source-only opt-in regressions and invalid/positive-owner conflict coverage; existing first-extension tests stay intact.
- [x] Implement the separate validated list and author the six named rules with hypotheses visible in their reasons.
- [x] Run focused red/green and full research suite; independently review; regenerate against the current 642-row baseline, preserve all unrelated outputs and publish actual changes only after verification.

Verified outcome:18 explicit-zero rows and nine recurring estimates;642→615 unresolved. The full316-test suite, independent code/publication reviews, exact raw/budget conservation and both offline verifiers passed. Focused desktop/measured390CSSpx, source-image dialog/focus, relative-task disclosure and actual conditional viewer checks are recorded in source-phase-relative-publication-qualification.json. Documentary filtered-row browser check returned no rows and is explicitly unverified; its model scopes are conserved.
