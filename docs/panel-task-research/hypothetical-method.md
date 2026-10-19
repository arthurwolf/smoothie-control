# Hypothetical individual-state research model

Status: implementation authored. The generated requirement audit records the current qualification state. This is an analyst-authored scenario model; actual behavioral validation remains separate. The worked fixture is not the whole-catalogue result.

Implemented validation checkpoint: focused tests cover the accounting engine,
exclusive task ownership and retained-state registry. All 2,077 identities have a
declared disposition: 2,053 assumed software states, 13 aliases and 11 physical
references. The 101 analytical configurations use the same normalized machine
vocabulary as task ownership. Whole-catalogue result counts, conservation checks
and implementation fingerprints are retained in the generated result and its
verification report. These registry counts are not behavioral validation.

The offline viewer loads one configuration's result script on demand, preserves
the full case-level ledger as a separate download, and sorts only within one
selected comparator. Canonical-only task timelines are shown separately from the
retained composite model. Caller-dependent states may include their named caller
within one episode: the existing component budget is divided between them, with
no additional task budget. This is a sequential participation hypothesis, not a
claim that both views appear simultaneously or that their use was observed.

# F2. Insertion-ready modeling specification

## Specification: `hypothetical_task_state_v1`

### Purpose and claim

Produce conditional, individual-state estimates of:

1. State-use episodes per declared horizon.
2. Active human attention minutes per declared horizon.
3. A normalized frequency-and-attention index.
4. Sensitivity across a finite, named set of analytical cases.

All numerical behavioral inputs in this version are analyst assumptions unless a parameter has separate, claim-specific evidence. Documentary support for state identity or route topology does not automatically support its quantitative inputs.

The result is an analytical demand index. It is not measured popularity, population prevalence, a probability of importance, or a safety priority.

## 1. Scope and identity

Freeze the retained catalogue at **2,077 record identities across 81 interfaces** for this implementation batch. Preserve every record and its current source classification.

Each record must identify:

- Its existing `interface_id` and `screen_id`.
- Its analytical entity decision.
- Its attention owner.
- Its relationship to other representations: distinct state, viewport, crop/alias, hardware alternative, firmware alternative, module alternative, or caller-dependent surface.
- At least one compatible analytical context, or a specific unresolved identity/meaning issue.

An identical crop or duplicate representation may reference one analytical state through `alias_of`. It remains a retained catalogue record but contributes no additional demand.

A scrolled viewport can be modeled as a distinct attention state when the hypothesis actively uses it. The underlying task budget must first be allocated to the task or interaction component, so splitting one screenshot into four does not quadruple its allocation weight.

### Horizons

Maintain these separate:

- **Setup:** per commissioning episode.
- **Day-to-day, debugging, maintenance:** per 30 days.
- **Steady-state summary:** derived from the three recurring phases.
- **Conditional exceptional event:** per named event, when an event frequency has deliberately not been assumed.

Do not add commissioning attention to a monthly total without an explicit commissioning incidence assumption. Do not add a conditional hazard-response example to ordinary monthly demand without a separately declared hazard rate.

## 2. Resolve task ownership before allocating screens

Create an exclusive owner registry scoped by:

\[
(\text{model version},\text{interface},\text{configuration},
\text{machine},\text{profile},\text{phase},\text{horizon},\text{owner ID}).
\]

For each applicable task demand, select one of:

- Adopt a composite action as the owner.
- Reserve a defined subtask segment within that owner.
- Replace a composite representation with explicitly partitioned canonical components.
- Add a genuinely disjoint activity with its own declared budget.
- Record explicit nonuse or inapplicability.

**A canonical ID appearing somewhere in the crosswalk is not proof of ownership everywhere.**

The current crosswalk names 103 of the 148 canonical IDs. `canonical_owners.py` and `canonical_coverage.py` use this global represented set; `build.py` also collapses the recurring phases when deciding whether a supplemental task is covered. These tests can suppress applicable demand in a different phase or context. For example, a commissioning `home` association does not establish ownership of debugging homing. 

