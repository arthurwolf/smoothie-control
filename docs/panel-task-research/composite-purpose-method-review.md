# Independent composite-record method review

Research proposal, 2026-10-20. The browser model/backend was unverified. This review used a frozen research packet, not independent inspection of original manuals. It does not resolve classifications or calibrate demand. Parent checks confirm seven unchanged record pairs and valid existing type hints; rendered integration remains pending.

## A — Methodological assessment

**Keep the current classifications and purpose holds unchanged, but represent more than “mixed purpose: uncertain.”** The packet supports a distinction between a record whose several functions are understood, a record that aggregates several screens or variants, and a record whose actual function remains unknown. Those conditions call for different research descriptions and different next evidence checks.

My recommendation is to preserve the existing category/type pair as the record’s current catalogue placement, while adding a **scoped description of its documented functions and representational boundaries**. That description can support two-level browsing without creating additional screen identities, accepting new primary classifications, or allocating demand to facets.

The other necessary methodological correction is to interpret *primary purpose* consistently. A primary purpose can be an evidenced organizing function encompassing several tasks. It does not require a measured majority of visits or attention, and it does not require every secondary control to fit the type exclusively.

### A1. What the supplied evidence can support

There are different kinds of authority within this packet:

| Evidence | Appropriate use in this review | Limit |
|---|---|---|
| Current category/type definitions and purpose-review contract | Establish the meanings of types and the requirements for accepting a purpose decision | Do not independently establish what a particular product displays |
| Current catalogue and effective review records | Establish the retained identity, current pair, active uncertainty and review history | An inherited `screen-state` or `confidence: high` value does not independently verify the entity or purpose |
| Exact-source follow-up notes, with versions, hashes and locators | Support provisional distinctions between direct controls, information, destinations, modes and documentary aggregates | The reported source checks are not independent examination of the originals in this consultation |
| Titles, generic features, source-kind labels and reconstructed images | Supply context and identify further questions | Cannot override stronger findings or establish an unknown screen body |
| Prior Marlin review | Supply a relevant consistency argument about organizing purpose and mixed functions | Does not independently qualify another screen or reopen Marlin’s individual decision |

This distinction matters in the current inventory. All 86 unresolved records are paired with effective purpose uncertainty, and their entity status remains `legacy-unverified`. Their inherited `screen-state` labels therefore describe candidates in the catalogue, not 86 independently established, distinct native UI states. The current review records also take precedence over older follow-up wording when those differ. composite-purpose-method-packet

### A2. Multiple tasks do not necessarily imply multiple primary purposes

Several existing definitions deliberately encompass more than one operation:

- `configuration / machine-settings` includes machine/controller parameters, axes, options and persistent operating defaults.
- `jobs / job-control` covers preparation, execution, monitoring, control, completion, queues and recovery.
- `materials / tool-management` encompasses registration, changes, offsets, wear and magazines.

Consequently, “the screen supports several tasks” is not a sufficient reason to reject an existing type. The relevant question is whether the documented operations share an organizing function at the **scope of the retained record**.

The prior Marlin review identifies the corresponding consistency problem: accepting one screen’s organizing purpose despite secondary functions, while holding another solely because its functions are diverse, applies different standards. Its argument that `machine-settings` remains a credible interpretation for a varied configuration menu is methodologically relevant here; it does not resolve any of the six current cases. composite-purpose-method-packet

The converse also holds: a broad definition cannot absorb any nearby function. A separately documented program simulation does not become a machine-setting edit merely because its tab shares an access key with Settings.

Some definitions impose explicit primary-function restrictions:

| Existing type | Restriction that the proposed representation must preserve |
|---|---|
| `process / lighting-output` | Direct illumination control must be the primary mixed-screen function for whole-screen assignment; otherwise it remains a secondary feature |
| `overview / live-video` | Main viewing purpose and the stated mixed-viewer dominance condition must be established |
| `materials / consumable-inventory` | Primary stock-record management must be established; its exclusions remain applicable |
| `programs / pattern-composition-editing` | Integrated whole-job preparation remains subject to the explicit `job-control` boundary |
| `interaction / entry` | A reusable input surface is required; an ordinary numeric field inside a domain screen is insufficient |

A facet description can therefore say that a screen contains a light control without asserting that the whole screen qualifies as `lighting-output`. **Descriptive correspondence and accepted screen classification must remain different relationships.**

“Dominant” should be justified through the documented organizing function where the definition requires it. Neither a control count nor an assumed attention percentage supplies that justification.

### A3. A selector or hub requires positive navigation evidence

The definition of `overview / navigation` is about navigating between major operating areas or utility functions. That is a functional claim.

Evidence of an actual selector can include controls whose documented effects open other operating areas, together with a sufficiently clear boundary for the represented selection state. A selector can still contain status information or an incidental action; absolute functional purity is unnecessary.

The following do not independently establish a navigation primary:

- Several unrelated controls on one page.
- A Menu, Back or END action.
- Cursor movement between settings.
- Numeric entry, toggling or choice lists within one domain.
- A documentation diagram containing many destinations.
- A shared navigation bar that also appears on ordinary working screens.

