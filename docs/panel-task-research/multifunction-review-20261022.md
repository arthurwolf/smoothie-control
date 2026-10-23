## A. Recommendation

**Keep a source-qualified organizing type where the evidence supports one, add separately qualified functional associations, and retain uncertainty for records that combine different states, variants, or insufficiently documented content. Do not replace the 48 holds with unqualified lists of types.**

The parent’s two-level catalogue objective does **not** require mutually exclusive membership. However, the supplied evidence does not establish that exclusivity is the main cause of these 48 holds. Several records have a defensible common organizing purpose; others combine separate tabs, conditional firmware branches, callers, or documentary regions; others lack enough information to establish even one function. Those cases need different treatment. multifunction-advisor-packet

I read the full packet, including all 50 definitions, all 48 current review records and matching catalogue records, and both appended source-review sections. The current review and catalogue lists contain the same 48 unique identities in the same order. The underlying manuals, source files, and rendered figures were not independently supplied for inspection here: their detailed findings below remain attributed to the supplied records and investigators.

### A1. Comparison of the three alternatives

| Alternative | What it gets right | Main risk | Recommendation |
|---|---|---|---|
| **(a) One source-qualified organizing type, plus secondary functions** | Describes why a documented surface exists while retaining its substantive actions, editors, readouts, and routes. It does not require every control to perform the same task. | “Primary” can be misinterpreted as the most-used control, the largest attention share, or proof of one deployed row set. | **Use as the default, with explicit claim scope and an optional unresolved organizing purpose.** |
| **(b) Multiple source-qualified type memberships, one frozen entity** | Supports discovery across functions without duplicating identities. The parent never required disjoint groups. | A flat type list can turn child destinations into parent operations, conditional alternatives into simultaneous capabilities, and secondary features into types whose definitions require a primary function. | **Allow only through explicit, individually qualified membership claims. Do not infer membership from every type-related feature. No additional whole-screen memberships are accepted by this review.** |
| **(c) Retained primary uncertainty for aggregates or conditional states** | Preserves the distinction between a documentary record and an identified operational state. | Applied indiscriminately, it can suppress a well-supported source-function organizing purpose merely because deployment is unknown. | **Retain the screen-level hold where necessary, while separately recording narrower supported claims.** |

The necessary change is therefore **a clearer semantic separation of claims**, not a new catchall type or a blanket replacement of the scalar classification with an array.

### A2. Organizing purpose does not require empirical dominance

An organizing classification answers:

> What documented function organizes this surface, menu, or source function, at the scope actually evidenced?

It does not answer which control receives the most clicks, occupies the most pixels, appears by default, or consumes the most operator attention.

This matters for several promising leads:

- **LulzBot Configuration:** the supplied investigator reports an explicit configuration-management purpose, direct save/load/reset actions, and an Advanced Settings child. That supports the existing `configuration/machine-settings` pair at documented-menu scope without claiming inline parent parameter editing.
- **PanelDue Setup:** the catalogue contains specific pinned field-construction excerpts and a reported save-on-leaving behavior. Its generic “mixed settings” hold deserves a more specific organizing-purpose review.
- **The two Siemens T,S,M forms:** several commanded operations may share the already-defined `process/manual_operation` purpose. Multiple operations alone do not require multiple primary types.
- **BTT print summary:** successful, aborted, and previous-print contexts may still share a retrospective reporting function. An aborted outcome does not establish a recovery operation.
- **Haas Alarms and Settings:** a stated manual purpose is a legitimate organizing-purpose lead. Missing native default-tab evidence is a separate issue, although the frozen tab unions still require scope qualification.

These are research leads, not automatic resolutions of the current reviews.

### A3. Existing type definitions constrain multiple membership

The current 50 types are not interchangeable capability tags.

For example:

- `lighting-output` explicitly says that a secondary light control on a mixed screen should remain a secondary feature.
- `live-video` requires live viewing to be the main function and excludes more specific alignment, diagnostic, and job-inspection workflows.
- `consumable-inventory` requires stock-record management and excludes mere routes and several installed-spool or telemetry cases.
- `controller_restart` requires a dedicated organizing function.
- `manual_operation` excludes documentary unions, navigation-only selectors, and surfaces organized around a more specific established operation.
- `calibration-procedure-selection` requires a bounded, dedicated selection surface.
- `pattern-composition-editing` explicitly leaves integrated whole-job preparation under `job-control`.

Consequently, a Bambu light toggle does not make the Controls record an accepted `lighting-output` screen, and a camera used for NeoDen fiducial alignment does not make that state an accepted `live-video` screen.

Other definitions, including `backup`, are less restrictive. Overlapping membership is therefore **not categorically prohibited**. Each proposed membership must satisfy the complete unchanged definition, including its scope and exclusions. A relation to a type’s subject matter is a weaker claim than membership in that type. multifunction-advisor-packet

One further qualification: `interaction/entry` expressly includes constrained input surfaces. A Klipper rotary editor is therefore not excluded merely because it is not a keyboard. But an interaction-form annotation would not resolve the operational distinction between editing speed, Z offset, temperature, or filament feed.

### A4. What the three principal examples establish

**LulzBot:** propose a narrowly source-qualified organizing-purpose resolution retaining `configuration/machine-settings`. Record configuration persistence as a direct secondary function and Advanced Settings as a child relation. The manual’s conceptual map does not establish native row order, simultaneous pixel visibility, firmware identity, or inline Advanced controls.

**Marlin:** record `configuration/machine-settings` as the strongest organizing interpretation of the retained **source function**, while keeping the effective screen-level hold. The conditional source union is not one identified printer configuration. Optional Store/Load, idle restrictions, alternative probe-offset interactions, arbitrary custom commands, and child preset editors must remain explicit.

**QIDI:** preserve the already-reported narrow acceptance of `calibration/calibration-procedure-selection`. The three documented choices establish selection or request among calibration tasks. They do not establish three procedure screens, three executed operations, or three attention allocations.

The strongest argument for broader membership is practical discovery: someone looking for configuration persistence should be able to find LulzBot Configuration. I agree. That benefit can be delivered through an explicitly labeled functional association without presenting every associated image as an accepted whole-screen exemplar of every referenced type.

---

## B. Complete illustrative semantic JSON prototype

The following two JSON documents define a **proposed research contract** and three records using it. They are not existing application APIs, production patches, or applied catalogue decisions.

The contract preserves the two taxonomy levels. Claim kinds and evidence scopes are metadata about a classification claim, not additional taxonomy levels. A feature’s `related_type` is expressly different from whole-screen membership.

### B1. Semantic contract