The new resolver must inspect the effective context and ownership boundary.

Existing composite and canonical outputs remain separate. Their source material may be adopted into the new registry, but their demand totals or route indices must not simply be added.

### Preserve event dependencies

Derive related counts from the same selected primitive assumptions.

For the supplied occasional FDM profile, choosing the midpoints of 1–8 sessions and 1–3 jobs per session gives:

\[
4.5\times2=9\text{ jobs per 30 days}.
\]

The midpoint of the already derived 1–24 job envelope is 12.5. Either could be declared as an illustrative value, but 12.5 is not the result of the stated primitive midpoint choice. Select the primitives and recompute dependent quantities consistently. Neither value is an observation. The relevant ranges and the per-job `fdm.select` action are present in the current usage projection. 

Likewise, do not apply fault probability twice when a parent count already represents affected-job episodes.

## 3. Episode and attention equations

For analytical case \(\theta\), let:

- \(e\): a stable, exclusively owned interaction episode.
- \(N_e(\theta)\): expected episode occurrences per selected horizon.
- \(b\): an exhaustive, mutually exclusive participation alternative within that episode.
- \(p_{eb}(\theta)\): conditional probability of alternative \(b\).
- \(D_{eb}(\theta)\): active human minutes per executed alternative.
- \(\rho_{eb}(\theta)\): fraction of active attention assigned to interactive surfaces.
- \(a_{ebs}(\theta)\): share of that UI attention allocated to state \(s\).
- \(a_{eb,\mathrm{unresolved}}(\theta)\): unresolved UI-attention share.
- \(\delta_{ebs}\): one if state \(s\) is explicitly assumed to receive active use in the alternative, otherwise zero.

Require:

\[
\sum_b p_{eb}=1,\qquad p_{eb}\ge0,
\]

\[
\sum_s a_{ebs}+a_{eb,\mathrm{unresolved}}=1,
\qquad a_{ebs}\ge0.
\]

Then:

\[
\boxed{
U_s(\theta)=
\sum_e N_e(\theta)
\sum_b p_{eb}(\theta)\delta_{ebs}
}
\]

and:

\[
\boxed{
T_s(\theta)=
\sum_e N_e(\theta)
\sum_b p_{eb}(\theta)
D_{eb}(\theta)\rho_{eb}(\theta)a_{ebs}(\theta)
}
\]

where \(U_s\) is **state-use episodes**, not observed visits, and \(T_s\) is active attention minutes.

Attention conservation is:

\[
\sum_s T_s+T_{\mathrm{unresolved}}
=
\sum_e N_e\sum_b p_{eb}D_{eb}\rho_{eb}.
\]

The remaining active human attention is:

\[
T_{\mathrm{other/unclassified}}
=
\sum_e N_e\sum_b p_{eb}D_{eb}(1-\rho_{eb}).
\]

That remainder is not automatically physical work or elapsed waiting.

### What must be conserved

Task ownership and attention are conserved. **The sum of state-use counts need not equal the number of task episodes.** One episode can actively use three different states; each may legitimately receive one state-use occurrence.

Within an episode, however:

- Repeating a task label cannot create another occurrence.
- Splitting a task into children cannot change its episode ID or state-use union.
- Repeating a screenshot cannot create another state.
- A zero-attention transit node does not receive an active-use count.
- Participation must be explicitly authored; it cannot be inferred from an epsilon allocation added to improve coverage.

If an executed branch has zero UI attention, it cannot simultaneously claim active use of its UI states.

### Different branch durations

The default is that alternatives redistribute the same episode budget. If omitting an optional interaction shortens the task, declare branch-specific duration or UI fraction.

Then either:

- The parent expected budget is derived from those branch costs; or
- Their probability-weighted costs must equal an already reserved parent budget.

Do not claim to preserve an imported budget while silently changing its expected total.

### Attention across devices