The packet supplies useful counterexamples. QIDI Q2 Control and Klipper Tune are described as direct controls, while Klipper’s restart entry contains direct restart commands. Their functional diversity or menu placement does not make them utility hubs. For MASSO F3, opening Probing must also remain distinct from executing the probing workflow on F3 itself. composite-purpose-method-packet

### A4. “Composite” currently covers several different research problems

A single `is_composite` flag would still be too coarse.

| Research condition | Example supported by the packet | Appropriate interpretation |
|---|---|---|
| Several functions reportedly belong to one page or scene | FluidDial About; MASSO F3 | Describe the functions and their conditions; evaluate organizing purpose separately |
| One retained record combines tabs, pages or areas | Haas Settings and Offsets; FANUC PMC | Establish what the record denotes before treating it as one UI state |
| Content changes with mode, caller or build | iTNC 530 MOD; shared Klipper editors | Keep context-specific contents separate; their union is not necessarily one displayed state |
| Function or screen body is unestablished | Mazak DISPLAY MAP; FANUC CUSTOM | Preserve an explicit content gap; do not manufacture a positive facet list |
| Functions are described but current taxonomy fit is unresolved | Klipper `main.setup.restart` | Treat this as a definition-fit issue, rather than missing behavior or generic multiplicity |
| A distinct destination itself is unproved | Prusa SL1 `area-fill` | Preserve the entity/route question; do not create a child state to simplify classification |

These are not necessarily mutually exclusive. A mode-dependent family can contain individually multifunctional states, and a documentary aggregate can also contain an unknown child.

The representation must also distinguish two forms of uncertainty:

**Positive multiplicity:** evidence supports function A and function B, within their stated scopes.

**Competing interpretations:** the available evidence may mean A or B, but does not establish which interpretation is correct.

An array of supported facets expresses the former. A separate set of unweighted hypotheses expresses the latter. Neither array implies simultaneous display, equal likelihood, equal importance or equal attention.

### A5. Two levels do not logically require exclusive membership—but the current implementation matters

Category → type specifies the depth of the taxonomy. It does not, by itself, prove that every retained documentary object must have exactly one exclusive membership.

Nevertheless, the current catalogue and generic functional-type proxy use an assigned primary pair. Converting that pair into an unqualified array of types would change the method and its downstream meaning.

The least disruptive proposal is therefore:

1. Retain the existing category/type placement and its visible uncertainty.
2. Describe supported facets with explicit scope and evidence relationships.
3. Where useful in the research document, expose clearly labelled facet references under existing category/type paths.
4. Make every such reference open the same retained record.
5. Keep references out of accepted-classification counts, task matching and demand allocation.

A link labelled **“documents a preview tab”** is different from asserting **“this record is classified as a preview screen.”** A link to a probing destination must not make its parent count as a probing-execution screen.

This preserves two-level navigation without adding a “Composite” functional category. It also preserves the distinction between unique records and non-additive facet references.

### A6. Alternatives and recommendation

| Alternative | Benefit | Principal problem |
|---|---|---|
| Retain only the current pair and generic hold | Minimal disruption | Conceals why the hold exists and what is already known |
| Apply a broad existing type to every hold | Simple catalogue placement | Cannot honestly resolve unknown content, missing type fit or uncertain record scope |
| Introduce one catch-all composite type | Makes multiplicity visible | Mixes representational form with functional purpose and becomes an “other” bucket |
| Treat every facet as an equal classification | Retains several functions within two levels | Changes membership, counting and allocation semantics; risks mixing facts with alternatives |
| Split every composite into children | Can improve precision when distinct states are evidenced | Invents states when the evidence only establishes controls, regions or a documentary union |
| Preserve the primary pair and add scoped descriptions | Records more of the evidence with limited disruption | Does not itself complete exclusive primary classification |

**I recommend the final option, combined with a consistent organizing-purpose rubric.**

The strongest objection is that additional descriptions may formalize uncertainty without completing the requested catalogue. That objection is valid. The answer is to preserve honest completion accounting: describing a record thoroughly does not automatically resolve its primary purpose.

For a genuinely multifunctional state with no defensible single organizing type, a future method could accept “documented composite with no single primary” and expose its qualified category/type references. That would require an explicit methodological decision about what counts as completed classification. It must not silently reduce today’s 86 active purpose uncertainties under the unchanged audit contract.

The required change here is in what the research **expresses**. The proposed JSON below illustrates that expression; it is not a claim that these exact fields or a new storage subsystem are necessary.

---

## B — Decision rubric, six-record assessment and proposed JSON

### B1. Decision rubric

Apply these questions in order, allowing more than one uncertainty reason to remain.

