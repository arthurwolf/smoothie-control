"""Compile a screenless WAZER replacement world from resolved canonical owners."""

from copy import deepcopy
import math
from typing import Any, Callable
from hypothetical_scoring import number, scope_raw

phases = (
    "setup",
    "day-to-day",
    "debugging",
    "maintenance",
)  # Keep commissioning separate.
new_roots = {
    "waterjet-tank-clean",
    "waterjet-water-seals",
    "waterjet-abrasive-flow",
    "waterjet-level-setup",
}
parent_ids = {
    "daily-clean",
    "inspect-stock",
    "prove-safety",
    "sensors",
    "sensor-fault",
    "material-profile",
}
function_contract = {
    "waterjet-tank-clean": {"maintenance": ("tank_cycles", {"waterjet-tank-clean"})},
    "waterjet-abrasive-path": {
        "maintenance": ("service_opportunities", {"daily-clean"})
    },
    "waterjet-cutbed-level": {"day-to-day": ("jobs", {"inspect-stock"})},
    "waterjet-water-seals": {
        "maintenance": ("service_opportunities", {"waterjet-water-seals"})
    },
    "waterjet-abrasive-flow": {
        "setup": ("commissioning", {"waterjet-abrasive-flow"}),
        "debugging": ("affected_jobs", {"waterjet-abrasive-flow"}),
        "maintenance": ("service_opportunities", {"waterjet-abrasive-flow"}),
    },
    "waterjet-level-setup": {
        "setup": ("commissioning", {"waterjet-level-setup"}),
        "debugging": ("affected_jobs", {"waterjet-level-setup"}),
    },
    "waterjet-input-check": {
        "setup": ("commissioning", {"prove-safety", "sensors"}),
        "maintenance": ("service_opportunities", {"prove-safety", "sensors"}),
        "debugging": ("affected_jobs", {"sensor-fault"}),
    },
    "waterjet-cut-rate-test": {
        "setup": ("commissioning", {"material-profile"}),
        "day-to-day": ("novel_jobs", {"material-profile"}),
    },
}
expected_units = {
    "triple_order": ["low", "reference", "high"],
    "sessions": "sessions_per_30_days",
    "jobs_per_session": "counted_cuts_per_session",
    "novel_fraction": "novel_jobs_per_counted_cut",
    "fault_probability": "affected_jobs_per_counted_cut",
    "extra_idle_cycles": "additional_nonoverlapping_tank_cycles_per_30_days",
    "runtime_hours_per_cut": "machine_runtime_hours_per_counted_cut",
    "service_interval_hours": "machine_runtime_hours_per_service_opportunity",
    "rate": "group_executions_per_named_driver_opportunity",
    "multiplicity": "component_executions_per_group_execution",
    "active_minutes": "human_active_minutes_per_component_execution",
    "panel_fraction": "ui_active_minutes_per_human_active_minute",
    "parent_reservations": "fraction_of_selected_baseline_active_and_ui_budget",
    "automated_elapsed_minutes": "machine_elapsed_minutes_per_component_execution",
}


def _require(condition: bool, message: str) -> None:
    if not condition:
        raise ValueError(message)


def _number(value: Any, label: str, maximum: float | None = None) -> float:
    try:
        return float(number(value, label, maximum))
    except (OverflowError, TypeError) as error:
        raise ValueError("Invalid numeric " + label) from error


def _keys(value: Any, expected: set[str], label: str) -> None:
    _require(
        isinstance(value, dict) and set(value) == expected, "Invalid fields: " + label
    )


def _triple(value: Any, label: str, maximum: float | None = None) -> None:
    _require(isinstance(value, list) and len(value) == 3, "Expected triple: " + label)
    values = [_number(item, label, maximum) for item in value]
    _require(values == sorted(values), "Unordered triple: " + label)


def _close(left: float, right: float, label: str) -> None:
    _number(left, label)
    _number(right, label)
    _require(
        math.isclose(left, right, rel_tol=1e-9, abs_tol=1e-9),
        "Conservation failure: " + label,
    )