Sum attention across all surfaces before checking conservation, then attribute each state to its owner.

For example, within a newly declared three-minute Wi-Fi UI budget, a hypothesis could allocate:

- 0.3 minute to FluidNC `ap-mode`.
- 2.4 minutes to its external `captive-portal`.
- 0.3 minute to `conn-connected`.

The pendant receives 0.6 minute and the external surface 2.4 minutes. The total remains three minutes. These numbers are a new illustration; the external ownership is supplied evidence. 

When importing the existing `panel_fraction_range`, preserve its stated meaning. If it represented native-panel attention, external attention must come from an explicitly repartitioned active-time budget, not be added on top without accounting.

## 4. Named priors and finite authoring defaults

The following table names the additional analytical choices. “Default” means a declared reference scenario, not a most-likely or empirically calibrated value.

| Prior or modeling choice | Unit / applicability | Reference rule and required sensitivity |
|---|---|---|
| **Configuration applicability** | Categorical, per retained state and configuration | Use a compatible named world. Keep known hardware, firmware, and module alternatives separate. No configuration prevalence is required. |
| **Analytical identity** | Categorical, per record | Confirmed state, assumed state, physical reference, alias, or specific unresolved entity. Preserve source-review status independently. |
| **Episode boundary** | Categorical accounting definition | Freeze the task segment and episode identity. Subtask decomposition must not change the frequency metric. |
| **Recurring workload** | Episodes per 30 days | Inherit effective workload assumptions after ownership reconciliation. Select primitive base values and recompute dependencies. |
| **Conditional task inclusion** | Executions per parent opportunity | Required-by-this-workflow: 1. Optional reference: 0.5, named `half_participation_reference`, with feasible 0 and 1 alternatives. Use a better context-specific prior when available. |
| **Task multiplicity** | Whole-task executions per opportunity | Default 1 only when the duration covers the whole named activity. Tools, feeders, axes, or repeated attempts need explicit multiplicity or an explicitly whole-task duration. |
| **Commissioning opportunity** | Task opportunities per commissioning episode | One opportunity for an applicable whole task; inclusion is separately required, optional, or omitted by the selected workflow. Never derive this from monthly frequency. |
| **Recurring phase allocation** | A coupled simplex | Reinterpret the selected new-ledger root as one aggregate recurring budget; use equal shares across its permitted recurring phases as the reference, with feasible vertices as alternatives. |
| **Phase duration transfer** | Active minutes per execution | Initially inherit the effective task duration across phase slices as an explicit transfer assumption. Phase-specific overrides require a corresponding budget recalculation. |
| **Active duration** | Human-active minutes per execution | Reuse the current task estimates where their boundaries match. New or revised durations require an explicit local rationale and tested alternatives. |
| **Attention destination** | Fraction of active attention | Declare native, external, and other/unclassified allocation consistently. Do not silently reinterpret native-panel fractions. |
| **Participation alternative** | Conditional probability | Declare required and optional state participation. Equal probabilities are permitted only for explicitly reviewed exchangeable alternatives. |
| **State attention allocation** | Fractions, or relative allocation weights | Allocate within each feasible branch. Explicit fractions are preferred where the task anatomy is clear. Templates below are permitted. |
| **Score preference** | Dimensionless weight | Frequency weight 0.65; test 0.30, 0.65, 0.90. This is a value choice, not a discovered behavioral coefficient. |
| **Reference scales** | One episode and one minute per selected horizon | Use \(u_0=1\), \(t_0=1\); convert these scales with the data if changing units. |
| **Hypothetical profile mixture** | Shares of modeled machine-months | Equal; occasional-heavy 0.7/0.2/0.1; production-heavy 0.1/0.2/0.7. Actual user prevalence remains unknown. |

### A usable attention template

After reviewing a state’s role within a task, the researcher may use these **relative allocation weights**:

- Glance or confirmation: 1.
- Reading or comparison: 2.
- Editing or diagnostic interaction: 4.