```json
{
  "contract_id": "panel_function_semantics_proposal_v1",
  "status": "proposal_not_applied",
  "scope": "research_catalogue_semantics_only",
  "taxonomy_policy": {
    "levels": [
      "category_id",
      "type_id"
    ],
    "definition_baseline": "the_fifty_current_definitions_in_the_supplied_packet",
    "definition_changes": [],
    "new_types": [],
    "pair_rule": "Every non-null type reference must use an existing type under its existing category.",
    "metadata_rule": "Claim kinds, evidence scopes and review states do not create another taxonomy level."
  },
  "identity_policy": {
    "identity_key": [
      "interface_id",
      "screen_id"
    ],
    "split_entities": false,
    "merge_entities": false,
    "create_entities_from_features": false,
    "rewrite_graph_edges": false,
    "preserve_frozen_category_type_pair": true
  },
  "claim_kinds": {
    "organizing_purpose": "A proposed interpretation of the function organizing the declared source scope; not a claim about numerical dominance.",
    "whole_surface_membership": "A separately reviewed claim that the bounded surface satisfies the complete referenced type definition.",
    "direct_action": "A documented action offered on the declared surface, without implying successful execution.",
    "direct_editor": "A documented value editor on the declared surface, without implying persistence.",
    "readout": "Information documented as displayed on the declared surface.",
    "select_or_request": "A documented choice or request whose subsequent behavior may remain unknown.",
    "child_route": "A documented relationship to another area or child function; not proof that the child operates inline.",
    "documentary_component": "A function attributed only to a specified region, branch or component of an aggregate record."
  },
  "claim_scopes": {
    "documented_menu": "A menu structure described by a bounded source, without asserting native rendering or deployment.",
    "source_function": "A retained implementation function, without asserting one configured build.",
    "conditional_source_branch": "A source claim subject to explicit feature, caller or runtime conditions.",
    "documented_selected_state": "A particular selected state described or depicted by the source.",
    "documentary_component": "A bounded portion of a broader retained documentary record.",
    "unknown": "The supplied evidence does not establish the relevant scope."
  },
  "claim_requirements": {
    "required_fields": [
      "claim_id",
      "kind",
      "scope",
      "related_type",
      "statement",
      "conditions",
      "evidence_refs",
      "source_locator"
    ],
    "related_type_semantics": "For feature, request, route and documentary claims, related_type is a domain reference and does not grant whole-surface membership.",
    "conditions_semantics": "Conditions are source-qualified descriptions, not executable predicates. Unspecified conditions remain unknown.",
    "evidence_semantics": "Evidence references identify supplied reports or excerpts. A source locator does not assert fresh inspection of that source.",
    "coverage_semantics": "Each record declares its coverage. Unlisted functions are not thereby absent."
  },
  "organizing_purpose_policy": {
    "cardinality": "zero_or_one_accepted_organizing_claim_per_explicit_scope",
    "unresolved_allowed": true,
    "evidence_required": "Documented function and scope sufficient to assess the unchanged type definition.",
    "not_required": [
      "majority_button_count",
      "measured_click_frequency",
      "largest_attention_share",
      "a_default_native_tab_when_the_claim_is_only_about_documented_organization"
    ],
    "scope_transfer": "A source-function claim cannot automatically resolve a deployed-screen claim."
  },
  "whole_surface_membership_policy": {
    "multiple_memberships_per_identity": "permitted_only_after_individual_qualification",
    "automatic_conversion_from_features": false,
    "requirements": [
      "The complete existing type definition is satisfied.",
      "Primary-purpose, dedicated-surface and exclusion clauses remain effective.",
      "The claim identifies its bounded state and evidence scope.",
      "A child, caller, documentary region or alternative branch is not represented as an unconditional parent operation.",
      "Coexistence is established before several claims are described as available together in one configuration or state.",
      "The membership receives its own explicit review decision."
    ],
    "additional_memberships_accepted_by_this_proposal": []
  },
  "unknown_policy": {
    "null": "Unknown or unassigned in the explicitly identified field; never a numerical zero.",
    "empty_claim_array": "No claims asserted in this proposal; not proof that the entity has no functions.",
    "empty_membership_array": "No additional whole-surface memberships accepted; not proof that none could later qualify.",
    "conditional_union": "Evidence that alternatives exist does not establish that they coexist."
  },
  "counting_policy": {
    "unique_entities": "Count distinct interface_id and screen_id tuples.",
    "type_member_count": "Count distinct identities with qualifying accepted whole-surface membership at the declared scope.",
    "feature_example_count": "Count separately from accepted whole-surface members.",
    "category_count": "Use the distinct identity union of qualifying member sets within that category.",
    "image_assets": "Count assets separately from identities and display appearances.",
    "image_reuse": "Repeated display does not create an entity or independent evidence.",
    "or_filter": "Count the distinct identity union of the selected qualified relations.",
    "and_filter": "Distinguish identity-level matching from proven coexistence in a common bounded state."
  },
  "quantitative_policy": {
    "create_task_participation": false,
    "create_numeric_ownership": false,
    "assign_membership_weights": false,
    "split_attention_equally": false,
    "inherit_scores_through_memberships": false,
    "join_membership_expansion_into_score_aggregation": false,
    "existing_tasks_profiles_timelines_and_scores": "preserve_unchanged",
    "unresolved_attention": "preserve_as_unresolved"
  },
  "preservation_policy": {
    "current_review_status": "Changes only through a later explicit scoped resolution, never through adding a feature.",
    "historical_reviews": "Retain all previous reasons, corrections and decisions.",
    "historical_chapters": "Do not rewrite their classifications, counts or contemporary conclusions.",
    "legacy_consumers": "Preserve the existing scalar pair and review status; any later projection must be explicit.",
    "acceptance_dimensions": [
      "source_integrity",
      "organizing_purpose",
      "entity_identity_and_granularity",
      "visual_fidelity",
      "deployment",
      "graph_routes",
      "persistence",
      "runtime_and_hardware",
      "task_participation",
      "numerical_demand"
    ]
  }
}
```

### B2. Three grounded records

The hashes below are copied from the supplied investigator’s report and are labeled accordingly. They have not been recomputed against the underlying retained files here. QIDI is a control example outside the present 48-hold list.