| Step | Question | Research outcome |
|---|---|---|
| 1. Establish the retained unit | Does this identity denote one state, a selected pane, a family of states, a documentary aggregate, or something unresolved? | Record a scoped entity hypothesis without changing the entity registry |
| 2. Bound the context | Which source edition, mode, build, caller, hardware variant or option applies? | Keep supported contexts separate; do not pool mutually incompatible contents |
| 3. Describe the evidence | Is each function directly displayed, edited, executed, selected, routed to, or only mentioned? | Attach the appropriate relationship to each claim |
| 4. Test an organizing purpose | Does one existing definition express the documented function of that unit, with secondary features explicitly retained? | Record a provisional fit argument; empirical usage dominance is unnecessary |
| 5. Test navigation specifically | Does selection between areas/utilities organize the represented state? | Navigation is a candidate only on positive evidence, not as a fallback for variety |
| 6. Diagnose the remaining uncertainty | Is the issue genuine multiplicity, unknown content, uncertain granularity, conditional composition, conflicting evidence, or a taxonomy gap? | Preserve the specific reason rather than a generic “mixed” label |
| 7. Consider decomposition | Are distinct states actually established, with their own evidence and relationships? | Propose separate entity research only when justified; controls and labels are insufficient |
| 8. Preserve consequences | Would this annotation change a type match, graph, task owner, count or numerical result? | Reject that consequence in this consultation; it requires separate review |

The rubric should not require a native screenshot when sufficiently exact source code establishes a documentary function. Conversely, a screenshot of a child does not establish its parent’s scope. A default tab can help identify an entry state, but it is neither a universal prerequisite for purpose classification nor evidence of majority use.

### B2. Current six-record assessment

**Every outcome below is provisional from the supplied notes. All six retain their current pair, active purpose hold, `legacy-unverified` entity status and unverified visual acceptance.**

| Record | Preserved category/type | Leading provisional representation |
|---|---|---|
| FluidDial `about` | `support / identity` | One scene with several functions and conditional content |
| Haas `settings` | `configuration / machine-settings` | Documentary aggregate over separately described tabs |
| iTNC 530 `mod_functions` | `configuration / machine-settings` | Mode-conditioned documentary family |
| TNC 426 `mod` | `configuration / machine-settings` | Parent MOD surface/family whose exact granularity remains unresolved |
| TNC 640 `mod` | `configuration / machine-settings` | Selector with selected content, or a broader MOD-family record |
| MASSO `f3-jog` | `calibration / work-coordinate` | One page with several direct operations and a separate probing destination |

#### 1. FluidDial About

The notes report firmware-version display, baud and connection information, conditional boot-log/error information, persisted brightness adjustment, status requests and several control legends. Firmware-version reading supports an identity facet; brightness adjustment supports a display-preference facet. Reading a baud value does not establish configuration of the serial connection.

The strongest representation hypothesis is one scene with conditional functions. Its Menu control does not establish a navigation primary. The non-`USE_WIFI` record condition, optional source branches, non-`USE_M5` reconstruction variant and Arduino-conditional Restart must remain distinct.

There is an important current-history detail: `fluiddial-about-firmware-version-fact-20261019` already supersedes the stale “no actual identity fields” reason. The later mixed-function reason remains effective. The older follow-up’s statement that supersession is still under review must not override the current review record.

**Reported source bounds:** `AboutScene.cpp`, revision `cc57bafa06`, lines 51–57, 59–68 and 73–150; current review additionally cites 82–85, 93–112 and 115–149.

#### 2. Haas Settings

The notes distinguish SETTINGS edits, GRAPHICS simulation and NOTIFICATIONS configuration. They do not establish that these functions appear together in one native state. The retained reconstruction is a union of documented labels, not evidence of the complete tab bar or default tab.

`machine-settings` has direct support for the SETTINGS-tab function. `programs / preview` has direct descriptive correspondence to the GRAPHICS-tab function. The exact notification controls should remain untyped in this proposal rather than being inferred from the label.

The unresolved question is whether the retained identity denotes the SETTINGS tab, a shared shell or the documentary union. A documented entry through `[SETTING]` does not settle that boundary.

**Reported source bounds:** Revision N, PDF 86/printed 64, PDF 90/printed 68, and PDF 457/recorded printed 435. The later printed-page locator must not be obtained by extrapolating an early-chapter offset. The cited F2.26 image is Active Codes, not a Settings root.

#### 3. iTNC 530 MOD

The notes explicitly report mode dependence, and page 608 contains separate Programming and Editing and Test Run examples. Several graph origins converge on one retained record, while the return to `prog_edit` is only representative.

That supports a mode-conditioned family hypothesis. It does not establish a common union of all fields across modes. The pictured software identifiers support scoped identity information. Numeric entry, ENT toggling and GOTO choices describe interaction mechanisms; they do not alone identify the domain being configured or establish a reusable `interaction / entry` screen.

**Reported source bounds:** 8/2005 manual, NC software `340 49x-xx`, PDF/printed 607–608, §13.1.

#### 4. TNC 426 MOD

The notes report software/option numbers, protected-function codes, selection/paging, value entry and END exit. They also identify the separate `mod-interfaces` destination reached through RS 232-/RS 422-SETUP.

The parent’s granularity remains unresolved: paging may represent several views or functions within a retained family. The wired-interface child must not be converted into a direct parent configuration operation. Protected code numbers do not, by themselves, establish account administration.