Normalize the weights within the relevant task component and feasible branch. These weights do not establish that editing actually takes four times as long as confirmation. Include a flat-weight sensitivity case and context-specific overrides.

Do this **after** allocating attention to task components. Four screenshots of one editing component must not turn weight 4 into weight 16.

Also normalize within branches before averaging branches. With one required glance of weight 1, an optional editing state of weight 4, participation probability 0.5, and a one-minute budget in either branch:

\[
T_{\mathrm{glance}}=0.5(1)+0.5(1/5)=0.6,
\]

\[
T_{\mathrm{editing}}=0.5(4/5)=0.4.
\]

Normalizing the probability-weighted weights \(1\) and \(0.5\times4\) would instead give \(1/3\) and \(2/3\), which describes a different model.

## 5. Close the phase gaps through explicit analytical choices

The current 15-task inventory contains 32 applicable task-phase pairs, leaving 17 additional phase models beyond the single legacy owner per task. The separate 393-root/849-vector output contains per-root alternatives, and `phase_sensitivity.py` deliberately selects no default. Those vectors are not 849 complete, jointly specified workload worlds. 

Use the following reference partition for the new ledger’s recurring roots:

| Applicable recurring phases | Current task IDs | Reference shares |
|---|---|---|
| Day-to-day / debugging | `cancel`, `exclude-object`, `mdi` | 1/2, 1/2 |
| Day-to-day / maintenance | `production-reports`, `program-archive` | 1/2, 1/2 |
| Debugging / maintenance | `panel-input`, `resin-exposure-diagnosis` | 1/2, 1/2 |
| Maintenance | `fdm-dynamics`, `machine-limits`, `sensors`, `software-update` | 1 |
| Debugging | `network-address` | 1 |
| Day-to-day | `pnp-vision`, `rotary-register` | 1 |
| Day-to-day / debugging / maintenance | `emergency` | 1/3 each **only if a recurring hazard-response root is explicitly modeled** |

This is a new assumption that the selected frequency represents **one aggregate recurring root**. The old phase-labeled frequency was not already established as such a total.

For root frequency \(F_t\), shared duration \(D_t\), shared UI fraction \(\rho_t\), and phase shares \(q_{t\phi}\):

\[
F_{t\phi}=F_tq_{t\phi},
\qquad
B_{t\phi}=F_tD_t\rho_tq_{t\phi},
\qquad
\sum_\phi q_{t\phi}=1.
\]

Reuse `phase_partition.py::monthly_phase_slices()` for this conserved operation. Do not add these slices to the old owner’s totals.

The **60 missing commissioning roots** need locally authored commissioning parameters. They do not need observations. Required inclusion means required by the selected hypothetical workflow, not universally mandated by canonical phase membership.

For actual emergency response, use a routine scenario with no hazard event and, where useful, a separately labeled **conditional hazard-response episode**. A count of one per conditional event is not a hazard rate and must not enter ordinary commissioning or monthly totals without an additional rate assumption. Safety consequence remains separate from frequency.

Finally, the ownership review must cover all applicable combinations in the 163-task inventory, not only these 15 known gaps.

## 6. Normalization and aggregation

For a declared comparator group, freeze:

- Analytical entity identities, with aliases deduplicated.
- Compatible configuration cases.
- Profiles and tested parameter cases.
- Phase and horizon.
- Attention-owner scope.
- Reference scales and score weights.

Use the same denominators across the profiles and cases being compared:

\[
L_U=
\max_{\theta\in R,\ s\in E_\theta}
\log\left(1+\frac{U_s(\theta)}{u_0}\right),
\]

\[
L_T=
\max_{\theta\in R,\ s\in E_\theta}
\log\left(1+\frac{T_s(\theta)}{t_0}\right).
\]

Then:

\[
\boxed{
I_s(\theta,w)=100\left[
w\frac{\log(1+U_s(\theta)/u_0)}{L_U}
+
(1-w)\frac{\log(1+T_s(\theta)/t_0)}{L_T}
\right].
}
\]