```json
{
  "contract_id": "panel_function_semantics_proposal_v1",
  "status": "proposal_not_applied",
  "evidence_basis": "Supplied catalogue records, current reviews and appended investigator reports; no fresh primary-source or image inspection.",
  "evidence_registry": [
    {
      "evidence_id": "lulzbot_manual_review",
      "packet_section": "Independent retained-source review, LulzBot and Marlin; companion review JSON",
      "source": "LulzBot TAZ 5 User Manual 5.0-20160225",
      "source_locator": "PDF/printed p.58 section 3.5; pp.58-61 advanced settings; p.62 Figure 3.4",
      "reported_sha256": "58a4c0d9cbfc086e8b68ef91334d1c346eb0be9aa4f560e6677e1f792ec88993",
      "hash_verification_here": "not_performed"
    },
    {
      "evidence_id": "marlin_configuration_review",
      "packet_section": "Independent retained-source review, LulzBot and Marlin; companion review JSON",
      "source": "Marlin 2.1.2.5, retained provenance commit e5a167aaa0a6, menu_configuration.cpp",
      "source_locator": "Lines 471-591; preheat child lines 324-349",
      "reported_sha256": "1be74cad41aaa1751e67690eee5acf16ab2cd343963a5d095c2e8ccb59cd8491",
      "hash_verification_here": "not_performed"
    },
    {
      "evidence_id": "marlin_configuration_header_review",
      "packet_section": "Independent retained-source review JSON",
      "source": "Retained Marlin Configuration.h",
      "source_locator": "Lines 2203-2212",
      "reported_sha256": "b302ae72693071e480b09248ccb3f602a3fe592d41e1fac3397f6ee43f19ffec",
      "hash_verification_here": "not_performed"
    },
    {
      "evidence_id": "qidi_selected_tab_review",
      "packet_section": "Complete QIDI classification advisory response; current packet statement of narrow acceptance",
      "source": "QIDI Q1 Pro UI introduction, S1 Printer Settings, retained img06.jpg",
      "source_locator": "Earlier investigator's description of the selected Calibration tab; retained HTML image reference at lines 12-13",
      "reported_sha256": null,
      "hash_verification_here": "not_performed",
      "image_inspection_here": "not_performed"
    }
  ],
  "records": [
    {
      "interface_id": "fdm-lulzbot-taz5-glcd-2016",
      "screen_id": "configuration",
      "frozen_baseline": {
        "category_id": "configuration",
        "type_id": "machine-settings",
        "purpose_status": "uncertain",
        "entity_kind": "screen-state",
        "entity_review_status": "legacy-unverified",
        "visual_acceptance": "unverified"
      },
      "proposed_disposition": "propose_source_qualified_organizing_purpose_resolution_retaining_current_pair",
      "resolution_scope": "documented_configuration_menu_purpose_only",
      "canonical_changes_applied": false,
      "coverage": "The reported four-entry Configuration grouping and its organizing purpose; not a complete Advanced Settings inventory.",
      "claims": [
        {
          "claim_id": "lulzbot_configuration_organization",
          "kind": "organizing_purpose",
          "scope": "documented_menu",
          "related_type": {
            "category_id": "configuration",
            "type_id": "machine-settings"
          },
          "statement": "The documented menu manages operating configuration through persistence actions and access to Advanced Settings.",
          "conditions": "Manual 5.0-20160225 scope; installed firmware identity remains unknown.",
          "evidence_refs": [
            "lulzbot_manual_review"
          ],
          "source_locator": "p.58 section 3.5 and p.62 Figure 3.4"
        },
        {
          "claim_id": "lulzbot_configuration_persistence_actions",
          "kind": "direct_action",
          "scope": "documented_menu",
          "related_type": {
            "category_id": "configuration",
            "type_id": "backup"
          },
          "statement": "Save Settings, Load Settings and Restore to Factory are documented Configuration actions. This is a secondary functional association, not an additional accepted whole-surface type.",
          "conditions": "Preserve differences between prose and map terminology; successful execution on an installed unit is unknown.",
          "evidence_refs": [
            "lulzbot_manual_review"
          ],
          "source_locator": "p.58 section 3.5 and p.62 Figure 3.4"
        },
        {
          "claim_id": "lulzbot_advanced_settings_child",
          "kind": "child_route",
          "scope": "documented_menu",
          "related_type": {
            "category_id": "configuration",
            "type_id": "machine-settings"
          },
          "statement": "Advanced Settings is a child. Z offset, velocity, acceleration, jerk and steps/mm are described there, not established as inline editors on Configuration.",
          "conditions": "The documented parent-child grouping does not accept every runtime route or return.",
          "evidence_refs": [
            "lulzbot_manual_review"
          ],
          "source_locator": "pp.58-61 and p.62 Figure 3.4"
        }
      ],
      "coexistence": {
        "documented_menu_grouping": "supported_by_supplied_review",
        "native_simultaneous_visibility": "unknown",
        "deployed_row_set": "unknown"
      },
      "additional_whole_surface_memberships": [],
      "retained_uncertainties": [
        "TAZ 5 identification versus TAZ 6 mentions in advanced-setting prose.",
        "Store/Load Memory and Control to Restore Failsafe versus map terminology.",
        "Firmware identity, native row order, header, scrolling and return behavior.",
        "Figure 3.4 is a conceptual map, not an on-device screenshot.",
        "Entity granularity, rendering, runtime and hardware acceptance remain separate."
      ]
    },
    {
      "interface_id": "fdm-marlin-reprapdiscount-fgsc-menu",
      "screen_id": "configuration",
      "frozen_baseline": {
        "category_id": "configuration",
        "type_id": "machine-settings",
        "purpose_status": "uncertain",
        "entity_kind": "screen-state",
        "entity_review_status": "legacy-unverified",
        "visual_acceptance": "unverified"
      },
      "proposed_disposition": "retain_effective_screen_hold_and_record_source_function_organizing_interpretation",
      "resolution_scope": "no_unconditional_screen_level_resolution",
      "canonical_changes_applied": false,
      "coverage": "Reported source-function action families and decisive conditions; not a reconstructed deployed row set.",
      "claims": [
        {
          "claim_id": "marlin_configuration_organization",
          "kind": "organizing_purpose",
          "scope": "source_function",
          "related_type": {
            "category_id": "configuration",
            "type_id": "machine-settings"
          },
          "statement": "Machine and controller configuration is the strongest organizing interpretation of the retained function, which contains direct editors, actions and child menus.",
          "conditions": "Applies to the retained source function, not every possible custom configuration or one identified printer build.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:471-591"
        },
        {
          "claim_id": "marlin_advanced_child",
          "kind": "child_route",
          "scope": "source_function",
          "related_type": {
            "category_id": "configuration",
            "type_id": "machine-settings"
          },
          "statement": "Advanced Settings is emitted as a child within the function.",
          "conditions": "Unconditional within the reviewed function; this does not establish deployment or all child behavior.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:494"
        },
        {
          "claim_id": "marlin_debug_and_custom_children",
          "kind": "child_route",
          "scope": "conditional_source_branch",
          "related_type": null,
          "statement": "Optional debug and custom-command children exist; custom command purposes are not classified from their container name.",
          "conditions": "HAS_DEBUG_MENU, CUSTOM_MENU_CONFIG and the reported optional idle restriction; custom titles and actions are configuration-dependent.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:479-491"
        },
        {
          "claim_id": "marlin_probe_offset_child",
          "kind": "child_route",
          "scope": "conditional_source_branch",
          "related_type": {
            "category_id": "calibration",
            "type_id": "leveling"
          },
          "statement": "Probe Z Offset is represented by a babystep child under the reported branch.",
          "conditions": "BABYSTEP_ZPROBE_OFFSET branch; deployed selection unknown.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:494-500"
        },
        {
          "claim_id": "marlin_probe_offset_direct_editor",
          "kind": "direct_editor",
          "scope": "conditional_source_branch",
          "related_type": {
            "category_id": "calibration",
            "type_id": "leveling"
          },
          "statement": "The alternative reported branch provides a direct probe.offset.z editor.",
          "conditions": "Otherwise HAS_BED_PROBE, as reported; do not assert coexistence with the alternative child branch.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:494-500"
        },
        {
          "claim_id": "marlin_other_feature_children",
          "kind": "child_route",
          "scope": "conditional_source_branch",
          "related_type": null,
          "statement": "Reported children include controller fan, delta calibration, tool offsets, IDEX, BLTouch, TouchMI, tool change and migration. This grouped claim assigns no single operational type to all children.",
          "conditions": "Respective feature gates; delta calibration, tool offsets, IDEX, BLTouch and TouchMI are reported as idle-only. Tool change and migration retain their reported multi-extruder feature conditions.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:505-539"
        },
        {
          "claim_id": "marlin_display_editors",
          "kind": "direct_editor",
          "scope": "conditional_source_branch",
          "related_type": {
            "category_id": "configuration",
            "type_id": "display"
          },
          "statement": "Brightness, contrast and backlight or sleep timeout have reported direct editors.",
          "conditions": "Respective display-capability and timeout gates; deployment and reboot persistence unknown.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:541-555"
        },
        {
          "claim_id": "marlin_option_editors",
          "kind": "direct_editor",
          "scope": "conditional_source_branch",
          "related_type": {
            "category_id": "configuration",
            "type_id": "machine-settings"
          },
          "statement": "Runout, fan-check, recovery and sound options have reported direct editors. A recovery option does not establish a job-recovery operation on this surface.",
          "conditions": "Respective feature gates; mutability does not establish automatic persistence.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:557-580"
        },
        {
          "claim_id": "marlin_retract_and_preheat_children",
          "kind": "child_route",
          "scope": "conditional_source_branch",
          "related_type": {
            "category_id": "configuration",
            "type_id": "machine-settings"
          },
          "statement": "Retract and preheat configuration are child menus. The reviewed preheat child edits fan, nozzle and bed preset variables; it is not an inline parent editor or a live-heating operation.",
          "conditions": "Respective feature gates; preheat requires HAS_PREHEAT and not SLIM_LCD_MENUS. Child storage is optional.",
          "evidence_refs": [
            "marlin_configuration_review"
          ],
          "source_locator": "menu_configuration.cpp:557-580 and 324-349"
        },
        {
          "claim_id": "marlin_store_load_reset_actions",
          "kind": "direct_action",
          "scope": "conditional_source_branch",
          "related_type": {
            "category_id": "configuration",
            "type_id": "backup"
          },
          "statement": "The source reports Store Settings, Load Settings and Restore Defaults actions with different availability conditions.",
          "conditions": "Store requires EEPROM_SETTINGS. Load requires EEPROM_SETTINGS and idle. Restore Defaults requires idle; no EEPROM_SETTINGS requirement is asserted for it. EEPROM_SETTINGS is commented out in the retained Configuration.h baseline.",
          "evidence_refs": [
            "marlin_configuration_review",
            "marlin_configuration_header_review"
          ],
          "source_locator": "menu_configuration.cpp:583-588; Configuration.h:2203-2212"
        }
      ],
      "coexistence": {
        "source_function_inventory": "conditional_union",
        "native_simultaneous_visibility": "unknown",
        "deployed_row_set": "unknown",
        "all_listed_functions_available_together": "not_established"
      },
      "additional_whole_surface_memberships": [],
      "retained_uncertainties": [
        "No identified printer build or complete active feature configuration.",
        "Arbitrary custom-command bodies may have different operational purposes.",
        "Conditional editors and child menus do not establish a homogeneous deployed surface.",
        "Persistence is action-specific and is not inferred for every editable variable.",
        "Native rendering, runtime, hardware, entity and graph acceptance remain unverified."
      ]
    },
    {
      "interface_id": "fdm-qidi-q1-pro-touch",
      "screen_id": "calibration",
      "baseline": {
        "category_id": "calibration",
        "type_id": "calibration-procedure-selection",
        "purpose_status": "narrow_acceptance_reported_by_current_packet",
        "baseline_origin": "Current packet acceptance statement and earlier QIDI advisory; this identity is outside the current 48 holds.",
        "entity_review_status": "legacy-unverified_as_reported_in_earlier_advisory",
        "visual_acceptance": "not_granted_by_this_proposal"
      },
      "proposed_disposition": "preserve_reported_narrow_acceptance",
      "resolution_scope": "selection_or_request_function_of_the_documented_selected_calibration_tab",
      "canonical_changes_applied": false,
      "coverage": "The three named choices and common prerequisite guidance reported for the selected tab; downstream procedures are unknown.",
      "claims": [
        {
          "claim_id": "qidi_calibration_selector_organization",
          "kind": "organizing_purpose",
          "scope": "documented_selected_state",
          "related_type": {
            "category_id": "calibration",
            "type_id": "calibration-procedure-selection"
          },
          "statement": "The selected Calibration tab offers three distinct named calibration choices with shared nozzle-cleanliness guidance.",
          "conditions": "Applies to the reported vendor figure; firmware version and installed-unit identity are unknown.",
          "evidence_refs": [
            "qidi_selected_tab_review"
          ],
          "source_locator": "S1 Printer Settings, img06.jpg, as described by the supplied investigator"
        },
        {
          "claim_id": "qidi_auto_bed_leveling_request",
          "kind": "select_or_request",
          "scope": "documented_selected_state",
          "related_type": {
            "category_id": "calibration",
            "type_id": "leveling"
          },
          "statement": "Auto Bed Leveling is a named choice. The type reference describes the named task domain, not a verified execution screen.",
          "conditions": "Post-selection behavior, destination and execution effects are unknown.",
          "evidence_refs": [
            "qidi_selected_tab_review"
          ],
          "source_locator": "Reported Auto Bed Leveling control in img06.jpg"
        },
        {
          "claim_id": "qidi_input_shaping_request",
          "kind": "select_or_request",
          "scope": "documented_selected_state",
          "related_type": {
            "category_id": "calibration",
            "type_id": "thermal-motion-calibration"
          },
          "statement": "Input shaping is a named choice. This does not establish measurements, progress, results or saved settings on this tab.",
          "conditions": "Post-selection behavior, destination and execution effects are unknown.",
          "evidence_refs": [
            "qidi_selected_tab_review"
          ],
          "source_locator": "Reported Input shaping control in img06.jpg"
        },
        {
          "claim_id": "qidi_platform_calibration_request",
          "kind": "select_or_request",
          "scope": "documented_selected_state",
          "related_type": null,
          "statement": "Platform calibration is a named choice. No narrower procedure-screen type is assigned from the label and supplied guidance alone.",
          "conditions": "Exact procedure, destination, execution and persistence are unknown.",
          "evidence_refs": [
            "qidi_selected_tab_review"
          ],
          "source_locator": "Reported Platform calibration control in img06.jpg"
        }
      ],
      "coexistence": {
        "three_choices_on_selected_tab": "supported_by_supplied_investigator_report",
        "procedure_execution_on_tab": "unknown",
        "installed_unit_behavior": "unknown"
      },
      "additional_whole_surface_memberships": [],
      "retained_uncertainties": [
        "Whether selection executes immediately, opens a wizard or requests confirmation.",
        "Procedure destinations, progress, results, cancellation and return behavior.",
        "Firmware version for this figure; a filename date is not a version.",
        "Firmware V1.1.1 shown in another image does not transfer to this figure.",
        "Default entry tab, installed deployment, entity and visual acceptance remain separate."
      ]
    }
  ],
  "common_effects": {
    "change_existing_identities": false,
    "change_existing_graphs": false,
    "create_task_ownership": false,
    "change_numerical_models": false,
    "clear_other_holds": false,
    "rewrite_historical_chapters": false,
    "implementation_acceptance": "not_assessed",
    "application_requirement": "Any later accepted decision must be bound to the parent's actual current sources and review records."
  }
}
```