**Reported source bounds:** PDF 290/printed `10-3` and PDF 291/printed `10-4`; reported graph relation `mod -> mod-interfaces`.

#### 5. TNC 640 MOD

This case has stronger positive evidence of navigation structure: S2 page 412 reportedly shows a left function list with selected code-number content. It is therefore a plausible selector-plus-content case.

However, branch labels do not establish that all their functions execute on the pictured state. Graphic settings do not automatically mean job preview; counter settings do not automatically mean historical production reporting; general information does not establish particular identity fields.

The S2 image and procedure also do not silently repair the separately inferred `manual-op -> mod` edge grounded in S1’s legal-information passage.

**Reported source bounds:** S2 `1261174-20`, PDF/printed 412; S1 `892903-27`, PDF/printed 39. Both are recorded in the 10/2018 software series, without establishing an installed configuration.

#### 6. MASSO F3

The notes distinguish direct homing, direct axis jogging, Continuous/Step controls and Axis Zero from the action that opens Probing. This supports the leading hypothesis of one multifunctional page.

Jogging and homing are supported descriptive facets. Axis Zero should retain the precise description “zero an axis DRO” until its coordinate semantics are established. The separate probing destination must remain separate.

The title “F3 – Jog” and documented direct jog controls make jogging a meaningful organizing-purpose hypothesis for a future review. They do not resolve the current hold here, and no use-frequency evidence is needed merely to assess that semantic hypothesis.

**Reported source bounds:** retained MASSO Graphical Interface page, updated 7 October 2026 with stated software 4/5 applicability, minified HTML line 328 and adjacent vertical image; reported probing edge `t044`.

These six assessments use the packet’s current reviews and three exact-source follow-up sections. They do not independently verify the manuals, firmware, assets or installed machines. composite-purpose-method-packet

### B3. Concrete proposed research JSON

The following is **a proposed companion-annotation format**, not an existing repository schema, importer contract, classification patch or purpose-resolution record.

It contains all six requested examples and one contrasting unknown-content example, Mazak DISPLAY MAP. Its facets are selected illustrative claims, not an exhaustive inventory.

The distinctions are intentional:

- `preserved_catalogue_pair` records the unchanged baseline.
- `representation_hypotheses` contains provisional scope interpretations without probabilities.
- `facets` contains reported claims within stated scopes.
- `type_hint` is a descriptive correspondence, not whole-record classification acceptance.
- A null type hint leaves the fit open.
- An empty facet array means no positive function is justified by this example’s evidence.
- No per-facet frequency, attention share, task allocation or score is supplied.