A component with a zero reference denominator contributes zero; report that no demand exists for that component. Do not divide by zero or silently renormalize the weights.

### Comparator rules

- The default local comparator spans one interface/machine/attention-owner scope and phase/horizon, across the declared profiles and compatible alternatives.
- A score of 80 under one comparator is not automatically comparable to 80 under another.
- Atlas-wide sorting requires an additional common reference group covering the compared interfaces under the same phase/horizon and metric definitions.
- Do not import isolated route normalizers or average already normalized type/route indices.
- A new case outside the frozen reference requires reference regeneration and a versioned result; do not silently clip an out-of-reference value to 100.

The current implementation’s profile-specific and isolated-route normalizers therefore cannot be reused as universal per-state comparators. 

### Aggregate raw demand first

With exactly one phase per owned episode:

\[
U_s^{\mathrm{steady}}=
U_s^{\mathrm{daily}}+U_s^{\mathrm{debug}}+U_s^{\mathrm{maintenance}},
\]

and similarly for \(T_s\).

If an alternative implementation permits one episode across several phases, it must compute the state-use **union** across those phases instead. Summing duplicated phase involvement would inflate \(U_s\).

For hypothetical profile weights \(\lambda_p\):

\[
U_s^{\mathrm{mix}}=\sum_p\lambda_pU_{sp},
\qquad
T_s^{\mathrm{mix}}=\sum_p\lambda_pT_{sp},
\qquad
\sum_p\lambda_p=1.
\]

Normalize those mixed raw values afterward. Averaging normalized scores is generally a different calculation.

Also report modeled attention shares where useful:

\[
A_s=\frac{T_s}{\text{total modeled UI attention in the stated scope}}.
\]

Include unresolved attention in that denominator when present. The importance scores themselves do not sum to 100.

## 7. Finite uncertainty policy

Freeze a finite case registry containing:

1. A selected reference case.
2. Coherent low/high workload cases, recomputing dependent counts.
3. One-at-a-time alternatives for declared **primitive parameter groups**.
4. Feasible participation and phase-simplex alternatives.
5. Flat and role-weighted attention cases.
6. Compatible configuration alternatives.
7. Independent setup-intensive and fault-intensive cases.
8. The three declared frequency weights and, where presented, hypothetical profile mixtures.

A grouped simplex is varied jointly; its coordinates are not independent sliders.

Each case must evaluate the whole applicable model with one selected allocation for every owner. Do not treat unrelated per-root vectors as complete scenarios or add their demands.

Report:

- Selected-case score and raw quantities.
- Minimum and maximum over the **tested case set**.
- Rank range within a compatible comparison set.
- Top-quartile membership as “in \(x\) of \(y\) named cases,” not a probability.
- The assumptions responsible for material rank changes.

These are tested scenario ranges, not confidence intervals or exhaustive mathematical bounds over every possible parameter combination.

# F3. Acceptance checklist and implementation boundary

## 1. Correct the coverage denominators

There are three separate questions:

1. Is every retained catalogue record accounted for?
2. Does every interpretable candidate have a compatible analytical result?
3. Is every required configuration/profile/phase combination computed or explicitly inapplicable?

Under the current reconciliation, the 13,230 existing scenario-record combinations decompose as follows, before additional version/configuration filtering:

| Current disposition | Combinations |
|---|---:|
| Physical references | 60 |
| External captive-portal surface | 24 |
| Explicit Snapmaker module exclusions | 48 |
| Currently eligible native candidate combinations | 13,098 |
| **Total** | **13,230** |

Thus “0 complete scores out of 13,230” includes legitimate N/A cases in the apparent missing-score denominator. Recompute eligibility after the new configuration cases are introduced. Keep this separate from the unique-record count of 2,077. 

