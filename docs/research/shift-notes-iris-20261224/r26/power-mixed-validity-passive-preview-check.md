# R26-POWER — distinguish zero, stale and missing readings

**Source audit only; six frames not run.** On a tiny panel, a dash replaces the explicit “No reading” wording used on larger panels. Test whether an actual zero still reads as a measurement and whether a stale reading remains recognizably stale instead of looking like a fresh value. This is a presentation check, not a claim about physical power, isolation, readiness, or any operating decision.

[Six frozen artificial cases](power-mixed-validity-passive-preview-stage.json) pair a 256×144 rectangular panel with 800×480. Static selectors choose priority 20 and 9 respectively. Safely preview the same data at each size: a valid zero against an old observation, the reverse, and an invalid-unit versus unknown pair. Their expected labels are explicit in the fixture; all outcomes remain **not run**.

## Acceptance checklist (not yet executed)

- Verify source hashes, route alias, actual engine resolution and computed viewport; if changed, freeze a separate version.
- With the isolated passive preview clock fixed at 13,000 ms, verify that the selected metric alone reads `0 V` or `0 A` and the other reads `Stale · 12 s`. Neither old numeric value may appear as a current measurement. Unknown power-state text stays unknown/dash; it must not acquire a physical meaning.
- In the invalid-unit/unknown case expect dashes (tiny) or “No reading” (wide), not the synthetic numeric value with a misleading unit. If dashes are ambiguous to a cold reader, record the observed issue before proposing a fix.
- Capture actual viewport frames; inspect text, metric/label association, clipping and whether all three metrics are visible or clearly reachable in the passive preview. Record exact bounding boxes and screenshot hashes. Preserve failures and distinguish absent evidence from a failed rendering check.
- No connection, machine commands, Refresh/Stop activation, changes to authority, firmware, production YAML or source. Never interpret a reading as permission to operate. Do not run until independent guarded admission. Do not add a completed operator story or original proposal credit until the separate required evidence exists.

Prior R24-S14 recorded all three readings unavailable (same source SHA); this fixture instead checks mixed validity/zero and invalid units at tiny and wide sizes. R26's historical nine-case plan and R31 staged pairs are not modified. No new visual proposal, rendering, or heavy local work performed.