```json
{
  "proposal_format": "composite_record_annotation_example_v1",
  "proposal_status": "unaccepted_research_only",
  "ingestion_policy": "not_a_purpose_resolution_or_catalogue_patch",
  "preservation_policy": {
    "catalogue_pairs": "unchanged",
    "effective_and_historical_reviews": "unchanged",
    "taxonomy_definitions": "unchanged",
    "entity_registry_and_graph": "unchanged",
    "task_mappings_and_all_numerical_models": "unchanged"
  },
  "acceptance_axes": {
    "primary_source_acceptance": "not_performed_here_originals_not_supplied",
    "purpose_acceptance": "preserve_current_uncertain_status",
    "entity_acceptance": "preserve_legacy_unverified_status",
    "installed_applicability": "unverified",
    "visual_acceptance": "unverified",
    "numerical_demand": "no_new_inference_preserve_existing_results"
  },
  "interpretation_policy": {
    "representation_hypotheses": "provisional_alternatives_without_probabilities",
    "facets": "selected_packet_reported_claims_with_scoped_relations_not_an_exhaustive_inventory",
    "type_hint": "descriptive_correspondence_not_a_whole_record_assignment",
    "null_type_hint": "no_exact_type_fit_proposed_for_this_claim",
    "empty_facets": "no_positive_function_claim_justified_not_proof_of_no_function",
    "co_presence": "not_implied_by_membership_in_the_same_facets_array"
  },
  "browse_policy": {
    "current_home": "preserved_category_then_type",
    "optional_facet_references": "label_as_contains_or_documents_and_open_the_same_record",
    "destination_references": "do_not_treat_parent_as_performing_destination_function",
    "counting_and_allocation": "no_extra_record_state_task_or_demand_from_references"
  },
  "records": [
    {
      "interface_id": "cnc-fluidnc-or-grbl-pendant",
      "screen_id": "about",
      "preserved_catalogue_pair": {
        "category_id": "support",
        "type_id": "identity"
      },
      "purpose_description_status": "multiple_functions_reported_primary_unresolved",
      "representation_hypotheses": [
        "single_scene_with_conditional_content"
      ],
      "co_presence_status": "conditional_content_not_fully_reconciled",
      "evidence": {
        "packet_section": "fluiddial-haas-purpose-followup.json",
        "source": "AboutScene.cpp at cc57bafa06",
        "locators": [
          "lines 51-57",
          "lines 59-68",
          "lines 73-150"
        ]
      },
      "conditions": [
        "Retained record is Build without USE_WIFI.",
        "Wi-Fi rendering branches require separate compatibility checking.",
        "The reconstruction uses the non-USE_M5 legend variant; Restart is Arduino-conditional."
      ],
      "facets": [
        {
          "claim": "Read git_info firmware version.",
          "relation": "displayed_information",
          "type_hint": {
            "category_id": "support",
            "type_id": "identity"
          },
          "locator": "lines 73-150"
        },
        {
          "claim": "Adjust and persist backlight brightness.",
          "relation": "direct_operation",
          "type_hint": {
            "category_id": "configuration",
            "type_id": "display"
          },
          "locator": "lines 59-68"
        },
        {
          "claim": "Display baud, connection information, errors and a disconnected boot log within their source conditions.",
          "relation": "conditional_information",
          "type_hint": null,
          "locator": "lines 73-150"
        },
        {
          "claim": "Touch requests realtime status and, when idle, sends $G and $I.",
          "relation": "conditional_direct_operation",
          "type_hint": null,
          "locator": "lines 51-57"
        },
        {
          "claim": "Display Sleep/Layout, Menu and conditional Restart legends.",
          "relation": "control_labels",
          "type_hint": null,
          "locator": "lines 73-150"
        }
      ],
      "review_continuity": {
        "preserve_validated_resolution_id": "fluiddial-about-firmware-version-fact-20261019",
        "scope": "Only the stale no-identity-fields reason is superseded; the active mixed-function purpose hold remains."
      },
      "remaining_questions": [
        "Which reported branches coexist in the retained non-WiFi scene?",
        "Does the source establish one organizing purpose beyond the individual facets?",
        "What are the exact effects of the labelled controls?"
      ]
    },
    {
      "interface_id": "cnc-haas-next-gen-control",
      "screen_id": "settings",
      "preserved_catalogue_pair": {
        "category_id": "configuration",
        "type_id": "machine-settings"
      },
      "purpose_description_status": "multiple_tab_functions_reported_scope_unresolved",
      "representation_hypotheses": [
        "documentary_tab_aggregate"
      ],
      "co_presence_status": "different_tabs_no_simultaneity_claim",
      "evidence": {
        "packet_section": "settings-mod-source-followup.json",
        "source": "Haas NGC 96-8210 Revision N, December 2020",
        "locators": [
          "PDF 86 / printed 64",
          "PDF 90 / printed 68",
          "PDF 457 / recorded printed 435"
        ]
      },
      "conditions": [
        "Do not merge Revision N with Revision T as proof of installed equivalence.",
        "The retained image reconstructs labels; layout and default tab are unknown."
      ],
      "facets": [
        {
          "claim": "Edit settings that affect machine behavior, including group navigation and value entry.",
          "relation": "documented_settings_tab_content",
          "type_hint": {
            "category_id": "configuration",
            "type_id": "machine-settings"
          },
          "locator": "PDF 86 and 457"
        },
        {
          "claim": "Show program simulation without moving axes.",
          "relation": "documented_graphics_tab_content",
          "type_hint": {
            "category_id": "programs",
            "type_id": "preview"
          },
          "locator": "PDF 86"
        },
        {
          "claim": "Configure alarm notifications.",
          "relation": "documented_notifications_tab_content",
          "type_hint": null,
          "locator": "PDF 90"
        }
      ],
      "remaining_questions": [
        "Does this retained identity denote the SETTINGS tab, a shared shell, or the documentary union?",
        "Is a distinct selector or landing state established?",
        "What exact notification controls support a type-level interpretation?"
      ]
    },
    {
      "interface_id": "cnc-heidenhain-itnc530",
      "screen_id": "mod_functions",
      "preserved_catalogue_pair": {
        "category_id": "configuration",
        "type_id": "machine-settings"
      },
      "purpose_description_status": "conditional_functions_reported_primary_unresolved",
      "representation_hypotheses": [
        "mode_conditioned_documentary_family"
      ],
      "co_presence_status": "different_mode_examples_no_common_union_claim",
      "evidence": {
        "packet_section": "settings-mod-source-followup.json",
        "source": "iTNC 530 Conversational Programming, 8/2005, NC software 340 49x-xx",
        "locators": [
          "PDF/printed 607-608, section 13.1"
        ]
      },
      "conditions": [
        "Available MOD functions depend on operating mode.",
        "Page 608 contains Programming and Editing, and Test Run examples.",
        "The recorded return to prog_edit is representative, not universal."
      ],
      "facets": [
        {
          "claim": "Show NC/PLC software identifiers in the pictured examples.",
          "relation": "mode_scoped_information",
          "type_hint": {
            "category_id": "support",
            "type_id": "identity"
          },
          "locator": "PDF 608"
        },
        {
          "claim": "Allow additional inputs and displays, with numeric entry, ENT toggling and GOTO choices.",
          "relation": "mode_scoped_procedure",
          "type_hint": null,
          "locator": "PDF 608"
        },
        {
          "claim": "Exit MOD using END.",
          "relation": "exit_procedure",
          "type_hint": null,
          "locator": "PDF 608"
        }
      ],
      "remaining_questions": [
        "Which functions belong to each pictured and unpictured mode?",
        "Are the examples distinct states, view variants, or documentary members of a family?",
        "What domains do the editable values control?"
      ]
    },
    {
      "interface_id": "cnc-heidenhain-tnc426-iso-1995",
      "screen_id": "mod",
      "preserved_catalogue_pair": {
        "category_id": "configuration",
        "type_id": "machine-settings"
      },
      "purpose_description_status": "partial_functions_reported_scope_unresolved",
      "representation_hypotheses": [
        "paged_mod_function_family",
        "single_mod_surface_with_child_routes"
      ],
      "co_presence_status": "parent_and_child_distinguished_other_scope_unknown",
      "evidence": {
        "packet_section": "settings-mod-source-followup.json",
        "source": "TNC 426/425/415 B/407 ISO programming manual",
        "locators": [
          "PDF 290 / printed 10-3",
          "PDF 291 / printed 10-4"
        ]
      },
      "conditions": [
        "Complete menu contents and installed options are unestablished.",
        "The retained image is a scanned page, not an isolated state capture."
      ],
      "facets": [
        {
          "claim": "Display software and option numbers.",
          "relation": "reported_parent_information",
          "type_hint": {
            "category_id": "support",
            "type_id": "identity"
          },
          "locator": "PDF 290"
        },
        {
          "claim": "Select or page through MOD functions, enter values, and exit using END.",
          "relation": "reported_parent_procedure",
          "type_hint": null,
          "locator": "PDF 290"
        },
        {
          "claim": "Use code numbers for protected functions.",
          "relation": "reported_protected_function_access",
          "type_hint": null,
          "locator": "PDF 290"
        },
        {
          "claim": "Open RS 232-/RS 422-SETUP.",
          "relation": "destination_link",
          "destination_screen_id": "mod-interfaces",
          "type_hint": null,
          "locator": "PDF 291"
        }
      ],
      "remaining_questions": [
        "What stable state or family does the parent record represent?",
        "Which edits occur on the parent and which belong to separate destinations?",
        "What exact behaviors do the protected functions provide?"
      ]
    },
    {
      "interface_id": "cnc-heidenhain-tnc640",
      "screen_id": "mod",
      "preserved_catalogue_pair": {
        "category_id": "configuration",
        "type_id": "machine-settings"
      },
      "purpose_description_status": "navigation_and_selected_content_reported_primary_unresolved",
      "representation_hypotheses": [
        "selector_with_selected_content",
        "documentary_mod_family"
      ],
      "co_presence_status": "selected_pane_is_not_all_branch_content",
      "evidence": {
        "packet_section": "settings-mod-source-followup.json",
        "source": "S2 1261174-20, 10/2018; S1 892903-27, 10/2018",
        "locators": [
          "S2 PDF/printed 412",
          "S1 PDF/printed 39"
        ]
      },
      "conditions": [
        "S2 supplies the MOD figure and procedure; S1 supplies a legal-information mention.",
        "The recorded manual-op to mod edge remains inferred.",
        "Installed software, OEM adaptation and enabled options remain unverified."
      ],
      "facets": [
        {
          "claim": "Select among display, graphic, counter, machine/system, diagnostics and general-information entries.",
          "relation": "navigation_structure",
          "type_hint": {
            "category_id": "overview",
            "type_id": "navigation"
          },
          "locator": "S2 PDF 412"
        },
        {
          "claim": "Show code-number entry and enabled functions in the selected pane.",
          "relation": "selected_pane_content",
          "type_hint": null,
          "locator": "S2 PDF 412"
        },
        {
          "claim": "Use numeric entry, Apply/OK, GOTO choices and END.",
          "relation": "documented_mod_procedure",
          "type_hint": null,
          "locator": "S2 PDF 412"
        }
      ],
      "remaining_questions": [
        "Does this identity denote the selector shell, the selected code-entry state, or all MOD destinations?",
        "Does navigation organize the represented state, or is it supporting selected content?",
        "What does each branch actually display or operate?"
      ]
    },
    {
      "interface_id": "cnc-masso-g3-touch",
      "screen_id": "f3-jog",
      "preserved_catalogue_pair": {
        "category_id": "calibration",
        "type_id": "work-coordinate"
      },
      "purpose_description_status": "multiple_parent_operations_reported_primary_unresolved",
      "representation_hypotheses": [
        "single_page_with_multiple_direct_functions"
      ],
      "co_presence_status": "parent_controls_reported_together_probe_destination_separate",
      "evidence": {
        "packet_section": "touch-hurco-masso-source-followup.json",
        "source": "MASSO Graphical Interface, updated 7 October 2026, software 4/5",
        "locators": [
          "HTML line 328, F3 - Jog section and adjacent vertical image"
        ]
      },
      "conditions": [
        "Documented software 4/5 applicability does not establish installed firmware or probing hardware.",
        "The adjacent text identifies Probing; the image icon is unlabeled."
      ],
      "facets": [
        {
          "claim": "Home the machine from F3.",
          "relation": "direct_operation",
          "type_hint": {
            "category_id": "motion",
            "type_id": "homing"
          },
          "locator": "HTML line 328"
        },
        {
          "claim": "Jog axes using Continuous or Step controls.",
          "relation": "direct_operation",
          "type_hint": {
            "category_id": "motion",
            "type_id": "jog"
          },
          "locator": "HTML line 328"
        },
        {
          "claim": "Zero an axis DRO.",
          "relation": "direct_operation",
          "type_hint": null,
          "locator": "HTML line 328"
        },
        {
          "claim": "Open probing functions.",
          "relation": "destination_link",
          "destination_screen_id": "probing",
          "type_hint": null,
          "locator": "HTML line 328; reported graph t044"
        },
        {
          "claim": "Display machine status, positions and operating information.",
          "relation": "displayed_information",
          "type_hint": {
            "category_id": "overview",
            "type_id": "status"
          },
          "locator": "Reported adjacent vertical source image"
        }
      ],
      "remaining_questions": [
        "What precise coordinate or display quantity does Axis Zero change?",
        "Does the complete source establish jogging as the organizing purpose?",
        "Does all reported parent content belong to the same documented variant?"
      ]
    },
    {
      "interface_id": "cnc-mazak-mazatrol-t32b-qt15n-1991",
      "screen_id": "map",
      "preserved_catalogue_pair": {
        "category_id": "programs",
        "type_id": "preview"
      },
      "purpose_description_status": "function_not_established",
      "representation_hypotheses": [
        "documentary_record_with_unestablished_content"
      ],
      "co_presence_status": "unknown",
      "evidence": {
        "packet_section": "All86 unresolved catalogue records and All86 review records",
        "source": "Mazak Mazatrol T32B Programming for QT-15N and QT-18N",
        "locators": [
          "S1 PDF 4 / printed 3-1, DISPLAY MAP menu-key label"
        ]
      },
      "conditions": [
        "The retained reconstruction marks the body as unknown."
      ],
      "facets": [],
      "remaining_questions": [
        "What content and operations does DISPLAY MAP actually provide?",
        "Does the evidence establish the represented display state?",
        "Which existing type, if any, fits that documented function?"
      ]
    }
  ]
}
```