Likewise, the 1,213 composite-covered states and 397 canonical-covered states are not disjoint counts. Their sum is not unique coverage, and their demand cannot be added without the new ownership decisions.

## 2. Bounded inventory obligations

The implementation batch must finish these finite inventories:

1. **All 2,077 retained identities:** one global disposition each, including aliases and physical references.
2. **All 2,067 candidate states:** a meaningful compatible modeled context, explicit analytical nonuse, external ownership, or a specific identity/semantic hold.
3. **All declared applicable task contexts from the 163-task inventory:** modeled owner, subsumed component, explicit nonuse, or inapplicability, including effective profile/configuration differences.
4. **The 15 known phase-gap tasks and 60 commissioning roots:** selected analytical assumptions in the new ledger.
5. **A finite configuration cover:** enough compatible cases to represent retained alternatives; no demand to enumerate every imaginable machine configuration.
6. **A finite sensitivity registry:** complete jointly evaluated cases, not unintegrated root fragments.

A state with zero demand in one workload remains modeled if its zero follows explicit assumptions. Absence of a mapping is not such an assumption.

If an eligible function is genuinely absent from the canonical inventory, add a named screen-driven task or subtask and its ownership decision. Do not create an independent full-budget task for every screenshot.

## 3. Missing facts versus authorable assumptions

| Item | What is needed now |
|---|---|
| State identity, recorded conditions, existing source edges | Use actual local records. Do not invent documentary support. |
| Narrow hardware/reference ambiguity | Inspect the parent’s exact originals; retain a specific hold if unresolved. |
| Full numeric values for the other 41 scenarios and supplemental owners | Consume the parent’s existing local files. The clarification supplies their contracts and one complete scenario, not all numerical rows. |
| Task rates, inclusion, commissioning counts, duration transfer | Analyst may author these now with units, scope, and rationale. |
| State participation, optional paths, attention allocation | Analyst may author these now without claiming observed visits. |
| Configuration or user-profile prevalence | Remains factually unknown; hypothetical mixtures are permitted. |
| Actual elapsed action durations | Remain unknown unless supported. They are unnecessary for this active-attention index. |
| Browser rendering acceptance | Requires an actual permitted render. The current refusal remains a verification limitation. |

This distinction closes authorable gaps while preserving factual limits.

## 4. Mandatory semantic and numerical tests

The following are acceptance gates for the new implementation:

- **Identity and references:** reject unknown catalogue IDs, task IDs, owner IDs, parameter references, duplicate identities, and cyclic aliases.
- **Configuration:** reject physical references and incompatible states in active participation sets. Test both directions of the Snapmaker FDM/laser exclusion.
- **Ownership:** reject duplicated reservations and additions of mutually exclusive composite/canonical representations. Shared parent/child work must have one time owner.
- **Conservation:** branch probabilities sum to one; attention shares plus explicit residual sum to one; reserved budgets equal allocated budgets.
- **Units:** recurring and commissioning/event horizons cannot be combined silently. Fractions stay within 0–1; counts and minutes are finite and nonnegative.
- **Participation:** positive active use must have an explicit task-linked assumption and attention allocation. Zero-attention transit cannot inflate \(U_s\).
- **Decomposition invariance:** splitting a task into labels or duplicating a crop leaves total attention and state-use counts unchanged.
- **Phase conservation:** the selected recurring phase slices preserve their root totals. Setup remains outside the monthly simplex.
- **Normalization:** compared cases use identical reference denominators; zero denominators are handled explicitly; indices remain within 0–100 for the declared reference cases.
- **Missing versus zero:** `estimated` and `explicit_zero` results contain numeric metrics; N/A and unresolved results retain nulls and reasons. Unresolved records are not removed from coverage.
- **Uncertainty:** reported ranges reproduce the named cases and are labeled as tested sensitivity. Configurational N/A is never converted to a low score for ranking.
- **Completion:** completion flags are derived from outputs and checks. A manually supplied Boolean is not proof of completion.

