# Nozzle-route sensitivity supplement

This separate analytical supplement asks how much of the inherited WAZER debugging homing budget would be attributed to the retained nozzle-clearance prompt under an explicit route hypothesis. It does not change the scoring model, owner receipts, source budgets or six unresolved nozzle results (debugging and steady-state for each of three profiles). It produces no normalized score or complete screen estimate.

## Source and inference boundary

The retained WAZER User Manual V7, PDF page 67 / printed page 61, documents the cut-file-selection sequence: “Lift Nozzle Clear of Cut Bed Obstructions” and “Press OK To Home Machine”. Confirmation initiates homing and then cut-extents checking. This establishes the prompt's function, not that every homing or recovery route visits it. The primary document is [the retained manual](sources/wazer-user-manual-v7.pdf#page=67), originally [published by WAZER](https://wazer.com/wp-content/uploads/2022/08/WAZER-User-Manual-V7.0-Web.pdf).

Restart Cut (PDF75 / printed69), ordinary pause and cancel (PDF78 / printed72), and collision discussion (PDF80 / printed74) do not establish a clearance/rehome route equivalent to file selection. Returning to file selection during recovery is a plausible authored scenario, not a documented universal route. No measured frequency or UI share follows from these pages.

## Conditional allocation family

Use only the existing `canonical:home` debugging receipt for each of three profiles and fifteen cases in `hypothetical-results.json`. Let N be inherited owner events and U inherited owner UI minutes. Let q be the hypothetical fraction taking the file-reselection clearance route. For q = 0 and q = 1:

- Prompt episodes = q × N.
- Allocated prompt UI minutes = q × 0.2 × U.
- Residual owner UI minutes = U − allocated prompt UI minutes.
- Owner event, active, UI and other-active budgets remain unchanged.

This assumes one prompt episode per selected event, equal UI burden per owner event, and transfer of the existing day-to-day clearance component's authored 0.2 UI share to debugging. The generator verifies that exact existing binding before using it. None of these hypotheses is an observation. No events or budgets are synthesized for missing cells.

The endpoints bound only this conditional allocation family. Zero means no allocation under the hypothesis, not observed screen absence. One means all inherited owner events take the hypothesized route; it is neither an empirical upper bound nor a bound on total screen attention across other owners/routes. Residual UI is unassigned by this supplement. Other homing paths remain unresolved. Complete debugging and recurring steady-state nozzle estimates cannot honestly be inferred from these endpoints.

## Reproduction and validation

Run `python nozzle_route_sensitivity.py` from this directory; the command reads existing model/spec/manual inputs and writes only `nozzle-route-sensitivity.json`. `generate_sensitivity(model, spec, source_hashes=None)` is a pure function accepting parsed inputs, so tests use small explicitly synthetic fixtures. The output contains all 90 endpoint records and three reference comparisons, plus byte hashes of the current results, spec, retained manual, generator and this method.

Run `background-run python -m unittest test_nozzle_route_sensitivity` for finite/nonnegative input, fraction range, matrix uniqueness/completeness, binding integrity, zero-budget consistency and input-preservation checks. Publication or visual acceptance is outside this supplement.