---

## C. Individual triage of all 48 current identities

**Codes**

- **E — Evidence insufficient:** retain uncertainty because the supplied material does not establish the relevant contents, scope, or behavior.
- **O — Organizing-purpose lead:** an existing type may be defensible after an explicitly scoped source review.
- **M — Genuine multifunction candidate:** investigate substantive functions within one bounded surface; this is not accepted multiple membership.
- **A — Aggregate or conditional caveat:** different states, callers, branches, documentary regions, or versions must remain distinguished.

Codes can coexist. **Every current effective hold remains unchanged by this review.** The LulzBot row includes a specific proposal for later source-qualified resolution. All other positive classifications below are research leads unless explicitly described as already reported acceptance.

The source IDs and locators in each row are local to that interface’s supplied catalogue/review record. They identify evidence reported in the packet, not new inspection of the referenced manual or source file. multifunction-advisor-packet

### C1. Identities 1–16

| # | Exact identity | Current uncertain pair | Individual triage |
|---:|---|---|---|
| 1 | `cnc-fanuc-20ta-crt-mdi-1994 / sys-pmc` | `support/diagnostics` | **A.** S1 PDF pp.260–261 / printed pp.248–249 combine selection, ladder/status/trace inspection, parameters/data, and stop/run/I/O controls. The image is a transition diagram, not a landing CRT. Record branch-specific functions without claiming one simultaneous screen. Preserve the inherited “PMC option” as unverified; those pages do not establish optionality or installation. SPEED belongs to I/O; TIMER and COUNTR to PMCPRM. |
| 2 | `cnc-fanuc-20ta-crt-mdi-1994 / custom` | `programs/program-editing` | **E + A.** S1 PDF pp.248, 264 and 15 distinguish conversational guidance from builder-created content and defer actual semantics. B-62204E-1, builder documentation, and installed content are absent. Alternative implementations are not several proven capabilities. Editing, invocation, help, preview, and navigation remain unknown; the retained description figure does not show the screen body. |
| 3 | `cnc-haas-next-gen-control / edit-mdi` | `programs/command-entry` | **A.** S1 pp.63/73 and S2 pp.201–202 distinguish EDIT, MDI, and display-key behavior. F5.2 shows only a partial EDIT: MDI input pane, not the complete EDIT/VPS/background editor. Preserve state-scoped entry and editing claims; do not infer simultaneous functions or narrow the frozen composite to its pictured child. The 2020/2023 editions do not prove installed equivalence. |
| 4 | `cnc-haas-next-gen-control / offsets` | `calibration/work-coordinate` | **A.** S1 pp.63/75 describes TOOL and WORK tabs; S2 p.187 F4.40 and p.192 F4.44 show different active tables. The retained crop shows TOOL. Tool management and work coordinates are separate supported domains, but the record aggregates selected states. Do not use the TOOL image as WORK evidence or turn the parent into a calibration-procedure selector. |
| 5 | `cnc-haas-next-gen-control / alarms` | `support/alarms` | **O + A.** The supplied review reports that S1 p.89 introduces current alarms, history, and definitions; pp.89–90 also document messages and key history. That stated purpose supports investigating `alarms` as a source-organizing classification. Three alarm-related tabs out of five is not dominance evidence. Preserve the superseded earlier retention, tab distinctions, and unknown native layout/default; the reconstruction cannot settle the whole frozen record. |
| 6 | `cnc-haas-next-gen-control / diagnostics` | `support/diagnostics` | **A + E.** S1 p.63 describes several areas; p.104 F2.43 depicts Maintenance → Touchscreen, while p.88 and p.254 mention GAUGES and I/O. The child image does not establish the root’s purpose or direct operations. Root organization and some nesting remain unknown. Navigation is only a lead for a properly bounded selector; do not transfer child calibration or diagnostic behavior to the parent. |
| 7 | `cnc-haas-next-gen-control / settings` | `configuration/machine-settings` | **O + A.** S1 pp.63, 86 and 457 documents setting selection/value changes; GRAPHICS simulates, and p.90 names NOTIFICATIONS. Investigate a settings-organizing source purpose without requiring click dominance. The tab bar is a union of textual mentions, however, and the native root is absent. Preserve separate facets and the current hold; p.86 F2.26 is Active Codes, not Settings. |
| 8 | `cnc-heidenhain-tnc640 / touch-panel` | `configuration/display` | **E + A.** S1 p.531 §15.1 identifies an integrated operating panel whose content changes by mode; the review mentions modes, files, and help. The touchscreen variant requires builder enablement. Neither display preferences nor simultaneous availability of all functions is established. Bound the mode and panel-versus-screen identity before classification. Navigation remains only a possible lead. |
| 9 | `cnc-hurco-winmax-mill / system-config` | `configuration/machine-settings` | **E + O.** S1 p.56 / printed 1-48 and the catalogue mention machine/controller/software information and enabling or disabling options. A configuration purpose is plausible, but the reconstruction contains documented soft-key names with unknown layout/values. Whether the record offers direct edits, information, or routes remains unknown. Do not automatically grant settings-plus-identity membership. |
| 10 | `cnc-hurco-winmax-mill / user-prefs` | `configuration/display` | **E + O; A possible.** The review lists serial, FTP, rotary, runtime, language, logging, and export preferences; S1 pp.57–58 supports preference groups and backup export. `display` is narrow, but the functions may share a configuration purpose. Establish whether this is an editor, selector, or collection of pages before proposing a replacement or additional membership. |
| 11 | `cnc-mazak-mazatrol-t32b-qt15n-1991 / setup` | `support/identity` | **E.** S1 p.4 / printed 3-1 supplies only SET UP INFO. The reconstruction explicitly marks the body unknown. Device identity and other purposes remain unestablished. The catalogue’s title-derived “high” confidence does not override the later hold. |
| 12 | `cnc-mazak-mazatrol-t32b-qt15n-1991 / diag` | `support/diagnostics` | **E.** The same source page supplies DIAGNOS as a menu label, without the display contents. Diagnostics, particular actions, destinations, and multifunctionality remain unknown. Preserve the label evidence without treating the name as operational qualification. |
| 13 | `cnc-mazak-mazatrol-t32b-qt15n-1991 / map` | `programs/preview` | **E.** S1 p.4 / printed 3-1 supplies DISPLAY MAP only; the catalogue says its contents are undocumented. “MAP” establishes neither job geometry preview nor navigation. No positive functional membership is justified. |
| 14 | `cnc-siemens-808d-milling-ppu / tsm-window` | `overview/status` | **O + M.** S1 pp.22–23 is reported to describe tool-number, spindle-speed and direction inputs, MCP CYCLE START activation, RESET stopping, and Back. Conditions include JOG and an existing tool. This challenges passive `status` and warrants testing `process/manual_operation`, including its boundary against command entry. Multiple commanded operations need not produce multiple primary types. Full source qualification remains pending. |
| 15 | `cnc-siemens-808d-milling-ppu / offset-area` | `calibration/work-coordinate` | **A + O for a scoped state.** S1 p.282 A.1.3 is described as a Tool list with tool controls and links to Work offset, R variables, and data areas; pp.20/45 concern area entry and tool wear. The pictured Tool list is a `tool-management` lead, but the frozen identity is the broader area. Do not silently narrow it or infer inline work-coordinate editing from a route. |
| 16 | `cnc-siemens-840d-hmi-embedded-2004 / channel_switch` | `configuration/network` | **E.** S1 p.61 / printed 2-61 establishes activation of the channel-switchover key. The review leaves operating-channel selection versus NCU connection unresolved. The title’s reference to NCU/PLC units does not settle the operation. Determine the actual behavior before choosing navigation or connection configuration; multifunctionality is not established. |