Missing analytical parameters fail the authoring gate. They do not qualify automatically as irreducible uncertainty.

## 5. What the offline HTML must show

For **every retained record**, the research document should include:

- Its image, title, category/type, and source/provenance description.
- Its analytical identity and representation relationship.
- Applicable configuration, profile, phase, horizon, and attention owner.
- Its hypothetical score, raw state-use episodes, and attention minutes—or an explicit zero/N/A/hold.
- Selected assumptions and links to the task/owner allocation.
- Tested score/rank sensitivity and the comparator identity.
- Existing partial-route support separately from quantitative assumption status.
- Actual-use and prevalence limits without implying those have been measured.

Physical references remain visible in the catalogue. External states retain their correct owner. Aliases reference shared demand. Generic/caller-dependent dialogs obtain demand from their callers, not a free-standing message-frequency budget.

The four ordered task lists must also remain visible with action frequency and active-time estimates. Their order is an analytical workflow, not a validated operating procedure or wall-clock schedule.

The current packet reports browser local-document access refusal and source/structural checks only. That remains the rendered-verification status; it must not be converted into visual acceptance. 

### Verification performed for this review

I checked the supplied current code and projections, and calculated the JSON fixture across seven cases and three weights. The fixture passed JSON round-trip, reference, parameter-bound, participation, attention-conservation, and fixed-normalization checks, plus structural validation for the schema keywords used through a local validator. All 21 weighted evaluations were within 0–100.

These checks validate the inline fixture. They do not constitute repository integration tests or browser acceptance.

---


## Source-specific WAZER replacement world

The eight reviewed WAZER V7 functions are modeled as an alternative to the generic other-CNC world, never an additive supplement. Four disjoint roots cover tank cleaning, water seals, abrasive-flow measurement and tank-water-level setup. Four components specialize daily cleaning, stock/bed inspection, input checks and material-parameter assessment. Input checks partition purpose across owners; hose-end O-rings are excluded from the separate water-seal root.

The executable specification is `hypothetical-waterjet.json`. Runtime per cut, idle cleaning, fault triggers, component durations and attention fractions are analyst assumptions, not observations. A prescribed four-runtime-hour service interval produces expected opportunities using assumed uniform carry-in service age; it does not establish observed adherence. Before/after-cut bed observations share one cut group. Test cuts are included in the cut count, not added again.

Reservations remove a declared fraction of already-scaled parent active and interactive budgets before adding components. Case-specific receipts expose baseline, removed and added budgets. Owner event counts use an explicitly assumed nested-event union; derived duration and attention fraction are calculated after selecting a scalar sensitivity case. Timeline ranges are marginal summaries, never jointly multiplicative inputs. Setup remains separate from recurring demand.

Three profile scenarios contribute twelve source-specific phase lists while preserving the 168 generic canonical lists and all existing screen scores. There is no compatible WAZER screen graph: interactive attention remains unresolved and screen results remain null. This eight-function review does not qualify every generic other-CNC capability for WAZER or exhaust the manufacturer manual.


## Source-supported task expansion

Seven additional task definitions distinguish digitising geometry, measurement-result output settings, plotter output defaults, palette mapping, page geometry, device data-sharing choice and service diagnostic tests. Primary evidence establishes the controls or task existence; the zero-inclusive workload envelopes remain analyst assumptions without observed frequency, duration or prevalence. Original 148 task rows are preserved. Fanuc CUSTOM and HP Demo Plots are held as unresolved functions, with no task allocation or numeric importance; unknown behavior is not explicit nonuse. Source-specific applicability and machine/PC boundaries remain mandatory.


## Source-qualified allocation hold: Prusa SL1 area-fill

The retained official SL1/SL1S menu article lists Area Fill Threshold, Above Area Fill Threshold Settings and Below Area Fill Threshold Settings as siblings under conditional Print settings (article lines157–165). The graph and documentary images now preserve that sibling hierarchy. A separate threshold destination, its contents and its return path remain unestablished.