I checked this example for strict JSON round-trip, duplicate record identities, exact preserved category/type pairs against the packet, and valid existing category/type references in every non-null type hint. These checks establish the example’s internal consistency with the supplied baseline. They do not constitute repository schema validation or source acceptance.

---

## C — Acceptance gates, preservation risks and next research step

### C1. Acceptance checklist

The gates below concern different claims. Passing one must not automatically pass another.

| Gate | Acceptance requirement |
|---|---|
| **C1 — Proposal boundary** | Treat the JSON as research annotations only. It must not be ingested as a purpose resolution, semantic correction, entity migration or numerical-model input. |
| **C2 — Exact identity** | Match every annotation to the existing `interface_id`/`screen_id`. Reject unknown or duplicate keys. A facet, tab label or image crop must not silently become a new screen identity. |
| **C3 — Source integrity** | Before independently accepting individual claims, bind the exact retained document/code version and verify the relevant bytes and locators. Reuse existing valid evidence bindings where available. Reported hashes in this packet are not newly verified hashes. |
| **C4 — Source interpretation** | Check the actual relevant figure, procedure or implementation. A valid hash does not establish that the interpretation follows from it. |
| **C5 — Scope and conditions** | Distinguish direct parent content, selected-pane content, child content, destinations and conditional variants. Reject unsupported simultaneity or propagation across modes/builds. |
| **C6 — Purpose rubric** | Apply the same organizing-purpose standard across screens. Preserve definition-specific exclusions and primary-function restrictions. Reject title-only, control-count and invented usage-dominance arguments. |
| **C7 — Entity acceptance** | Preserve current entity statuses during this work. Any later split, alias, family or evidence-container decision requires its own justification and migration review. |
| **C8 — History and effective status** | Preserve original review rows and current resolutions. Adding descriptions must leave the 86 active purpose uncertainties unchanged. Preserve FluidDial’s existing scoped supersession without suppressing its surviving uncertainty. |
| **C9 — Graph separation** | Preserve documentary edges and their confidence/conditions. A stronger content source must not silently upgrade an inferred entry edge. A destination link must not import its task onto the parent. |
| **C10 — Two-level presentation** | Preserve current category/type navigation. Clearly distinguish accepted placement from optional “contains/documents” references. Deduplicate retained identities in result counts. |
| **C11 — Visual acceptance** | Keep original-source imagery, reconstruction fidelity, installed appearance and rendered research-HTML acceptance separate. `exists`, `available`, or `screenshot` metadata is insufficient. |
| **C12 — Numerical preservation** | Added facets must not enter type matching, task ownership, allocation denominators, participation sets, scores or sensitivity cases. Existing numerical outputs and residual attention remain unchanged. |
| **C13 — Missing versus zero** | An unknown function or mapping is not zero use. Conversely, whole-record primary uncertainty must not automatically erase an already explicit, conditional task contribution. |
| **C14 — Completion accounting** | Report descriptive coverage, accepted purpose coverage, entity acceptance and visual acceptance separately. More complete annotations do not establish completed exclusive classification. |

