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
- [ ] Write real-code failing regressions: explicit close-door maintenance rule produces conditional zero; no rule stays unknown; positive-owner lift-nozzle debugging rule rejected; bound-phase conflict, unknown/duplicate/foreign state, wrong basis and missing reason rejected. Existing Brother unknown and documentary holds remain unknown.
- [ ] Implement optional rule validation and per-case owner-event guard; keep default/missing list behavior unchanged. Author only rules whose absence of declared owner events is verified across all profiles/cases; record exact rules and exclusions. Keep no-rule selected-owner gaps unknown. Verify task UI/active/event budgets and existing positive raw state contributions are conserved.
- [ ] Run focused regression red/green plus full research Python suite, report exact commands/counts and failures. Parent independently reviews code/data and regenerates models and bundles without rewriting historical chapters; then verifies rendered statuses and explanatory copy.

## Review focus
Empty rules preserve baseline. Positive owner in an unbound phase never becomes zero. Source-only/Brother worlds stay unchanged. Optional cases and phase vertices are guarded, not merely reference values. Recurring sum excludes commissioning and retains unresolved phases.

## Acceptance
Test counts and model input fingerprints are evidence of specific checks, not whole-goal completion. Numerical changes must be explained as authored conditional assumptions. Preserve baseline source records and historical chapter bodies. New estimates remain incomplete-source contribution scores.
