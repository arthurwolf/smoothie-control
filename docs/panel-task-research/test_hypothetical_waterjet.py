"""Source ownership and conservation tests."""

import copy
import functools
import json
import math
import unittest
from pathlib import Path
from hypothetical_model import CASES, _frequency
from hypothetical_waterjet import compile_waterjet_source

_active = "active_budget_minutes"
_ui = "ui_budget_minutes"
_physical = "physical_active_minutes"
_other = "other_unclassified_active_minutes"
_events = "event_count"
_groups = "group_event_count"
_profiles = ("occasional", "prototype", "repeat-production")
_phases = ("setup", "day-to-day", "debugging", "maintenance")
_functions = {
    "waterjet-" + name
    for name in (
        "tank-clean",
        "abrasive-path",
        "cutbed-level",
        "water-seals",
        "abrasive-flow",
        "level-setup",
        "input-check",
        "cut-rate-test",
    )
}


@functools.lru_cache(maxsize=1)
def _owners():
    tasks = json.loads(Path(__file__).with_name("tasks.json").read_text())["tasks"]
    episodes, decisions = [], []
    for task in tasks:
        recurring = [p for p in task["phases"] if p != "setup"]
        shares = {p: 1 / len(recurring) for p in recurring}
        vertices = [
            {p: int(p == selected) for p in recurring} for selected in recurring
        ]
        for p in _profiles:
            for phase in _phases:
                context = dict(
                    task_id=task["id"],
                    machine_id="waterjet",
                    profile_id=p,
                    phase=phase,
                    owner_id="canonical:" + task["id"],
                )
                applicable = (
                    "other-cnc" in task["machine_types"] and phase in task["phases"]
                )
                decisions.append(
                    {
                        **context,
                        "disposition": "modeled" if applicable else "inapplicable",
                    }
                )
                if not applicable:
                    continue
                emergency = task["id"] == "emergency"
                fraction = (
                    [0, 0, 0]
                    if emergency
                    or task["interaction_mode"] in ("physical", "off-machine")
                    else [0.2, 0.5, 0.8]
                )
                row = {
                    **context,
                    "active_minutes": [1, 2, 3],
                    "panel_fraction": fraction,
                    "semantic_boundary": task["description"],
                }
                if phase == "setup":
                    row.update(
                        frequency=[0, 0, 0] if emergency else [1, 1, 1],
                        horizon_unit="commissioning_episode",
                        horizon_length=1,
                    )
                else:
                    root = [0, 0, 0] if emergency else [2, 4, 6]
                    row.update(
                        frequency=[v * shares[phase] for v in root],
                        horizon_unit="day",
                        horizon_length=30,
                        root_frequency=root,
                        recurring_root_id=":".join((task["id"], "waterjet", p)),
                        phase_share=shares[phase],
                        phase_simplex_vertices=vertices,
                    )
                episodes.append(row)
    episodes.append({**copy.deepcopy(episodes[0]), "machine_id": "other-cnc"})
    return dict(
        episodes=episodes,
        decisions=decisions,
        summary=dict(canonical_task_count=len(tasks)),
    )


@functools.lru_cache(maxsize=1)
def _spec():
    return json.loads(
        Path(__file__).with_name("hypothetical-waterjet.json").read_text()
    )


def _compile(spec=None, owners=None):
    return compile_waterjet_source(
        _owners() if owners is None else owners,
        _spec() if spec is None else spec,
        CASES,
        _frequency,
    )


@functools.lru_cache(maxsize=1)
def _result():
    return _compile()


def _cases(result=None):
    for s in (_result() if result is None else result)["scenarios"]:
        for c in s["case_results"]:
            yield s, c


def _components(c):
    for o in c["owners"]:
        for x in o["components"]:
            yield o, x


def _indexed(result):
    return {
        (s["profile_id"], c["phase"], c["case_id"], o["owner_id"]): o
        for s, c in _cases(result)
        for o in c["owners"]
    }