def _validate_spec(spec: dict[str, Any]) -> None:
    fields = {
        "schema_version",
        "source_model_id",
        "source_machine_id",
        "baseline_machine_id",
        "basis",
        "observed_frequency",
        "observed_duration",
        "screen_graph",
        "source",
        "units",
        "assumptions",
        "runtime_hours_per_cut",
        "service_interval_hours",
        "profiles",
        "parent_reservations",
        "remainder_boundaries",
        "boundary_exclusions",
        "functions",
    }
    _keys(spec, fields, "source specification")
    _require(
        type(spec["schema_version"]) is int and spec["schema_version"] == 1,
        "Unknown source schema",
    )
    _require(
        (
            spec["source_model_id"],
            spec["source_machine_id"],
            spec["baseline_machine_id"],
            spec["basis"],
        )
        == ("wazer_v7_ownership_v1", "waterjet", "other-cnc", "analyst_assumption"),
        "Wrong source scope",
    )
    _require(
        all(
            spec[key] is None
            for key in ("observed_frequency", "observed_duration", "screen_graph")
        ),
        "Observations and graph must remain unknown",
    )
    _require(spec["units"] == expected_units, "Source units mismatch")
    _keys(spec["source"], {"url", "sha256", "pdf_pages"}, "source citation")
    _require(
        spec["source"]["pdf_pages"] == [87, 107, 109]
        and isinstance(spec["source"]["url"], str)
        and bool(spec["source"]["url"]),
        "Source pages missing",
    )
    digest = spec["source"]["sha256"]
    _require(
        isinstance(digest, str)
        and len(digest) == 64
        and set(digest) <= set("0123456789abcdef"),
        "Invalid source digest",
    )
    assumption_keys = {
        "jobs",
        "runtime",
        "cadence",
        "idle",
        "rebase",
        "episode_union",
        "input_owner",
        "phase",
        "effort",
        "seals",
        "scope_limit",
    }
    _keys(spec["assumptions"], assumption_keys, "assumptions")
    _require(
        all(
            isinstance(text, str) and text.strip()
            for text in spec["assumptions"].values()
        ),
        "Missing assumption explanation",
    )
    _triple(spec["runtime_hours_per_cut"], "runtime hours per cut")
    _require(
        _number(spec["service_interval_hours"], "service interval") == 4,
        "Expected supplied four-hour prescription",
    )
    _keys(
        spec["profiles"], {"occasional", "prototype", "repeat-production"}, "profiles"
    )
    for profile_id, profile in spec["profiles"].items():
        _keys(
            profile,
            {
                "scenario_id",
                "sessions",
                "jobs_per_session",
                "novel_fraction",
                "fault_probability",
                "extra_idle_cycles",
            },
            profile_id,
        )
        _require(
            profile["scenario_id"] == "waterjet--" + profile_id,
            "Source scenario/profile mismatch",
        )
        for field in (
            "sessions",
            "jobs_per_session",
            "novel_fraction",
            "fault_probability",
            "extra_idle_cycles",
        ):
            _triple(
                profile[field],
                field,
                1 if field in ("novel_fraction", "fault_probability") else None,
            )
    _keys(spec["parent_reservations"], parent_ids, "parent reservations")
    _keys(spec["remainder_boundaries"], parent_ids, "parent remainder boundaries")
    for parent_id, fraction in spec["parent_reservations"].items():
        _require(
            _number(fraction, "parent reservation", 1) < 1,
            "Generic remainder must be retained",
        )
        _require(
            isinstance(spec["remainder_boundaries"][parent_id], str)
            and bool(spec["remainder_boundaries"][parent_id].strip()),
            "Missing remainder boundary",
        )
    _keys(
        spec["boundary_exclusions"],
        {"housekeeping", "initial-selftest", "monitor-process"},
        "boundary exclusions",
    )
    _require(
        all(
            isinstance(text, str) and text.strip()
            for text in spec["boundary_exclusions"].values()
        ),
        "Missing exclusion boundary",
    )
    _require(isinstance(spec["functions"], list), "Functions must be a list")
    ids = [row.get("id") for row in spec["functions"] if isinstance(row, dict)]
    _require(
        all(isinstance(identity, str) for identity in ids), "Invalid source function ID"
    )
    _require(
        len(ids) == len(spec["functions"]) == 8
        and len(set(ids)) == 8
        and set(ids) == set(function_contract),
        "Expected eight unique source functions",
    )
    for row in spec["functions"]:
        _keys(
            row,
            {
                "id",
                "title",
                "ownership",
                "pdf_page",
                "owner_by_phase",
                "counts",
                "multiplicity",
                "active_minutes",
                "panel_fraction",
                "boundary",
                "observed_frequency",
                "observed_duration",
                "automated_elapsed_minutes",
            },
            row["id"],
        )
        _require(
            isinstance(row["title"], str) and bool(row["title"].strip()),
            "Missing source task title",
        )
        contract = function_contract[row["id"]]
        _require(
            row["ownership"]
            == (
                "new_disjoint_root"
                if row["id"] in new_roots
                else "replacement_component"
            ),
            "Wrong ownership mode",
        )
        _keys(row["counts"], set(contract), "function phase counts")
        _keys(row["owner_by_phase"], set(contract), "function phase owners")
        _require(
            type(row["multiplicity"]) is int
            and row["multiplicity"]
            == (2 if row["id"] == "waterjet-cutbed-level" else 1),
            "Wrong component multiplicity",
        )
        _triple(row["active_minutes"], "component active minutes")
        _triple(row["panel_fraction"], "component UI fraction", 1)
        _require(
            all(
                row[key] is None
                for key in (
                    "observed_frequency",
                    "observed_duration",
                    "automated_elapsed_minutes",
                )
            ),
            "Source observations and elapsed time must remain unknown",
        )
        _require(
            isinstance(row["boundary"], str) and bool(row["boundary"].strip()),
            "Missing component boundary",
        )
        _require(
            type(row["pdf_page"]) is int
            and row["pdf_page"] in spec["source"]["pdf_pages"],
            "Unknown source page",
        )
        if row["id"] in (
            "waterjet-abrasive-path",
            "waterjet-cutbed-level",
            "waterjet-water-seals",
        ):
            _require(
                row["panel_fraction"] == [0, 0, 0],
                "Physical source component cannot borrow a UI",
            )
        for phase, (driver, allowed_owners) in contract.items():
            _keys(row["counts"][phase], {"driver", "rate"}, "component count")
            _require(
                row["counts"][phase]["driver"] == driver, "Incorrect component driver"
            )
            _triple(row["counts"][phase]["rate"], "conditional execution rate", 1)
            _keys(row["owner_by_phase"][phase], allowed_owners, "component owners")
            probabilities = [
                _number(value, "conditional owner probability", 1)
                for value in row["owner_by_phase"][phase].values()
            ]
            _close(sum(probabilities), 1, "exclusive input owner probabilities")