### C2. Identities 17–32

| # | Exact identity | Current uncertain pair | Individual triage |
|---:|---|---|---|
| 17 | `cnc-siemens-sinumerik-802sc / diagnostics` | `support/diagnostics` | **E + O; A possible.** S1 p.89 / printed 7-7 §7.2/Fig.7-4 and p.15’s chart identify the area. Catalogue features combine pending alarms, cancel criteria, service axes, startup, and machine data. Inspect direct contents versus destinations before choosing alarms or diagnostics as the organizing purpose. The metadata does not establish simultaneous operations. |
| 18 | `cnc-siemens-sinumerik-810t-1993 / auto-setting` | `calibration/work-coordinate` | **A.** S1 p.68 / printed 2-48 is a menu-tree diagram of successive bars: offsets, R parameters, spindle, angle, and scale; `>` and ZERO-OFFSET lead onward. This is not proof of one work-coordinate editor or one multifunction CRT. Preserve documentary component and route claims without accepting the aggregate as a single operating state. |
| 19 | `cnc-siemens-sinumerik-810t-1993 / auto-actual` | `programs/preview` | **A.** The p.68 tree combines program selection, guiding, simulation, plane, input/display, and a subsequent plane-selection bar. SIMULATION does not classify all those functions as preview. Descendant plane controls cannot be treated as concurrently available parent operations. Keep the aggregate held. |
| 20 | `cnc-siemens-sinumerik-810t-1993 / auto-diag` | `support/diagnostics` | **A.** S1 p.69 / printed 2-49 is a whole AUTOMATIC-tree continuation page encompassing block search, diagnosis, and over-store; diagnosis continues on JOG pages. The evidence unit is documentary. Neither one branch nor the retained title establishes a single diagnostic screen. |
| 21 | `cnc-siemens-sinumerik-810t-1993 / jog-store` | `motion/jog` | **A.** S1 p.72 / printed 2-51 diagrams TO AUTOM., ZO AUTOM., OVER-STORE and STORE X/Z descendants. Placement in a JOG tree does not establish manual axis motion as the organizing task. Offset/storage relationships also do not establish calibration-procedure selection. Preserve the scoped relationships and unresolved aggregate. |
| 22 | `cnc-siemens-sinumerik-one-or-840d-sl / tsm` | `motion/jog` | **O + M.** S1 p.18 §2.3, guide 10/2015, reports one form with tool change, spindle speed/direction, M functions, zero offsets, plane, and gear fields. JOG mode does not make the form’s purpose jogging. Investigate `process/manual_operation` before multiplying types, while checking exact request behavior and more-specific exclusions. Do not generalize the 2015 evidence to every installed ONE/840D-sl variant. |
| 23 | `cnc-siemens-sinumerik-one-or-840d-sl / collision` | `support/diagnostics` | **E.** S1 p.54 §2.16 and catalogue metadata mention collision monitoring in JOG/MDA/AUTO, machine data, and visualization, conditional on the option. They do not distinguish protection configuration, monitoring, alarms, and visualization at this screen. Availability in several modes does not itself prove multifunctionality or a documentary union. |
| 24 | `cnc-siemens-sinumerik-system3-1988 / mda_teachin` | `programs/command-entry` | **E.** S1 p.32 / printed 4-4 reports program-number input, decoding, and starting within MDA teach-in. Actual teaching, recording, and editing behavior is insufficiently described to distinguish entry, authoring, or execution organization. Do not derive several memberships from the hybrid name. Preserve the missing original download URL. |
| 25 | `cnc-tormach-pathpilot-touch / offsets` | `calibration/work-coordinate` | **M + E; O possible.** S1 Offsets Tab and S2 Set Tool Length Offsets, step 1, report backups, tool-table CSV transfer, tool offsets, ETS, G30, and work-offset viewing. Establish which operations occur on the tab and which open children. The annotated, partly blurred `kb-069` tool-table image does not prove dominance or all co-presence. A common organizing purpose remains a research question. |
| 26 | `cnc-tormach-pathpilot-touch / status` | `overview/status` | **M + E; O possible.** S1 Status Tab and the update procedure report diagnostic information, errors, Internet configuration, and updates/previous-version installation. The older screenshot identifies status labels plus INTERNET and UPDATE. Separate displayed information from child workflows before retaining status or proposing diagnosis. Preserve mixed-version provenance and the Internet requirement for Check Online. |
| 27 | `desktop-mach3 / settings` | `configuration/machine-settings` | **O + M + E.** S1 p.142 / printed 11-2 and p.79 / printed 6-11 §6.2.15 concern runtime settings, limit overrides, units, encoder/MPG displays, and reference/tool-change controls. Configuration is a plausible organizing lead; persistence and full effects remain unknown. Preserve Rev 1.84-B1 and the Mach2 page-header versus Mach3 caption mismatch. |
| 28 | `fdm-bambu-x1c-touch / controls` | `materials/material-handling` | **M + O + E.** S1 §Controls, `ctl-ed17b8.jpg`, and §§1–7 report status, navigation, fan/speed, motion, nozzle/extruder, heatbed, and a light toggle. Test `manual_operation` only after distinguishing direct commands from child links. One LED toggle does not qualify the whole screen as `lighting-output`. X1C chamber temperature is displayed; active chamber setting is the X1E exception. |
| 29 | `fdm-bambu-x1c-touch / filament.spool.edit` | `materials/material-handling` | **A + E; conditional O.** S1 §Filament → Spool distinguishes view-only RFID parameters from editable unread-RFID information. The pictured edit fields come from an H2-path image, so native X1C identity is unknown. Preserve Load and Re-Read separately. `machine-settings` is a conditional lead; persistence and stock-record management are unestablished, so `consumable-inventory` is not justified. |
| 30 | `fdm-creality-ender3-v2-knob / main.print.printing-display.tune` | `process/process-settings` | **O + E.** The retained correction describes print speed, nozzle/bed temperature, fan, and Z-offset adjustments during printing; S1 p.20 / printed p.19 provides the tree. A common in-print adjustment purpose deserves review without requiring identical field domains. Exact labels/boundaries remain incomplete. Preserve the earlier correction and later uncertainty; the reconstruction is not native layout evidence. |
| 31 | `fdm-creality-ender3-v2-knob / main.info` | `support/identity` | **E.** The evidence quotes Info and generic Back behavior at S1 p.20. The catalogue’s “such as firmware version” condition supplies no field-level evidence sufficient to overturn the specific hold. Actual contents remain unknown. This is not demonstrated multifunctionality. |
| 32 | `fdm-duet-paneldue / setup` | `configuration/machine-settings` | **O + M.** Pinned `CreateSetupTabFields:1093–1133` includes baud, calibration, reset, combining/log options, and IP; the catalogue reports settings saved on leaving and suppressed host polling. This is a strong controller/panel-configuration lead despite varied functions. Verify full handlers and scope before acceptance. One touch-calibration button does not establish a calibration selector; reconstruction values and gradient remain illustrative. |