The existing purpose-resolution mechanism already requires exact identities, definitions, original review bindings and retained evidence, and explicitly separates purpose acceptance from entity identity, imagery, runtime and demand. The proposed representation should preserve that discipline rather than use the purpose-only mechanism for a broader representation change. composite-purpose-method-packet

### C2. Migration and preservation risks

**The most consequential risk is changing the unit being counted.** One retained record can have several facet references. One screenshot can contain several states. Several screenshots can represent one state. Those relationships must not be inferred from one another.

If the annotations are implemented later, useful invariance checks are:

- Adding or reordering descriptive facets leaves current classifications, task matches and every existing numerical result unchanged.
- Displaying the same record under two facet references leaves the unique-record count unchanged.
- Adding a destination annotation leaves the parent’s functional-type membership unchanged.
- Describing two mode-specific examples does not combine their controls or assign both configurations simultaneously.
- An unknown-content record with no positive facets retains its hold and does not acquire a zero score.
- The existing FluidDial resolution remains present, while its effective purpose status remains uncertain.

A later entity split presents a larger risk. It must preserve the original record as traceable history, establish the actual child identities, and separately review images, graph relationships, task ownership and allocation. Copying a parent’s full demand to each child would duplicate attention; redistributing it equally would invent an assumption.

The packet also warns that even introducing an unmapped type can alter the generic proxy by changing matching sets. Facet references therefore need to remain outside that machinery unless a separately reviewed change intentionally connects them.