def _workload(
    spec: dict[str, Any], profile: dict[str, Any], endpoint: int
) -> dict[str, float]:
    jobs = profile["sessions"][endpoint] * profile["jobs_per_session"][endpoint]
    runtime_hours = jobs * spec["runtime_hours_per_cut"][endpoint]
    service = (
        runtime_hours / spec["service_interval_hours"]
    )  # Preserve partial service-clock carry-in in expectation.
    result = dict(
        jobs=jobs,
        runtime_hours=runtime_hours,
        service_opportunities=service,
        bed_inspections=2 * jobs,
        affected_jobs=jobs * profile["fault_probability"][endpoint],
        novel_jobs=jobs * profile["novel_fraction"][endpoint],
        tank_cycles=service + profile["extra_idle_cycles"][endpoint],
        commissioning=1,
    )
    for label, value in result.items():
        _number(value, label)
    _require(runtime_hours <= 720, "Runtime exceeds one machine per 30-day horizon")
    return result


def _empty_owner(task_id: str, boundary: str) -> dict[str, Any]:
    return dict(
        owner_id=("source:" if task_id in new_roots else "canonical:") + task_id,
        task_id=task_id,
        semantic_boundary=boundary,
        event_count=0.0,
        baseline_active_minutes=0.0,
        removed_active_minutes=0.0,
        added_active_minutes=0.0,
        baseline_ui_minutes=0.0,
        removed_ui_minutes=0.0,
        added_ui_minutes=0.0,
        physical_active_minutes=0.0,
        other_unclassified_active_minutes=0.0,
        components=[],
        observed_frequency=None,
        observed_duration=None,
        automated_elapsed_minutes=None,
    )  # Components never create a second parent owner.