### C3. Identities 33–48

| # | Exact identity | Current uncertain pair | Individual triage |
|---:|---|---|---|
| 33 | `fdm-klipper-lcd-menu-cfg / edit-main.tune` | `process/process-settings` | **A.** `menu.cfg:103/114/125` identifies Speed, Flow, and Offset Z; one shared editor represents the selected field. This is conditional task identity, not three simultaneous operations. Preserve field-qualified process/offset claims and the unknown selection. An `entry` interaction-form annotation could be considered under the actual definition, but would not resolve the operational-purpose hold. |
| 34 | `fdm-klipper-lcd-menu-cfg / edit-main.filament` | `materials/material-handling` | **A.** The selected input is hotend target (`menu.cfg:601`) or Feed (`:647`). Heating and extrusion are different actions; positive feed is not automatically a load/unload workflow, and separate commands implement those workflows. Preserve caller, extruder, and configuration unknowns. Shared editing mechanics establish neither simultaneous multifunctionality nor one accepted operational type. |
| 35 | `fdm-lulzbot-taz5-glcd-2016 / configuration` | `configuration/machine-settings` | **O, with a specific source-qualified proposal.** The supplied investigator reports p.58 §3.5 and p.62 Fig.3.4 as configuration management with Advanced, Save, Load, and Restore. Retaining `machine-settings` is defensible at documented-menu scope; backup is secondary, Advanced editing is in the child. Preserve terminology/model mismatches, conceptual-map status, firmware/rendering/route unknowns. Three actions versus one submenu is not dominance evidence. |
| 36 | `fdm-marlin-btt-tft35-touch / print_summary` | `support/statistics` | **A + O.** `PrintingMenu.c:435/480`, `Print.c:490`, and `Popup.c:220` report successful/aborted outcomes, previous-print access, and acknowledgement. Those contexts may share a retrospective-report purpose, making `statistics` worth reconsidering. Preserve the current hold pending full contextual review. No recovery controls are shown; an aborted report does not justify `recovery` membership. Runtime values are not observed outcome data. |
| 37 | `fdm-marlin-btt-tft35-touch / marlin_mode` | `overview/navigation` | **A + E.** The source describes an emulator/transport surface receiving printer-drawn content and transmitting encoder input. Only its frame is reconstructed. Mode switching elsewhere does not classify the displayed printer task as navigation. Preserve emulator/board conditions. Attached firmware, actual content, and operational purpose remain unknown; do not assign every potentially transported function to this record. |
| 38 | `fdm-marlin-reprapdiscount-fgsc-menu / configuration` | `configuration/machine-settings` | **A + O at source-function scope.** The supplied review of `menu_configuration.cpp:471–591` supports a configuration-organizing interpretation, but the record unions gated children, direct editors, and actions. Store/Load require EEPROM; Load/Restore require idle; the retained EEPROM flag is commented out. Preheat children edit presets, not live heating. Retain the screen-level hold and unknown deployed coexistence. |
| 39 | `fdm-prusa-mk3s-lcd-fw3-x / support` | `support/help` | **A + E; M remains a lead.** S2 immediate information/full-length export and S1 hierarchy combine parent identity/status, links, and diagnostic destinations. The export is 3.10.0-4481; the hierarchy describes 3.13.0. Preserve Einsy/MiniRambo, MMU, and network conditions. Child sensor/calibration readings cannot be transferred to the parent, and a scrolled export does not establish one simultaneous visible state. |
| 40 | `fdm-smoothieware-glcd-panel / configure_screen` | `configuration/machine-settings` | **O + M + E.** S5 `MainMenuScreen.cpp:46–93` and S14 `ModifyValuesScreen.cpp:163–170` support reported acceleration/steps/Z/contrast edits and truncation. Controller/axis configuration is a plausible common purpose despite the display function. Full effects and persistence are not supplied. Preserve illustrative reconstruction values; live mutability does not establish saving or a calibration routine. |
| 41 | `laser-epilog-zing-keypad / twokey` | `configuration/machine-settings` | **E + A risk.** S1 p.5 / manual p.57 lists several key combinations, Up/Down editing, and Go saving, but item-specific effects and one combined displayed state are not established. Preserve the possible documentary-family scope. A save gesture does not classify unidentified values, and LCD layout remains unknown. |
| 42 | `multi-snapmaker-2-touch-laser-flow / select-mode` | `process/process-settings` | **O + E.** S1 Manual Mode on Touchscreen, step 4, and the recorded figure/features identify Auto versus Manual height setting within one laser workflow. `process-settings`, which includes focus, is a lead. Determine the exact selector role before resolution. Two modes of one task are not two calibration routines or proof of multifunctionality. Preserve the historical correction from navigation. |
| 43 | `plasma-hypertherm-edge-connect-phoenix / soc-station` | `configuration/machine-settings` | **M + O + E.** S1 p.66 reports station enable/disable and manual/program mode with an always-visible speed/Start/Stop strip. Investigate station operation, job control, and process adjustment; the title does not establish persistent configuration. Preserve station 1–8 versus 9–20 setup sources and the speed-pot prerequisite. “Manual” alone does not establish `manual_operation` over a more specific job purpose. |
| 44 | `pnp-neoden-neoden7 / vision-align` | `calibration/work-coordinate` | **A + O for the pictured caller.** S1 p.16 / printed p.12 Fig.2.1.3.3 supports moving the camera to find a fiducial and save alignment. `work-coordinate` is plausible for that instance. Other caller notes do not establish feeder reuse of the exact figure. Keep the shared-record hold and unknown caller controls. Alignment-purpose video does not qualify as `live-video`. |
| 45 | `pnp-neoden-neoden7 / mount-config` | `configuration/machine-settings` | **M + O + E.** The supplied review of S1 pp.25–26 identifies one dialog with mounting options, log level, and a direct post-mount Rail raise PCB action. This is a strong bounded multifunction candidate. Investigate its configuration versus job/process organization without counting controls. Persistence and cross-job scope remain unknown; neither a rail action nor an options majority settles the whole-screen type. |
| 46 | `pnp-neoden-neoden7 / manual-test` | `support/diagnostics` | **E.** S1 p.26 establishes the tab strip; p.28’s fiducial-camera setup instructs head movement, Nozzle #1, and Back. Body controls and test feedback are undocumented. Diagnostics is not established; jogging or service calibration are possibilities only after fuller evidence. Participation in a calibration procedure does not establish the screen’s organizing purpose. |
| 47 | `resin-prusa-sl1-touch / area-fill` | `process/process-settings` | **E + A/entity caveat.** The supplied exact-source review of HTML 157–165 identifies Threshold and Above/Below settings as siblings. Values, effects, editability, and separate destinations remain unknown; the earlier nested interpretation is unsupported. Preserve the provisional identity/edges, print-start condition, SL1/SL1S applicability, and unspecified firmware. This is not evidence of a multifunction page. |
| 48 | `resin-prusa-sl1-touch / platform-tank` | `materials/material-handling` | **E; M lead with scope caveat.** HTML 195–206 reportedly lists three action labels and five parameter/value labels, but widgets, consequences, and organization are unknown. S3 depicts only the parent row/chevron. No loading/unloading is listed. Do not convert the nested list into proven simultaneous direct controls, `manual_operation`, or accepted material handling. |