The isolated `resin-prusa-sl1-area-fill-entry` route is explicitly held. Its authored probabilities and weights remain preserved, but it emits no state allocations or coverage: all parent panel minutes remain unresolved. This is unknown participation, not zero use or a verified importance score. See `prusa-sl1-route-review.json` for primary evidence and qualification limits.


## Conditional WAZER and Brother state-attention worlds

`hypothetical-panel-attention.json` declares two **analyst-authored, mutually
exclusive** workload selections. `wazer_v7_conditional_attention_v1` draws from
the existing WAZER V7 scalar replacement receipts plus two narrow local roots:
one selected Output Check and one runtime service-due review. The original
screenless `wazer_v7_ownership_v1` object and the qualified partial
file-selection allocation remain separate. `brother_xe9989_conditional_attention_v1`
adopts the existing 23 Brother composite actions exclusively for a built-in
pattern route with exactly one category decision. It neither imports canonical
owner totals nor upgrades the qualified partial pattern-selection allocation.
The two original `:documentary-hold` configurations remain empty and preserve
their unresolved results.

The WAZER world explicitly assumes **door open before Start**. The close-door
prompt is required only in that conditional world. The source documents the
prompt as conditional; its prevalence, installed configuration, human attention
and rates remain unknown. The inherited tank workload uses runtime divided by
four hours plus net idle cycles. The manual also instructs after-each-cut tank
cleaning. This unresolved schedule discrepancy means the inherited workload is
not a complete manufacturer-compliance schedule; the attention layer does not
silently change it.

Each owner-part receipt has selected event count `n`, active budget `A`, and UI
budget `B`. Component shares reserve fractions of `B`, never fractions of
machine elapsed time or another owner's physical work. Required members take
sequential attention within that reservation; role weights divide a component
without changing its total. Optional members use a named joint cohort (0,
0.5, or 1 in explicit sensitivity cases). If absent, their reserved UI stays
unresolved. A zero-UI physical part retains its active budget and yields zero
screen visits. Parts with different counts use count-proportional intervals
inside the owner event union; a state repeated in two parts counts once in an
overlapping owner episode. Alias screenshots resolve to one canonical state.
For each owner, phase and case, allocated plus unresolved UI equals selected
`B`, while UI plus other active work equals selected `A`.

The selected source and composite cases use coherent scalar drivers, duration
and UI fractions. Marginal low/reference/high timeline triples are display
envelopes and must not be multiplied together to invent a joint case. Each
conditional action exposes a scalar `reference_metrics` receipt with
`occurrences`, `active_minutes`, and `ui_minutes`; `source_model_id` and
`conditional_world_id` identify the selected alternative. The Brother
provider selects sessions, jobs per session, new-pattern share, fault share and
monitoring checks before deriving dependent counts; it separates base effort
from the profile multiplier before choosing a duration endpoint. Setup means
one commissioning episode; recurring phases use separate 30-day horizons.
Profile prevalence and observed behavior remain null.

A conditional state has numerical demand only in phases with explicit
owner-part bindings. A missing phase stays unknown, and a complete steady-state
score exists only if every recurring phase is authored. Zero is reserved for
an explicitly bound state with zero selected demand in a named case. Scoring
uses the existing log-normalized state-use and attention formula with the
selected 0.65 frequency weight; denominators are fixed across profiles and
cases only within the same interface, machine, attention owner, phase,
**conditional world**, and horizon. Scores are authored task contributions,
not complete source-supported importance, empirical priority or a population
frequency.

The offline viewer and result emitter must select one world before assembling
timelines, show `reference_metrics` as the reference totals, keep null phases
visibly distinct from explicit zero, and show owner-part residuals and source
limits. Existing canonical timelines and original WAZER source timelines remain
separate; conditional timelines retain `source_model_id` so they cannot be
counted as legacy canonical actions. Source identity, numeric model checks,
projected data and actual desktop/mobile rendering require separate acceptance.