class WaterjetSourceTests(unittest.TestCase):
    def test_held_unknown_decisions_do_not_create_source_owners(self):
        owners = copy.deepcopy(_owners())
        held = {'configure-alternative-hotend-fan-detection', 'configure-extruder-ecool-mode'}
        rows = [row for row in owners['decisions'] if row['task_id'] in held]
        self.assertEqual(24, len(rows))
        self.assertFalse(any(row['task_id'] in held for row in owners['episodes']))
        for row in rows:
            row['disposition'] = 'held-unknown'
        baseline, result = _compile(), _compile(owners=owners)
        for before, after in zip(baseline['scenarios'], result['scenarios']):
            for key in ('timelines', 'case_results', 'steady_state', 'superseded_baseline'):
                self.assertEqual(before[key], after[key])
            self.assertEqual({'held-unknown'}, {row['disposition'] for row in after['canonical_decisions'] if row['task_id'] in held})

    def test_real_resolver_machine_contract(self):
        from hypothetical_owners import resolve_hypothetical_owners

        owners = resolve_hypothetical_owners(Path(__file__).parent)
        result = _compile(owners=owners)
        self.assertEqual(len(result["scenarios"]), 3)
        self.assertEqual(sum(len(s["timelines"]) for s in result["scenarios"]), 12)
        for scenario in result["scenarios"]:
            self.assertTrue(
                all(
                    row["machine_id"] == "waterjet"
                    for row in scenario["canonical_decisions"]
                )
            )
            for case in scenario["case_results"]:
                self.assertEqual(case["demand"], {})
                self._close(case["audit"]["allocated_attention_minutes"], 0)
                self._close(
                    case["audit"]["unresolved_attention_minutes"],
                    case["audit"]["ui_budget_minutes"],
                )

    def _close(self, left, right):
        self.assertAlmostEqual(left, right, delta=1e-8)

    def _reject(self, spec=None, owners=None):
        with self.assertRaises(ValueError):
            _compile(spec, owners)

    def test_inventory(self):
        owners = copy.deepcopy(_owners())
        before = copy.deepcopy(owners)
        result = _compile(owners=owners)
        self.assertEqual(owners, before)
        self.assertEqual(owners["summary"]["canonical_task_count"], 183)
        self.assertEqual(len(owners["decisions"]), 183 * 3 * 4)
        self.assertEqual({s["profile_id"] for s in result["scenarios"]}, set(_profiles))
        self.assertEqual(len({s["source_scenario_id"] for s in result["scenarios"]}), 3)
        self.assertFalse(_functions & {o["task_id"] for o in owners["episodes"]})
        for s in result["scenarios"]:
            self.assertEqual(len(s["timelines"]), 4)
            self.assertEqual({t["phase"] for t in s["timelines"]}, set(_phases))
            self.assertEqual(
                {
                    x["function_id"]
                    for c in s["case_results"]
                    if c["case_id"] == "reference"
                    for _, x in _components(c)
                },
                _functions,
            )
            for timeline in s["timelines"]:
                self.assertEqual(timeline["machine_id"], "waterjet")
                self.assertEqual(timeline["source_model_id"], result["source_model_id"])

    def test_conservation(self):
        for s, c in _cases():
            inherited = {
                r["task_id"]
                for r in _owners()["episodes"]
                if (r["machine_id"], r["profile_id"], r["phase"])
                == ("waterjet", s["profile_id"], c["phase"])
            }
            self.assertTrue(inherited <= {o["task_id"] for o in c["owners"]})
            self.assertEqual(
                len(c["owners"]), len({o["owner_id"] for o in c["owners"]})
            )
            self.assertEqual(
                c["horizon_unit"],
                "commissioning_episode" if c["phase"] == "setup" else "day",
            )
            for o in c["owners"]:
                for field in ("active", "ui"):
                    self._close(
                        o[field + "_budget_minutes"],
                        o["baseline_" + field + "_minutes"]
                        - o["removed_" + field + "_minutes"]
                        + o["added_" + field + "_minutes"],
                    )
                    self._close(
                        o["added_" + field + "_minutes"],
                        math.fsum(
                            x[field + "_budget_minutes"] for x in o["components"]
                        ),
                    )
                    self._close(
                        o["removed_" + field + "_minutes"],
                        _spec()["parent_reservations"].get(o["task_id"], 0)
                        * o["baseline_" + field + "_minutes"],
                    )
                self._close(o[_active], o[_ui] + o[_physical] + o[_other])
                self._close(o[_active], o[_events] * o["active_minutes_per_episode"])
                self._close(o[_ui], o[_active] * o["ui_attention_fraction"])
                self.assertIsNone(o["observed_frequency"])
                self.assertIsNone(o["observed_duration"])
            ui = math.fsum(o[_ui] for o in c["owners"])
            self._close(c["audit"][_ui], ui)
            self._close(c["audit"]["allocated_attention_minutes"], 0)
            self._close(c["audit"]["unresolved_attention_minutes"], ui)
            self.assertEqual(c["demand"], {})

    def test_timelines(self):
        for s in _result()["scenarios"]:
            expected = {
                (c["phase"], o["owner_id"]): o
                for c in s["case_results"]
                if c["case_id"] == "reference"
                for o in c["owners"]
            }
            shown = {
                (t["phase"], a["owner_id"]): a
                for t in s["timelines"]
                for a in t["actions"]
            }
            self.assertEqual(set(shown), set(expected))
            for key, o in expected.items():
                action = shown[key]
                for field in ("frequency", "active_minutes", "panel_fraction"):
                    values = action[field]
                    self.assertEqual(len(values), 3)
                    self.assertEqual(values, sorted(values))
                    self.assertTrue(
                        all(
                            type(v) in (int, float) and math.isfinite(v) and v >= 0
                            for v in values
                        )
                    )
                self._close(action["frequency"][1], o[_events])
                active = action["frequency"][1] * action["active_minutes"][1]
                self._close(active, o[_active])
                self._close(active * action["panel_fraction"][1], o[_ui])

    def test_primitives(self):
        jobs = {
            "occasional": [1, 9, 24],
            "prototype": [8, 45, 110],
            "repeat-production": [54, 253, 520],
        }
        added = {
            "occasional": (20.431, 3.122375),
            "prototype": (93.245, 12.056875),
            "repeat-production": (354.959, 23.1495),
        }
        endpoints = {"joint-low": 0, "reference": 1, "joint-high": 2}
        for s, c in _cases():
            if c["case_id"] not in endpoints:
                continue
            i = endpoints[c["case_id"]]
            work = c["derived_workload"]
            self._close(work["jobs"], jobs[s["profile_id"]][i])
            self._close(work["runtime_hours"], work["jobs"] * [0.1, 0.25, 0.5][i])
            self._close(work["service_opportunities"], work["runtime_hours"] / 4)
            self._close(work["bed_inspections"], 2 * work["jobs"])
        for s in _result()["scenarios"]:
            for setup, target in ((True, (9, 3)), (False, added[s["profile_id"]])):
                owners = [
                    o
                    for c in s["case_results"]
                    if c["case_id"] == "reference" and (c["phase"] == "setup") == setup
                    for o in c["owners"]
                ]
                for field, value in zip(
                    ("added_active_minutes", "added_ui_minutes"), target
                ):
                    self._close(math.fsum(o[field] for o in owners), value)

    def test_grouping(self):
        f = next(f for f in _spec()["functions"] if f["id"] == "waterjet-input-check")
        endpoints = {row[0]: row[1] for row in CASES}
        for _, c in _cases():
            inputs = [(o, x) for o, x in _components(c) if x["function_id"] == f["id"]]
            if c["phase"] in f["counts"]:
                rule = f["counts"][c["phase"]]
                count = (
                    c["derived_workload"][rule["driver"]]
                    * rule["rate"][endpoints[c["case_id"]]]
                )
                self._close(sum(x["occurrences"] for _, x in inputs), count)
                for o, x in inputs:
                    self._close(
                        x[_groups],
                        count * f["owner_by_phase"][c["phase"]][o["task_id"]],
                    )
            for _, x in _components(c):
                if x["function_id"] == "waterjet-cutbed-level":
                    self._close(x["occurrences"], 2 * x[_groups])

    def test_zero_drivers(self):
        spec = copy.deepcopy(_spec())
        spec["runtime_hours_per_cut"] = [0, 0, 0]
        for p in spec["profiles"].values():
            p["fault_probability"] = [0, 0, 0]
            p["extra_idle_cycles"] = [0, 0, 0]
        rules = {f["id"]: f["counts"] for f in spec["functions"]}
        for _, c in _cases(_compile(spec)):
            for _, x in _components(c):
                driver = rules[x["function_id"]][c["phase"]]["driver"]
                if driver in ("affected_jobs", "service_opportunities", "tank_cycles"):
                    self._close(x["occurrences"], 0)
                    self._close(x[_active], 0)

    def test_phases(self):
        for s in _result()["scenarios"]:
            totals = {}
            for c in s["case_results"]:
                if c["phase"] == "setup":
                    continue
                for _, x in _components(c):
                    values = totals.setdefault(
                        (c["case_id"], x["function_id"]), [0, 0, 0]
                    )
                    for i, field in enumerate(("occurrences", _active, _ui)):
                        values[i] += x[field]
            for (case_id, function_id), values in totals.items():
                if case_id.startswith("phase-vertex:"):
                    for actual, expected in zip(
                        values, totals[("reference", function_id)]
                    ):
                        self._close(actual, expected)
            for steady in s["steady_state"]:
                rows = [
                    c
                    for c in s["case_results"]
                    if c["case_id"] == steady["case_id"] and c["phase"] != "setup"
                ]
                for field in (_active, _ui, _physical):
                    self._close(
                        steady["audit"][field],
                        math.fsum(c["audit"][field] for c in rows),
                    )

    def test_order(self):
        spec = copy.deepcopy(_spec())
        spec["functions"].reverse()
        expected, actual = _indexed(_result()), _indexed(_compile(spec))
        self.assertEqual(set(expected), set(actual))
        for key, row in expected.items():
            for field in (_events, _active, _ui, _physical, _other):
                self._close(row[field], actual[key][field])

    def test_bad_inputs(self):
        changes = [
            ("schema_version", 999),
            ("service_interval_hours", 0),
            ("service_interval_hours", True),
            ("runtime_hours_per_cut", [0.1, 0.25, float("inf")]),
            ("baseline_machine_id", "fdm"),
            ("source_machine_id", "other-cnc"),
            ("observed_frequency", 1),
        ]
        for key, value in changes:
            spec = copy.deepcopy(_spec())
            spec[key] = value
            self._reject(spec)
        for value in (True, float("nan"), float("inf"), -1):
            for field in ("active_minutes", "panel_fraction"):
                spec = copy.deepcopy(_spec())
                spec["functions"][0][field][0] = value
                self._reject(spec)
        for field, values in (
            ("active_minutes", [3, 2, 1]),
            ("panel_fraction", [0, 0.5, 1.1]),
        ):
            spec = copy.deepcopy(_spec())
            spec["functions"][0][field] = values
            self._reject(spec)
        for duplicate in (False, True):
            spec = copy.deepcopy(_spec())
            spec["functions"].pop()
            if duplicate:
                spec["functions"].append(copy.deepcopy(spec["functions"][0]))
            self._reject(spec)

    def test_bad_owners(self):
        for parent, fraction in (
            ("invented-owner", 0.25),
            ("daily-clean", 1.01),
            ("daily-clean", True),
        ):
            spec = copy.deepcopy(_spec())
            spec["parent_reservations"][parent] = fraction
            self._reject(spec)
        for phase_owners in ({"bed-mesh": 1}, {"prove-safety": 0.75, "sensors": 0.5}):
            spec = copy.deepcopy(_spec())
            next(f for f in spec["functions"] if f["id"] == "waterjet-input-check")[
                "owner_by_phase"
            ]["setup"] = phase_owners
            self._reject(spec)
        owners = copy.deepcopy(_owners())
        index = next(
            i for i, r in enumerate(owners["episodes"]) if r["task_id"] == "daily-clean"
        )
        owners["episodes"].pop(index)
        self._reject(owners=owners)
        owners = copy.deepcopy(_owners())
        owners["episodes"].append(copy.deepcopy(owners["episodes"][index]))
        self._reject(owners=owners)


if __name__ == "__main__":
    unittest.main()