### C4. What this triage establishes

The 48 records do not support one uniform remedy.

There are:

- **Missing-content cases**, such as the three Mazak labels, Creality Info, the BTT emulator’s transported contents, and NeoDen Manual Test.
- **Clear scope problems**, such as the 810T documentary bars, Haas tab composites, Klipper selected-input editors, and Marlin’s conditional source function.
- **Promising organizing-purpose cases**, including LulzBot, PanelDue, the T,S,M forms, and several configuration/reporting surfaces.
- **Actual mixed-surface candidates**, particularly the T,S,M forms, Bambu Controls, PanelDue Setup, and NeoDen’s mounting dialog—subject to their individual evidence limits.

The old QIDI comparative audit answered whether those records qualified for a dedicated calibration selector. Its “different,” “adjacent,” and “insufficient” dispositions do not independently resolve their broader organizing purposes.

---

## D. Preservation and acceptance checklist

The following are gates for any later research implementation and regenerated research publication. They are not claimed as completed consumer, browser, source-image, or hardware tests.

| Gate | Required preservation or acceptance condition |
|---|---|
| **D1 — Frozen inventory** | Preserve exact identity tuples and graphs. The supplied current lists contain 48 matching uncertain identities and 50 definitions. The opening’s 2,102 entities, 83 graphs, 44 resolved identities, and 600 unresolved attention rows are corpus-level reported figures, not a complete corpus recounted here. Reconcile later work against the actual current baseline. |
| **D2 — Taxonomy meaning** | Keep the 11-category/50-type structure and every definition’s inclusion/exclusion requirements. Validate every referenced category/type pair. Do not introduce arbitrary functional tags, a third taxonomy level, or a mixed-screen bucket through the metadata contract. |
| **D3 — Independent claim scopes** | Store source-function organization, documented-state organization, direct functions, requests, routes, documentary components, and deployment claims distinctly. A supported feature must not clear an unresolved organizing purpose. A source-function resolution must not silently become deployed-state acceptance. |
| **D4 — Evidence and missing sources** | Bind later decisions to exact current source, catalogue, and review records. Distinguish supplied investigator findings from fresh inspection and derivative catalogue text from primary evidence. Preserve missing bodies, absent URLs, unavailable builder documentation, unknown firmware, and unsupported destinations. Reported hashes are not newly verified hashes. |
| **D5 — Identity versus images** | Count unique identities, identities with images, distinct image assets/crops, and displayed image appearances separately. An image shown under two groups creates two appearances, not two entities or two independent observations. Reusing one asset across identities does not justify merging those identities. |
| **D6 — Image applicability** | Preserve native screenshot, documentary diagram, full manual page, scrolled export, reconstruction, and unknown-body placeholder distinctions. Existing `image.type: screenshot` metadata sometimes accompanies explicit diagram caveats. An image of TOOL, a maintenance child, or an H2-derived page must not visually qualify WORK, a parent Diagnostics root, or native X1C behavior. |
| **D7 — Deduplication and filters** | Deduplicate within a group by exact identity. Category totals use distinct unions, not sums of overlapping type counts. Separate accepted members, feature-related examples, conditional/documentary examples, and unresolved candidates. OR filtering uses a union. An AND match across conditional claims must not imply coexistence in one build or state. Unknown coexistence must remain visible. |
| **D8 — Numerical separation** | Keep expanded membership relations out of score and attention aggregation. Do not duplicate budgets, divide by the number of memberships, assign equal shares, infer ownership from image placement, or turn unknown into zero. Deduplicating after an expanded join is not by itself a sound demand model. Preserve all existing task participation, profiles, timelines, frequency/duration assumptions, scores, and unresolved rows. |
| **D9 — History and chronology** | Append scoped decisions with evidence and rationale; retain old reviews, semantic corrections, and their conditions. Do not rewrite historical chapters or their then-current counts. The appended QIDI review’s 49 types/50 holds is historical; QIDI and MakerBot must not be restored to the present 48-hold census. |
| **D10 — Backwards compatibility** | Preserve the old scalar category/type and effective review status for existing consumers. Do not replace the scalar with an array, select the first association as a primary, or let a known secondary feature erase uncertainty. Any new projection must specify its meaning and remain distinguishable from the frozen baseline. |
| **D11 — Research presentation** | Every repeated image must explain why it appears: accepted whole-surface member, related feature, conditional claim, or documentary example. Show applicable source scope and unresolved-primary status. Display counts with their unit and filter scope. These requirements concern the research catalogue; they do not authorize product-interface changes. |
| **D12 — Separate acceptance dimensions** | Purpose acceptance must not implicitly accept entity granularity, native pixels, firmware deployment, graph routes, persistence, runtime behavior, hardware effects, task demand, or numerical ownership. Missing native pixels alone need not defeat a well-supported textual/source-function purpose claim, but they remain missing visual evidence. |