def compile_waterjet_source(
    owners: dict[str, Any],
    spec: dict[str, Any],
    cases: tuple,
    select_frequency: Callable[[dict[str, Any], int, str | None], float],
) -> dict[str, Any]:
    _validate_spec(spec)
    canonical_task_count = owners.get("summary", {}).get("canonical_task_count")
    _require(
        isinstance(canonical_task_count, int) and not isinstance(canonical_task_count, bool)
        and canonical_task_count > 0,
        "Expected a positive canonical task count",
    )
    case_ids = [case[0] for case in cases]
    _require(
        len(case_ids) == len(set(case_ids))
        and {"reference", "joint-low", "joint-high"} <= set(case_ids),
        "Missing or duplicate source cases",
    )
    for (
        case_id,
        frequency_endpoint,
        duration_endpoint,
        fraction_endpoint,
        flat,
        target,
    ) in cases:
        _require(
            all(
                type(value) is int and value in (0, 1, 2)
                for value in (frequency_endpoint, duration_endpoint, fraction_endpoint)
            ),
            "Invalid case endpoint",
        )
        _require(
            type(flat) is bool
            and target in (None, "day-to-day", "debugging", "maintenance"),
            "Invalid case policy",
        )  # Source functions have fixed purpose phases.
    # Resolved owners retain the source machine identity; other-cnc is the
    # catalog applicability category, not a resolver ledger machine.
    source_rows = [
        row
        for row in owners["episodes"]
        if row["machine_id"] == spec["source_machine_id"]
    ]
    source_decisions = [
        row
        for row in owners["decisions"]
        if row["machine_id"] == spec["source_machine_id"]
    ]
    row_index: dict[tuple[str, str, str], dict[str, Any]] = {}
    for row in source_rows:
        key = (row["profile_id"], row["phase"], row["task_id"])
        _require(
            key not in row_index and row["owner_id"] == "canonical:" + row["task_id"],
            "Duplicate or noncanonical baseline owner",
        )
        _require(row["phase"] in phases, "Unknown baseline phase")
        horizon = (
            ("commissioning_episode", 1) if row["phase"] == "setup" else ("day", 30)
        )
        _require(
            (row["horizon_unit"], row["horizon_length"]) == horizon,
            "Baseline horizon mismatch",
        )
        for field in ("frequency", "active_minutes", "panel_fraction"):
            _triple(
                row[field],
                "baseline " + field,
                1 if field == "panel_fraction" else None,
            )
        row_index[key] = row
    scenarios: list[dict[str, Any]] = []
    for profile_id, profile in spec["profiles"].items():
        decisions = [row for row in source_decisions if row["profile_id"] == profile_id]
        decision_keys = {(row["task_id"], row["phase"]) for row in decisions}
        task_ids = {row["task_id"] for row in decisions}
        _require(
            len(task_ids) == canonical_task_count
            and len(decisions) == len(decision_keys) == canonical_task_count * 4
            and decision_keys
            == {(task_id, phase) for task_id in task_ids for phase in phases},
            "Incomplete baseline task/profile/phase coverage",
        )
        _require(
            (parent_ids | set(spec["boundary_exclusions"])) <= task_ids
            and not (new_roots & task_ids),
            "Unknown canonical parent or source root collision",
        )
        _require(
            all(
                row["disposition"] in ("modeled", "explicit-nonuse", "inapplicable", "held-unknown")
                for row in decisions
            ),
            "Unknown canonical disposition",
        )
        expected_rows = {
            (row["task_id"], row["phase"])
            for row in decisions
            if row["disposition"] in ("modeled", "explicit-nonuse")
        }
        actual_rows = {
            (task_id, phase)
            for candidate_profile, phase, task_id in row_index
            if candidate_profile == profile_id
        }
        _require(
            actual_rows == expected_rows,
            "Baseline episodes do not match canonical decisions",
        )
        for function in spec["functions"]:
            for phase, phase_owners in function["owner_by_phase"].items():
                for task_id in set(phase_owners) - new_roots:
                    _require(
                        (profile_id, phase, task_id) in row_index,
                        "Missing applicable canonical parent: " + task_id,
                    )
        results: list[dict[str, Any]] = []
        for (
            case_id,
            frequency_endpoint,
            duration_endpoint,
            fraction_endpoint,
            flat,
            target,
        ) in cases:
            workload = _workload(spec, profile, frequency_endpoint)
            for phase in phases:
                if phase == "setup" and target is not None:
                    continue
                groups: dict[str, dict[str, Any]] = {}
                for source_row in source_rows:
                    if (source_row["profile_id"], source_row["phase"]) != (
                        profile_id,
                        phase,
                    ):
                        continue
                    task_id = source_row["task_id"]
                    boundary = spec["remainder_boundaries"].get(
                        task_id, source_row["semantic_boundary"]
                    )
                    boundary += " " + spec["boundary_exclusions"].get(task_id, "")
                    group = _empty_owner(task_id, boundary.strip())
                    if task_id in parent_ids:
                        group["generic_remainder_boundary"] = boundary.strip()
                        group["semantic_boundary"] = (
                            "Revised source owner: "
                            + boundary.strip()
                            + " The explicitly attached source components are included once within this owner."
                        )
                    frequency = _number(
                        select_frequency(source_row, frequency_endpoint, target),
                        "selected baseline frequency",
                    )
                    duration = source_row["active_minutes"][duration_endpoint]
                    fraction = source_row["panel_fraction"][fraction_endpoint]
                    reserved = spec["parent_reservations"].get(task_id, 0)
                    active = _number(frequency * duration, "baseline active budget")
                    ui = active * fraction
                    group.update(
                        event_count=frequency,
                        baseline_active_minutes=active,
                        removed_active_minutes=active * reserved,
                        baseline_ui_minutes=ui,
                        removed_ui_minutes=ui * reserved,
                        other_unclassified_active_minutes=active
                        * (1 - reserved)
                        * (1 - fraction),
                    )
                    groups[task_id] = group
                for function in spec["functions"]:
                    if phase not in function["counts"]:
                        continue
                    count_rule = function["counts"][phase]
                    group_count = (
                        workload[count_rule["driver"]]
                        * count_rule["rate"][frequency_endpoint]
                    )
                    for task_id, probability in function["owner_by_phase"][
                        phase
                    ].items():
                        group = groups.setdefault(
                            task_id, _empty_owner(task_id, function["boundary"])
                        )
                        if task_id in new_roots:
                            group["title"] = function["title"]
                        count = group_count * probability
                        occurrences = count * function["multiplicity"]
                        active = _number(
                            occurrences * function["active_minutes"][duration_endpoint],
                            "component active budget",
                        )
                        ui = active * function["panel_fraction"][fraction_endpoint]
                        component = dict(
                            function_id=function["id"],
                            title=function["title"],
                            ownership=function["ownership"],
                            phase=phase,
                            owner_id=group["owner_id"],
                            group_event_count=count,
                            occurrences=occurrences,
                            conditional_owner_probability=probability,
                            active_minutes_per_occurrence=function["active_minutes"][
                                duration_endpoint
                            ],
                            active_budget_minutes=active,
                            ui_budget_minutes=ui,
                            physical_active_minutes=active - ui,
                            boundary=function["boundary"],
                            observed_frequency=None,
                            observed_duration=None,
                            automated_elapsed_minutes=None,
                            disposition="modeled" if count else "explicit_zero",
                        )
                        group["components"].append(component)
                        group["event_count"] = max(
                            group["event_count"], count
                        )  # Apply the declared maximal-nesting episode union.
                        group["added_active_minutes"] += active
                        group["added_ui_minutes"] += ui
                        group["physical_active_minutes"] += active - ui
                episodes: list[dict[str, Any]] = []
                for group in groups.values():
                    active = (
                        group["baseline_active_minutes"]
                        - group["removed_active_minutes"]
                        + group["added_active_minutes"]
                    )
                    ui = (
                        group["baseline_ui_minutes"]
                        - group["removed_ui_minutes"]
                        + group["added_ui_minutes"]
                    )
                    count = group["event_count"]
                    _require(
                        count > 0 or active == 0,
                        "Positive budget without owner episode",
                    )
                    group.update(
                        active_budget_minutes=active,
                        ui_budget_minutes=ui,
                        active_minutes_per_episode=active / count if count else 0,
                        ui_attention_fraction=ui / active if active else 0,
                    )  # Derive coupled scalar duration and fraction after replacement.
                    _close(
                        active,
                        ui
                        + group["physical_active_minutes"]
                        + group["other_unclassified_active_minutes"],
                        "owner attention partition",
                    )
                    episodes.append(
                        dict(
                            episode_id=group["owner_id"],
                            owner_id=group["owner_id"],
                            event_count=count,
                            active_minutes_per_episode=group[
                                "active_minutes_per_episode"
                            ],
                            ui_attention_fraction=group["ui_attention_fraction"],
                            alternatives=[
                                dict(
                                    alternative_id="unresolved_source_ui",
                                    probability=1,
                                    active_state_keys=[],
                                    attention_allocations=[],
                                    unresolved_ui_share=1,
                                )
                            ],
                        )
                    )  # All UI demand remains unresolved.
                horizon_unit, horizon_length = (
                    ("commissioning_episode", 1) if phase == "setup" else ("day", 30)
                )
                ledger = dict(
                    scope=dict(
                        horizon_unit=horizon_unit, horizon_length=horizon_length
                    ),
                    policy=dict(
                        frequency_metric="state_use_episodes",
                        episode_phase_policy="one_phase_per_episode",
                        selected_case_id=case_id,
                    ),
                    records=[],
                    episodes=episodes,
                    parameter_priors={},
                    cases=[dict(case_id=case_id, parameter_overrides={})],
                )
                evaluated = scope_raw(ledger)["cases"][0]
                audit = dict(evaluated["audit"])
                fields = (
                    "active_budget_minutes",
                    "baseline_active_minutes",
                    "removed_active_minutes",
                    "added_active_minutes",
                    "baseline_ui_minutes",
                    "removed_ui_minutes",
                    "added_ui_minutes",
                    "physical_active_minutes",
                )
                audit.update(
                    {
                        field: math.fsum(group[field] for group in groups.values())
                        for field in fields
                    }
                )
                audit["unclassified_remainder_active_minutes"] = math.fsum(
                    group["other_unclassified_active_minutes"]
                    for group in groups.values()
                )
                _close(
                    audit["active_budget_minutes"],
                    audit["baseline_active_minutes"]
                    - audit["removed_active_minutes"]
                    + audit["added_active_minutes"],
                    "source replacement active total",
                )
                _close(
                    audit["ui_budget_minutes"],
                    audit["baseline_ui_minutes"]
                    - audit["removed_ui_minutes"]
                    + audit["added_ui_minutes"],
                    "source replacement UI total",
                )
                _close(
                    audit["other_unclassified_active_minutes"],
                    audit["physical_active_minutes"]
                    + audit["unclassified_remainder_active_minutes"],
                    "source non-UI classification",
                )  # Do not double-add the raw non-UI remainder.
                _close(audit["allocated_attention_minutes"], 0, "absent source graph")
                _close(
                    audit["unresolved_attention_minutes"],
                    audit["ui_budget_minutes"],
                    "source residual UI",
                )
                results.append(
                    dict(
                        case_id=case_id,
                        phase=phase,
                        horizon_unit=horizon_unit,
                        horizon_length=horizon_length,
                        owners=list(groups.values()),
                        audit=audit,
                        derived_workload=workload,
                        demand=evaluated["demand"],
                    )
                )
        timelines: list[dict[str, Any]] = []
        for phase in phases:
            phase_results = [result for result in results if result["phase"] == phase]
            reference = next(
                result for result in phase_results if result["case_id"] == "reference"
            )
            actions: list[dict[str, Any]] = []
            for sequence, group in enumerate(reference["owners"], 1):
                variants = [
                    next(
                        row
                        for row in result["owners"]
                        if row["owner_id"] == group["owner_id"]
                    )
                    for result in phase_results
                ]
                action = dict(sequence=sequence, **deepcopy(group))
                for output_field, scalar_field in (
                    ("frequency", "event_count"),
                    ("active_minutes", "active_minutes_per_episode"),
                    ("panel_fraction", "ui_attention_fraction"),
                ):
                    values = [row[scalar_field] for row in variants]
                    action[output_field] = [
                        min(values),
                        group[scalar_field],
                        max(values),
                    ]  # Marginal tested ranges are not inputs to a new calculation.
                action["range_semantics"] = (
                    "Marginal minimum/reference/maximum over named cases; use case_results for joint budgets, never multiply marginal endpoints."
                )
                actions.append(action)
            timelines.append(
                dict(
                    machine_id="waterjet",
                    normalized_machine_id="other-cnc",
                    profile_id=profile_id,
                    source_model_id=spec["source_model_id"],
                    source_scenario_id=spec["source_model_id"]
                    + "::"
                    + profile["scenario_id"],
                    phase=phase,
                    horizon_unit=reference["horizon_unit"],
                    horizon_length=reference["horizon_length"],
                    ordering_basis="Canonical inventory followed by source roots; analytical grouping, not operating instructions.",
                    actions=actions,
                )
            )
        steady = []
        for case_id in case_ids:
            rows = [
                result
                for result in results
                if result["case_id"] == case_id and result["phase"] != "setup"
            ]
            fields = [
                key
                for key, value in rows[0]["audit"].items()
                if key != "case_id" and isinstance(value, (int, float))
            ]
            steady.append(
                dict(
                    case_id=case_id,
                    horizon_unit="day",
                    horizon_length=30,
                    audit={
                        field: math.fsum(row["audit"][field] for row in rows)
                        for field in fields
                    },
                )
            )
        recurring_totals: dict[tuple[str, str], list[float]] = {}
        for result in results:
            if result["phase"] == "setup":
                continue  # Keep the separate horizon out of this check.
            for group in result["owners"]:
                total = recurring_totals.setdefault(
                    (result["case_id"], group["owner_id"]), [0.0, 0.0, 0.0]
                )
                for index, field in enumerate(
                    ("event_count", "active_budget_minutes", "ui_budget_minutes")
                ):
                    total[index] += group[field]
        for (case_id, owner_id), total in recurring_totals.items():
            if not case_id.startswith("phase-vertex:"):
                continue
            for actual, reference in zip(
                total, recurring_totals[("reference", owner_id)]
            ):
                _close(actual, reference, "recurring owner phase partition")
        coverage = [
            dict(
                function_id=function["id"],
                owner_by_phase=deepcopy(function["owner_by_phase"]),
                inapplicable_phases=[
                    phase for phase in phases if phase not in function["counts"]
                ],
                observed_frequency=None,
                observed_duration=None,
            )
            for function in spec["functions"]
        ]
        superseded = [
            deepcopy(row)
            for row in source_rows
            if row["profile_id"] == profile_id and row["task_id"] in parent_ids
        ]
        scenarios.append(
            dict(
                source_scenario_id=spec["source_model_id"]
                + "::"
                + profile["scenario_id"],
                source_scenario_reference=profile["scenario_id"],
                profile_id=profile_id,
                source_machine_id="waterjet",
                baseline_machine_id="other-cnc",
                canonical_decisions=deepcopy(decisions),
                function_coverage=coverage,
                superseded_baseline=superseded,
                timelines=timelines,
                case_results=results,
                steady_state=steady,
                screen_results=None,
                screen_status="unresolved_no_compatible_graph",
                observed_frequency=None,
                observed_duration=None,
            )
        )
    return dict(
        schema_version=1,
        source_model_id=spec["source_model_id"],
        basis="analyst_assumption",
        assumption_specification=deepcopy(spec),
        assumptions=deepcopy(spec["assumptions"]),
        source=deepcopy(spec["source"]),
        scenarios=scenarios,
        canonical_task_count=canonical_task_count,
        source_function_count=8,
        new_disjoint_root_count=4,
        composite_totals_imported=False,
        observed_frequency=None,
        observed_duration=None,
    )