Use the current audit’s denominators. It reports 2,102 retained records, including 10 static physical references, and separately reports the 86 unresolved functional classifications. Older method sections describe earlier corpus sizes. Neither retained-record counts nor authored hypothetical result counts establish distinct native-state acceptance. The current audit remains incomplete overall. composite-purpose-method-packet

### C3. Actionable next research step

Conduct a **bounded representation review of the six records**, using the already identified originals to answer scope questions rather than repeating the search for a usage-dominant function.

For each record, produce one evidence matrix with these columns:

**Claim; exact source locator; direct operation/information/destination relationship; applicable mode/build/caller; scope of the image; unresolved implication.**

Then answer the following discriminating question:

| Record | Next question that can materially change the representation |
|---|---|
| FluidDial About | Which rendering branches and handlers actually coexist in the retained non-WiFi scene? |
| Haas Settings | Does the retained identity denote the SETTINGS tab, a shared shell, or a documentary union of tabs? |
| iTNC 530 MOD | Which contents belong to each pictured mode, and what does the single catalogue identity intentionally aggregate? |
| TNC 426 MOD | Does paging represent distinct stable states, views within one surface, or a documentary family; which edits belong to the parent? |
| TNC 640 MOD | Does the retained image represent a selector shell, one selected-content state, or evidence for the whole MOD family? |
| MASSO F3 | Which operations occur directly on F3, and what precisely does Axis Zero change? |

MASSO and Haas provide a useful first contrast: a reported multifunctional page versus a tab aggregate. FluidDial and the MOD cases then test conditional content and selector/content boundaries.

Use Mazak DISPLAY MAP and Klipper restart as checks on the rubric itself: the first must remain a content gap when only a label is known; the second must remain capable of expressing known behavior with unresolved taxonomy fit. Those checks do not require changing either classification.

### C4. Evidence that could change the recommendation

The following could support a more specific future outcome:

- **An established landing selector with explicit destination behavior** could support `overview / navigation` for that narrowly identified state.
- **A clearly bounded record and coherent operating procedure** could justify an existing organizing type despite secondary functions.
- **Distinct documented state identities and transitions** could justify decomposing an aggregate. Merely finding more controls would not.
- **Pinned build, mode or caller evidence** could resolve conditional scope without implying how prevalent that context is.
- **Complete behavior showing a genuine definition gap** could justify a separately reviewed taxonomy extension with explicit inclusions and exclusions.
- **An explicit decision about exclusive versus nonexclusive classification** could change the completion standard for irreducibly multifunctional states.

Empirical observations could inform the separate demand model. They would not, by themselves, establish missing source content, resolve an image-to-record mismatch, or prove a taxonomy definition fits.

### Delivery coverage and unresolved boundaries

| Mandatory output | Coverage |
|---|---|
| **A** | Evidence-ranked assessment, definition-based reasoning, hub/content and record/state distinctions, alternatives, recommendation and strongest counterargument supplied |
| **B** | Decision rubric, all six provisional assessments, and complete inline JSON covering the six plus an unknown-content example supplied |
| **C** | Acceptance gates, migration risks, preservation checks, next research step and evidence that could change the recommendation supplied |

**No mandatory A/B/C component is missing.** The proposed JSON was checked against the supplied record keys and taxonomy pairs. No classifications, reviews, entity identities, graphs, product interfaces or numerical models were changed.

Independent acceptance of the original sources, individual representation outcomes, installed applicability, rendered visuals and any future migration remains unresolved. Those are the stated limits of this methodological review, rather than omitted deliverables.