### Required boundary checks for a later implementation

The semantic representation should be able to express all of the following without contradictory counts or status changes:

1. **LulzBot:** configuration organization is supported at documented-menu scope; save/load/reset is a secondary function; Advanced parameter editing remains in the child.
2. **Marlin:** a source-function configuration claim coexists with an unresolved deployed-screen claim. Store/Load retain EEPROM conditions; Load/Restore retain idle conditions; Restore does not acquire an invented EEPROM gate.
3. **QIDI:** one selected calibration selector with three requests remains one entity. The requests create no procedure screens, execution claims, or demand shares.
4. **Bambu:** a light toggle remains a feature unless the full `lighting-output` predicate independently qualifies the screen.
5. **NeoDen alignment:** the camera belongs to a specific alignment workflow; it is not automatically a general live-video screen.
6. **Klipper editors:** field-conditioned operational claims do not become simultaneously active functions; a form-level entry annotation does not resolve the selected task.
7. **Mazak:** a named menu item with unknown contents stays unknown even if the frozen catalogue confidence says high.
8. **Overlapping discovery:** showing one identity in several research groups leaves identity counts and numerical outputs unchanged, while appearance and relation counts are reported separately.

**Coverage:** A recommendation, B complete semantic contract with three grounded records, C all 48 current identities, and D preservation/acceptance gates are supplied. **Missing mandatory output IDs: none.** The remaining unknowns are evidence and acceptance limits identified above; no canonical classification, graph, product interface, historical chapter, or numerical model has been changed.